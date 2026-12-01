project(libs)

add_library(${PROJECT_NAME})

add_subdirectory(device)
add_subdirectory(logging)
add_subdirectory(profiling)
add_subdirectory(stdio-text-protocol)
add_subdirectory(systime)

target_link_libraries(${PROJECT_NAME}
    pico_stdlib 
    device
    logging
    profiling
    systime
    stdio_text_protocol
    pico_unique_id)