#pragma once

#include <stdint.h>

static char* const MMIO_BASE = (char*)0xFE000000;
constexpr const uint32_t CAN_PIN = 17;

void gpio_init();
void gpio_init_interrupt();

void gpio_set_pin_low_detect(uint32_t pin, int enable);
uint32_t gpio_get_event_detect_status(uint32_t pin);
void gpio_clr_event_detect_status(uint32_t pin);
