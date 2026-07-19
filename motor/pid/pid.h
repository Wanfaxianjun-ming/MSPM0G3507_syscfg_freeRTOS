#ifndef __PID_H__
#define __PID_H__

#include <stdint.h>
#include "../Time_manager/timemanager.h"

typedef struct {
    float Target_Val;
    float Actual_Val;
    float Error;
    float Last_Error;
    float Prev_Error;
    float Kp, Ki, Kd;
    float PID_Output;
    float PID_Limit;
} PID_TypeDef;

typedef struct {
    PID_TypeDef *outer;
    PID_TypeDef *inner;
} CascadePID_TypeDef;

extern PID_TypeDef PID_Left;
extern PID_TypeDef PID_Right;
extern PID_TypeDef PID_Angle;
extern PID_TypeDef PID_Dir;

/* 控制模式：Speed=速度循迹, Angle=角度转向, Dir=串级航向锁定 */
enum {
  PID_MODE_SPEED = 0,
  PID_MODE_ANGLE = 1,
  PID_MODE_DIR = 2,
};
extern uint8_t g_pid_mode;
extern float s_dir_base_speed;

float PID_Calculate(PID_TypeDef *pid, float measured_val);
float PID_Calculate_forAngle(PID_TypeDef *pid, float measured_val);
void PID_loop_Init(PID_TypeDef *loop,
                   float target,
                   float kp,
                   float ki,
                   float kd,
                   float limit,
                   float init_output);
void CascadePID_Bind(CascadePID_TypeDef *cascade,
                     PID_TypeDef *outer_pid,
                     PID_TypeDef *inner_pid);
float CascadePID_Update(CascadePID_TypeDef *cascade,
                        float outer_measured,
                        float inner_measured);
void PID_loop_Connect(CascadePID_TypeDef *cascade,
                      PID_TypeDef *outer,
                      PID_TypeDef *inner);
void PID_Init(void);
void Motor_PID_Init(void);
void motor_control(void);
void PID_Switch(uint8_t MODE);
void PID_Reset(PID_TypeDef *pid);

#endif
