#ifndef CAR_CONTROL_H
#define CAR_CONTROL_H

#include <stdint.h>

typedef enum {
    CAR_DIRECTION_FORWARD = 1,
    CAR_DIRECTION_BACKWARD = -1
} CarDirection;

float Angle_Wrap180(float angle_deg);
void CarControl_Init(void);
void CarControl_SetStraightSpeed(float speed, CarDirection direction);
void CarControl_SetStraightSpeed_angle(float speed, float angle);
void CarControl_SetTargetAngle(float angle_deg);
void CarControl_Stop(void);
uint8_t CarControl_IsBusy(void);
uint8_t CarControl_Update(void);
void Car_Stop(void);

#endif
