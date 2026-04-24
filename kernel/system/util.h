#pragma once

#include <stdbool.h>

// ascii conversion primitives
int a2d(char ch);
char a2ui(char ch, char **src, unsigned int base, unsigned int *nump);
void ui2a(unsigned int num, unsigned int base, char *bf);
void i2a(int num, char *bf);

// ascii conversion routines
int parse_uint(const char *s, unsigned int base, unsigned int *out);

// char classification checks
bool is_space(char ch);
bool is_nl(char ch);
bool is_ws(char ch);
bool is_alpha(char ch);
bool is_numeric(char ch);
bool is_alpha_num(char ch);

// min/max primitives
template<class T> const T& min(const T& a, const T& b) { return (a <= b) ? a : b; }
template<class T> const T& max(const T& a, const T& b) { return (a <= b) ? b : a; }
