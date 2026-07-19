#ifndef __JY61P_H__
#define __JY61P_H__
#include "ti_msp_dl_config.h"

/* JY61P 协议定义 */
#define JY61P_FRAME_HEADER     0x55
#define ANGLE_DATA_PACKET      0x53

/* 解析后的角度值 */
extern volatile float angle_x, angle_y, angle_z;

void JY61P_Init(void);
void JY61P_enable(void);
void JY61P_disable(void);
void JY61P_ParseData(uint8_t *data);

#endif
