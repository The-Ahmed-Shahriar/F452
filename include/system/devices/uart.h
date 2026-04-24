#pragma once

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "config.h"


// uart configuration
#define SOUT 0
#define SERR 3
void uart_config_and_enable(size_t line);

// synchronous communication
char uart_getc(size_t line);
void uart_putc(size_t line, char c);
void uart_putl(size_t line, const char *buf, size_t blen);
void uart_puts(size_t line, const char *buf);
void uart_vprintf(size_t line, const char *fmt, va_list va);
void uart_printf(size_t line, const char *fmt, ...);

// asynchronous communication
bool uart_rx_ready();
bool uart_tx_ready();
char uart_getc_async();
void uart_putc_async(char c);

// interrupt communication
enum class interrupt_t;
io_t uart_get_io_mode();								// read MIS
void uart_clr_interrupt(interrupt_t interrupt_id);		// write ICR
void uart_enable_interrupt(interrupt_t interrupt_id);	// IMSC enable
void uart_disable_interrupt(interrupt_t interrupt_id);	// IMSC disable
