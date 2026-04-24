#ifndef _clock_h_
#define _clock_h_ 1

#include <stddef.h>
#include <stdint.h>
#include "config.h"


// =================== //
// === Time Struct === //
// =================== //

class Time_t {
  public:
	static const size_t LEN = 8;

  private:
	static const size_t DIV = 100000;	// to allow milli seconds from 1 MHz
	uint32_t raw;

  public:
	// Initialization methods and operators
	Time_t();
	Time_t(const Time_t&) = default;
	Time_t(uint32_t raw);
	Time_t(uint32_t m, uint32_t s, uint32_t t);
	Time_t& operator=(Time_t other);

	// Relational operators
	bool operator<=(const Time_t& other) const;
	bool operator==(const Time_t& other) const;

	// Arithmetic operators
	Time_t operator+(Time_t other) const;
	int32_t delta(Time_t other) const;
	
	// Output methods
	char* to_cstr(char dst[]) const;
	uint32_t micros() const;
}; // Time_t


// =============================== //
// === Timer Interrupt Control === //
// =============================== //

enum class interrupt_t;
void timer_increment_interrupt(interrupt_t interrupt_id, uint32_t offset=0);
void timer_set_interrupt(interrupt_t interrupt_id, Time_t time);
void timer_clr_interrupt(interrupt_t interrupt_id);


#endif /* _clock_h_ */
