#include "system/drivers/rpi.h"		// MMIO_BASE
#include "system/util.h"
#include "def.h"
#include "timer.h"


// ================================== //
// ===== System timer registers ===== //
// ================================== //

// Refer to data sheet BCM 10:
// https://datasheets.raspberrypi.com/bcm2711/bcm2711-peripherals.pdf

static const char* STIMER_BASE = MMIO_BASE + 0x3000;
#define STIMER_REG(offset) (*(volatile uint32_t*)(STIMER_BASE + offset))

// System timer register offsets
static const uint32_t STIMER_CS  = 0x00;
static const uint32_t STIMER_CLO = 0x04;
static const uint32_t STIMER_CHI = 0x08;
static const uint32_t STIMER_C0  = 0x0C;
static const uint32_t STIMER_C1  = 0x10;
static const uint32_t STIMER_C2  = 0x14;
static const uint32_t STIMER_C3  = 0x18;

// Masks for specific fields in the system timer registers
static const uint32_t STIMER_CS_RST = 0xFFFFFFF0;
static const uint32_t STIMER_RST    = 0x00000000;


// ================================= //
// ===== Intialization methods ===== //
// ================================= //

// System timer used, stable at 1 MHz
Time_t::Time_t() : raw(STIMER_REG(STIMER_CLO)) {}
Time_t::Time_t(uint32_t raw) : raw(raw) {}
Time_t::Time_t(uint32_t m, uint32_t s, uint32_t t) : raw((10*((60*m)+s)+t)*DIV) {}

Time_t& Time_t::operator=(Time_t other) {
	raw = other.raw;
	return *this;
}


// ================================ //
// ===== Relational operators ===== //
// ================================ //

bool Time_t::operator<=(const Time_t& other) const { return raw <= other.raw; }
bool Time_t::operator==(const Time_t& other) const { return raw == other.raw; }


// ================================ //
// ===== Arithmetic operators ===== //
// ================================ //

Time_t Time_t::operator+(Time_t other) const { return Time_t(raw+other.raw); }
int32_t Time_t::delta(Time_t other) const { return (int32_t)(raw - other.raw); }


// =========================== //
// ===== Output routines ===== //
// =========================== //

// Initialize a C string of length Time_t.LEN, and pass as the argument here; assuming < 100 minutes
char* Time_t::to_cstr(char dst[]) const {
	// compute time fields from raw value
	static const int STRDIV = 1000;
	static const int SECDIV = 1000000 / STRDIV;
	int millis = (raw / STRDIV) % SECDIV;
	int seconds = ((raw / STRDIV) / SECDIV) % 60;
	int minutes = ((raw / STRDIV) / SECDIV) / 60;
	char* cur = dst;

	// minutes
	if (minutes < 10) { *(cur++) = '0'; *(cur++) = '0'+minutes; }
	else { ui2a(minutes, 10, cur); cur += 2; }
	*(cur++) = ':';

	// seconds
	if (seconds < 10) { *(cur++) = '0'; *(cur++) = '0'+seconds; }
	else { ui2a(seconds, 10, cur); cur += 2; }
	*(cur++) = '.';

	// milliseconds
	int picking = 3;
	if (millis < 100) { *(cur++) = '0'; picking--; }
	if (millis < 10) { *(cur++) = '0'; picking--; }
	ui2a(millis, 10, cur); cur += picking;

	*cur = '\0';
	return dst;
}

// Return raw time (microseconds)
uint32_t Time_t::micros() const { return raw; }


// =============================== //
// === Timer Interrupt Control === //
// =============================== //

void timer_increment_interrupt(interrupt_t interrupt_id, uint32_t offset) {
	switch (interrupt_id) {
		case interrupt_t::TIMER_C1:
			if (offset == 0) { offset = C1_FREQUENCY; }
			STIMER_REG(STIMER_C1) = STIMER_REG(STIMER_C1) + offset;
			break;
		case interrupt_t::TIMER_C3:
			if (offset == 0) { offset = C3_FREQUENCY; }
			STIMER_REG(STIMER_C3) = STIMER_REG(STIMER_C3) + offset;
			break;
		default: break;
	}
}

void timer_set_interrupt(interrupt_t interrupt_id, Time_t time) {
	switch (interrupt_id) {
		case interrupt_t::TIMER_C1: STIMER_REG(STIMER_C1) = time.micros(); break;
		case interrupt_t::TIMER_C3: STIMER_REG(STIMER_C3) = time.micros(); break;
		default: break;
	}
}

void timer_clr_interrupt(interrupt_t interrupt_id) {
	int shift;
	switch (interrupt_id) {
		case interrupt_t::TIMER_C1: shift = 1; break;
		case interrupt_t::TIMER_C3: shift = 3; break;
		default: return;
	}
	STIMER_REG(STIMER_CS) = (1 << shift);
}
