
#include "board.h"
#include "stdio.h"
#include "ti_msp_dl_config.h"
#define RE_0_BUFF_LEN_MAX	128

volatile uint8_t  recv0_buff[RE_0_BUFF_LEN_MAX] = {0};
volatile uint16_t recv0_length = 0;
volatile uint8_t  recv0_flag = 0;

void board_init(void)
{
	SYSCFG_DL_init();

}
//微秒延时
void delay_us(unsigned long __us) 
{
    delay_cycles(__us * (CPUCLK_FREQ / 1000000U));
}
//毫秒延时
void delay_ms(unsigned long ms) 
{
	while(ms--)
	{
		delay_us(1000);
	}
}

void delay_1us(unsigned long __us){ delay_us(__us); }
void delay_1ms(unsigned long ms){ delay_ms(ms); }








