cmake_minimum_required(VERSION 3.15)
set(PICO_BOARD pico)
set(PICO_PLATFORM rp2040)

include(pico_sdk_import.cmake)
project(231_firmware_template)
pico_sdk_init()

add_subdirectory(../libs ${CMAKE_BINARY_DIR}/libs)

# выключатель профилирования: 0 — вызовов секундомеров в образе нет
target_compile_definitions(profiling PUBLIC
    PROFILING_ENABLED=0
)

# железо прибора: единственное место проекта с SDK
add_library(platform STATIC
    platform/platform.c
)

# путь к заголовкам — папка проекта, platform подключает pico_stdlib как PRIVATE;
# через этот путь logic находит и firmware.h
target_link_libraries(platform PRIVATE
    pico_stdlib
    systime
)



# логика прибора: задачи и команды, без SDK
add_library(logic STATIC
    # исходники api, led-task, button-task и pi-task
    logic/api/api-callbacks.c
    logic/api/api.c
    logic/led-task/led-task.c
    logic/button-task/button-task.c
    logic/pi-task/pi-task.c
)
target_include_directories(logic PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/logic/led-task
    ${CMAKE_CURRENT_SOURCE_DIR}/logic/api
    ${CMAKE_CURRENT_SOURCE_DIR}/logic/pi-task
    ${CMAKE_CURRENT_SOURCE_DIR}/logic/button-task
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
    ${CMAKE_CURRENT_SOURCE_DIR}
)
# путь к заголовкам — папка logic
# stdio_text_protocol — PUBLIC, остальные библиотеки — PRIVATE
target_link_libraries(logic 
    PUBLIC
        stdio_text_protocol
    PRIVATE
        device
        profiling
        logging
        systime
        platform
)


add_compile_options(-Wall)
add_executable(${PROJECT_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/main.c
                        )

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/logic
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
)

target_link_libraries(${PROJECT_NAME}
    pico_stdlib 
    device
    logging
    profiling
    stdio_text_protocol
    systime
    logic
    pico_unique_id)


pico_enable_stdio_usb(${PROJECT_NAME} 1)
pico_enable_stdio_uart(${PROJECT_NAME} 0)

pico_add_extra_outputs(${PROJECT_NAME})