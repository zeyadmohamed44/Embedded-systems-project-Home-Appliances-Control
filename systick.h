#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

/* Default TM4C123GH6PM clock after reset (16 MHz PIOSC).
 * Update this macro if you later configure the PLL (e.g., 80000000U for 80 MHz). */
#define SYSTEM_CLOCK_HZ         16000000U

/**
 * @brief Configures SysTick to generate an interrupt every 1 ms.
 *        Requires global interrupts (__enable_interrupt()) to increment ticks.
 */
void Timer_Init(void);

/**
 * @brief Returns elapsed time in milliseconds since Timer_Init() was called.
 *        Safe for unsigned wrap-around comparisons: (now - start) >= period.
 */
uint32_t Timer_GetMs(void);

/**
 * @brief Accurate blocking delay in milliseconds (useful for startup/bench tests).
 *        Do NOT call before __enable_interrupt(), and avoid inside the main loop.
 */
void Timer_DelayMs(uint32_t ms);

#endif /* SYSTICK_H */