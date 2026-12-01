#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/regs/addressmap.h"
#include "hardware/regs/sio.h"
#include <stdio.h>
#include "logging/log.h"
#include "device/device.h"
#include <string.h>
#include "profiling/profiling.h"
#include "stdio-text-protocol/stdio-text-protocol.h"
#include "api.h"
#include <errno.h>
#include <ctype.h>
#include "led-task.h"
#include "pi-task.h"
#include "button-task.h"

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

void cmd_uptime(const command_t *cmd)
{
    printf("uptime: %.2f ms\n", systime_ms());
}

void cmd_info(const command_t *cmd)
{
    device_info();
}

void cmd_led_enable(const command_t *cmd)
{
    printf("led: on, period: %u ms\n", led_task_get_period_ms());
    led_task_set_state(LED_STATE_ON);
}

void cmd_led_disable(const command_t *cmd)
{
    printf("led: off, period: %u ms\n", led_task_get_period_ms());
    led_task_set_state(LED_STATE_OFF);
}

void cmd_led_blink(const command_t *cmd)
{
    printf("led: blink, period: %u ms\n", led_task_get_period_ms());
    led_task_set_state(LED_STATE_BLINK);
}

void cmd_led_period(const command_t *command)
{
    uint32_t period;
    if (command->argc != 1 || !parse_u32(command->argv[0], &period))
    {
        printf("usage led_period <period_ms>\n");
        return;
    }
    else if (command->argv[0] <= 0)
    {
        printf("error: period_ms must be greater than 0\n");
        return;
    }
    led_task_set_period_ms(period);
    printf("new period: %u ms\n", period);
}

void cmd_button(const command_t *command)
{
    printf("button: ");
    if (button_task_is_pressed())
    {
        printf("pressed\n");
    }
    else
    {
        printf("released\n");
    }
    printf("presses: %u\n", button_task_get_press_count());
}

void cmd_pi_start(const command_t *command)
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
    else if (command->argv[0] <= 0)
    {
        printf("error: terms must be greater than 0\n");
        return;
    }
    pi_task_start(pi_terms);
}

void cmd_pi(const command_t *command)
{
    uint64_t exec_time_us;
    double result;
    bool pi_is_available = pi_task_get_result(&result, &exec_time_us);
    if (pi_is_available)
    {
        printf("pi: %.8f in %llu ms\n", result, exec_time_us);
    }
    else
    {
        if (pi_task_get_state() == PI_RUNNING)
        {
            printf("pi: running\n");
        }
        else if (pi_task_get_state() == PI_NOT_LAUNCHED)
        {
            printf("pi: not running\n");
        }
    }
}

void cmd_profiling(const command_t *command)
{
    #if PROFILING_ENABLED
    for (int id = 0; id < NUM_OF_COUNTERS; ++id)
    {
        profiling_result_t res;
        bool bIsOK = profiling_get(id, &res);
        printf("%-10s", res.name);
        printf("%-10s %-5u ", "count", res.num_of_measurements);
        printf("%-2s %.2f %-5s ", "mean", res.profiling_avg_us, "us");
        printf("%-2s %u %-5s\n", "max", res.profiling_max_us, "us");
    }
    #else
    printf("%s\n", "profiling is disabled in this build");
    #endif
}

void cmd_profiling_reset(const command_t *command)
{
    profiling_reset();
}

void cmd_device_get_info(const command_t *command)
{
    device_info_t device_info;
    device_get_info(&device_info);
    // printf("project: %s\n", device_info.device_project);
    // printf("repo: %s\n", DEVICE_REPO);
    printf("board: %s\n", device_info.device_board);
    printf("serial: %s\n", device_info.board_id);
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n", device_info.manufacturer, device_info.part, device_info.revision);
    printf("pico-sdk: %s\n", device_info.pico_sdk);
}

const api_command_t commands[] = {
    {"device_get_info", "device info", cmd_device_get_info},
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

const uint command_count = sizeof(commands) / sizeof(commands[0]);

void api_handle(const command_t *command)
{
    if (command->truncated)
    {
        printf("error: command longer than 63 characters or 4 arguments\n");
    }
    else if (strcmp(command->name, "help") == 0)
    {
        printf("%-20s %s\n", "help", "list of commands");
        for (int i = 0; i < command_count; i++)
        {
            printf("%-20s %s\n", commands[i].name, commands[i].help);
        }
    }
    else
    {
        bool found = 0;
        for (int i = 0; i < command_count; i++)
        {
            if (strcmp(command->name, commands[i].name) == 0)
            {
                found = 1;
                commands[i].callback(command);
            }
        }
        if (!found)
        {
            printf("error: unknown command '%s', try help\n", command->name);
        }
    }
}
