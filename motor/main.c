#include "JY61P.h"
#include "Time_manager/timemanager.h"
#include "car_control.h"
#include "decoder.h"
#include "motor.h"
#include "oled.h"
#include "pid.h"
#include "ti_msp_dl_config.h"
#include "tracking.h"
#include "tracking/prob1/prob1.h"
#include "tracking/prob2/prob2.h"

#include <stdint.h>

float base_speed = 30.0f;
FunctionEnableState function_EnState = UEN;
FunctionSelect function_Select = EG1;

/* 标记沉重初始化是否已完成（PID ISR、IMU、计时器） */
static uint8_t s_initialized = 0;

/* 消抖计数器：预初始化阶段主循环极快，3 轮足够消抖且几乎无延迟 */
static uint8_t s_btn1_debounce = 0;
static uint8_t s_btn2_debounce = 0;

static uint8_t Button_Read(uint8_t *debounce, volatile uint8_t *event_flag) {
  if (*event_flag) {
    *event_flag = 0;
    *debounce = 3;
  }
  if (*debounce > 0) {
    (*debounce)--;
    if (*debounce == 0) {
      return 1;
    }
  }
  return 0;
}

/* 仅在第一次按使能键时调用，启动所有重型外设 */
static void Heavy_Init(void) {
  PID_Init();
  JY61P_Init();
  JY61P_enable();
  timemanager_count_reset();
  timemanager_count_start();
  s_initialized = 1;
}

static void SelectedFunction_Reset(void) {
  Car_Stop();
  Encoder_Reset_Distance();
  ScanStateMachine_Reset();

  if (function_Select == EG1) {
    eg1_init();
  } else if (function_Select == EG2) {
    prob2_init();
  }
}

static void Buttons_Update(void) {
  if (Button_Read(&s_btn1_debounce, &g_btn1_event)) {
    DL_GPIO_togglePins(LED_PORT, LED_Board_PIN);
    if (function_EnState == EN) {
      function_EnState = UEN;
      Car_Stop();
    } else {
      if (!s_initialized) {
        Heavy_Init();  // 这里会启动计时器
      }
      function_EnState = EN;
      SelectedFunction_Reset();  // 移到后面，确保 s_initialized = 1

      // TEST_MODE 每次启动时重置并启动计时器
      if (function_Select == TEST_MODE) {
        timemanager_count_reset();
        timemanager_count_start();
      }
    }
  }

  if (Button_Read(&s_btn2_debounce, &g_btn2_event)) {
    DL_GPIO_togglePins(LED_PORT, LED_Board_PIN);
    function_EnState = UEN;
    Car_Stop();
    function_Select = (FunctionSelect)(((uint8_t)function_Select + 1U) % 5U);
    SelectedFunction_Reset();
  }
}

/* 预初始化阶段：只刷 2 行，循环极快 */
static void Display_Light(void) {
  const char *mode = "NONE";
  switch (function_Select) {
  case EG1: mode = "EG1"; break;
  case EG2: mode = "EG2"; break;
  case EG3: mode = "EG3"; break;
  case EG4: mode = "EG4"; break;
  case TEST_MODE: mode = "TEST"; break;
  default:  break;
  }
  OLED_printf(1, 1, "%s %s", mode, function_EnState == EN ? "ON" : "OFF");
  OLED_printf(2, 1, "Press enable");
}

/* 完全初始化后：4 行详细数据 */
static void Display_Full(void) {
  switch (function_Select) {
  case EG1:
    OLED_printf(1, 1, "EG1 %s P:%u", function_EnState == EN ? "ON" : "OFF",
                prob1_get_stage());
    OLED_printf(2, 1, "Z:%.1f B:%u S:%u", angle_z, CarControl_IsBusy(),
                ScanStateMachine_GetState());
    OLED_printf(3, 1, "DIS:%.1f", prob1_distance_count);
    OLED_printf(4, 1, "TR:%02X", TRACK_STATE);
    break;

  case EG2:
    OLED_printf(1, 1, "EG2 %s", function_EnState == EN ? "ON" : "OFF");
    OLED_printf(2, 1, "P:%s S:%d B:%u", prob2_get_point_name(),
                prob2_get_stage_value(), CarControl_IsBusy());
    OLED_printf(3, 1, "TR:%02X D:%.0f", TRACK_STATE, prob2_distance_count);
    OLED_printf(4, 1, "PL:%.0f PR:%.0f", PID_Left.PID_Output,
                PID_Right.PID_Output);
    break;

  case EG3:
    OLED_printf(1, 1, "EG3 %s", function_EnState == EN ? "ON" : "OFF");
    break;

  case EG4:
    OLED_printf(1, 1, "EG4 %s", function_EnState == EN ? "ON" : "OFF");
    break;

  case TEST_MODE: {
    //时间测试
    // uint32_t time_ms = timemanager_count_get();
    // uint8_t is_running = timemanager_count_is_running();
    // float dist_l = Encoder_Get_Distance_CM(1);
    // float dist_r = Encoder_Get_Distance_CM(0);
    // float dist_avg = (dist_l + dist_r) / 2.0f;

    // OLED_printf(1, 1, "TST %s T:%.1fs", function_EnState == EN ? "ON":"OFF",
    //             time_ms / 1000.0f);
    // OLED_printf(2, 1, "Run:%d ms:%lu", is_running, time_ms);
    // OLED_printf(3, 1, "Avg:%.1f F:%d", dist_avg, g_diag_fire_count);
    // OLED_printf(4, 1, "L:%d R:%d", Motor_Left_GetSpeed(), Motor_Right_GetSpeed());

    OLED_printf(1, 1, "TST %s Angle:%.1f", function_EnState == EN ? "ON":"OFF",angle_z);
    OLED_printf(2, 1, "err%.1f,Tar%.1f", PID_Angle.Error, PID_Angle.Target_Val);
    OLED_printf(3, 1, "Out%.1f", PID_Angle.PID_Output);
    OLED_printf(4, 1, "STATE:%d", g_pid_mode == PID_MODE_ANGLE ? 1 : 0);

    break;
  }

  case MODE_NONE:
  default:
    OLED_printf(1, 1, "MODE NONE");
    break;
  }
}

int main(void) {
  SYSCFG_DL_init();

  /* CMSIS NVIC 优先级：MSPM0G3507 是 2-bit，有效值 0/1/2/3。之前 0x80 溢出成了 0x00 */
  NVIC_SetPriority(GPIOA_INT_IRQn, 0);
  NVIC_SetPriority(GPIOB_INT_IRQn, 0);
  NVIC_SetPriority(TIMA1_INT_IRQn, 2);

  /* 轻量级初始化：按键 + 显示 + 电机 GPIO，不启动 PID/IMU/计时 */
  OLED_Init();
  DECODER_Init();
  Motor_Init();

  while (1) {
    Buttons_Update();
    if (s_initialized) {
      Display_Full();
    } else {
      Display_Light();
    }
  }
}
