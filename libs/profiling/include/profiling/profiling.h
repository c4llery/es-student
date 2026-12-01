#pragma once

// по умолчанию профилирование включено
#ifndef PROFILING_ENABLED
#define PROFILING_ENABLED 1
#endif


#include "pico/types.h"
#include "pico/stdlib.h"

// void profiling_init(void);
// void profiling_iteration(void);
// float profiling_avg_us(void);
// uint32_t profiling_max_us(void);
// void profiling_reset_max(void);

#define NUM_OF_COUNTERS 5

typedef struct 
{
    char* name;
    uint32_t num_of_measurements;
    uint32_t profiling_max_us;
    uint32_t previous_us;
    uint64_t avg_sum;
    float profiling_avg_us;

} profiling_result_t;

void profiling_stopwatch_init(uint32_t id, const char *name);

#if PROFILING_ENABLED
// запомнить время начала выполнения блока
void profiling_start(uint32_t id);

// конец замера итерации 
// обновить среднее, максимум и количество измерений
void profiling_stop(uint32_t id);
#else
#define profiling_start(id) ((void)0)
#define profiling_stop(id) ((void)0)
#endif
// false — секундомер с таким номером не заведён
bool profiling_get(uint32_t id, profiling_result_t *result);
void profiling_reset(void);