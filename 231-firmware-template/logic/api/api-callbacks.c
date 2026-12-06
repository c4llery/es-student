#include <stdio.h>
#include <stdlib.h>
#include "logging/log.h"
#include "device/device.h"
#include <string.h>
#include <stdint.h>
#include "profiling/profiling.h"
#include "stdio-text-protocol/stdio-text-protocol.h"
#include "api.h"
#include <errno.h>
#include <ctype.h>
#include "led-task.h"
#include "pi-task.h"
#include "button-task.h"
#include "api-commands.h"
#include "systime/systime.h"
#include "firmware.h"


// Число без знака из десятичной записи. false — в записи не только цифры
// или число не помещается в uint32_t.
static bool parse_u32(const char *text, uint32_t *value)
{
    // strtoul приняла бы и знак: из "-1" получилось бы 4294967295
    if (!isdigit((unsigned char)text[0]))
    {
        return false;
    }
    char *end;
    errno = 0;
    unsigned long number = strtoul(text, &end, 10);

    // после числа остались символы или число не поместилось
    if (*end != '\0' || errno == ERANGE || number > UINT32_MAX)
    {
        return false;
    }

    *value = (uint32_t)number;
    return true;
}

static void cmd_uptime(const command_t *cmd)
{
    printf("uptime: %llu ms\n", systime_ms());
}

static void cmd_led_enable(const command_t *cmd)
{
    printf("led: on, period %u ms\n", led_task_get_period_ms());
    led_task_set_state(LED_STATE_ON);
}

static void cmd_led_disable(const command_t *cmd)
{
    printf("led: off, period %u ms\n", led_task_get_period_ms());
    led_task_set_state(LED_STATE_OFF);
}

static void cmd_led_blink(const command_t *cmd)
{
    printf("led: blink, period %u ms\n", led_task_get_period_ms());
    led_task_set_state(LED_STATE_BLINK);
}

static void cmd_led_period(const command_t *command)
{
    uint32_t period;
    if (command->argc != 1 || !parse_u32(command->argv[0], &period))
    {
        printf("error: usage led_period <period_ms>\n");
        return;
    }
    else if (period <= 0)
    {
        printf("error: period_ms must be greater than 0\n");
        return;
    }
    led_task_set_period_ms(period);
    int current_state = led_task_get_state();
    switch (current_state)
    {
    case LED_STATE_OFF:
        printf("led: off, ");
        break;
    case LED_STATE_ON:
        printf("led: on, ");
        break;
    case LED_STATE_BLINK:
        printf("led: blink, ");
        break;    
    default:
        break;
    }

    printf("period %u ms\n", period);
}

static void cmd_button(const command_t *command)
{
    printf("button: ");
    if (button_task_is_pressed())
    {
        printf("pressed, ");
    }
    else
    {
        printf("released, ");
    }
    printf("presses %u\n", button_task_get_press_count());
}

static void cmd_pi_start(const command_t *command)
{
    uint32_t pi_terms;
    if (pi_task_get_state() == PI_RUNNING)
    {
        printf("error: pi is busy\n");
        return;
    }
    if (command->argc == 0)
    {
        pi_terms = 1000000;
    }
    else if (command->argc > 1 || !parse_u32(command->argv[0], &pi_terms))
    {
        printf("error: usage pi_start [<terms>]\n");
        printf("%u\n", command->argc);
        return;
    }
    else if (pi_terms <= 0)
    {
        printf("error: terms must be greater than 0\n");
        return;
    }
    pi_task_start(pi_terms);
    printf("pi: started, %u terms\n", pi_terms);
}

static void cmd_pi(const command_t *command)
{
    uint64_t exec_time_us;
    double result;
    bool pi_is_available = pi_task_get_result(&result, &exec_time_us);
    if (pi_is_available)
    {
        printf("pi: %.9f in %llu ms\n", result, exec_time_us / 1000);
    }
    else
    {
        if (pi_task_get_state() == PI_RUNNING)
        {
            printf("pi: running\n");
        }
        else if (pi_task_get_state() == PI_NOT_LAUNCHED)
        {
            printf("pi: not started\n");
        }
    }
}

static void cmd_profiling(const command_t *command)
{
    #if PROFILING_ENABLED
    for (int id = 0; id < NUM_OF_COUNTERS; ++id)
    {
        profiling_result_t res;
        bool bIsOK = profiling_get(id, &res);
        printf("%-10s", res.name);
        printf("%-10s %-5u ", "count", res.num_of_measurements);
        printf("%-2s %.2f %-5s ", "mean", res.profiling_avg_us, "us");
        printf("%-2s %llu %-7s \n", "max", res.profiling_max_us, "us");
    }
    #else
    printf("%s\n", "profiling is disabled in this build");
    #endif
}

static void cmd_profiling_reset(const command_t *command)
{
    profiling_reset();
    printf("profiling reset\n");
}

static void cmd_info(const command_t *command)
{
    device_info_t device_info;
    device_get_info(&device_info);
    printf("name: %s\n", FIRMWARE_NAME);
    printf("version: %s\n", FIRMWARE_VERSION);
    printf("project: %s\n", FIRMWARE_PROJECT);
    printf("repo: %s\n", FIRMWARE_REPO);
    // printf("project: %s\n", device_info.device_project);
    printf("board: %s\n", device_info.device_board);
    printf("serial: %s\n", device_info.board_id);
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n", device_info.manufacturer, device_info.part, device_info.revision);
    printf("pico-sdk: %s\n", device_info.pico_sdk);
}

const api_command_t api_commands[] = {
    {"info", "device passport", cmd_info},
    {"uptime", "time since reset", cmd_uptime},
    {"led_enable", "turn led on", cmd_led_enable},
    {"led_disable", "turn led off", cmd_led_disable},
    {"led_blink", "led blinking", cmd_led_blink},
    {"led_period", "set led period: [period_ms]", cmd_led_period},
    {"button", "button_info", cmd_button},
    {"pi_start", "start pi computing: [<terms>]", cmd_pi_start},
    {"pi", "computation info", cmd_pi},
    {"profiling", "profiling info", cmd_profiling},
    {"profiling_reset", "profiling reset", cmd_profiling_reset},

};

const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);

