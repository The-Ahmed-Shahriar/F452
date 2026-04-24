#pragma once

#include <stdarg.h>
#include <stdint.h>


// ============================== //
// === Symbol Table Interface === //
// ============================== //

struct Symbol {
	uint64_t addr;
	const char* name;
};

extern Symbol symbols[];
extern int NUM_SYMBOLS;

const char* lookup_symbol(uint64_t pc);


// ============================== //
// === System Panic Interface === //
// ============================== //

extern "C" void _reboot();
void _vpanic(const char* file, int line, const char* func, const char* expr, const char* fmt, va_list* va);
void _panic(const char* file, int line, const char* func, const char* expr, const char* fmt, ...);
