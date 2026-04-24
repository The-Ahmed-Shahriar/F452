#pragma once

#include <stdint.h>

void gic_init();
uint32_t gic_read_interrupt_id();
void gic_write_interrupt_id(uint32_t id);
