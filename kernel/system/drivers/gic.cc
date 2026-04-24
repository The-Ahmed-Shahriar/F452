#include "config.h"
#include "gic.h"
#include "rpi.h"


// GIC register bases and access
static char* const GIC_BASE = (char*)(MMIO_BASE + 0x1840000);
static char* const GICD_BASE = (char*)(GIC_BASE + 0x1000);
static char* const GICC_BASE = (char*)(GIC_BASE + 0x2000);
#define GICD_REG(offset) (*(volatile uint32_t*)(GICD_BASE + offset))
#define GICC_REG(offset) (*(volatile uint32_t*)(GICC_BASE + offset))

// GIC control registers
static const uintptr_t GICD_CTLR = 0x000;
static const uintptr_t GICC_CTLR = 0x000;
static const uintptr_t GICC_PMR = 0x004;

// GICD registers with appropriate offsets
#define GICD_ISENABLER(n) GICD_REG(0x100 + 4*(n/32))
#define GICD_ICENABLER(n) GICD_REG(0x180 + 4*(n/32))
#define GICD_ITARGETSR(n) GICD_REG(0x800 + 4*(n/4))
// GICD bit fields
#define GICD_ENABLE_BIT(n) (uint32_t)(1 << (n%32))
#define GICD_TARGET_BIT_CPU0(n) (uint32_t)(1 << (8*(n%4)))

// GICC register offsets
static const uintptr_t GICC_IAR  = 0x000C;	// Interrupt Acknowledgement Register (RO)
static const uintptr_t GICC_EOIR = 0x0010;	// End of Interrupt Register (WO)
// GICC bit fields (for our intents and purposes, don't need - directly write interrupt ID)
static const uint32_t GICC_CPUID = 0x1C00;
static const uint32_t GICC_INTID = 0x03FF;


void gic_init() {
	event_t interrupt[] = {event_t::TIMER_C1, event_t::TIMER_C3, event_t::UART, event_t::CAN};

	// disable control bits for config
	GICD_REG(GICD_CTLR) = 0;
	GICC_REG(GICC_CTLR) = 0;

	// only setup required interrupts
	for (int i = 0; i < NUM_EVENTS; ++i) {
		volatile uint8_t id = interrupt[i];
		// set itargetsr for core 0
		GICD_ITARGETSR(id) |= GICD_TARGET_BIT_CPU0(id);
		// enable each bit
		GICD_ISENABLER(id) |= GICD_ENABLE_BIT(id);
	}

	// enable control bits again
	GICD_REG(GICD_CTLR) = 1;
	GICC_REG(GICC_CTLR) = 1;
	GICC_REG(GICC_PMR) = 0xFF;
}

uint32_t gic_read_interrupt_id() {
	return GICC_REG(GICC_IAR);
}

void gic_write_interrupt_id(uint32_t id) {
	// adding barriers because uart interface was causing ordering issues apparently
	GICC_REG(GICC_EOIR) = id;
	asm volatile("dsb sy" ::: "memory");
	asm volatile("isb");
}