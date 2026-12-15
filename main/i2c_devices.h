/**
 * i2c_devices.h - Shared I2C bus + LCD1602 (PCF8574 backpack) + MPU-6050 probe
 *
 * Wiring (see Figure 1 of the assessment):
 *   ESP32-S3 GPIO 38 = SDA, GPIO 37 = SCL  (3.3 V side)
 *   2N7000 level shifter: S -> 3.3 V bus, G -> +3.3 V, D -> 5 V bus
 *   LCD1602 backpack: VCC -> +5 V, GND -> common GND, SDA/SCL on the 5 V side
 *   MPU-6050 (0x68): VCC -> +3.3 V, AD0 -> GND, SDA/SCL on the 3.3 V side
 */
#ifndef I2C_DEVICES_H
#define I2C_DEVICES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#define I2C_SDA_GPIO      38
#define I2C_SCL_GPIO      37
#define I2C_FREQ_HZ       100000   /* 100 kHz: safest through the 2N7000 shifter */

#define LCD_ADDR_A        0x27     /* PCF8574  (A0-A2 open)   */
#define LCD_ADDR_B        0x3F     /* PCF8574A (A0-A2 open)   */
#define MPU6050_ADDR      0x68     /* AD0 -> GND              */

#define LCD_COLS          16
#define LCD_ROWS          2

/* ---- Shared bus ---- */
esp_err_t i2c_bus_init(void);
/** Probe 0x08..0x77. Returns number of devices found; fills found[] (up to max). */
int       i2c_bus_scan(uint8_t *found, size_t max); //function not used in main
bool      i2c_bus_device_present(uint8_t addr);

/* ---- LCD1602 ---- */
/** Auto-detects 0x27 / 0x3F, then runs the HD44780 4-bit init sequence. */
esp_err_t lcd_init(void);
uint8_t   lcd_address(void);
esp_err_t lcd_clear(void);
esp_err_t lcd_set_cursor(uint8_t col, uint8_t row);
esp_err_t lcd_print(const char *str);
esp_err_t lcd_write_char(char c);
esp_err_t lcd_backlight(bool on);

/* ---- MPU-6050 ---- */
typedef struct {
    float ax, ay, az;     /* acceleration, g      (+/-2 g range)    */
    float gx, gy, gz;     /* angular rate, deg/s  (+/-250 dps range) */
    float temp_c;         /* die temperature, degC                  */
} mpu6050_data_t;

esp_err_t mpu6050_read_whoami(uint8_t *id);   /* expect 0x68 */
esp_err_t mpu6050_wake(void);                 /* clear SLEEP bit (device boots asleep) */
esp_err_t mpu6050_read(mpu6050_data_t *out);  /* one 14-byte burst read, converted to units */

#endif 
