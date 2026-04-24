#pragma once

#include <stdarg.h>

// ANSI - Formatting
constexpr const char* C_RESET    = "\033[0m";
constexpr const char* C_BOLD     = "\033[1m";
constexpr const char* C_ITALIC   = "\033[3m";

// ANSI - Base Colours
constexpr const char* C_RED      = "\033[31m";
constexpr const char* C_GREEN    = "\033[32m";
constexpr const char* C_YELLOW   = "\033[33m";
constexpr const char* C_BLUE     = "\033[34m";
constexpr const char* C_PURPLE   = "\033[35m";
constexpr const char* C_CYAN     = "\033[36m";
constexpr const char* C_WHITE    = "\033[37m";

// ANSI - Light Colours
constexpr const char* C_L_RED    = "\033[91m";
constexpr const char* C_L_GREEN  = "\033[92m";
constexpr const char* C_L_YELLOW = "\033[93m";
constexpr const char* C_L_BLUE   = "\033[94m";
constexpr const char* C_L_PURPLE = "\033[95m";
constexpr const char* C_L_CYAN   = "\033[96m";
constexpr const char* C_L_WHITE  = "\033[97m";

// base kernel assert macro
extern void _panic(
	const char* file,
	int line,
	const char* func,
	const char* expr,
	const char* fmt,
	...
);

#define _assert(expr, fmt, ...) if (!(expr)) { \
	_panic(__FILE__, __LINE__, __func__, #expr, fmt __VA_OPT__(, __VA_ARGS__)); \
}
