#include <stdarg.h>
#include "core/dispatch/syscall.h"		// SyscallRequest defined in kernel
#include "core/message.h"
#include "base.h"
#include "services.h"
#include "util.h"


// ================================= //
// === K2: Name Server Interface === //
// ================================= //

int RegisterAs(const char* name) {
	// return QueryNameServer(nscall_t::RegisterAs, name);
	int res;
	(void)Send<NSMessage,int>(
		name_server().Tid(),
		{nscall_t::RegisterAs, name},
		res,
		message_t::NAME_SERVER
	);
	return res;
}

int WhoIs(const char* name) {
	// return QueryNameServer(nscall_t::WhoIs, name);
	int res;
	(void)Send<NSMessage,int>(
		name_server().Tid(),
		{nscall_t::WhoIs, name},
		res,
		message_t::NAME_SERVER
	);
	return res;
}


// ================================== //
// === K3: Clock Server Interface === //
// ================================== //

int Time() {
	return clock_server().Time();
}

int Delay(int ticks) {
	return clock_server().Delay(ticks);
}

int DelayUntil(int ticks) {
	return clock_server().DelayUntil(ticks);
}


// =============================== //
// === K4: IO Server Interface === //
// =============================== //

char Getc() { return io_server().Getc(); }
void Putc(char ch) { io_server().Putc(ch); }
void Puts(const char* buf) { io_server().Puts(buf); }
void Printf(const char* fmt, ...) {
	va_list va;
	va_start(va, fmt);
	io_server().VPrintf(fmt, va);
	va_end(va);
}
void PosnPrintf(int row, int col, const char* fmt, ...) {
	va_list va;
	va_start(va, fmt);
	io_server().PosnPrintf(row, col, fmt, va);
	va_end(va);
}
void PosnPrintf(const char* posn, const char* fmt, ...) {
	va_list va;
	va_start(va, fmt);
	io_server().PosnPrintf(posn, fmt, va);
	va_end(va);
}
