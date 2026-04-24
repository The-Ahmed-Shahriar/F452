#pragma once

#include <stdbool.h>
#include "containers/runqueue.h"
#include "handlers.h"


// ===================================== //
// === Interrupt Queues (Task Bench) === //
// ===================================== //

class InterruptQueues {
	RunQueue queues[NUM_INTERRUPTS];
  public:
	InterruptQueues();
	RunQueue* operator[](interrupt_t interrupt_id);

	// identification processing
	static interrupt_t get_interrupt_id(uint16_t event_id, uint8_t event_arg1);
	static interrupt_t get_interrupt_id(event_t event_id, uint8_t event_arg1);
	static interrupt_t fetch_interrupt_id(uint16_t event_id);	// accesses interrupt registers
};

InterruptQueues& interrupt_queues();


// ========================== //
// === Interrupt Handlers === //
// ========================== //

/* K3 */
int interrupt_Timer(interrupt_t interrupt_id);

/* K4 */
int interrupt_UART(interrupt_t interrupt_id);
int interrupt_CAN(interrupt_t interrupt_id);
