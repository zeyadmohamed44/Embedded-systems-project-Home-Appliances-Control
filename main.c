#include <stdint.h>
#include <intrinsics.h>
#include "tm4c123gh6pm.h"
#include "gpio.h"
#include "systick.h"

/* --------------------------------------------------------------------------
 * Onboard LaunchPad Port F Pins (Test Harness Only)
 * -------------------------------------------------------------------------- */
#define SW2_PIN                 (1U << 0)   /* PF0: Toggles Plug relay (PA3)   */
#define LED_RED_PIN             (1U << 1)   /* PF1: ON when Door is OPEN (PA4) */
#define LED_BLUE_PIN            (1U << 2)   /* PF2: Mirrors Lamp relay (PA2)   */
#define LED_GREEN_PIN           (1U << 3)   /* PF3: Mirrors Plug relay (PA3)   */
#define SW1_PIN                 (1U << 4)   /* PF4: Toggles Lamp relay (PA2)   */

#define PORTF_ALL_PINS          (SW2_PIN | LED_RED_PIN | LED_BLUE_PIN | LED_GREEN_PIN | SW1_PIN)
#define PORTF_LED_PINS          (LED_RED_PIN | LED_BLUE_PIN | LED_GREEN_PIN)
#define PORTF_SW_PINS           (SW1_PIN | SW2_PIN)
#define PORTF_UNLOCK_KEY        (0x4C4F434BU)

/* --------------------------------------------------------------------------
 * Timing Constants (ms)
 * -------------------------------------------------------------------------- */
#define BTN_DEBOUNCE_MS         30U
#define DOOR_DEBOUNCE_MS        50U
#define ONE_SECOND_MS           1000U

/* --------------------------------------------------------------------------
 * Non-Blocking Button Debounce State
 * -------------------------------------------------------------------------- */
typedef struct {
    uint8_t  stableState;
    uint8_t  lastRawState;
    uint32_t lastChangeMs;
} ButtonDebounce_t;

/* --------------------------------------------------------------------------
 * Live Debug Variables (Add to IAR Live Watch to inspect in real time)
 * -------------------------------------------------------------------------- */
volatile uint8_t     g_testLampState     = 0U;
volatile uint8_t     g_testPlugState     = 0U;
volatile DoorState_t g_testDoorState     = DOOR_CLOSED;
volatile uint32_t    g_testDoorEdgeCount = 0U;
volatile uint32_t    g_testSecondsCount  = 0U;
volatile uint32_t    g_testUptimeMs      = 0U;

/* --------------------------------------------------------------------------
 * Local Helper Prototypes
 * -------------------------------------------------------------------------- */
static void PortF_TestInit(void);
static void SysTick_StartupBlinkTest(void);
static void UpdateTestLEDs(void);
static uint8_t Button_PressedEvent(ButtonDebounce_t *btn, uint8_t rawPressed, uint32_t nowMs);

/* --------------------------------------------------------------------------
 * Main Test Loop
 * -------------------------------------------------------------------------- */
int main(void)
{
    ButtonDebounce_t sw1 = { 0U, 0U, 0U };
    ButtonDebounce_t sw2 = { 0U, 0U, 0U };

    uint32_t lastSecondMs      = 0U;
    uint32_t doorDebounceStart = 0U;
    uint8_t  doorDebounceBusy  = 0U;

    /* 1. Initialize GPIO (PA2, PA3, PA4), Port F test LEDs/buttons, and SysTick */
    GPIO_Init();
    PortF_TestInit();
    Timer_Init();

    /* 2. Enable global interrupts in IAR so SysTick_Handler starts ticking */
    __enable_interrupt();

    /* 3. Visual SysTick self-test: blinks Green LED 3 times using Timer_DelayMs()
     *    If SysTick_Handler is missing from startup_ewarm.c, execution stops here. */
    SysTick_StartupBlinkTest();

    /* 4. Enable PA4 door interrupt and sync initial states */
    GPIO_DoorInterruptInit();
    UpdateTestLEDs();

    lastSecondMs = Timer_GetMs();

    while (1) {
        uint32_t now = Timer_GetMs();
        g_testUptimeMs = now;

        /* --- Test 1: SW1 (PF4) toggles Lamp Relay (PA2) with SysTick debounce --- */
        uint8_t sw1Raw = ((GPIO_PORTF_DATA_R & SW1_PIN) == 0U) ? 1U : 0U;
        if (Button_PressedEvent(&sw1, sw1Raw, now) != 0U) {
            GPIO_SetLamp((GPIO_GetLampState() == 0U) ? 1U : 0U);
            UpdateTestLEDs();
        }

        /* --- Test 2: SW2 (PF0) toggles Plug Relay (PA3) with SysTick debounce --- */
        uint8_t sw2Raw = ((GPIO_PORTF_DATA_R & SW2_PIN) == 0U) ? 1U : 0U;
        if (Button_PressedEvent(&sw2, sw2Raw, now) != 0U) {
            GPIO_SetPlug((GPIO_GetPlugState() == 0U) ? 1U : 0U);
            UpdateTestLEDs();
        }

        /* --- Test 3: PA4 interrupt + non-blocking 50 ms SysTick door debounce --- */
        if (GPIO_IsDoorChanged() != 0U) {
            GPIO_ClearDoorChangedFlag();
            doorDebounceStart = now;
            doorDebounceBusy  = 1U;
        }

        if ((doorDebounceBusy != 0U) && ((now - doorDebounceStart) >= DOOR_DEBOUNCE_MS)) {
            DoorState_t settledDoor = GPIO_ReadDoor();
            doorDebounceBusy = 0U;

            if (settledDoor != g_testDoorState) {
                g_testDoorEdgeCount++;
                UpdateTestLEDs();
            }
        }

        /* --- Test 4: Non-blocking 1-second SysTick periodic task --- */
        if ((now - lastSecondMs) >= ONE_SECOND_MS) {
            lastSecondMs += ONE_SECOND_MS;
            g_testSecondsCount++;
        }
    }
}

/* --------------------------------------------------------------------------
 * Local Helper Implementations
 * -------------------------------------------------------------------------- */
static void PortF_TestInit(void)
{
    SYSCTL_RCGCGPIO_R |= 0x20U;
    while ((SYSCTL_PRGPIO_R & 0x20U) == 0U) {
        /* Wait for Port F ready */
    }

    GPIO_PORTF_LOCK_R  = PORTF_UNLOCK_KEY;  /* Unlock PF0 (SW2) */
    GPIO_PORTF_CR_R   |= PORTF_ALL_PINS;

    GPIO_PORTF_AMSEL_R &= ~PORTF_ALL_PINS;
    GPIO_PORTF_PCTL_R  &= ~0x000FFFFFU;
    GPIO_PORTF_AFSEL_R &= ~PORTF_ALL_PINS;

    GPIO_PORTF_DIR_R   |= PORTF_LED_PINS;   /* PF1-PF3 outputs */
    GPIO_PORTF_DIR_R   &= ~PORTF_SW_PINS;   /* PF0, PF4 inputs */
    GPIO_PORTF_PUR_R   |= PORTF_SW_PINS;    /* Internal pull-ups on SW1/SW2 */
    GPIO_PORTF_DEN_R   |= PORTF_ALL_PINS;

    GPIO_PORTF_DATA_R  &= ~PORTF_LED_PINS;
}

static void SysTick_StartupBlinkTest(void)
{
    uint8_t i;
    for (i = 0U; i < 3U; i++) {
        GPIO_PORTF_DATA_R |= LED_GREEN_PIN;
        Timer_DelayMs(250U);
        GPIO_PORTF_DATA_R &= ~LED_GREEN_PIN;
        Timer_DelayMs(250U);
    }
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

static uint8_t Button_PressedEvent(ButtonDebounce_t *btn, uint8_t rawPressed, uint32_t nowMs)
{
    if (rawPressed != btn->lastRawState) {
        btn->lastRawState = rawPressed;
        btn->lastChangeMs = nowMs;
    }

    if (((nowMs - btn->lastChangeMs) >= BTN_DEBOUNCE_MS) && (rawPressed != btn->stableState)) {
        btn->stableState = rawPressed;
        if (btn->stableState == 1U) {
            return 1U;
        }
    }

    return 0U;
}