#ifndef __DECODER_H__
#define __DECODER_H__

#include "ti_msp_dl_config.h"

typedef struct{
    int Should_Get_Encoder_Count;   // 将要获得的编码器计数
    int Obtained_Get_Encoder_Count; // 得到的编码器的计数
}Encoder;


extern volatile Encoder Encoder_A;
extern volatile Encoder Encoder_B;

void DECODER_Init(void);
int Motor_Get_Encoder(int dir);
void Encoder_Update_Distance(void);
float Encoder_Get_Distance_CM(int dir);
void Encoder_Reset_Distance(void);

/* 按键中断事件标志（GROUP1_IRQHandler 写入，main 循环读取） */
extern volatile uint8_t g_btn1_event;
extern volatile uint8_t g_btn2_event;

/* 诊断：编码器采样 ISR 状态 */
extern volatile int g_diag_should;
extern volatile int g_diag_obtained;
extern volatile int g_diag_fire_count;

#endif
