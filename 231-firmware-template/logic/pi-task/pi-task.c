#include "pi-task.h"
#include <stdio.h>
#include "systime/systime.h"

static uint32_t pi_k; // использование uint32_t, т.к граничные значения подходят и описаны в ТЗ
static uint32_t pi_n;
static double pi_sum;
static double pi_sign;
static double pi_result;
static uint64_t compute_time_us;
static pi_task_state_t pi_task_state;
static uint64_t compute_start_us;
bool pi_task_start(uint32_t n)
{
    if (pi_task_state != PI_RUNNING)
    {
        uint64_t start = systime_us();
        pi_n = n;
        pi_k = 0;
        pi_sum = 0.0;
        pi_sign = 1.0;
        pi_task_set_state(PI_RUNNING);
        compute_start_us = systime_us();
        return true;
    }
    return false;
}

static void count_portion(void)
{
    // Очередная порция членов ряда, но не дальше последнего
    int end = pi_k + PI_TERMS_PER_CALL;
    if (end > pi_n)
    {
        end = pi_n;
    }

    for (; pi_k < end; pi_k++)
    {
        pi_sum += pi_sign / (2.0 * pi_k + 1.0);
        pi_sign = -pi_sign;
    }

    if (pi_k == pi_n)
    {
        pi_result = 4.0 * pi_sum;
        uint64_t compute_finish_us = systime_us();
        compute_time_us = compute_finish_us - compute_start_us;
        pi_task_set_state(PI_READY);
    } 
}

// Готов ли результат: если да, записать его по указателю
bool pi_task_get_result(double *result, uint64_t *exec_time)
{   
    if (pi_task_state != PI_READY)
    {
        return false;
    }
    *result = pi_result;
    *exec_time = compute_time_us;
    return true;
}

pi_task_state_t pi_task_get_state(void)
{
    return pi_task_state;
}

void pi_task_set_state(pi_task_state_t state)
{
    pi_task_state = state;
}

void pi_task_handle(void)
{
    switch (pi_task_state)
    {
    case PI_NOT_LAUNCHED:
        break;
    case PI_RUNNING:
        count_portion();
        break;
    case PI_READY:
        break;
    }
}