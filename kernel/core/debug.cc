#include "system/devices/uart.h"
#include "assert.h"
#include "debug.h"
#include "kernel.h"
#include "scheduler.h"


// ====================================== //
// ===== Symbol Table Functionality ===== //
// ====================================== //

const char* lookup_symbol(uint64_t pc) {
	const char* best = "???";
    uint64_t best_addr = 0;
	pc -= 4;

    for (int i = 0; i < NUM_SYMBOLS; i++) {
        if (symbols[i].addr <= pc && symbols[i].addr >= best_addr) {
            best_addr = symbols[i].addr;
            best = symbols[i].name;
        }
    }
    return best;
}


// ====================================== //
// ===== System-wide Panic Handling ===== //
// ====================================== //

#define print_stack_row(idx, addr) {		\
	name = lookup_symbol(addr);				\
	uart_printf(							\
		SOUT, "   %p [%d]  |  %s%s%s\r\n",	\
		(void*)addr, idx,					\
		C_BOLD, name, C_RESET				\
	);										\
}

void print_stack_trace(TaskDescriptor* active_task) {
	// fetch trace state from trap frame
	uint64_t addr0 = active_task->trap.elr_el1;
	uint64_t addr1 = active_task->trap.x[30];
	uint64_t fp = active_task->trap.x[29];

	uint64_t prev_fp = UINT64_MAX;
	const char* name;
	
    // print call top of call stack before frame ptrs
    uart_printf(SOUT, "  stack trace:\r\n");
	print_stack_row(0, addr0);
	print_stack_row(1, addr1);
	
    for (int i = 2; i < 32 && fp; i++) {
		if (fp % 16 != 0) { break; }
        if (fp < active_task->sp_lo() || fp > active_task->sp_hi()) { break; }
		if (prev_fp <= fp) { break; }

        uint64_t* frame = (uint64_t*)fp;
        uint64_t prev_fp = frame[0];  // saved x29
        uint64_t ret_addr = frame[1]; // saved x30

        if (ret_addr == 0) { break; }
		print_stack_row(i, ret_addr);

		// name = lookup_symbol(ret_addr);
        // uart_printf(SOUT, "  > from [%d] pc = %p | %s%s%s\r\n", i, (void*)ret_addr, C_BOLD, name, C_RESET);

        fp = prev_fp;
    }
}

void _vpanic(
	const char* file,
	int line,
	const char* func,
	const char* expr,
	const char* fmt,
	va_list* va
) {
	// fetch active task number
	int active_tid = -NUM_TASKS;
	TaskDescriptor* active_task = scheduler().get_active_task();
	if (active_task != nullptr) { active_tid = active_task->tid; }

	// compute time of panic reception
	Time_t panic_time = {};
	char panic_time_str[Time_t::LEN];
	
	// print assertion message
	uart_printf(SOUT, "\033[r\033[2J\033[r\033[%u;1H\r\n", 1);
	uart_printf(SOUT, "%s%s═══════════════════════════════════════════════════════════════════════════%s\r\n", C_BOLD, C_RED, C_RESET);
	uart_printf(SOUT, "%s%s═════════════════════════════ PANIC TRIGGERED ═════════════════════════════%s\r\n", C_BOLD, C_RED, C_RESET);
	uart_printf(SOUT, "%s%s═══════════════════════════════════════════════════════════════════════════%s\r\n", C_BOLD, C_RED, C_RESET);
	uart_printf(SOUT, "\r\n");
	uart_printf(SOUT, "  triggered by task %u\r\n", active_tid);
	uart_printf(SOUT, "  at time: %s\r\n", panic_time.to_cstr(panic_time_str));
	uart_printf(SOUT, "  at source location %s:%u [%s()]\r\n", file, line, func);
	uart_printf(SOUT, "  failed condition: %s%s%s\r\n", C_BOLD, expr, C_RESET);
	if (fmt[0]) {
		uart_printf(SOUT, "\r\n");
		uart_printf(SOUT, "  %shint%s:\n  %s", C_YELLOW, C_RESET, C_ITALIC);
		uart_vprintf(SOUT, fmt, *va);
		uart_printf(SOUT, "%s\n", C_RESET);
	}
    uart_printf(SOUT, "\r\n");
	print_stack_trace(active_task);
	uart_printf(SOUT, "\r\n");
	uart_printf(SOUT, "%s%s═══════════════════════════════════════════════════════════════════════════%s\r\n", C_BOLD, C_RED, C_RESET);
	uart_printf(SOUT, "\r\n\r\n");

	// NOTE: dump scheduler state too ?
	// ...
	
	// dump task state
	for (int i = 0; i < NUM_TASKS; ++i) {
		if (task_manager()[i]->state == task_state_t::FREE) { continue; }
		task_manager()[i]->dump_debug_info();
		uart_printf(SOUT, "\r\n");
	}

	// try to reboot system; halt system
	uart_printf(SOUT, "%spress enter to **reboot** ...%s", C_L_CYAN, C_RESET);
	uart_getc(SOUT);
	uart_printf(SOUT, "\033[2J");
	_reboot();
	for (;;) {}
}

void _panic(
	const char* file,
	int line,
	const char* func,
	const char* expr,
	const char* fmt,
	...
) {
	va_list va;
	va_start(va, fmt);
	_vpanic(file, line, func, expr, fmt, &va);
	va_end(va);
}


// ==================================== //
// ===== Task-wise Panic Handling ===== //
// ==================================== //

static constexpr const char* STATE_STR_NONE    = "NONE";
static constexpr const char* STATE_STR_FREE    = "FREE";
static constexpr const char* STATE_STR_ACTIVE  = "\033[91m ACTIVE  \033[0m";
static constexpr const char* STATE_STR_READY   = "\033[32m READY   \033[0m";
static constexpr const char* STATE_STR_EXITED  = "\033[3m  EXITED  \033[0m";
static constexpr const char* STATE_STR_SEND    = "\033[36m SEND    \033[0m";
static constexpr const char* STATE_STR_RECEIVE = "\033[35m RECEIVE \033[0m";
static constexpr const char* STATE_STR_REPLY   = "\033[94m REPLY   \033[0m";
static constexpr const char* STATE_STR_EVENT   = "\033[1m  EVENT   \033[0m";

#define print_tid_or_null(fmt, ptr) if (ptr) {	\
	uart_printf(SOUT, fmt);						\
	uart_printf(SOUT, "%d ", ptr->tid);			\
	uart_printf(SOUT, "(%s)\r\n", ptr->name);	\
} else {										\
	uart_printf(SOUT, fmt);						\
	uart_printf(SOUT, "\r\n");					\
}

#define print_msg_str(fmt, str, len) {			\
	uart_printf(SOUT, fmt);						\
	uart_printf(SOUT, "(%d)\r\n\t    ", len);	\
	for (int i = 0; i < len; ++i) {				\
		uart_printf(SOUT, "%x ", str[i]);		\
		if (i%16 == 15 && i < len-1) {			\
			uart_printf(SOUT, "\r\n\t    ");	\
		}										\
	}											\
	uart_printf(SOUT, "\r\n");					\
}


void TaskDescriptor::dump_debug_info() {
	// map state to its string name
	const char* state_str = "";
	switch (state) {
		case task_state_t::NONE: 	state_str = STATE_STR_NONE; break;
		case task_state_t::FREE: 	state_str = STATE_STR_FREE; break;
		case task_state_t::ACTIVE: 	state_str = STATE_STR_ACTIVE; break;
		case task_state_t::READY: 	state_str = STATE_STR_READY; break;
		case task_state_t::EXITED: 	state_str = STATE_STR_EXITED; break;
		case task_state_t::SEND: 	state_str = STATE_STR_SEND; break;
		case task_state_t::RECEIVE: state_str = STATE_STR_RECEIVE; break;
		case task_state_t::REPLY: 	state_str = STATE_STR_REPLY; break;
		case task_state_t::EVENT: 	state_str = STATE_STR_EVENT; break;
		default: return;
	}

	// log task context core
	uart_printf(SOUT, "════════════════════\r\n");
	uart_printf(SOUT, "═════ Task %c%c%d ═════\r\n", ((tid < 10) ? ' ' : '\0'), ((tid < 100) ? ' ' : '\0'),  tid);
	uart_printf(SOUT, "════════════════════\r\n");
	uart_printf(SOUT, "\r\n");
	uart_printf(SOUT, "\tname    : %s%s%s\r\n", C_BOLD, name, C_RESET);
	uart_printf(SOUT, "\r\n");
	print_tid_or_null("\tparent  : ", parent);
	uart_printf(SOUT, "\tprio    : %d\r\n", static_cast<int>(prio));
	uart_printf(SOUT, "\tstate   : %s\r\n", state_str);
	print_tid_or_null("\tnext    : ", next);
	uart_printf(SOUT, "\trefcnt  : %d\r\n", ref_count);
	uart_printf(SOUT, "\r\n");
	uart_printf(SOUT, "\tSP_HI   : %x\r\n", sp_hi());
	uart_printf(SOUT, "\tSP_EL0  : %x\r\n", trap.sp_el0);
	uart_printf(SOUT, "\tSP_LO   : %x\r\n", sp_lo());
	uart_printf(SOUT, "\tSP_USED : %x\r\n", sp_hi() - trap.sp_el0);
	uart_printf(SOUT, "\r\n");

	// log task message passing context
	uart_printf(SOUT, "\ts_queue : (%d)\r\n", sender_queue.size());
	if (sender_queue.size() > 0) {
		uart_printf(SOUT, "\t    %s<--", C_L_YELLOW);
		for (int i = 0; i < sender_queue.size(); ++i) {
			uart_printf(SOUT, " %u", sender_queue[i]);
		}
		uart_printf(SOUT, " <--%s\r\n", C_RESET);
	}

	switch (state) {
		case task_state_t::SEND:
		case task_state_t::RECEIVE:
		case task_state_t::REPLY:
			print_msg_str("\tmessage : ", msg.msg, msg.msglen);
			print_msg_str("\treply   : ", msg.rp, msg.rplen);
		default: break;
	}
}

