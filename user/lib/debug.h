#pragma once

#include "system/devices/uart.h"
#include "assert.h"

// General debug output
// Elide by not providing compiler flag `-DDEBUG`
#if defined(DEBUG)
	#define DLOG(color, module, format, ...) 				\
		do { 												\
			uart_printf(SOUT, "[%s%s\033[0m] ", color, module); 	\
			uart_printf(SOUT, format __VA_OPT__(, __VA_ARGS__)); 	\
			uart_puts(SOUT, "\r\n");								\
		} while (0)
#else
	#define DLOG(color, module, format, ...)
#endif

// Define module specific debug with following macro placement in .cc:
//     > #define <module_name>_DLOG(fmt, ...) DLOG(<color>, <module_component>, fmt __VA_OPT__(, __VA_ARGS__))
