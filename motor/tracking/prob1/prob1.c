#include "prob1.h"
#include "../JY61P/JY61P.h"
#include "../../decoder/decoder.h"
#include "../../motor/car_control.h"
#include "../tracking.h"

#include <stdlib.h>

const float PROB1_DRIVE_SPEED = 30.0f;

// 题目一阶段枚举
enum {
  STAGE_1_STRAIGHT,
  STAGE_2_FOINDLINE,
} prov1_stage_enum = STAGE_1_STRAIGHT;
//扫描状态枚举

volatile bool prob1_done = false;
volatile float prob1_distance_count = 0.0f;

uint8_t prob1_get_stage(void) {
  return (uint8_t)prov1_stage_enum;
}

void eg1_init(void) {
  prob1_done = false;
  prob1_distance_count = 0.0f;
  prov1_stage_enum = STAGE_1_STRAIGHT;
  Encoder_Reset_Distance();
  ScanStateMachine_Reset();
  Car_Stop();
}

void prob1_sov(void) {

  if (prob1_done) {
    Car_Stop();
    return;
  }
  if (!prob1_done) {
    float left_delta;
    float right_delta;

    switch (prov1_stage_enum) {
    case STAGE_1_STRAIGHT:
      Encoder_Update_Distance();
      
      left_delta = Encoder_Get_Distance_CM(1);
      right_delta = Encoder_Get_Distance_CM(0);
      prob1_distance_count = ((left_delta) + (right_delta)) / 2;

      CarControl_SetStraightSpeed(PROB1_DRIVE_SPEED,1.0f); /* 开机后沿直线走固定距离 */

      if (prob1_distance_count >= 105 && TRACK_STATE != 0x00U) {
        Car_Stop(); /* 到达目标距离后先结束直行，再开始左右扫描。 */
        DL_GPIO_setPins(LED_PORT, LED_Board_PIN);
        prob1_done = true;
        Car_Stop();
        Encoder_Reset_Distance();
        return;
      } else if (prob1_distance_count >= 105 && TRACK_STATE == 0x00U) {
        ScanStateMachine_Reset(); /* 每次进入找线阶段都从左扫状态重新开始。 */
        prov1_stage_enum = STAGE_2_FOINDLINE;
      }
      break;

    case STAGE_2_FOINDLINE:
      if(SCAN_STATE_MACHINE()){
        DL_GPIO_setPins(LED_PORT, LED_Board_PIN);
        prob1_done = true;
        Car_Stop();
      }
      break;
    }
  }
}
