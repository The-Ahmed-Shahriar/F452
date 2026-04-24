#pragma once

#include <stddef.h>
#include "config.h"
#include "def.h"


// ======================= //
// === Dispatch Tables === //
// ======================= //

template <size_t NUM_CALLS, typename ID_T, typename... PARAMS_T>
class DispatchTable {
  private:
   	// dispatch resources (all handlers assumed id mapped)
	using HANDLER_T = int (*)(PARAMS_T...);
	HANDLER_T handlers[NUM_CALLS];

  public:
	// interfacing
  	constexpr DispatchTable(const HANDLER_T (&table)[NUM_CALLS]) {
		for (size_t i = 0; i < NUM_CALLS; ++i) {
			handlers[i] = table[i];
		}
	}
	int handle(ID_T id, PARAMS_T... args) const;
};

// Global dispatch tables (managers)
struct SyscallRequest;
typedef DispatchTable<NUM_SYSCALLS, syscall_t, SyscallRequest&> SyscallDispatcher;
typedef DispatchTable<NUM_INTERRUPTS, interrupt_t, interrupt_t> InterruptDispatcher;

SyscallDispatcher& syscalls();
InterruptDispatcher& interrupts();


// =================== //
// === Dispatchers === //
// =================== //

extern "C" {
	int synchronous_handler(SyscallRequest* request);
	int interrupt_handler();
	void data_abort_handler(uint64_t esr_el1, uint64_t ec);
}
