#pragma once

extern int Panic(const char* file, int line, const char* func, const char* expr, const char* fmt, ...);
#define Assert(expr, fmt, ...) if (!(expr)) { Panic(__FILE__, __LINE__, __func__, #expr, fmt __VA_OPT__(, __VA_ARGS__)); }
