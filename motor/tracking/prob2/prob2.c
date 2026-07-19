#include "prob2.h"
#include "../../JY61P/JY61P.h"
#include "../../decoder/decoder.h"
#include "../../motor/car_control.h"
#include "../tracking.h"
#include "ti_msp_dl_config.h"

volatile bool prob2_done = false;
volatile float prob2_distance_count = 0.0f;
volatile float prob2_AB_dir = 0.0f; // AB方向

static const float PROB2_DRIVE_SPEED = 30.0f;
static const float PROB2_STRAIGHT_TRIGGER_CM = 105.0f;
static const float PROB2_CURVE_TRIGGER_CM = 115.0f;

typedef enum {
  PROB2_STATE_AB_STRAIGHT = 0,
  PROB2_STATE_B_FIND_LINE,
  PROB2_STATE_BC_FOLLOW,
  PROB2_STATE_C_TRANSITION,
  PROB2_STATE_CD_STRAIGHT,
  PROB2_STATE_D_FIND_LINE,
  PROB2_STATE_DA_FOLLOW,
  PROB2_STATE_A_DONE
} Prob2State;

static Prob2State s_prob2_state = PROB2_STATE_AB_STRAIGHT;
static uint8_t s_prob2_initialized = 0U;

static void Prob2_ResetDistance(void) {
  prob2_distance_count = 0.0f;
  Encoder_Reset_Distance();
}

static void Prob2_UpdateDistance(void) {
  float left_distance = Encoder_Get_Distance_CM(1);
  float right_distance = Encoder_Get_Distance_CM(0);

  Encoder_Update_Distance();
  prob2_distance_count = (left_distance + right_distance) / 2.0f;
}

void prob2_init(void) {
  prob2_done = false;
  s_prob2_state = PROB2_STATE_AB_STRAIGHT;
  s_prob2_initialized = 1U;

  Car_Stop();
  ScanStateMachine_Reset();
  Prob2_ResetDistance();
}

void prob2_sov(void) {
  if (!s_prob2_initialized) {
    prob2_init();
  }

  if (prob2_done) {
    Car_Stop();
    return;
  }

  Prob2_UpdateDistance();

  switch (s_prob2_state) {
  case PROB2_STATE_AB_STRAIGHT: {
    static uint8_t ab_init = 0U;
    DL_GPIO_clearPins(LED_PORT, LED_Board_PIN);
    /* 首拍记录 AB 航向，后续用串级 DIR 模式锁住方向直行 */
    if (!ab_init) {
      ab_init = 1U;
      prob2_AB_dir = angle_z;
      CarControl_SetStraightSpeed_angle(PROB2_DRIVE_SPEED, prob2_AB_dir);
    }
    if (prob2_distance_count >= PROB2_STRAIGHT_TRIGGER_CM) {
      ab_init = 0U;
      Car_Stop();
      Prob2_ResetDistance();
      s_prob2_state = PROB2_STATE_B_FIND_LINE;
    }
    break;
  }

  case PROB2_STATE_B_FIND_LINE:
    if (SCAN_STATE_MACHINE()) {
      CarControl_Stop();
      Prob2_ResetDistance();
      DL_GPIO_setPins(LED_PORT, LED_Board_PIN);
      s_prob2_state = PROB2_STATE_BC_FOLLOW;
      Track_Follow_line();
    }
    break;

  case PROB2_STATE_BC_FOLLOW:
    DL_GPIO_clearPins(LED_PORT, LED_Board_PIN);
    Track_Follow_line();
    if (prob2_distance_count >= PROB2_CURVE_TRIGGER_CM &&
        TRACK_STATE == 0x00U) {
      Car_Stop();
      Prob2_ResetDistance();
      s_prob2_state = PROB2_STATE_C_TRANSITION;
    }
    break;

  case PROB2_STATE_C_TRANSITION:
    if (fabs(Angle_Wrap180(angle_z - (prob2_AB_dir + 180.0f))) <= 5.0f) {
      Car_Stop();
      Prob2_ResetDistance();
      DL_GPIO_setPins(LED_PORT, LED_Board_PIN);
      s_prob2_state = PROB2_STATE_CD_STRAIGHT;
      CarControl_SetStraightSpeed(PROB2_DRIVE_SPEED, CAR_DIRECTION_FORWARD);
    } else if (!CarControl_IsBusy()) {
      CarControl_SetTargetAngle(prob2_AB_dir + 180.0f);
    }
    break;

  case PROB2_STATE_CD_STRAIGHT: {
    static uint8_t cd_init = 0U;
    DL_GPIO_clearPins(LED_PORT, LED_Board_PIN);
    /* 首拍锁定 AB 反方向，串级 DIR 模式直行 */
    if (!cd_init) {
      cd_init = 1U;
      CarControl_SetStraightSpeed_angle(PROB2_DRIVE_SPEED,
                                        prob2_AB_dir + 180.0f);
    }
    if (prob2_distance_count >= PROB2_STRAIGHT_TRIGGER_CM) {
      cd_init = 0U;
      Car_Stop();
      ScanStateMachine_Reset();
      Prob2_ResetDistance();
      s_prob2_state = PROB2_STATE_D_FIND_LINE;
    }
    break;
  }

  case PROB2_STATE_D_FIND_LINE:
    if (SCAN_STATE_MACHINE()) {
      CarControl_Stop();
      ScanStateMachine_Reset();
      Prob2_ResetDistance();
      DL_GPIO_setPins(LED_PORT, LED_Board_PIN);
      s_prob2_state = PROB2_STATE_DA_FOLLOW;
      Track_Follow_line();
    }
    break;

  case PROB2_STATE_DA_FOLLOW:
    DL_GPIO_clearPins(LED_PORT, LED_Board_PIN);
    Track_Follow_line();
    if (prob2_distance_count >= PROB2_CURVE_TRIGGER_CM &&
        TRACK_STATE == 0x00U) {
      Car_Stop();
      Prob2_ResetDistance();
      s_prob2_state = PROB2_STATE_A_DONE;
    }
    break;

  case PROB2_STATE_A_DONE:
    Car_Stop();
    DL_GPIO_setPins(LED_PORT, LED_Board_PIN);
    prob2_done = true;
    break;

  default:
    Car_Stop();
    prob2_done = true;
    break;
  }
}

const char *prob2_get_point_name(void) {
  switch (s_prob2_state) {
  case PROB2_STATE_AB_STRAIGHT:
    return "AB";
  case PROB2_STATE_B_FIND_LINE:
    return "B";
  case PROB2_STATE_BC_FOLLOW:
    return "BC";
  case PROB2_STATE_C_TRANSITION:
    return "C";
  case PROB2_STATE_CD_STRAIGHT:
    return "CD";
  case PROB2_STATE_D_FIND_LINE:
    return "D";
  case PROB2_STATE_DA_FOLLOW:
    return "DA";
  case PROB2_STATE_A_DONE:
    return "A";
  default:
    return "ERR";
  }
}

int prob2_get_stage_value(void) { return (int)s_prob2_state; }
