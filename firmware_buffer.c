/**
 * @file    blinky_baremetal.c
 * @brief   Bare-metal ARM Cortex-R/M GPIO Toggle Demo (Zero-OS / Freestanding)
 * @details Directly configures memory-mapped peripheral registers (MMIO)
 *          without vendor HALs or standard C runtime libraries (-nostdlib).
 */

#include <stdint.h>

/* ============================================================================
 * 1. MEMORY-MAPPED I/O (MMIO) PERIPHERAL DEFINITIONS
 *    Matches GPIOA Base Address (0x40020000) in the SFR Silicon Register Map
 * ============================================================================
 */
#define GPIOA_BASE_ADDR (0x40020000UL)

/* GPIO Port Mode Register (Offset: 0x00) - Controls pin direction
 * (Input/Output) */
#define GPIOA_MODER (*(volatile uint32_t *)(GPIOA_BASE_ADDR + 0x00UL))

/* GPIO Port Output Data Register (Offset: 0x14) - Drives logic HIGH/LOW on pins
 */
#define GPIOA_ODR (*(volatile uint32_t *)(GPIOA_BASE_ADDR + 0x14UL))

/* Bitfield Macros for Pin PA5 (On-board Status LED) */
#define LED_PIN (5U)
#define MODER_OUTPUT_BIT                                                       \
	(1U << (LED_PIN * 2U))	     /* Set bits [11:10] to 01 (Output) */
#define ODR_LED_MASK (1U << LED_PIN) /* Bit 5 controls PA5 output state */

/* ============================================================================
 * 2. BARE-METAL ENTRY POINT (RESET HANDLER)
 *    Invoked directly by the hardware vector table on power-on or system reset
 * ============================================================================
 */
void Reset_Handler(void)
{
	/* Step 1: Configure Pin PA5 as a General-Purpose Digital Output */
	GPIOA_MODER |= MODER_OUTPUT_BIT;

	/* Step 2: Super-loop (Infinite firmware execution cycle) */
	while (1) {
		/* Toggle Pin PA5 state (HIGH <-> LOW) using bitwise XOR */
		GPIOA_ODR ^= ODR_LED_MASK;

		/* Blocking software delay loop.
		 * 'volatile' prevents the compiler (-O2/-O3) from optimizing
		 * away an empty loop that has no visible side effects. */
		for (volatile uint32_t delay = 0; delay < 10000U; delay++) {
			/* Busy-wait cycle */
		}
	}
}