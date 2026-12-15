/**
 * io_hal.h - 4x4 matrix keypad driver + RGB LED helpers
 *
 * Wiring: keypad pins 1-4 = ROWS (ESP32 outputs), pins 5-8 = COLUMNS (ESP32
 * inputs with internal pull-ups). All pins are 3.3 V GPIOs - no level shifter.
 * 
 *
 *   Row 1..4 -> GPIO 5, 6, 7, 15
 *   Col 1..4 -> GPIO 11, 12, 13, 14
 */
#ifndef IO_HAL_H
#define IO_HAL_H

#include "driver/gpio.h"
#include "esp_err.h"

#define KEYPAD_ROW_GPIOS  { 5, 6, 7, 15 }
#define KEYPAD_COL_GPIOS  { 11, 12, 13, 14 }


#define KEYPAD_NO_KEY     0

/* ---- RGB LED ----
 * One 220 ohm resistor in series with EACH color leg.
 * Order R=16, G=17, B=10 and COMMON CATHODE (common -> GND, HIGH = ON).
 */
#define RGB_R_GPIO        16
#define RGB_G_GPIO        17
#define RGB_B_GPIO        10
#define RGB_COMMON_ANODE  0

esp_err_t keypad_init(void);

esp_err_t rgb_init(void);
void rgb_blue(void);    /* Idle / Ready   */
void rgb_green(void);   /* Access Granted */
void rgb_red(void);     /* Access Denied  */
void rgb_off(void);

/**
 * Non-blocking, debounced. Call every ~10-20 ms.
 * Returns the key character ('0'-'9','A'-'D','*','#') exactly ONCE per press,
 * or KEYPAD_NO_KEY (0) when nothing new happened.
 */
char keypad_get_key(void);

#endif /* IO_HAL_H */
