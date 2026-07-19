#ifndef PROB1_H
#define PROB1_H

#include <stdbool.h>
#include <stdint.h>

extern volatile bool prob1_done;
extern volatile float prob1_distance_count;

void eg1_init(void);
void prob1_sov(void);
uint8_t prob1_get_stage(void);

#endif
