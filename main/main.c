/**
 * main.c - 4-digit keypad authentication (LCD behaviour per Section 4)
 *
 *   Idle      : "Enter Key Code:" / one '*' per digit typed
 *   Correct   : "Access Granted!" -> Accel (3 s) -> Gyro (3 s) -> Temp (3 s) -> Idle
 *   Wrong     : "Access Denied!" (2 s) -> Idle
 *   '*' key   : "Cleared!" (1 s) -> Idle
 *   No input  : stays on prompt; serial prints "System running..." once a second
 * RGB LED: Blue = idle/ready | Green = granted (5 s) | Red = denied (2 s)
 */
#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2c_devices.h"
#include "io_hal.h"

static const char *TAG = "auth";

#define CORRECT_PIN        "8008"      /* <-- change to your PIN */
#define PIN_LEN            4
#define GRANTED_MSG_MS     2000
#define DENIED_MSG_MS      2000
#define CLEARED_MSG_MS     1000
#define SENSOR_SCREEN_MS   3000        /* each of Accel / Gyro / Temp */
#define SENSOR_REFRESH_MS  500

static char s_pin[PIN_LEN + 1];
static int  s_len;

/* ---- LCD helpers ---- */
/* Write a full 16-char row (pads with spaces so old text never lingers). */
static void lcd_line(uint8_t row, const char *text)
{
    char buf[LCD_COLS + 1];
    snprintf(buf, sizeof buf, "%-16.16s", text);
    lcd_set_cursor(0, row);
    lcd_print(buf);
}

static void show_idle(void)
{
    s_len = 0;
    s_pin[0] = '\0';
    rgb_blue();                                    /* Idle / Ready */
    lcd_clear();
    lcd_line(0, "Enter Key Code:");
    lcd_line(1, "");
}

static void show_message(const char *msg, uint32_t ms)
{
    lcd_clear();
    lcd_line(0, msg);
    vTaskDelay(pdMS_TO_TICKS(ms));
}

static void print_wiring_help(void)
{
    ESP_LOGW(TAG, "LCD not responding. Check: common GND, LCD VCC on 5 V, 2N7000 S-G-D");
    ESP_LOGW(TAG, "orientation, SDA=GPIO38 / SCL=GPIO37, 10k pull-ups (3.3 V and 5 V sides),");
    ESP_LOGW(TAG, "and the contrast pot on the LCD backpack.");
}

/* ---- Sensor display: 3 screens x 3 s, refreshed live on LCD + serial ---- */
typedef enum { SCREEN_ACCEL, SCREEN_GYRO, SCREEN_TEMP } screen_t;

static void show_sensor_screen(screen_t which)
{
    lcd_clear();
    switch (which) {
    case SCREEN_ACCEL: lcd_line(0, "Accel X Y Z (g)"); break;
    case SCREEN_GYRO:  lcd_line(0, "Gyro X Y Z dps");  break;
    case SCREEN_TEMP:  lcd_line(0, "Temp (C):");       break;
    }

    for (int t = 0; t < SENSOR_SCREEN_MS; t += SENSOR_REFRESH_MS) {
        mpu6050_data_t d;
        char row[24];
        if (mpu6050_read(&d) != ESP_OK) {
            lcd_line(1, "MPU read error");
            printf("MPU-6050 read error\n");
        } else {
            switch (which) {
            case SCREEN_ACCEL:
                snprintf(row, sizeof row, "%+.1f %+.1f %+.1f", d.ax, d.ay, d.az);
                printf("Accel (g):   X=%+.2f Y=%+.2f Z=%+.2f\n", d.ax, d.ay, d.az);
                break;
            case SCREEN_GYRO:
                snprintf(row, sizeof row, "%+4d %+4d %+4d", (int)d.gx, (int)d.gy, (int)d.gz);
                printf("Gyro (dps):  X=%+.1f Y=%+.1f Z=%+.1f\n", d.gx, d.gy, d.gz);
                break;
            default:
                snprintf(row, sizeof row, "%.1f C", d.temp_c);
                printf("Temp (C):    %.1f\n", d.temp_c);
                break;
            }
            lcd_line(1, row);
        }
        vTaskDelay(pdMS_TO_TICKS(SENSOR_REFRESH_MS));
    }
}

static void access_granted(void)
{
    printf("Access Granted\n");
    rgb_green();                                   /* green for 5 s total: 2 s message + 3 s Accel */
    show_message("Access Granted!", GRANTED_MSG_MS);
    show_sensor_screen(SCREEN_ACCEL);
    rgb_blue();                                    /* back to ready for Gyro / Temp */
    show_sensor_screen(SCREEN_GYRO);
    show_sensor_screen(SCREEN_TEMP);
}

static void access_denied(void)
{
    printf("Access Denied\n");
    rgb_red();
    show_message("Access Denied!", DENIED_MSG_MS);
}

/* ---- main ---- */
void app_main(void)
{
    if (i2c_bus_init() != ESP_OK) { ESP_LOGE(TAG, "I2C bus init failed"); return; }
    if (keypad_init() != ESP_OK)  { ESP_LOGE(TAG, "Keypad GPIO init failed"); return; }
    if (rgb_init() != ESP_OK)     { ESP_LOGE(TAG, "RGB GPIO init failed"); return; }

    while (lcd_init() != ESP_OK) {                 /* retry so a wire can be fixed live */
        print_wiring_help();
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    if (mpu6050_wake() != ESP_OK) ESP_LOGW(TAG, "MPU-6050 (0x68) not responding");

    show_idle();
    int ticks = 0;

    while (1) {
        char k = keypad_get_key();

        if (k >= '0' && k <= '9' && s_len < PIN_LEN) {
            s_pin[s_len] = k;
            s_pin[++s_len] = '\0';
            lcd_set_cursor(s_len - 1, 1);
            lcd_write_char('*');                   /* mask the digit */
            printf("Digit %d of %d entered\n", s_len, PIN_LEN);

            if (s_len == PIN_LEN) {
                vTaskDelay(pdMS_TO_TICKS(300));    /* let the 4th '*' be seen */
                if (strcmp(s_pin, CORRECT_PIN) == 0) access_granted();
                else                                 access_denied();
                show_idle();
            }
        } else if (k == '*') {
            printf("PIN entry cleared.\n");
            show_message("Cleared!", CLEARED_MSG_MS);
            show_idle();
        }

        if (++ticks >= 50) {                       /* once a second */
            ticks = 0;
            printf("System running...\n");
            if (!i2c_bus_device_present(lcd_address())) {
                ESP_LOGE(TAG, "LCD lost from bus");
                while (lcd_init() != ESP_OK) vTaskDelay(pdMS_TO_TICKS(1000));
                show_idle();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));             /* keypad poll period */
    }
}
