project(systime)

add_library(systime STATIC
    src/systime.c
)

target_include_directories(systime PUBLIC
    include
)
