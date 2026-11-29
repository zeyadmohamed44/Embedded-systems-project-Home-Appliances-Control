#include "systick.h"
#include "tm4c123gh6pm.h"

#define SYSTICK_RELOAD_1MS      ((SYSTEM_CLOCK_HZ / 1000U) - 1U)

/* NVIC_ST_CTRL_R control bits */
#define SYSTICK_CTRL_ENABLE     (1U << 0)   /* Start counter              */
#define SYSTICK_CTRL_INTEN      (1U << 1)   /* Enable SysTick interrupt   */
#define SYSTICK_CTRL_CLK_SRC    (1U << 2)   /* Use system clock (16 MHz)  */

static volatile uint32_t g_msTicks = 0U;

void Timer_Init(void)
{
    /* 1. Disable SysTick during setup */
    NVIC_ST_CTRL_R = 0U;

    /* 2. Set reload value for 1 ms period (16,000 - 1 = 15,999 at 16 MHz) */
    NVIC_ST_RELOAD_R = SYSTICK_RELOAD_1MS;

    /* 3. Write any value to clear the current counter and COUNT flag */
    NVIC_ST_CURRENT_R = 0U;

    /* 4. Set SysTick interrupt priority to 2 (bits 31:29 of NVIC_SYS_PRI3_R) */
    NVIC_SYS_PRI3_R = (NVIC_SYS_PRI3_R & ~0xE0000000U) | (2U << 29);

    /* 5. Enable SysTick with system clock and interrupts */
    NVIC_ST_CTRL_R = SYSTICK_CTRL_CLK_SRC | SYSTICK_CTRL_INTEN | SYSTICK_CTRL_ENABLE;
}

uint32_t Timer_GetMs(void)
{
    /* Single 32-bit aligned read is atomic on ARM Cortex-M4 */
    return g_msTicks;
}

void Timer_DelayMs(uint32_t ms)
{
    uint32_t start = Timer_GetMs();
    while ((Timer_GetMs() - start) < ms) {
        /* Wait until ms ticks have elapsed */
    }
}

/* SysTick ISR: fires every 1 ms (no manual flag clearing needed on SysTick) */
void SysTick_Handler(void)
{
    g_msTicks++;
}