#ifndef TRACKING_H
#define TRACKING_H

#include <stdbool.h>
#include <stdint.h>
#include "ti_msp_dl_config.h"

typedef enum {
    EG1 = 0,
    EG2,
    EG3,
    EG4,
    TEST_MODE,
    MODE_NONE
} FunctionSelect;

typedef enum {
    EN = 0,
    UEN
} FunctionEnableState;

extern FunctionSelect function_Select;
extern FunctionEnableState function_EnState;
extern float base_speed;


#define SENSOR_PORT GPIOA
#define PIN_L2 sensor_sensor0_PIN
#define PIN_L1 sensor_sensor1_PIN
#define PIN_M  sensor_sensor2_PIN
#define PIN_R1 sensor_sensor3_PIN
#define PIN_R2 sensor_sensor4_PIN

#define LINE_BLACK 1
#define LINE_WHITE 0

#define TRACK_READ(pin) ((DL_GPIO_readPins(SENSOR_PORT, (pin)) & (pin)) ? LINE_BLACK : LINE_WHITE)

uint8_t Track_ReadStateRaw(void);
uint8_t Track_ReadStateFiltered(void);

#define TRACK_STATE Track_ReadStateFiltered()

void prob1_sov(void);
void prob2_sov(void);
void prob3_sov(void);
void prob4_sov(void);
_Bool SCAN_STATE_MACHINE(void);
void ScanStateMachine_Reset(void);
uint8_t ScanStateMachine_GetState(void);
void Track_Follow_line(void) ;
void Test(void);
void Track_Control(void);

#endif
