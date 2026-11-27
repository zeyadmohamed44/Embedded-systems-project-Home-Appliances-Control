#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>

/* --------------------------------------------------------------------------
 * Hardware Configuration Macros
 * -------------------------------------------------------------------------- */
/* Set to 1 for active-LOW 5V relay modules (most SRD-05VDC-SL-C boards).
 * Set to 0 if your relay module turns ON when IN is driven HIGH. */
#define RELAY_ACTIVE_LOW        1U

/* Set to 1 for a standard Normally-Open (NO) magnetic reed switch wired
 * between PA4 and GND: magnet near (door closed) pulls PA4 LOW (0),
 * magnet away (door open) lets the internal pull-up pull PA4 HIGH (1).
 * Set to 0 if using a Normally-Closed (NC) switch. */
#define DOOR_CLOSED_WHEN_LOW    1U

/* Pin bitmasks on GPIO Port A */
#define LAMP_RELAY_PIN          (1U << 2)   /* PA2: Lamp relay IN  */
#define PLUG_RELAY_PIN          (1U << 3)   /* PA3: Plug relay IN  */
#define DOOR_SWITCH_PIN         (1U << 4)   /* PA4: Door switch    */

/* Logical states */
typedef enum {
    DOOR_CLOSED = 0U,
    DOOR_OPEN   = 1U
} DoorState_t;

/* --------------------------------------------------------------------------
 * Public Function Prototypes
 * -------------------------------------------------------------------------- */

/**
 * @brief Initializes Port A pins: PA2 & PA3 as digital outputs (relays OFF),
 *        and PA4 as a digital input with internal weak pull-up enabled.
 */
void GPIO_Init(void);

/**
 * @brief Turns the lamp relay ON (1) or OFF (0).
 */
void GPIO_SetLamp(uint8_t on);

/**
 * @brief Returns current lamp relay state: 1 = ON, 0 = OFF.
 */
uint8_t GPIO_GetLampState(void);

/**
 * @brief Turns the power plug relay ON (1) or OFF (0).
 */
void GPIO_SetPlug(uint8_t on);

/**
 * @brief Returns current plug relay state: 1 = ON, 0 = OFF.
 */
uint8_t GPIO_GetPlugState(void);

/**
 * @brief Reads the current magnetic door switch state (DOOR_OPEN or DOOR_CLOSED).
 */
DoorState_t GPIO_ReadDoor(void);

/**
 * @brief Optional: Enables both-edge interrupts on PA4 (GPIO Port A, IRQ 0)
 *        to flag door state transitions automatically.
 */
void GPIO_DoorInterruptInit(void);

/**
 * @brief Returns 1 if a PA4 edge interrupt occurred since last clear, else 0.
 */
uint8_t GPIO_IsDoorChanged(void);

/**
 * @brief Clears the software door-change flag set by GPIOA_Handler.
 */
void GPIO_ClearDoorChangedFlag(void);

#endif /* GPIO_H */