#include "motor.h"
#include "ti_msp_dl_config.h"
#include "decoder.h"

// ============================================================
// 引脚定义
// ============================================================

// ---------- 左电机（电机A）引脚 ----------
#define MOTOR_LEFT_IN1_PORT        motor_AIN1_PORT
#define MOTOR_LEFT_IN1_PIN         motor_AIN1_PIN
#define MOTOR_LEFT_IN2_PORT        motor_AIN2_PORT
#define MOTOR_LEFT_IN2_PIN         motor_AIN2_PIN

// ---------- 右电机（电机B）引脚 ----------
#define MOTOR_RIGHT_IN1_PORT       motor_BIN1_PORT
#define MOTOR_RIGHT_IN1_PIN        motor_BIN1_PIN
#define MOTOR_RIGHT_IN2_PORT       motor_BIN2_PORT
#define MOTOR_RIGHT_IN2_PIN        motor_BIN2_PIN

// ---------- STBY引脚 ----------
#define MOTOR_STBY_PORT            motor_STBY_PORT
#define MOTOR_STBY_PIN             motor_STBY_PIN

// ---------- PWM定时器 ----------
#define PWM_LEFT_INST              PWMA_INST
#define PWM_LEFT_CC_INDEX          DL_TIMER_CC_0_INDEX

#define PWM_RIGHT_INST             PWMB_INST
#define PWM_RIGHT_CC_INDEX         DL_TIMER_CC_1_INDEX

// ---------- 编码器ID ----------
#define ENCODER_LEFT_ID            1   // 左电机编码器ID
#define ENCODER_RIGHT_ID           0   // 右电机编码器ID

// ---------- PWM参数 ----------
#define PWM_MAX                    1600
#define PWM_MIN                    -1600

// ---------- 方向反转（如果电机装反了，改成1） ----------
#define MOTOR_LEFT_DIR_INVERT      0
#define MOTOR_RIGHT_DIR_INVERT     0

static int16_t s_left_last_pwm = 0;
static int16_t s_right_last_pwm = 0;


// ============================================================
// 内部辅助函数（不对外暴露）
// ============================================================

static void Motor_SetPWM_Internal(uint8_t is_left, int16_t duty) {
    uint16_t pwm_value;
    int16_t real_duty = duty;
    
    // 方向反转处理
    if (is_left) {
        #if MOTOR_LEFT_DIR_INVERT
            real_duty = -duty;
        #endif
    } else {
        #if MOTOR_RIGHT_DIR_INVERT
            real_duty = -duty;
        #endif
    }
    
    // 限幅
    if (real_duty > PWM_MAX) real_duty = PWM_MAX;
    if (real_duty < PWM_MIN) real_duty = PWM_MIN;
    
    pwm_value = (real_duty > 0) ? real_duty : -real_duty;
    
    if (is_left) {  // 左电机
        if (real_duty > 0) {
            DL_GPIO_setPins(MOTOR_LEFT_IN1_PORT, MOTOR_LEFT_IN1_PIN);
            DL_GPIO_clearPins(MOTOR_LEFT_IN2_PORT, MOTOR_LEFT_IN2_PIN);
            DL_Timer_setCaptureCompareValue(PWM_LEFT_INST, pwm_value, PWM_LEFT_CC_INDEX);
        } else if (real_duty < 0) {
            DL_GPIO_clearPins(MOTOR_LEFT_IN1_PORT, MOTOR_LEFT_IN1_PIN);
            DL_GPIO_setPins(MOTOR_LEFT_IN2_PORT, MOTOR_LEFT_IN2_PIN);
            DL_Timer_setCaptureCompareValue(PWM_LEFT_INST, pwm_value, PWM_LEFT_CC_INDEX);
        } else {
            DL_GPIO_clearPins(MOTOR_LEFT_IN1_PORT, MOTOR_LEFT_IN1_PIN);
            DL_GPIO_clearPins(MOTOR_LEFT_IN2_PORT, MOTOR_LEFT_IN2_PIN);
            DL_Timer_setCaptureCompareValue(PWM_LEFT_INST, 0, PWM_LEFT_CC_INDEX);
        }
    } else {  // 右电机
        if (real_duty > 0) {
            DL_GPIO_clearPins(MOTOR_RIGHT_IN1_PORT, MOTOR_RIGHT_IN1_PIN);
            DL_GPIO_setPins(MOTOR_RIGHT_IN2_PORT, MOTOR_RIGHT_IN2_PIN);
            DL_Timer_setCaptureCompareValue(PWM_RIGHT_INST, pwm_value, PWM_RIGHT_CC_INDEX);
        } else if (real_duty < 0) {
            DL_GPIO_setPins(MOTOR_RIGHT_IN1_PORT, MOTOR_RIGHT_IN1_PIN);
            DL_GPIO_clearPins(MOTOR_RIGHT_IN2_PORT, MOTOR_RIGHT_IN2_PIN);
            DL_Timer_setCaptureCompareValue(PWM_RIGHT_INST, pwm_value, PWM_RIGHT_CC_INDEX);
        } else {
            DL_GPIO_clearPins(MOTOR_RIGHT_IN1_PORT, MOTOR_RIGHT_IN1_PIN);
            DL_GPIO_clearPins(MOTOR_RIGHT_IN2_PORT, MOTOR_RIGHT_IN2_PIN);
            DL_Timer_setCaptureCompareValue(PWM_RIGHT_INST, 0, PWM_RIGHT_CC_INDEX);
        }
    }
}


// ============================================================
// 对外接口函数
// ============================================================

void Motor_Init(void) {
    // STBY使能
    DL_GPIO_setPins(MOTOR_STBY_PORT, MOTOR_STBY_PIN);
    
    // 初始PWM占空比设为0
    DL_Timer_setCaptureCompareValue(PWM_LEFT_INST, 0, PWM_LEFT_CC_INDEX);
    DL_Timer_setCaptureCompareValue(PWM_RIGHT_INST, 0, PWM_RIGHT_CC_INDEX);
  
    // 初始状态：电机停止
    DL_GPIO_clearPins(MOTOR_LEFT_IN1_PORT, MOTOR_LEFT_IN1_PIN);
    DL_GPIO_clearPins(MOTOR_LEFT_IN2_PORT, MOTOR_LEFT_IN2_PIN);
    DL_GPIO_clearPins(MOTOR_RIGHT_IN1_PORT, MOTOR_RIGHT_IN1_PIN);
    DL_GPIO_clearPins(MOTOR_RIGHT_IN2_PORT, MOTOR_RIGHT_IN2_PIN);
}

// ---------- 左电机 ----------
void Motor_Left_SetPWM(int16_t duty) {
    s_left_last_pwm = duty;
    Motor_SetPWM_Internal(1, duty);
}

void Motor_Left_Stop(void) {
    Motor_Left_SetPWM(0);
}

int16_t Motor_Left_GetSpeed(void) {
    return Motor_Get_Encoder(ENCODER_LEFT_ID);
}

int16_t Motor_Left_GetLastPWM(void) {
    return s_left_last_pwm;
}

// ---------- 右电机 ----------
void Motor_Right_SetPWM(int16_t duty) {
    s_right_last_pwm = duty;
    Motor_SetPWM_Internal(0, -duty);
}

void Motor_Right_Stop(void) {
    Motor_Right_SetPWM(0);
}

int16_t Motor_Right_GetSpeed(void) {
    return Motor_Get_Encoder(ENCODER_RIGHT_ID);
}

int16_t Motor_Right_GetLastPWM(void) {
    return s_right_last_pwm;
}
