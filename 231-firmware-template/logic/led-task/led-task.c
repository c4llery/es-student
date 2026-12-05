#include "led-task.h"
#include "pico/stdlib.h"
#include "systime/systime.h"
#include "platform.h"

static led_state_t led_state;
static uint64_t last_toggle_us = 0;
static uint half_period_ms = 0;

uint32_t led_task_get_period_ms(void)
{
    return half_period_ms * 2;
}

void led_task_init()
{
    // настраиваем вывод светодиода - перенесено в platform.c
    //период 1000 мс
    half_period_ms = 500;
    // состояние «мигает»
    led_task_set_state(LED_STATE_BLINK);

}

void led_task_handle(void)
{
    switch (led_state)
    {
    case LED_STATE_OFF:
    case LED_STATE_ON:
        // Светодиод уже установили, когда дали led_state_t state, делать нечего 
        break;
    case LED_STATE_BLINK:
        if (systime_period_elapsed(&last_toggle_us, half_period_ms * 1000))
        {
            // меняем состояние на противоположное 
            platform_led_set(!platform_led_get());
        }
    default:
        break;
    }
}

void led_task_set_state(led_state_t state)
{
    led_state = state;

    // Действие при входе: выполняется один раз, в момент перехода 
    switch (led_state)
    {
        case LED_STATE_OFF:
            // гасим светодиод
            platform_led_set(false);
            break;
        case LED_STATE_ON:
            // зажигаем светодиод
            platform_led_set(true);
            break;
        case LED_STATE_BLINK:
            // Первое включение - на ближайшей итерации 
            last_toggle_us = 0;
            break;
        default:
            break;
    }
}

led_state_t led_task_get_state(void)
{
    return led_state;
}

bool led_task_set_period_ms(uint32_t period_ms)
{
    // С нулевым полупериодом светодиод не перключался бы, такое нельзя 
    if (period_ms == 0)
    {
        return false;
    }
    else
    {
        half_period_ms = (uint64_t)period_ms / 2;
        return true;
    }
}

void led_task_next_state(void)
{
    led_task_set_state((led_task_get_state() + 1) % 3);
}