#include "gpio.h"
#include "tm4c123gh6pm.h"

#define PORTA_USED_PINS         (LAMP_RELAY_PIN | PLUG_RELAY_PIN | DOOR_SWITCH_PIN)
#define PORTA_PCTL_CLEAR_MASK   (0x000FFF00U)   /* Clears PCTL nibbles for PA2, PA3, PA4 */

static volatile uint8_t g_doorChangedFlag = 0U;

void GPIO_Init(void)
{
    /* 1. Enable clock to GPIO Port A and wait until peripheral is ready */
    SYSCTL_RCGCGPIO_R |= 0x01U;
    while ((SYSCTL_PRGPIO_R & 0x01U) == 0U) {
        /* Wait for Port A clock stabilization */
    }

    /* 2. Disable analog function and alternate functions on PA2, PA3, PA4 */
    GPIO_PORTA_AMSEL_R &= ~PORTA_USED_PINS;
    GPIO_PORTA_PCTL_R  &= ~PORTA_PCTL_CLEAR_MASK;
    GPIO_PORTA_AFSEL_R &= ~PORTA_USED_PINS;

    /* 3. Pre-load relay outputs to OFF before enabling output drivers
     *    to prevent a brief relay click/glitch on power-up */
#if RELAY_ACTIVE_LOW
    GPIO_PORTA_DATA_R |= (LAMP_RELAY_PIN | PLUG_RELAY_PIN);
#else
    GPIO_PORTA_DATA_R &= ~(LAMP_RELAY_PIN | PLUG_RELAY_PIN);
#endif

    /* 4. Configure directions: PA2 & PA3 as outputs, PA4 as input */
    GPIO_PORTA_DIR_R |= (LAMP_RELAY_PIN | PLUG_RELAY_PIN);
    GPIO_PORTA_DIR_R &= ~DOOR_SWITCH_PIN;

    /* 5. Enable internal weak pull-up resistor on PA4 (door switch to GND) */
    GPIO_PORTA_PUR_R |= DOOR_SWITCH_PIN;

    /* 6. Enable digital functionality on PA2, PA3, PA4 */
    GPIO_PORTA_DEN_R |= PORTA_USED_PINS;
}

void GPIO_SetLamp(uint8_t on)
{
#if RELAY_ACTIVE_LOW
    if (on != 0U) {
        GPIO_PORTA_DATA_R &= ~LAMP_RELAY_PIN;   /* Active LOW -> ON  */
    } else {
        GPIO_PORTA_DATA_R |= LAMP_RELAY_PIN;    /* Inactive HIGH -> OFF */
    }
#else
    if (on != 0U) {
        GPIO_PORTA_DATA_R |= LAMP_RELAY_PIN;    /* Active HIGH -> ON */
    } else {
        GPIO_PORTA_DATA_R &= ~LAMP_RELAY_PIN;   /* Inactive LOW -> OFF */
    }
#endif
}

uint8_t GPIO_GetLampState(void)
{
#if RELAY_ACTIVE_LOW
    return ((GPIO_PORTA_DATA_R & LAMP_RELAY_PIN) == 0U) ? 1U : 0U;
#else
    return ((GPIO_PORTA_DATA_R & LAMP_RELAY_PIN) != 0U) ? 1U : 0U;
#endif
}

void GPIO_SetPlug(uint8_t on)
{
#if RELAY_ACTIVE_LOW
    if (on != 0U) {
        GPIO_PORTA_DATA_R &= ~PLUG_RELAY_PIN;   /* Active LOW -> ON  */
    } else {
        GPIO_PORTA_DATA_R |= PLUG_RELAY_PIN;    /* Inactive HIGH -> OFF */
    }
#else
    if (on != 0U) {
        GPIO_PORTA_DATA_R |= PLUG_RELAY_PIN;    /* Active HIGH -> ON */
    } else {
        GPIO_PORTA_DATA_R &= ~PLUG_RELAY_PIN;   /* Inactive LOW -> OFF */
    }
#endif
}

uint8_t GPIO_GetPlugState(void)
{
#if RELAY_ACTIVE_LOW
    return ((GPIO_PORTA_DATA_R & PLUG_RELAY_PIN) == 0U) ? 1U : 0U;
#else
    return ((GPIO_PORTA_DATA_R & PLUG_RELAY_PIN) != 0U) ? 1U : 0U;
#endif
}

DoorState_t GPIO_ReadDoor(void)
{
    uint8_t pinHigh = ((GPIO_PORTA_DATA_R & DOOR_SWITCH_PIN) != 0U) ? 1U : 0U;

#if DOOR_CLOSED_WHEN_LOW
    return (pinHigh != 0U) ? DOOR_OPEN : DOOR_CLOSED;
#else
    return (pinHigh != 0U) ? DOOR_CLOSED : DOOR_OPEN;
#endif
}

void GPIO_DoorInterruptInit(void)
{
    /* Mask PA4 interrupt during configuration */
    GPIO_PORTA_IM_R  &= ~DOOR_SWITCH_PIN;

    /* Configure PA4 as edge-sensitive on BOTH rising and falling edges */
    GPIO_PORTA_IS_R  &= ~DOOR_SWITCH_PIN;
    GPIO_PORTA_IBE_R |= DOOR_SWITCH_PIN;

    /* Clear any stale interrupt flag before unmasking */
    GPIO_PORTA_ICR_R  = DOOR_SWITCH_PIN;
    GPIO_PORTA_IM_R  |= DOOR_SWITCH_PIN;

    /* Set NVIC priority 3 for IRQ 0 (GPIO Port A: bits 7:5 of NVIC_PRI0_R) */
    NVIC_PRI0_R = (NVIC_PRI0_R & ~0x000000E0U) | (3U << 5);

    /* Enable IRQ 0 in NVIC */
    NVIC_EN0_R |= (1U << 0);
}

uint8_t GPIO_IsDoorChanged(void)
{
    return g_doorChangedFlag;
}

void GPIO_ClearDoorChangedFlag(void)
{
    g_doorChangedFlag = 0U;
}

/* GPIO Port A ISR - matches default Keil uVision startup_TM4C123.s vector name.
 * If using Code Composer Studio, register GPIOA_Handler in tm4c123gh6pm_startup_ccs.c
 * at the GPIO Port A entry (IRQ 0). */
void GPIOA_Handler(void)
{
    if ((GPIO_PORTA_MIS_R & DOOR_SWITCH_PIN) != 0U) {
        GPIO_PORTA_ICR_R = DOOR_SWITCH_PIN;     /* Clear interrupt flag */
        g_doorChangedFlag = 1U;
    }
}