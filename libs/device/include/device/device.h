#pragma once

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif

#include "pico/unique_id.h"
#include "pico/version.h"
#include <stdio.h>
#include "hardware/regs/addressmap.h"
#include "hardware/regs/sysinfo.h"

void device_info(void);


typedef struct
{
    char* device_project;
    char* device_board;
    char name[13];
    char board_id[PICO_UNIQUE_BOARD_ID_SIZE_BYTES * 2 + 1];
    uint32_t chip_id;
    uint32_t manufacturer;
    uint32_t part;
    uint32_t revision;
    char* pico_sdk;
} device_info_t;

extern struct device_info_t device_card;

void device_get_info(device_info_t* info);