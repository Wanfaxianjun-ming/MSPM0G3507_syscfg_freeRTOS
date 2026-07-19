
#include "timemanager.h"

static volatile uint8_t s_race_timer_running = 0U;
static volatile uint32_t s_race_timer_ticks = 0U;

void RaceTimer_Reset(void)
{
    s_race_timer_ticks = 0U;
    // 不修改 running 状态，允许在运行时重置计数
}

void RaceTimer_Start(void)
{
    s_race_timer_running = 1U;
}

void RaceTimer_Stop(void)
{
    s_race_timer_running = 0U;
}

void RaceTimer_OnTick(void)
{
    if (s_race_timer_running != 0U) {
        s_race_timer_ticks++;
    }
}

uint32_t RaceTimer_GetMs(void)
{
  return (uint32_t)s_race_timer_ticks * 2.5f; // 周期改为5ms
}

uint8_t RaceTimer_IsRunning(void)
{
    return s_race_timer_running;
}

uint8_t timemanager_count_is_running(void)
{
    return RaceTimer_IsRunning();
}

void timemanager_count_start(void)
{
    RaceTimer_Start();
}

void timemanager_count_stop(void)
{
    RaceTimer_Stop();
}

void timemanager_count_reset(void)
{
    RaceTimer_Reset();
}

uint32_t timemanager_count_get(void)
{
    return RaceTimer_GetMs();
}