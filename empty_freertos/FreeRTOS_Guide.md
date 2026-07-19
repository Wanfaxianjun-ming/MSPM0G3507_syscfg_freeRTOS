# FreeRTOS 使用指南

## 目录
1. [FreeRTOS 简介](#1-freertos-简介)
2. [基本概念](#2-基本概念)
3. [任务管理](#3-任务管理)
4. [任务调度](#4-任务调度)
5. [任务间通信](#5-任务间通信)
6. [定时器](#6-定时器)
7. [内存管理](#7-内存管理)
8. [实战示例](#8-实战示例)
9. [常见问题](#9-常见问题)

---

## 1. FreeRTOS 简介

### 什么是 FreeRTOS？

FreeRTOS 是一个**免费开源的实时操作系统内核**，专为嵌入式系统设计。

**特点：**
- ✅ 轻量级（内核仅几KB）
- ✅ 可移植性强（支持多种 MCU）
- ✅ 抢占式调度
- ✅ 支持多任务
- ✅ 丰富的同步和通信机制

**适用场景：**
- 需要多任务并发的应用
- 需要实时响应的系统
- 复杂的嵌入式项目

---

## 2. 基本概念

### 2.1 任务（Task）

**任务**是 FreeRTOS 的基本执行单元，类似于"线程"。

**特点：**
- 每个任务都有自己的堆栈
- 每个任务都有优先级
- 任务可以处于不同的状态

### 2.2 任务状态

```
         创建
          ↓
    ┌──────────┐
    │  就绪态  │ ←─────┐
    └──────────┘       │
          ↓            │
    ┌──────────┐       │
    │  运行态  │       │
    └──────────┘       │
          ↓            │
    ┌──────────┐       │
    │  阻塞态  │ ──────┘
    └──────────┘
          ↓
    ┌──────────┐
    │  挂起态  │
    └──────────┘
```

- **就绪态（Ready）**: 准备运行，等待 CPU
- **运行态（Running）**: 正在执行
- **阻塞态（Blocked）**: 等待事件（延时、信号量等）
- **挂起态（Suspended）**: 被暂停

### 2.3 调度器（Scheduler）

调度器决定哪个任务运行：
- **抢占式调度**: 高优先级任务可以抢占低优先级任务
- **时间片轮转**: 同优先级任务轮流执行

---

## 3. 任务管理

### 3.1 创建任务

#### API：`xTaskCreate()`

```c
BaseType_t xTaskCreate(
    TaskFunction_t pvTaskCode,      // 任务函数指针
    const char * const pcName,      // 任务名称（用于调试）
    configSTACK_DEPTH_TYPE usStackDepth,  // 堆栈大小（字）
    void *pvParameters,             // 传递给任务的参数
    UBaseType_t uxPriority,         // 任务优先级
    TaskHandle_t *pxCreatedTask     // 返回的任务句柄
);
```

**返回值：**
- `pdPASS`: 成功
- `errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY`: 内存不足

**示例：**

```c
#include <FreeRTOS.h>
#include <task.h>

// 任务函数
void myTask(void *pvParameters)
{
    while (1) {
        // 任务代码
        vTaskDelay(pdMS_TO_TICKS(1000));  // 延时 1 秒
    }
}

// 创建任务
void createMyTask(void)
{
    BaseType_t xReturned;
    TaskHandle_t taskHandle = NULL;

    xReturned = xTaskCreate(
        myTask,                  // 任务函数
        "MyTask",                // 任务名称
        128,                     // 堆栈大小（128 字 = 512 字节）
        NULL,                    // 任务参数
        tskIDLE_PRIORITY + 1,    // 优先级
        &taskHandle              // 任务句柄
    );

    if (xReturned != pdPASS) {
        // 创建失败
        while (1);
    }
}
```

### 3.2 任务函数规范

**任务函数必须：**
1. 返回类型为 `void`
2. 参数为 `void *`
3. 包含无限循环
4. 在循环中必须有阻塞或延时

**正确示例：**

```c
void taskFunction(void *pvParameters)
{
    // 初始化代码（只执行一次）
    uint32_t counter = 0;

    // 无限循环
    while (1) {
        // 任务主体
        counter++;

        // 必须有延时或阻塞！
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
```

**错误示例：**

```c
void taskFunction(void *pvParameters)
{
    while (1) {
        // 错误：没有延时，会一直占用 CPU！
        counter++;  // ❌
    }
}
```

### 3.3 任务延时

#### API：`vTaskDelay()`

```c
void vTaskDelay(const TickType_t xTicksToDelay);
```

**延时指定的 tick 数（相对延时）**

```c
// 延时 1000ms
vTaskDelay(pdMS_TO_TICKS(1000));

// 延时 500ms
vTaskDelay(pdMS_TO_TICKS(500));
```

#### API：`vTaskDelayUntil()`

```c
void vTaskDelayUntil(
    TickType_t *pxPreviousWakeTime,
    const TickType_t xTimeIncrement
);
```

**周期性延时（绝对延时，不累积误差）**

```c
void periodicTask(void *pvParameters)
{
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(100);  // 100ms

    // 初始化时间
    xLastWakeTime = xTaskGetTickCount();

    while (1) {
        // 执行任务

        // 精确周期延时
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}
```

**对比：**

| 函数 | 特点 | 适用场景 |
|------|------|----------|
| `vTaskDelay()` | 相对延时 | 一般延时 |
| `vTaskDelayUntil()` | 绝对延时，不累积误差 | 周期性任务 |

### 3.4 删除任务

#### API：`vTaskDelete()`

```c
void vTaskDelete(TaskHandle_t xTaskToDelete);
```

```c
// 删除自己
vTaskDelete(NULL);

// 删除其他任务
vTaskDelete(taskHandle);
```

### 3.5 挂起和恢复任务

#### API：`vTaskSuspend()` / `vTaskResume()`

```c
void vTaskSuspend(TaskHandle_t xTaskToSuspend);
void vTaskResume(TaskHandle_t xTaskToResume);
```

```c
// 挂起任务
vTaskSuspend(taskHandle);

// 恢复任务
vTaskResume(taskHandle);
```

---

## 4. 任务调度

### 4.1 任务优先级

**优先级范围：** `0` ~ `configMAX_PRIORITIES - 1`

- **数字越大，优先级越高**
- **0 是最低优先级（Idle 任务）**

**常用优先级：**

```c
#define IDLE_PRIORITY       0
#define LOW_PRIORITY        (tskIDLE_PRIORITY + 1)
#define NORMAL_PRIORITY     (tskIDLE_PRIORITY + 2)
#define HIGH_PRIORITY       (tskIDLE_PRIORITY + 3)
#define REALTIME_PRIORITY   (configMAX_PRIORITIES - 1)
```

**示例：**

```c
// 低优先级任务
xTaskCreate(lowPriorityTask, "Low", 128, NULL, LOW_PRIORITY, NULL);

// 高优先级任务
xTaskCreate(highPriorityTask, "High", 128, NULL, HIGH_PRIORITY, NULL);
```

### 4.2 修改优先级

#### API：`vTaskPrioritySet()`

```c
void vTaskPrioritySet(
    TaskHandle_t xTask,
    UBaseType_t uxNewPriority
);
```

```c
// 提高任务优先级
vTaskPrioritySet(taskHandle, HIGH_PRIORITY);
```

### 4.3 让出 CPU

#### API：`taskYIELD()`

```c
taskYIELD();  // 主动让出 CPU
```

---

## 5. 任务间通信

### 5.1 队列（Queue）

**队列**是 FreeRTOS 中最常用的通信方式。

#### 创建队列

```c
QueueHandle_t xQueueCreate(
    UBaseType_t uxQueueLength,     // 队列长度
    UBaseType_t uxItemSize         // 每个元素的大小（字节）
);
```

#### 发送数据

```c
BaseType_t xQueueSend(
    QueueHandle_t xQueue,
    const void *pvItemToQueue,
    TickType_t xTicksToWait        // 等待时间
);
```

#### 接收数据

```c
BaseType_t xQueueReceive(
    QueueHandle_t xQueue,
    void *pvBuffer,
    TickType_t xTicksToWait
);
```

#### 完整示例：

```c
// 定义数据结构
typedef struct {
    uint32_t id;
    float value;
} DataPacket;

QueueHandle_t dataQueue;

// 发送任务
void senderTask(void *pvParameters)
{
    DataPacket data;

    // 创建队列（可以存放 10 个 DataPacket）
    dataQueue = xQueueCreate(10, sizeof(DataPacket));

    while (1) {
        data.id = 123;
        data.value = 3.14;

        // 发送数据（等待 100ms）
        if (xQueueSend(dataQueue, &data, pdMS_TO_TICKS(100)) == pdPASS) {
            // 发送成功
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

// 接收任务
void receiverTask(void *pvParameters)
{
    DataPacket receivedData;

    while (1) {
        // 接收数据（永久等待）
        if (xQueueReceive(dataQueue, &receivedData, portMAX_DELAY) == pdPASS) {
            // 处理接收到的数据
            printf("ID: %lu, Value: %.2f\n", receivedData.id, receivedData.value);
        }
    }
}
```

### 5.2 信号量（Semaphore）

#### 二值信号量（Binary Semaphore）

用于任务同步。

```c
SemaphoreHandle_t xSemaphoreCreateBinary(void);

// 释放信号量（give）
xSemaphoreGive(semaphore);

// 获取信号量（take）
xSemaphoreTake(semaphore, portMAX_DELAY);
```

**示例：**

```c
SemaphoreHandle_t syncSemaphore;

void task1(void *pvParameters)
{
    syncSemaphore = xSemaphoreCreateBinary();

    while (1) {
        // 等待信号量
        if (xSemaphoreTake(syncSemaphore, portMAX_DELAY) == pdTRUE) {
            // 执行任务
        }
    }
}

void task2(void *pvParameters)
{
    while (1) {
        // 触发 task1
        xSemaphoreGive(syncSemaphore);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
```

#### 计数信号量（Counting Semaphore）

用于资源管理。

```c
SemaphoreHandle_t xSemaphoreCreateCounting(
    UBaseType_t uxMaxCount,        // 最大计数值
    UBaseType_t uxInitialCount     // 初始计数值
);
```

### 5.3 互斥量（Mutex）

用于保护共享资源。

```c
SemaphoreHandle_t xSemaphoreCreateMutex(void);

// 锁定
xSemaphoreTake(mutex, portMAX_DELAY);

// 访问共享资源

// 解锁
xSemaphoreGive(mutex);
```

**示例：**

```c
SemaphoreHandle_t resourceMutex;
int sharedResource = 0;

void protectedTask(void *pvParameters)
{
    resourceMutex = xSemaphoreCreateMutex();

    while (1) {
        // 锁定互斥量
        if (xSemaphoreTake(resourceMutex, portMAX_DELAY) == pdTRUE) {
            // 访问共享资源
            sharedResource++;

            // 解锁互斥量
            xSemaphoreGive(resourceMutex);
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
```

### 5.4 事件组（Event Groups）

用于多事件同步。

```c
EventGroupHandle_t xEventGroupCreate(void);

// 设置事件位
xEventGroupSetBits(eventGroup, BIT_0 | BIT_1);

// 等待事件位
EventBits_t xEventGroupWaitBits(
    EventGroupHandle_t xEventGroup,
    const EventBits_t uxBitsToWaitFor,
    const BaseType_t xClearOnExit,
    const BaseType_t xWaitForAllBits,
    TickType_t xTicksToWait
);
```

**示例：**

```c
#define EVENT_BIT_0 (1 << 0)
#define EVENT_BIT_1 (1 << 1)

EventGroupHandle_t eventGroup;

void waitingTask(void *pvParameters)
{
    eventGroup = xEventGroupCreate();

    while (1) {
        // 等待两个事件都发生
        EventBits_t bits = xEventGroupWaitBits(
            eventGroup,
            EVENT_BIT_0 | EVENT_BIT_1,
            pdTRUE,      // 清除事件位
            pdTRUE,      // 等待所有位
            portMAX_DELAY
        );

        if (bits == (EVENT_BIT_0 | EVENT_BIT_1)) {
            // 两个事件都发生了
        }
    }
}

void triggerTask(void *pvParameters)
{
    while (1) {
        // 触发事件
        xEventGroupSetBits(eventGroup, EVENT_BIT_0);

        vTaskDelay(pdMS_TO_TICKS(500));

        xEventGroupSetBits(eventGroup, EVENT_BIT_1);

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
```

---

## 6. 定时器

### 软件定时器

软件定时器由定时器任务管理，不占用硬件定时器。

#### 创建定时器

```c
TimerHandle_t xTimerCreate(
    const char * const pcTimerName,
    const TickType_t xTimerPeriod,
    const UBaseType_t uxAutoReload,
    void * const pvTimerID,
    TimerCallbackFunction_t pxCallbackFunction
);
```

**示例：**

```c
TimerHandle_t timerHandle;

// 定时器回调函数
void timerCallback(TimerHandle_t xTimer)
{
    // 定时器到期时执行
    DL_GPIO_togglePins(LED_PORT, LED_PIN);
}

void createTimer(void)
{
    // 创建周期性定时器（1秒）
    timerHandle = xTimerCreate(
        "MyTimer",                  // 定时器名称
        pdMS_TO_TICKS(1000),        // 周期（1秒）
        pdTRUE,                     // 自动重载
        (void *)0,                  // 定时器 ID
        timerCallback               // 回调函数
    );

    // 启动定时器
    if (timerHandle != NULL) {
        xTimerStart(timerHandle, 0);
    }
}
```

---

## 7. 内存管理

FreeRTOS 提供了 5 种内存管理方案（heap_1 ~ heap_5）。

### 动态分配内存

```c
void *pvPortMalloc(size_t xWantedSize);
void vPortFree(void *pv);
```

### 查询剩余内存

```c
size_t xPortGetFreeHeapSize(void);
```

---

## 8. 实战示例

### 8.1 LED 闪烁任务

```c
#include <FreeRTOS.h>
#include <task.h>
#include "ti_msp_dl_config.h"

void ledBlinkTask(void *pvParameters)
{
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(1000);

    xLastWakeTime = xTaskGetTickCount();

    while (1) {
        DL_GPIO_togglePins(LED_PORT, LED_PIN);
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

void createLedTask(void)
{
    xTaskCreate(ledBlinkTask, "LED", 128, NULL, tskIDLE_PRIORITY + 1, NULL);
}
```

### 8.2 生产者-消费者模式

```c
QueueHandle_t dataQueue;

// 生产者任务
void producerTask(void *pvParameters)
{
    uint32_t data = 0;

    while (1) {
        data++;
        xQueueSend(dataQueue, &data, portMAX_DELAY);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// 消费者任务
void consumerTask(void *pvParameters)
{
    uint32_t receivedData;

    while (1) {
        if (xQueueReceive(dataQueue, &receivedData, portMAX_DELAY) == pdPASS) {
            printf("Received: %lu\n", receivedData);
        }
    }
}

void createTasks(void)
{
    dataQueue = xQueueCreate(10, sizeof(uint32_t));

    xTaskCreate(producerTask, "Producer", 128, NULL, tskIDLE_PRIORITY + 1, NULL);
    xTaskCreate(consumerTask, "Consumer", 128, NULL, tskIDLE_PRIORITY + 1, NULL);
}
```

### 8.3 多优先级任务

```c
void highPriorityTask(void *pvParameters)
{
    while (1) {
        // 高优先级工作
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void lowPriorityTask(void *pvParameters)
{
    while (1) {
        // 低优先级工作
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void createTasks(void)
{
    xTaskCreate(highPriorityTask, "High", 128, NULL, tskIDLE_PRIORITY + 3, NULL);
    xTaskCreate(lowPriorityTask, "Low", 128, NULL, tskIDLE_PRIORITY + 1, NULL);
}
```

---

## 9. 常见问题

### 9.1 任务栈溢出

**症状：** 程序崩溃、死机

**原因：** 任务堆栈太小

**解决：**
1. 增加堆栈大小
2. 启用栈溢出检测：

```c
// FreeRTOSConfig.h
#define configCHECK_FOR_STACK_OVERFLOW 2
```

### 9.2 任务饿死

**症状：** 低优先级任务永远不运行

**原因：** 高优先级任务一直占用 CPU

**解决：**
1. 确保高优先级任务有阻塞或延时
2. 调整优先级

### 9.3 内存不足

**症状：** 任务创建失败

**原因：** 堆内存不足

**解决：**
1. 增加 `configTOTAL_HEAP_SIZE`
2. 减少任务数量或堆栈大小

```c
// FreeRTOSConfig.h
#define configTOTAL_HEAP_SIZE ((size_t)(20 * 1024))
```

### 9.4 优先级反转

**症状：** 高优先级任务等待低优先级任务

**解决：** 使用互斥量（Mutex）而不是信号量

---

## 10. 最佳实践

### ✅ 推荐做法

1. **每个任务都要有延时或阻塞**
2. **使用 `vTaskDelayUntil()` 进行周期性任务**
3. **使用互斥量保护共享资源**
4. **合理设置任务优先级**
5. **启用栈溢出检测**
6. **使用队列进行任务间通信**

### ❌ 避免

1. **任务中没有延时（会占满 CPU）**
2. **在中断中使用非 FromISR 版本的 API**
3. **过度使用高优先级任务**
4. **堆栈设置过小**

---

## 11. API 速查表

| 功能 | API |
|------|-----|
| 创建任务 | `xTaskCreate()` |
| 删除任务 | `vTaskDelete()` |
| 延时 | `vTaskDelay()` |
| 周期延时 | `vTaskDelayUntil()` |
| 挂起任务 | `vTaskSuspend()` |
| 恢复任务 | `vTaskResume()` |
| 创建队列 | `xQueueCreate()` |
| 发送队列 | `xQueueSend()` |
| 接收队列 | `xQueueReceive()` |
| 创建信号量 | `xSemaphoreCreateBinary()` |
| 释放信号量 | `xSemaphoreGive()` |
| 获取信号量 | `xSemaphoreTake()` |
| 创建互斥量 | `xSemaphoreCreateMutex()` |
| 创建定时器 | `xTimerCreate()` |

---

## 12. 学习资源

- **官方文档**: https://www.freertos.org/
- **API 参考**: https://www.freertos.org/a00106.html
- **示例代码**: FreeRTOS Demo 文件夹

---

**祝学习愉快！🚀**
