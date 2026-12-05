#include "platform.h"
#include "pico/stdlib.h"

#include "hardware/regs/addressmap.h"
#include "hardware/regs/sio.h"
#include "systime/systime.h"
#include "hardware/gpio.h"

//Номера выводов светодиода и кнопки задайте только в platform.c. То, что нажатая кнопка даёт на выводе ноль, 
// тоже знает только platform.c. Логики в platform нет, каждая функция занимает одну-две строки.
// Переведите led-task на platform_led_set(), button-task на platform_button_read(), а main.c на platform_init().
const uint BUTTON_PIN = 15;
const uint LED_PIN = 25;


// запускает стандартный ввод-вывод и настраивает выводы
void platform_init(void)
{
    stdio_init_all();   
     
    // настраиваем вывод светодиода
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);

    // инициализируем кнопку 
    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);

}

void platform_led_set(bool on)
{
    gpio_put(PICO_DEFAULT_LED_PIN, on);
}


bool platform_led_get(void)
{
    return gpio_get(PICO_DEFAULT_LED_PIN);
}

// нажата ли кнопка сейчас, без подавления дребезга
bool platform_button_read(void)
{
    return !gpio_get(BUTTON_PIN);
}