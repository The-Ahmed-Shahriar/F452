#pragma once

#include <stdint.h>

class Float {
  public:
	static const int STRLEN = 22;
    static const int SHIFT = 16;

  private:
	// fixed decimal point in partition (64-SHIFT bits).(SHIFT bits)
    int64_t raw;

  public:
	// constructors
    Float();
    Float(int64_t integer);
	Float(int64_t numerator, int64_t denominator);

	// type compatibility
    static Float fromRaw(int64_t raw);
	int64_t toInt() const;
	int64_t getRaw() const;

    // float-float arithmetic operators
    Float operator+(const Float& other) const;
    Float operator-(const Float& other) const;
    Float operator*(const Float& other) const;
    Float operator/(const Float& other) const;
    Float operator%(const Float& other) const;
	Float operator-() const;	// negation

    // float-int arithmetic operators
	Float operator+(int other) const;
    Float operator-(int other) const;
    Float operator*(int other) const;
    Float operator/(int other) const;

	// float-int bitshift operators
	Float operator<<(int shift) const;
	Float operator>>(int shift) const;

	// float-float relational operators
	bool operator==(const Float& other) const;
	bool operator!=(const Float& other) const;
	bool operator<=(const Float& other) const;
	bool operator<(const Float& other) const;
	bool operator>=(const Float& other) const;
	bool operator>(const Float& other) const;

	// String representation
	char* toStr(char* buf, int precision=3) const;
};

// floating point math functions
Float ewma(Float norm, Float alt, int shift);
