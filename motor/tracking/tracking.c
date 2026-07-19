#include "tracking.h"
#include "pid.h"
#include "board.h"
#include "prob1/prob1.h"
#include "prob2/prob2.h"
#include "prob3/prob3.h"
#include "prob4/prob4.h"
#include "../decoder/decoder.h"
#include "../JY61P/JY61P.h"
#include "car_control.h"

#include <stdlib.h>


static uint8_t Track_ReadOnce(void)
{
    return ((TRACK_READ(PIN_L2) << 4) |
            (TRACK_READ(PIN_L1) << 3) |
            (TRACK_READ(PIN_M)  << 2) |
            (TRACK_READ(PIN_R1) << 1) |
            (TRACK_READ(PIN_R2) << 0));
}

uint8_t Track_ReadStateRaw(void)
{
    return Track_ReadOnce();
}

uint8_t Track_ReadStateFiltered(void)
{
    enum { SAMPLE_COUNT = 3 };
    uint8_t count_l2 = 0;
    uint8_t count_l1 = 0;
    uint8_t count_m = 0;
    uint8_t count_r1 = 0;
    uint8_t count_r2 = 0;

    for (uint8_t i = 0; i < SAMPLE_COUNT; ++i) {
        uint8_t state = Track_ReadOnce();

        count_l2 += (state >> 4) & 0x01U;
        count_l1 += (state >> 3) & 0x01U;
        count_m  += (state >> 2) & 0x01U;
        count_r1 += (state >> 1) & 0x01U;
        count_r2 += (state >> 0) & 0x01U;
    }

    return ((count_l2 >= 3U ? 1U : 0U) << 4) |
           ((count_l1 >= 3U ? 1U : 0U) << 3) |
           ((count_m  >= 3U ? 1U : 0U) << 2) |
           ((count_r1 >= 3U ? 1U : 0U) << 1) |
           ((count_r2 >= 3U ? 1U : 0U) << 0);
}

// 扫描状态机,先向左再向右
static enum { SET, LEFT, RIGHT, CENTER } scan_state = SET;
static float scan_center_angle = 0.0f;
static uint8_t scan_line_was_lost = 0U;

void ScanStateMachine_Reset(void) {
  scan_state = SET;
  scan_center_angle = 0.0f;
  scan_line_was_lost = 0U;
}

uint8_t ScanStateMachine_GetState(void) {
  return (uint8_t)scan_state;
}

_Bool SCAN_STATE_MACHINE(void) {
  
  uint8_t track_state = TRACK_STATE;

    if (track_state != 0x00U) {
      ScanStateMachine_Reset();
      return true;
    }

  switch (scan_state) {
  case SET:
    if (angle_z == 404.0f) {
      Car_Stop();
      return false; /* 姿态角无效时等待，不能推进扫描状态。 */
    }
    
    scan_center_angle = angle_z;
    CarControl_SetTargetAngle(Angle_Wrap180(scan_center_angle + 60.0f));
    scan_state = LEFT;
    return false;

  case LEFT:
    if (!CarControl_IsBusy()) {
      CarControl_SetTargetAngle(Angle_Wrap180(scan_center_angle - 60.0f));
      scan_state = RIGHT;
    }
    return false;

  case RIGHT:
    if (!CarControl_IsBusy()) {
      CarControl_SetTargetAngle(scan_center_angle);
      scan_state = CENTER;
    }
    return false;

  case CENTER:
    if (!CarControl_IsBusy()) {
      /* 回到原朝向后仍未找到线，直接开始下一轮左扫。
       * 必须立即设角度目标并置 busy，否则本拍回到
       * motor_control() 会错误跑速度PID。 */
      CarControl_SetTargetAngle(Angle_Wrap180(scan_center_angle + 60.0f));
      scan_state = LEFT;
    }
    return false;
  }
  return false;
}
//巡线
typedef enum {
  TRACK_LOST = 0x00,
  TRACK_RIGHT_HARD_2 = 0x01,
  TRACK_RIGHT = 0x02,
  TRACK_RIGHT_HARD = 0x03,
  TRACK_CENTER = 0x04,
  TRACK_RIGHT_SLIGHT = 0x06,
  TRACK_LEFT = 0x08,
  TRACK_LEFT_SLIGHT = 0x0C,
  TRACK_LEFT_HARD_2 = 0x10,
  TRACK_LEFT_HARD = 0x18,
  TRACK_ALL = 0x1F
} TrackLineState;

void Track_Follow_line(void) {
  static int8_t last_turn = 0;
  float left_target = base_speed;
  float right_target = base_speed;

  g_pid_mode = PID_MODE_SPEED; /* 循迹走纯速度环，不与 DIR 模式冲突 */

  switch ((TrackLineState)TRACK_STATE) {
  case TRACK_CENTER:
  case TRACK_ALL:
    break;
  case TRACK_LEFT_SLIGHT:
    left_target -= 6.0f;
    right_target += 6.0f;
    last_turn = -1;
    break;
  case TRACK_LEFT:
    left_target -= 12.0f;
    right_target += 12.0f;
    last_turn = -1;
    break;
  case TRACK_LEFT_HARD:
  case TRACK_LEFT_HARD_2:
    left_target = -10.0f;
    right_target = base_speed + 20.0f;
    last_turn = -1;
    break;
  case TRACK_RIGHT_SLIGHT:
    left_target += 6.0f;
    right_target -= 6.0f;
    last_turn = 1;
    break;
  case TRACK_RIGHT:
    left_target += 12.0f;
    right_target -= 12.0f;
    last_turn = 1;
    break;
  case TRACK_RIGHT_HARD:
  case TRACK_RIGHT_HARD_2:
    left_target = base_speed + 20.0f;
    right_target = -10.0f;
    last_turn = 1;
    break;
  case TRACK_LOST:
    if (last_turn < 0) {
      left_target = -10.0f;
      right_target = base_speed + 20.0f;
    } else if (last_turn > 0) {
      left_target = base_speed + 20.0f;
      right_target = -10.0f;
    }
    break;
  default:
    break;
  }
  PID_Left.Target_Val = left_target;
  PID_Right.Target_Val = right_target;

  return;


}

void Track_Control(void)
{
    if (function_EnState != EN) {
        Car_Stop();
        return;
    }

    switch (function_Select) {
    case EG1:
        prob1_sov();
        break;
    case EG2:
        prob2_sov();
        break;
    case EG3:
        prob3_sov();
        break;
    case EG4:
        prob4_sov();
        break;
    case TEST_MODE:
        Test();
        break;
    case MODE_NONE:
        Track_Follow_line();
        break;
    default:
        break;
    }
}

/* 简单计时测试：直行并显示时间和距离 */
void Test(void)
{
    // 小车直行，速度由 base_speed 控制
    // CarControl_SetStraightSpeed(base_speed, CAR_DIRECTION_FORWARD);
    // 计时器在 main.c 的 Heavy_Init() 中已启动
    // 距离和时间会自动累计并在 OLED 上显示

    //角度测试
    CarControl_SetTargetAngle(150);
}
