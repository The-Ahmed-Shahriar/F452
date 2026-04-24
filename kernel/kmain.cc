#include <stdint.h>
#include <string.h>

#include "core/kernel.h"
#include "system/devices/mcp2515.h"
#include "system/devices/uart.h"
#include "system/drivers/gic.h"
#include "system/drivers/rpi.h"
#include "system/drivers/spi.h"


// ========================== //
// ===== Resource Setup ===== //
// ========================== //

extern char __bss_start, __bss_end;  // in linker.ld
typedef void (*funcvoid0_t)();
extern funcvoid0_t __init_array_start, __init_array_end;  // defined in linker.ld

#ifdef __cplusplus
extern "C" {
	void setup_mmu();
	void init_exceptions();
}
#endif


// ======================= //
// ===== Set Caching ===== //
// ======================= //

void setup_caches() {
	static const uint64_t I_BIT = (1 << 12);
	static const uint64_t C_BIT = (1 << 2);
	
	#if defined(PERF_NOCACHE)
	bool icache = false, dcache = false;
	#elif defined(PERF_DCACHE)
	bool icache = false, dcache = true;
	#elif defined(PERF_ICACHE)
	bool icache = true, dcache = false;
	#else
	bool icache = true, dcache = true;
	#endif

	uint64_t sctlr_el1;
	asm volatile("mrs %0, sctlr_el1" : "=r"(sctlr_el1));
	if (icache) { sctlr_el1 |= I_BIT; }
	else        { sctlr_el1 &= ~I_BIT; }
	if (dcache) { sctlr_el1 |= C_BIT; }
	else        { sctlr_el1 &= ~C_BIT; }
	asm volatile("msr sctlr_el1, %0" :: "r"(sctlr_el1));
	asm volatile("isb");
	asm volatile("dsb sy");
}


// ========================= //
// ===== Kernal Driver ===== //
// ========================= //

#ifdef __cplusplus
extern "C"
#endif
int kmain() {
#if defined(MMU)
    setup_mmu();
#endif
	setup_caches();
	
    // Populate bss and c++ ctor sections
    (void)memset(&__bss_start, 0, &__bss_end - &__bss_start);
    for (funcvoid0_t* ctr = &__init_array_start; ctr < &__init_array_end; ctr += 1) {
        (*ctr)();
    }

	// Initialize kernel resources
    init_exceptions();
	gpio_init();
	uart_config_and_enable(SOUT);
	uart_config_and_enable(SERR);
    gic_init();
	spi_init();
	mcp2515_init();
	// gpio_init_interrupt();
	
	// Bootstrap into first task automatically
	kernel_run();
    uart_puts(SERR, "\033[31mERROR: EXECUTION SHOULD NOT REACH HERE IN THIS VERSION!\033[0m\r\n");
    uart_puts(SERR, "\033[31m       SHOULD RETURN TO BOOT AFTER THIS MESSAGE THEN :O\033[0m\r\n");
	return 0;	// return to boot
}
