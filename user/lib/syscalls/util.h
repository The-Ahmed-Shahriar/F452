#pragma once

#include "services.h"

// =============================== //
// === Utility Pseudo-syscalls === //
// =============================== //

/* K2: Name Server Interface */
int RegisterAs(const char* name);
int WhoIs(const char* name);

/* K3: Clock Server Interface */
int Time();
int Delay(int ticks);
int DelayUntil(int ticks);

/* K4: IO Server Interface */
char Getc();
void Putc(char ch);
void Puts(const char* buf);
void Printf(const char* fmt, ...);
void PosnPrintf(int row, int col, const char* fmt, ...);
void PosnPrintf(const char* posn, const char* fmt, ...);
