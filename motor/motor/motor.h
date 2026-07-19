#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>

// ========== 电机控制函数 ==========
void Motor_Init(void);

// 左电机
void Motor_Left_SetPWM(int16_t duty);
void Motor_Left_Stop(void);
int16_t Motor_Left_GetSpeed(void);
int16_t Motor_Left_GetLastPWM(void);

// 右电机
void Motor_Right_SetPWM(int16_t duty);
void Motor_Right_Stop(void);
int16_t Motor_Right_GetSpeed(void);
int16_t Motor_Right_GetLastPWM(void);

#endif
