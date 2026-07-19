#ifndef PROB2_H
#define PROB2_H

#include <stdbool.h>

extern volatile bool prob2_done;
extern volatile float prob2_distance_count;

void prob2_init(void);
void prob2_sov(void);
const char *prob2_get_point_name(void);
int prob2_get_stage_value(void);

#endif
