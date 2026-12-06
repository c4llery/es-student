#include "stdio-text-protocol/stdio-text-protocol.h"
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/regs/addressmap.h"
#include "hardware/regs/sio.h"
#include "logging/log.h"
#include <stdio.h>


static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE]; // строка
static uint line_length = 0; // длина строки  
static command_t cmd; // структура команды, куда будем её записывать 

const command_t *stdio_text_protocol_handle(void)
{
    
    // // читаем символ без ожидания; нет символа — возвращаем NULL
    int symbol = getchar_timeout_us(0);

    if (symbol == PICO_ERROR_TIMEOUT)
    {
        return NULL;
    }
    
    // конец строки: пустую строку пропускаем, иначе переводим строку в терминале,
    // делим строку на слова и возвращаем команду
    if (symbol == '\r' || symbol == '\n')
    {
        putchar('\n');
        LOG_DBG("got %s\n", line);
        
        // начальная инициализация структуры команды 
        cmd.name = NULL;
        cmd.argc = 0;
        cmd.truncated = false;
        //
        
        // добавляем 0 в конец строки 
        line[line_length] = '\0';
        // если длина строки больше 0
        char *p = line;
        while (*p == ' ')
        {
            p += 1;
        }
        if (line_length > 0 && *(p+1) != '\0')
        { 
            // будем посимвольно смотреть команду 
            uint arg_id = 0; // номер параметра 
            cmd.name = p; // первое слово - имя команды
            printf("%s\n", cmd.name); 
            while (*p != '\0') // пока не обработаем всю строку 
            {
                if (*p == ' ' || *p == '\r' || *p == '\n') // если символ - это пробел или переход на другую строку 
                {
                    *p = '\0'; // убираем символ 
                    if (arg_id <= STDIO_TEXT_PROTOCOL_MAX_ARGS - 1) // если текущий айди параметра подходит
                    {
                        if (*(p+1) != ' ' && *(p+1) != '\0') // если следующий символ не пробел и не конец строки 
                        {
                            printf("в проверке\n");
                            cmd.argv[arg_id] = p + 1; // добавляем новый параметр к аргументам
                            arg_id += 1; // увеличиваем айди аргумента
                            cmd.argc += 1; // увеличиваем число аргумента 
                        }
                        else if (*(p + 1) == ' ')
                        {
                            *(p+1) = '\0';
                        }
                        
                    }
                    else // иначе
                    {
                        cmd.truncated = true; // помечаем команду неполной 
                        line_length = 0; // зануляем строку 
                        return &cmd; // возвращаем &cmd
                    }
                }
                p += 1; // увеличиваем указатель на символ 
            }
        }
        else // если длина нулевая 
        {
            line_length = 0;
            return NULL;
        }
        line_length = 0;
        return &cmd;
    }

    // Backspace (0x08 или 0x7f): убираем последний символ и стираем его на экране "\b \b"
    if (symbol == 0x08 || symbol == 0x7f){
        if (line_length != 0)
        {
            line_length -= 1;
            line[line_length] = '\0';
            putchar('\b');
            putchar(' ');
            putchar('\b');
        }
        return NULL;
    }

    // печатный символ: кладём в буфер и повторяем в терминал;
    if (line_length + 1 < STDIO_TEXT_PROTOCOL_LINE_SIZE)
    {
        line[line_length] = (char)symbol;
        line_length = line_length + 1;
        putchar(symbol);
        return NULL;
    }
    // буфер полон — помечаем строку как переполненную
    else
    {
        cmd.truncated = true;
        cmd.argc = 0;
        line_length = 0;
        return &cmd;
    }
}


