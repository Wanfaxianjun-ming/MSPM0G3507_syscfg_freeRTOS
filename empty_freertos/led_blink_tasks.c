/*
 * LED 闪烁任务示例 - FreeRTOS 多任务版本
 *
 * 功能：
 * - 任务1：LED 每 1 秒闪烁一次
 * - 任务2：LED 每 500ms 快速闪烁（可选）
 */

#include <stddef.h>
#include <stdint.h>

/* RTOS header files */
#include <FreeRTOS.h>
#include <task.h>

/* Driver configuration */
#include "ti_msp_dl_config.h"

/* 任务堆栈大小 */
#define LED_TASK_STACK_SIZE 128

/* 任务句柄 */
TaskHandle_t ledTask1Handle = NULL;
TaskHandle_t ledTask2Handle = NULL;

/**
 * LED 任务 1：慢速闪烁（1秒）
 */
void ledTask1(void *pvParameters)
{
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(500);

    // 初始化延时时间
    xLastWakeTime = xTaskGetTickCount();

    while (1) {
        // 翻转 LED
        DL_GPIO_togglePins(LED_PORT, LED_A21_GREEN_PIN);

        // 精确延时（不会累积误差）
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

/**
 * LED 任务 2：快速闪烁（500ms）- 可选
 * 如果板子有第二个 LED，可以使用这个任务
 */
void ledTask2(void *pvParameters)
{
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(500); // 500ms

    xLastWakeTime = xTaskGetTickCount();

    while (1) {
        // 如果有第二个 LED，取消下面的注释
        // DL_GPIO_togglePins(GPIO_LEDS_PORT, GPIO_LEDS_USER_LED_2_PIN);

        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

/**
 * 创建 LED 任务
 * 在 main_freertos.c 的 prvSetupHardware() 之后调用
 */
void createLedTasks(void)
{
    BaseType_t xReturned;

    // 创建任务 1：慢速闪烁
    xReturned = xTaskCreate(
        ledTask1,                    // 任务函数
        "LED_Slow",                  // 任务名称
        LED_TASK_STACK_SIZE,         // 堆栈大小
        NULL,                        // 任务参数
        tskIDLE_PRIORITY + 1,        // 优先级
        &ledTask1Handle              // 任务句柄
    );

    if (xReturned != pdPASS) {
        // 任务创建失败
        while (1);
    }

    // 可选：创建任务 2（快速闪烁）
    // 取消下面的注释来启用第二个任务
    /*
    xReturned = xTaskCreate(
        ledTask2,
        "LED_Fast",
        LED_TASK_STACK_SIZE,
        NULL,
        tskIDLE_PRIORITY + 1,
        &ledTask2Handle
    );

    if (xReturned != pdPASS) {
        while (1);
    }
    */
}
