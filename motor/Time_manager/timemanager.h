#ifndef TIMEMANAGER_H
#define TIMEMANAGER_H

#include <stdint.h>

void RaceTimer_Reset(void);
void RaceTimer_Start(void);
void RaceTimer_Stop(void);
void RaceTimer_OnTick(void);
uint32_t RaceTimer_GetMs(void);
uint8_t RaceTimer_IsRunning(void);

void timemanager_count_start(void);
void timemanager_count_stop(void);
void timemanager_count_reset(void);
uint32_t timemanager_count_get(void);
uint8_t timemanager_count_is_running(void);

#endif