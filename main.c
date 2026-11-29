#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "gpio.h"

/* --------------------------------------------------------------------------
 * Onboard LaunchPad Port F Pins (Test Harness Only)
 * -------------------------------------------------------------------------- */
#define SW2_PIN             (1U << 0)   /* PF0: Toggles Plug relay (PA3)     */
#define LED_RED_PIN         (1U << 1)   /* PF1: ON when Door is OPEN (PA4)   */
#define LED_BLUE_PIN        (1U << 2)   /* PF2: Mirrors Lamp relay (PA2)     */
#define LED_GREEN_PIN       (1U << 3)   /* PF3: Mirrors Plug relay (PA3)     */
#define SW1_PIN             (1U << 4)   /* PF4: Toggles Lamp relay (PA2)     */

#define PORTF_ALL_PINS      (SW2_PIN | LED_RED_PIN | LED_BLUE_PIN | LED_GREEN_PIN | SW1_PIN)
#define PORTF_LED_PINS      (LED_RED_PIN | LED_BLUE_PIN | LED_GREEN_PIN)
#define PORTF_SW_PINS       (SW1_PIN | SW2_PIN)
#define PORTF_UNLOCK_KEY    (0x4C4F434BU)

#include <intrinsics.h>

/* --------------------------------------------------------------------------
 * Live Debug Variables (Add to Keil/CCS Watch Window to inspect states)
 * -------------------------------------------------------------------------- */
volatile uint8_t     g_testLampState     = 0U;
volatile uint8_t     g_testPlugState     = 0U;
volatile DoorState_t g_testDoorState     = DOOR_CLOSED;
volatile uint32_t    g_testDoorEdgeCount = 0U;

/* --------------------------------------------------------------------------
 * Local Helper Prototypes
 * -------------------------------------------------------------------------- */
static void PortF_TestInit(void);
static void UpdateTestLEDs(void);
static void DelayMs(uint32_t ms);
static void EnableGlobalInterrupts(void);

/* --------------------------------------------------------------------------
 * Main Test Loop
 * -------------------------------------------------------------------------- */
int main(void)
{
    uint8_t sw1Prev = 0U;
    uint8_t sw2Prev = 0U;

    /* 1. Initialize the GPIO driver under test (PA2, PA3, PA4) */
    GPIO_Init();
    GPIO_DoorInterruptInit();

    /* 2. Initialize LaunchPad Port F buttons and RGB LED for visual feedback */
    PortF_TestInit();

    /* 3. Enable CPU interrupts so GPIOA_Handler fires on PA4 edges */
    EnableGlobalInterrupts();

    /* 4. Sync LEDs and watch variables with initial hardware states */
    UpdateTestLEDs();

    while (1) {
        /* --- Test 1: SW1 (PF4) toggles Lamp Relay on PA2 --- */
        uint8_t sw1Now = ((GPIO_PORTF_DATA_R & SW1_PIN) == 0U) ? 1U : 0U;
        if (sw1Now != sw1Prev) {
            DelayMs(30U);   /* Debounce pushbutton */
            sw1Now = ((GPIO_PORTF_DATA_R & SW1_PIN) == 0U) ? 1U : 0U;
            if ((sw1Now == 1U) && (sw1Prev == 0U)) {
                uint8_t nextLamp = (GPIO_GetLampState() == 0U) ? 1U : 0U;
                GPIO_SetLamp(nextLamp);
                UpdateTestLEDs();
            }
            sw1Prev = sw1Now;
        }

        /* --- Test 2: SW2 (PF0) toggles Plug Relay on PA3 --- */
        uint8_t sw2Now = ((GPIO_PORTF_DATA_R & SW2_PIN) == 0U) ? 1U : 0U;
        if (sw2Now != sw2Prev) {
            DelayMs(30U);   /* Debounce pushbutton */
            sw2Now = ((GPIO_PORTF_DATA_R & SW2_PIN) == 0U) ? 1U : 0U;
            if ((sw2Now == 1U) && (sw2Prev == 0U)) {
                uint8_t nextPlug = (GPIO_GetPlugState() == 0U) ? 1U : 0U;
                GPIO_SetPlug(nextPlug);
                UpdateTestLEDs();
            }
            sw2Prev = sw2Now;
        }

        /* --- Test 3: PA4 interrupt + debounce updates Door State --- */
        if (GPIO_IsDoorChanged() != 0U) {
            GPIO_ClearDoorChangedFlag();
            DelayMs(50U);   /* Debounce magnetic reed switch / jumper wire */
            g_testDoorEdgeCount++;
            UpdateTestLEDs();
        }
    }
}

/* --------------------------------------------------------------------------
 * Local Helper Implementations
 * -------------------------------------------------------------------------- */
static void PortF_TestInit(void)
{
    SYSCTL_RCGCGPIO_R |= 0x20U;             /* Enable clock to Port F */
    while ((SYSCTL_PRGPIO_R & 0x20U) == 0U) {
        /* Wait for Port F ready */
    }

    GPIO_PORTF_LOCK_R  = PORTF_UNLOCK_KEY;  /* Unlock PF0 (SW2) */
    GPIO_PORTF_CR_R   |= PORTF_ALL_PINS;

    GPIO_PORTF_AMSEL_R &= ~PORTF_ALL_PINS;
    GPIO_PORTF_PCTL_R  &= ~0x000FFFFFU;
    GPIO_PORTF_AFSEL_R &= ~PORTF_ALL_PINS;

    GPIO_PORTF_DIR_R   |= PORTF_LED_PINS;   /* PF1-PF3 outputs (RGB LED) */
    GPIO_PORTF_DIR_R   &= ~PORTF_SW_PINS;   /* PF0, PF4 inputs (SW2, SW1) */
    GPIO_PORTF_PUR_R   |= PORTF_SW_PINS;    /* Internal pull-ups for switches */
    GPIO_PORTF_DEN_R   |= PORTF_ALL_PINS;

    GPIO_PORTF_DATA_R  &= ~PORTF_LED_PINS;  /* Start with all LEDs OFF */
}

static void UpdateTestLEDs(void)
{
    uint32_t ledMask = 0U;

    g_testLampState = GPIO_GetLampState();
    g_testPlugState = GPIO_GetPlugState();
    g_testDoorState = GPIO_ReadDoor();

    if (g_testDoorState == DOOR_OPEN) {
        ledMask |= LED_RED_PIN;
    }
    if (g_testLampState != 0U) {
        ledMask |= LED_BLUE_PIN;
    }
    if (g_testPlugState != 0U) {
        ledMask |= LED_GREEN_PIN;
    }

    GPIO_PORTF_DATA_R = (GPIO_PORTF_DATA_R & ~PORTF_LED_PINS) | ledMask;
}

/* Approximate millisecond delay assuming default 16 MHz PIOSC clock */
static void DelayMs(uint32_t ms)
{
    volatile uint32_t i;
    while (ms-- > 0U) {
        for (i = 0U; i < 3180U; i++) {
            /* Busy wait */
        }
    }
}

static void EnableGlobalInterrupts(void)
{
#if defined(__ICCARM__)
    __enable_interrupt();
#elif defined(__CC_ARM)
    __enable_irq();
#elif defined(__TI_ARM__)
    _enable_interrupts();
#else
    __asm volatile ("cpsie i" : : : "memory");
#endif
}