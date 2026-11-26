/*
 * ESP32-C6 SAR ADC emulation
 *
 * Copyright (c) 2026 Espressif Systems (Shanghai) Co. Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 or
 * (at your option) any later version.
 */
#pragma once

#include "hw/hw.h"
#include "hw/sysbus.h"

#define TYPE_ESP32C6_SARADC "misc.esp32c6.saradc"
#define ESP32C6_SARADC(obj) OBJECT_CHECK(ESP32C6SarAdcState, (obj), TYPE_ESP32C6_SARADC)

#define ESP32C6_SARADC_REGS_SIZE (0x400)

#define APB_SARADC_ONETIME_SAMPLE_REG   0x20
#define APB_SARADC_ONETIME_START        (1U << 29)
#define APB_SARADC_SARADC2_ONETIME      (1U << 30)
#define APB_SARADC_SARADC1_ONETIME      (1U << 31)

#define APB_SARADC_SAR1DATA_STATUS_REG  0x2C
#define APB_SARADC_SAR2DATA_STATUS_REG  0x30
#define APB_SARADC_INT_ENA_REG          0x40
#define APB_SARADC_INT_RAW_REG          0x44
#define APB_SARADC_INT_ST_REG           0x48
#define APB_SARADC_INT_CLR_REG          0x4C
#define APB_SARADC_CALI_REG             0x60

#define APB_SARADC_ADC2_DONE_INT        (1U << 30)
#define APB_SARADC_ADC1_DONE_INT        (1U << 31)

typedef struct ESP32C6SarAdcState {
    SysBusDevice parent_object;
    MemoryRegion iomem;
    qemu_irq irq;
    uint32_t regs[ESP32C6_SARADC_REGS_SIZE / 4];
    uint32_t sample_value;
} ESP32C6SarAdcState;
