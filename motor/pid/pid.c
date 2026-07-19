#include "pid.h"
#include <math.h>
#include "../JY61P/JY61P.h"
#include "../decoder/decoder.h"
#include "../motor/motor.h"
#include "../tracking/tracking.h"
#include "../Time_manager/timemanager.h"
#include "car_control.h"

extern volatile Encoder Encoder_A;
extern volatile Encoder Encoder_B;

PID_TypeDef PID_Left, PID_Right, PID_Angle, PID_Dir;
static CascadePID_TypeDef s_angle_left_loop;
static CascadePID_TypeDef s_angle_right_loop;
float s_dir_base_speed = 30.0f;

uint8_t g_pid_mode = PID_MODE_SPEED;

void PID_Reset(PID_TypeDef *pid) {
  pid->Actual_Val = 0.0f;
  pid->Error = 0.0f;
  pid->Last_Error = 0.0f;
  pid->Prev_Error = 0.0f;
  pid->PID_Output = 0.0f;
}

float PID_Calculate(PID_TypeDef *pid, float measured_val) {
  float delta_pwm;

  pid->Actual_Val = measured_val;
  pid->Error = pid->Target_Val - pid->Actual_Val;

  delta_pwm = pid->Kp * (pid->Error - pid->Last_Error) + pid->Ki * pid->Error +
              pid->Kd * (pid->Error - 2.0f * pid->Last_Error + pid->Prev_Error);

  pid->PID_Output += delta_pwm;
  pid->Prev_Error = pid->Last_Error;
  pid->Last_Error = pid->Error;

  if (pid->PID_Output > pid->PID_Limit) {
    pid->PID_Output = pid->PID_Limit;
  }
  if (pid->PID_Output < -pid->PID_Limit) {
    pid->PID_Output = -pid->PID_Limit;
  }

  return pid->PID_Output;
}
float PID_Calculate_forAngle(PID_TypeDef *pid, float measured_val) {
  float delta_pwm;

  pid->Actual_Val = measured_val;
  pid->Error = Angle_Wrap180(pid->Target_Val - pid->Actual_Val);

  delta_pwm = pid->Kp * (pid->Error - pid->Last_Error) + pid->Ki * pid->Error +
              pid->Kd * (pid->Error - 2.0f * pid->Last_Error + pid->Prev_Error);

  pid->PID_Output += delta_pwm;
  pid->Prev_Error = pid->Last_Error;
  pid->Last_Error = pid->Error;

  if (pid->PID_Output > pid->PID_Limit) {
    pid->PID_Output = pid->PID_Limit;
  }
  if (pid->PID_Output < -pid->PID_Limit) {
    pid->PID_Output = -pid->PID_Limit;
  }

  return pid->PID_Output;
}

void PID_loop_Init(PID_TypeDef *loop, float target, float kp, float ki,
                   float kd, float limit, float init_output) {
  loop->Target_Val = target;
  loop->Kp = kp;
  loop->Ki = ki;
  loop->Kd = kd;
  loop->PID_Limit = limit;
  loop->PID_Output = init_output;

  PID_Reset(loop);
}

void CascadePID_Bind(CascadePID_TypeDef *cascade, PID_TypeDef *outer_pid,
                     PID_TypeDef *inner_pid) {
  cascade->outer = outer_pid;
  cascade->inner = inner_pid;
}

float CascadePID_Update(CascadePID_TypeDef *cascade, float outer_measured,
                        float inner_measured) {
  float outer_output;

  outer_output = PID_Calculate_forAngle(cascade->outer, outer_measured);
  cascade->inner->Target_Val = outer_output;

  return PID_Calculate(cascade->inner, inner_measured);
}

void PID_loop_Connect(CascadePID_TypeDef *cascade, PID_TypeDef *outer,
                      PID_TypeDef *inner) {
  CascadePID_Bind(cascade, outer, inner);
}
void PID_Switch(uint8_t MODE) { g_pid_mode = MODE; }

void PID_Init(void) {
  DL_TimerA_startCounter(pid_timer_INST);
  NVIC_SetPriority(pid_timer_INST_INT_IRQN, 2);
  NVIC_EnableIRQ(pid_timer_INST_INT_IRQN);

  PID_loop_Init(&PID_Left, 0.0f, 15.5f, 1.2f, 0.5f, 1600.0f, 0.0f);
  PID_loop_Init(&PID_Right, 0.0f, 15.5f, 1.2f, 0.5f, 1600.0f, 0.0f);
  PID_loop_Init(&PID_Angle, 0.0f, 4.4f, 0.5f, 25.0f, 300.0f, 0.0f);
  PID_loop_Init(&PID_Dir,   0.0f, 5.0f, 0.3f, 10.0f, 4.4f,  0.0f);

  PID_loop_Connect(&s_angle_left_loop, &PID_Angle, &PID_Left);
  PID_loop_Connect(&s_angle_right_loop, &PID_Angle, &PID_Right);

  CarControl_Init();
}

void Motor_PID_Init(void) { PID_Init(); } /* 兼容旧调用入口 */

void motor_control(void) {
  float left_speed, right_speed;
  float left_pwm_out, right_pwm_out;
  float turn_out, dir_out;

  Track_Control();

  left_speed  = Encoder_A.Obtained_Get_Encoder_Count;
  right_speed = Encoder_B.Obtained_Get_Encoder_Count;

  switch (g_pid_mode) {
  case PID_MODE_SPEED:
    /* 纯速度环：循迹时使用，目标由 Track_Follow_line 设定 */
    left_pwm_out  = PID_Calculate(&PID_Left,  left_speed);
    right_pwm_out = PID_Calculate(&PID_Right, right_speed);
    break;

  case PID_MODE_ANGLE:
    /* 角度环：扫描转向，差速 PWM 开环输出 */
    turn_out = PID_Calculate_forAngle(&PID_Angle, angle_z);
    if (fabsf(PID_Angle.Error) <= 5.0f) {
      Car_Stop();
    }
    left_pwm_out  = -turn_out;
    right_pwm_out =  turn_out;
    break;

  case PID_MODE_DIR:
    /* 串级：航向 PID(外环) → 速度 PID(内环)
     * 外环输出偏置左右轮速度目标，维持平均速度 = s_dir_base_speed */
    dir_out = PID_Calculate_forAngle(&PID_Dir, angle_z);
    PID_Left.Target_Val  = s_dir_base_speed - dir_out;
    PID_Right.Target_Val = s_dir_base_speed + dir_out;
    left_pwm_out  = PID_Calculate(&PID_Left,  left_speed);
    right_pwm_out = PID_Calculate(&PID_Right, right_speed);
    break;

  default:
    left_pwm_out  = 0;
    right_pwm_out = 0;
    break;
  }
  Motor_Left_SetPWM((int16_t)left_pwm_out);
  Motor_Right_SetPWM((int16_t)right_pwm_out);
}

void pid_timer_INST_IRQHandler(void) {
  if (DL_TimerG_getPendingInterrupt(pid_timer_INST) == DL_TIMER_IIDX_ZERO) {
    motor_control();
  }
}
