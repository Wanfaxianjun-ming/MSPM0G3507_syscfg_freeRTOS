/*
 * Copyright (c) 2018-2024, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 *  ======== adcsinglechannel.c ========
 */
/* For usleep() */
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

/* POSIX Header files */
#include <pthread.h>

/* RTOS Header files */
#include <FreeRTOS.h>
#include <task.h>

/* Driver Header files */
#include <ti/drivers/GPIO.h>

/* Driver configuration */
#include "ti_msp_dl_config.h"

/* ========================================================================
 * FreeRTOS 任务定义
 * ======================================================================== */

/**
 * LED 闪烁任务（FreeRTOS 任务）
 */
void ledBlinkTask(void *pvParameters)
{
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(1000); // 1秒

    // 初始化时间
    xLastWakeTime = xTaskGetTickCount();

    while (1) {
        // 翻转 LED
        DL_GPIO_togglePins(LED_PORT, LED_A21_GREEN_PIN);

        // FreeRTOS 延时（让出 CPU 给其他任务）
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

/*
 *  ======== mainThread ========
 *  创建 FreeRTOS 任务
 */
void *mainThread(void *arg0)
{
    BaseType_t xReturned;

    // 创建 FreeRTOS 任务
    xReturned = xTaskCreate(
        ledBlinkTask,              // 任务函数
        "LED_Blink",               // 任务名称
        128,                       // 堆栈大小（字）
        NULL,                      // 任务参数
        tskIDLE_PRIORITY + 1,      // 任务优先级
        NULL                       // 任务句柄
    );

    if (xReturned != pdPASS) {
        // 任务创建失败
        while (1);
    }

    // mainThread 返回，FreeRTOS 调度器接管
    return NULL;
}
