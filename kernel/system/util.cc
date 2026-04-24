#include "util.h"


// ======================================= //
// ===== Ascii conversion primitives ===== //
// ======================================= //

// ascii digit to integer
int a2d(char ch) {
	if (ch >= '0' && ch <= '9') return ch - '0';
	if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
	if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
	return -1;
}

// ascii string to unsigned int, with base
char a2ui(char ch, char **src, unsigned int base, unsigned int *nump) {
	unsigned int num;
	int digit;
	char *p;

	p = *src; num = 0;
	while ((digit = a2d(ch)) >= 0) {
		if ((unsigned int)digit > base) break;
		num = num * base + digit;
		ch = *p++;
	}
	*src = p; *nump = num;
	return ch;
}

// unsigned int to ascii string, with base
void ui2a(unsigned int num, unsigned int base, char *buf) {
	unsigned int n = 0;
	unsigned int d = 1;

	while ((num / d) >= base) d *= base;
	while (d != 0) {
		unsigned int dgt = num / d;
		num %= d;
		d /= base;
		if (n || dgt > 0 || d == 0) {
			*buf++ = dgt + (dgt < 10 ? '0' : 'A' - 10);
			++n;
		}
	}
	*buf = 0;
}

// signed int to ascii string
void i2a(int num, char *buf) {
	if (num < 0) {
		num = -num;
		*buf++ = '-';
	}
	ui2a(num, 10, buf);
}


// ===================================== //
// ===== Ascii conversion routines ===== //
// ===================================== //

int parse_uint(const char *s, unsigned int base, unsigned int *out) {
    if (!s || !out) { return -1; }
    char *ptr, ch;

    ptr = (char *)s;
    ch = *ptr++;
    ch = a2ui(ch, &ptr, base, out);

    /* No digits parsed if p only advanced once */
    if (ptr == s + 1) { return -1; }
	if (ch != '\0') { return -1; }
    return 0;
}


// ====================================== //
// ===== Char classification checks ===== //
// ====================================== //

bool is_space(char ch) {
	switch (ch) {
		case ' ': case '\t':
		return true;
	}
	return false;
}

bool is_nl(char ch) {
	switch (ch) {
		case '\r': case '\n':
		return true;
	}
	return false;
}

bool is_ws(char ch) {
	switch (ch) {
		case ' ': case '\t':
		case '\r': case '\n':
		return true;
	}
	return false;
}

bool is_alpha(char ch) {
	return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

bool is_numeric(char ch) {
	return (ch >= '0' && ch <= '9');
}

bool is_alpha_num(char ch) {
	return (is_alpha(ch) || is_numeric(ch));
}
