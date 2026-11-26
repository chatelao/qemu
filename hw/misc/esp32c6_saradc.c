/*
 * ESP32-C6 SAR ADC emulation
 *
 * Copyright (c) 2026 Espressif Systems (Shanghai) Co. Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 or
 * (at your option) any later version.
 */

#include "qemu/osdep.h"
#include "hw/hw.h"
#include "hw/irq.h"
#include "hw/sysbus.h"
#include "hw/qdev-properties.h"
#include "hw/misc/esp32c6_saradc.h"

static void esp32c6_saradc_update_irq(ESP32C6SarAdcState *s)
{
    uint32_t raw = s->regs[APB_SARADC_INT_RAW_REG / 4];
    uint32_t ena = s->regs[APB_SARADC_INT_ENA_REG / 4];
    qemu_set_irq(s->irq, (raw & ena) != 0);
}

static uint64_t esp32c6_saradc_read(void *opaque, hwaddr addr, unsigned int size)
{
    ESP32C6SarAdcState *s = ESP32C6_SARADC(opaque);
    (void) size;

    if (addr >= ESP32C6_SARADC_REGS_SIZE) {
        return 0;
    }

    if (addr == APB_SARADC_INT_ST_REG) {
        return s->regs[APB_SARADC_INT_RAW_REG / 4] &
               s->regs[APB_SARADC_INT_ENA_REG / 4];
    }

    return s->regs[addr / 4];
}

static void esp32c6_saradc_write(void *opaque, hwaddr addr, uint64_t value,
                                 unsigned int size)
{
    ESP32C6SarAdcState *s = ESP32C6_SARADC(opaque);
    uint32_t v = (uint32_t) value;
    (void) size;

    if (addr >= ESP32C6_SARADC_REGS_SIZE) {
        return;
    }

    switch (addr) {
    case APB_SARADC_ONETIME_SAMPLE_REG:
        if (v & APB_SARADC_ONETIME_START) {
            if (v & APB_SARADC_SARADC1_ONETIME) {
                s->regs[APB_SARADC_SAR1DATA_STATUS_REG / 4] = s->sample_value & 0xfff;
                s->regs[APB_SARADC_INT_RAW_REG / 4] |= APB_SARADC_ADC1_DONE_INT;
            }
            if (v & APB_SARADC_SARADC2_ONETIME) {
                s->regs[APB_SARADC_SAR2DATA_STATUS_REG / 4] = s->sample_value & 0xfff;
                s->regs[APB_SARADC_INT_RAW_REG / 4] |= APB_SARADC_ADC2_DONE_INT;
            }
            v &= ~APB_SARADC_ONETIME_START;
            esp32c6_saradc_update_irq(s);
        }
        s->regs[addr / 4] = v;
        break;
    case APB_SARADC_INT_CLR_REG:
        s->regs[APB_SARADC_INT_RAW_REG / 4] &= ~v;
        esp32c6_saradc_update_irq(s);
        break;
    case APB_SARADC_INT_ENA_REG:
        s->regs[addr / 4] = v;
        esp32c6_saradc_update_irq(s);
        break;
    default:
        s->regs[addr / 4] = v;
        break;
    }
}

static const MemoryRegionOps esp32c6_saradc_ops = {
    .read = esp32c6_saradc_read,
    .write = esp32c6_saradc_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
};

static void esp32c6_saradc_reset_hold(Object *obj, ResetType type)
{
    ESP32C6SarAdcState *s = ESP32C6_SARADC(obj);
    memset(s->regs, 0, sizeof(s->regs));
    qemu_irq_lower(s->irq);
}

static void esp32c6_saradc_init(Object *obj)
{
    ESP32C6SarAdcState *s = ESP32C6_SARADC(obj);
    SysBusDevice *sbd = SYS_BUS_DEVICE(obj);

    memory_region_init_io(&s->iomem, obj, &esp32c6_saradc_ops, s,
                          TYPE_ESP32C6_SARADC, ESP32C6_SARADC_REGS_SIZE);
    sysbus_init_mmio(sbd, &s->iomem);
    sysbus_init_irq(sbd, &s->irq);
}

static Property esp32c6_saradc_properties[] = {
    DEFINE_PROP_UINT32("sample-value", ESP32C6SarAdcState, sample_value, 2048),
    DEFINE_PROP_END_OF_LIST(),
};

static void esp32c6_saradc_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    ResettableClass *rc = RESETTABLE_CLASS(klass);

    rc->phases.hold = esp32c6_saradc_reset_hold;
    device_class_set_props(dc, esp32c6_saradc_properties);
}

static const TypeInfo esp32c6_saradc_info = {
    .name = TYPE_ESP32C6_SARADC,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(ESP32C6SarAdcState),
    .instance_init = esp32c6_saradc_init,
    .class_init = esp32c6_saradc_class_init,
};

static void esp32c6_saradc_register_types(void)
{
    type_register_static(&esp32c6_saradc_info);
}

type_init(esp32c6_saradc_register_types)
