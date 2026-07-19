#include "car_control.h"

#include <math.h>
#include <stdlib.h>

#include "../decoder/decoder.h"
#include "../JY61P/JY61P.h"
#include "../pid/pid.h"
#include "motor.h"

static uint8_t s_angle_turn_busy = 0U;
static float s_angle_tolerance = 2.0f;

float Angle_Wrap180(float angle_deg)
{
    while (angle_deg > 180.0f) {
        angle_deg -= 360.0f;
    }
    while (angle_deg < -180.0f) {
        angle_deg += 360.0f;
    }
    return angle_deg;
}

void CarControl_Init(void)
{
    s_angle_turn_busy = 0U;
    s_angle_tolerance = 2.0f;
    PID_Reset(&PID_Angle);
    PID_Reset(&PID_Dir);
    PID_Angle.Target_Val = 0.0f;
    PID_Dir.Target_Val    = 0.0f;
    g_pid_mode = PID_MODE_SPEED;
}

void CarControl_SetStraightSpeed(float speed, CarDirection direction)
{
    float target_speed = fabsf(speed);

    if (direction == CAR_DIRECTION_BACKWARD) {
        target_speed = -target_speed;
    }

    g_pid_mode = PID_MODE_SPEED;
    PID_Left.Target_Val  = target_speed;
    PID_Right.Target_Val = target_speed;
}

void CarControl_SetStraightSpeed_angle(float speed, float angle)
{
    /* 串级模式：以 speed 为基准速度直行，同时用航向 PID 锁定 angle 方向 */
    PID_Switch(PID_MODE_DIR);
    s_dir_base_speed = fabsf(speed);
    PID_Dir.Target_Val = Angle_Wrap180(angle);
    PID_Reset(&PID_Dir);
    /* 重置速度 PID 状态，避免前一次模式残留的 Error 历史影响 */
    PID_Reset(&PID_Left);
    PID_Reset(&PID_Right);
    PID_Left.Target_Val  = s_dir_base_speed;
    PID_Right.Target_Val = s_dir_base_speed;
}

void CarControl_SetTargetAngle(float angle_deg) {
  float target_angle;
  if (angle_z == 404.0f) {
    return; /* 姿态角还没准备好时不启动角度环 */
  }
  PID_Switch(PID_MODE_ANGLE);
  target_angle = Angle_Wrap180(angle_deg);
  PID_Angle.Target_Val = target_angle;
  PID_Reset(&PID_Angle);
  s_angle_turn_busy = 1U;
}

void CarControl_Stop(void)
{
    s_angle_turn_busy = 0U;
    /* 不清零速度 PID 目标值，避免状态过渡拍用 target=0 跑出零输出 */
}

uint8_t CarControl_IsBusy(void)
{
    return s_angle_turn_busy;
}

void Car_Stop(void) { CarControl_Stop(); }
