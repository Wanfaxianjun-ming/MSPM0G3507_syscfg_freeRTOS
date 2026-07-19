#include "decoder.h"
#include "../Time_manager/timemanager.h"

volatile Encoder Encoder_A = {0,0};
volatile Encoder Encoder_B = {0,0};

static float s_left = 0.0f;
static float s_right = 0.0f;

/* 按键中断事件标志，GROUP1_IRQHandler 置位，main 循环消费 */
volatile uint8_t g_btn1_event = 0;
volatile uint8_t g_btn2_event = 0;

/* 诊断：编码器采样 ISR 状态 */
volatile int g_diag_should = 0;
volatile int g_diag_obtained = 0;
volatile int g_diag_fire_count = 0;

void DECODER_Init(void) {
  NVIC_SetPriority(decoder_timer_INST_INT_IRQN, 1);
  NVIC_EnableIRQ(decoder_timer_INST_INT_IRQN);
  NVIC_EnableIRQ(motor_INT_IRQN);
}

void GROUP1_IRQHandler(void) {
  RaceTimer_OnTick();
  /* --- GPIOA: 按键下降沿中断 --- */
  uint32_t btn_status = DL_GPIO_getEnabledInterruptStatus(
      GPIOA, BUTTON_BUTTTON1_PIN | BUTTON_BUTTON2_PIN);
  if (btn_status) {
    if (btn_status & BUTTON_BUTTTON1_PIN)
      g_btn1_event = 1;
    if (btn_status & BUTTON_BUTTON2_PIN)
      g_btn2_event = 1;
    DL_GPIO_clearInterruptStatus(GPIOA, btn_status);
  }

  /* --- GPIOB: 编码器脉冲中断 --- */
  uint32_t encoder_interrupt = DL_GPIO_getEnabledInterruptStatus(
      motor_decoder_1A_PORT, motor_decoder_1A_PIN | motor_decoder_1B_PIN |
                                 motor_decoder_2A_PIN | motor_decoder_2B_PIN);

  if ((encoder_interrupt & motor_decoder_1A_PIN) == motor_decoder_1A_PIN) {
    if (!DL_GPIO_readPins(motor_decoder_1B_PORT, motor_decoder_1B_PIN)) {
      Encoder_A.Should_Get_Encoder_Count--;
    } else {
      Encoder_A.Should_Get_Encoder_Count++;
    }
  } else if ((encoder_interrupt & motor_decoder_1B_PIN) ==
             motor_decoder_1B_PIN) {
    if (!DL_GPIO_readPins(motor_decoder_1A_PORT, motor_decoder_1A_PIN)) {
      Encoder_A.Should_Get_Encoder_Count++;
    } else {
      Encoder_A.Should_Get_Encoder_Count--;
    }
  }

  if ((encoder_interrupt & motor_decoder_2A_PIN) == motor_decoder_2A_PIN) {
    if (!DL_GPIO_readPins(motor_decoder_2B_PORT, motor_decoder_2B_PIN)) {
      Encoder_B.Should_Get_Encoder_Count--;
    } else {
      Encoder_B.Should_Get_Encoder_Count++;
    }
  } else if ((encoder_interrupt & motor_decoder_2B_PIN) ==
             motor_decoder_2B_PIN) {
    if (!DL_GPIO_readPins(motor_decoder_2A_PORT, motor_decoder_2A_PIN)) {
      Encoder_B.Should_Get_Encoder_Count++;
    } else {
      Encoder_B.Should_Get_Encoder_Count--;
    }
  }

  DL_GPIO_clearInterruptStatus(motor_decoder_1A_PORT,
                               motor_decoder_1A_PIN | motor_decoder_1B_PIN |
                                   motor_decoder_2A_PIN | motor_decoder_2B_PIN);
}

void decoder_timer_INST_IRQHandler(void) {
  if (DL_TimerG_getPendingInterrupt(decoder_timer_INST) == DL_TIMER_IIDX_ZERO) {
    RaceTimer_OnTick();  // 更新计时器

    g_diag_fire_count++;
    g_diag_should  = Encoder_A.Should_Get_Encoder_Count;
    Encoder_A.Obtained_Get_Encoder_Count = Encoder_A.Should_Get_Encoder_Count;
    Encoder_B.Obtained_Get_Encoder_Count = -Encoder_B.Should_Get_Encoder_Count;
    g_diag_obtained = Encoder_A.Obtained_Get_Encoder_Count;

    /* Accumulate each encoder sample exactly once. */
    s_left += (float)Encoder_A.Obtained_Get_Encoder_Count;
    s_right += (float)Encoder_B.Obtained_Get_Encoder_Count;

    Encoder_A.Should_Get_Encoder_Count = 0;
    Encoder_B.Should_Get_Encoder_Count = 0;
  }
}

int Motor_Get_Encoder(int dir) {
  if (dir) {
    return Encoder_A.Obtained_Get_Encoder_Count;
  }
  return Encoder_B.Obtained_Get_Encoder_Count;
}

void Encoder_Update_Distance(void) {
  /* Kept for compatibility; distance is updated in the timer ISR. */
}

float Encoder_Get_Distance_CM(int dir) {
  if (dir) {
    return s_left * 0.029f;
  }
  return s_right * 0.029f;
}
//使用完成后记得清零
void Encoder_Reset_Distance(void) {
  uint32_t primask = __get_PRIMASK();

  __disable_irq();
  s_left = 0.0f;
  s_right = 0.0f;
  Encoder_A.Should_Get_Encoder_Count = 0;
  Encoder_B.Should_Get_Encoder_Count = 0;
  Encoder_A.Obtained_Get_Encoder_Count = 0;
  Encoder_B.Obtained_Get_Encoder_Count = 0;
  if (primask == 0U) {
    __enable_irq();
  }
}
