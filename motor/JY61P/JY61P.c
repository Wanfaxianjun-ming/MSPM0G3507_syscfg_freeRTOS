#include "JY61P.h"

volatile float angle_x, angle_y;
volatile float angle_z = 404;
static uint8_t uart0_rx_buf[11];

void JY61P_Init(void)
{
    NVIC_EnableIRQ(UART_0_INST_INT_IRQN);
}

void JY61P_enable(void)
{
    DL_UART_Main_enable(UART_0_INST);
}

void JY61P_disable(void)
{
    DL_UART_Main_disable(UART_0_INST);
}

void JY61P_ParseData(uint8_t *data)
{
    angle_x = (int16_t)((data[3] << 8) | data[2]) / 32768.0f * 180.0f;
    angle_y = (int16_t)((data[5] << 8) | data[4]) / 32768.0f * 180.0f;
    angle_z = (int16_t)((data[7] << 8) | data[6]) / 32768.0f * 180.0f;
}

void UART_0_INST_IRQHandler(void)
{
    uint8_t ch = 255;
    static uint8_t index = 0;
    static uint8_t state = 0;

    if (DL_UART_Main_getPendingInterrupt(UART_0_INST) == DL_UART_MAIN_IIDX_RX) {
        ch = DL_UART_Main_receiveData(UART_0_INST);

        if (state == 0) {
            index = 0;
            if (ch == JY61P_FRAME_HEADER) {
                state = 1;
                uart0_rx_buf[index++] = ch;
            }
        } else {
            uart0_rx_buf[index++] = ch;
            if (index >= 11) {
                if (uart0_rx_buf[1] == ANGLE_DATA_PACKET) {
                    JY61P_ParseData(uart0_rx_buf);
                }
                index = 0;
                state = 0;
            }
        }

        DL_UART_Main_clearInterruptStatus(UART_0_INST, DL_UART_MAIN_INTERRUPT_RX);
    }
}
