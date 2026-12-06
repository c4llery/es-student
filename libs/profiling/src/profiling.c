#include "profiling/profiling.h"
#include "systime/systime.h"
// замер в 1/256 долях микросекунды, чтобы среднее не теряло дробную часть
#define FRACTION_SHIFT 8


profiling_result_t stopwatches[NUM_OF_COUNTERS];

// создание секундомера
void profiling_stopwatch_init(uint32_t id, const char *name)
{
    stopwatches[id].name = name;
    stopwatches[id].num_of_measurements = 0;
    stopwatches[id].profiling_avg_us = 0;
    stopwatches[id].avg_sum = 0;
    stopwatches[id].profiling_max_us = 0;
}

#if PROFILING_ENABLED
// начало замера итерации
void profiling_start(uint32_t id)
{
    // замер какой-то функции (или набора) в итерации
    // старт замера
    stopwatches[id].previous_us = systime_us();
    stopwatches[id].num_of_measurements += 1;
}

void profiling_stop(uint32_t id)
{
    uint32_t now_us = systime_us();
    uint32_t iteration_us = now_us - stopwatches[id].previous_us;
    if (iteration_us >= stopwatches[id].profiling_max_us)
    {
        stopwatches[id].profiling_max_us = iteration_us;
    }
    stopwatches[id].avg_sum += ((uint64_t)iteration_us << FRACTION_SHIFT);
}
#endif

bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id < 0 || id > NUM_OF_COUNTERS - 1)
    {
        return false;
    }
    result->name = stopwatches[id].name;
    result->num_of_measurements = stopwatches[id].num_of_measurements;
    result->profiling_max_us = stopwatches[id].profiling_max_us;
    result->profiling_avg_us = (float)(stopwatches[id].avg_sum / (uint64_t)stopwatches[id].num_of_measurements) / (1 << FRACTION_SHIFT);
    return true;
}

void profiling_reset(void)
{
    for (int id = 0; id < NUM_OF_COUNTERS; ++id)
    {
        profiling_stopwatch_init(id, stopwatches[id].name);
    }
}


