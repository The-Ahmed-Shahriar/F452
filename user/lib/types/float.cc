#include <string.h>
#include "system/util.h"
#include "float.h"


// ============================== //
// ===== Float Constructors ===== //
// ============================== //

Float::Float() : raw(0) {}
Float::Float(int64_t integer) { raw = integer << SHIFT; }
Float::Float(int64_t numerator, int64_t denominator) {
    raw = (numerator << SHIFT) / denominator;
}


// ==================================== //
// ===== Float Type Compatibility ===== //
// ==================================== //

Float Float::fromRaw(int64_t raw) {
	Float f; f.raw = raw; return f;
}
int64_t Float::toInt() const { return raw >> SHIFT; }
int64_t Float::getRaw() const { return raw; }


// ================================== //
// ===== Float-float Arithmetic ===== //
// ================================== //

Float Float::operator+(const Float& other) const {
	return fromRaw(raw + other.raw);
}
Float Float::operator-(const Float& other) const {
	return fromRaw(raw - other.raw);
}
Float Float::operator*(const Float& other) const {
	return fromRaw((raw * other.raw) >> SHIFT);
}
Float Float::operator/(const Float& other) const {
	return fromRaw((raw << SHIFT) / other.raw);
}
Float Float::operator%(const Float& other) const {
	return fromRaw((raw << SHIFT) % other.raw);
}
Float Float::operator-() const {
	return Float::fromRaw(-raw);
}


// ================================ //
// ===== Float-int Arithmetic ===== //
// ================================ //

Float Float::operator+(int other) const {
	return fromRaw(raw + (other << SHIFT));
}
Float Float::operator-(int other) const {
	return fromRaw(raw - (other << SHIFT));
}
Float Float::operator*(int other) const {
	return fromRaw(raw * other);
}
Float Float::operator/(int other) const {
	return fromRaw(raw / other);
}

Float Float::operator<<(int shift) const {
	return fromRaw(raw << shift);
}
Float Float::operator>>(int shift) const {
	return fromRaw(raw >> shift);
}


// ================================== //
// ===== Float-float Relational ===== //
// ================================== //

bool Float::operator==(const Float& other) const {
	return (raw == other.raw);
}
bool Float::operator!=(const Float& other) const {
	return (raw != other.raw);
}
bool Float::operator<=(const Float& other) const {
	return (raw <= other.raw);
}
bool Float::operator<(const Float& other) const {
	return (raw < other.raw);
}
bool Float::operator>=(const Float& other) const {
	return (raw >= other.raw);
}
bool Float::operator>(const Float& other) const {
	return (raw > other.raw);
}


// ================================= //
// ===== String Representation ===== //
// ================================= //

char* Float::toStr(char* str, int precision) const {
	// empty the buffer
	memset(str, '\0', STRLEN);
	char* start = str;
	int64_t val = raw;

	// handle negation
	if (val < 0) {
		val *= -1;
		*(str++) = '-';
	}

	// handle integer part
	int64_t integer_part = (val >> SHIFT);
	ui2a(integer_part, 10, str);
	while (*(++str));

	// fixed floating point
	*(str++) = '.';

	// setup for fractional part
	int64_t fraction_raw = (val & ((1ul << SHIFT) - 1));
	int64_t scale = 1;	// want scale == 10^precision
	for (int i = 0; i < precision; ++i) { scale *= 10; }

	// handle fractional part
	int64_t fraction_part = (fraction_raw * scale) >> SHIFT;
	int digits = 0;
	int64_t raw_copy = fraction_part;
	while (raw_copy > 0) { raw_copy /= 10; ++digits; }
	for (int i = 0; i < precision-digits; ++i) { *(str++) = '0'; }	// pad zeroes
	if (fraction_part > 0) { ui2a(fraction_part, 10, str); }

	// return the same buffer for convenience
	return start;
}


// ========================================= //
// ===== Floating Point Math Functions ===== //
// ========================================= //

Float ewma(Float norm, Float alt, int shift) {
	return ((norm << shift) + alt - norm) >> shift;
}
