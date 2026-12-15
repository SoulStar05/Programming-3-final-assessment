/**
 * i2c_devices.c - Shared I2C bus + LCD1602 (PCF8574) + MPU-6050 probe
 * Uses the ESP-IDF "new" I2C master driver (driver/i2c_master.h, IDF >= 5.2).
 */
#include "i2c_devices.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "i2c_devices";

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_lcd;
static i2c_master_dev_handle_t s_mpu;
static uint8_t s_lcd_addr;
static uint8_t s_backlight = 0x08;          /* P3 = backlight transistor */

/* PCF8574 -> HD44780 bit map (standard backpack):
 *   P0=RS  P1=RW  P2=EN  P3=BL  P4=D4  P5=D5  P6=D6  P7=D7            */
#define LCD_RS 0x01
#define LCD_EN 0x04

/* ------------------------------------------------------------------ */
/* Shared bus                                                          */
/* ------------------------------------------------------------------ */
esp_err_t i2c_bus_init(void)
{
    if (s_bus) return ESP_OK;
    i2c_master_bus_config_t cfg = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .sda_io_num = I2C_SDA_GPIO,
        .scl_io_num = I2C_SCL_GPIO,
        .glitch_ignore_cnt = 7,
        /* External 10k pull-ups on both sides of the 2N7000 do the job.*/
        .flags.enable_internal_pullup = false,
    };
    esp_err_t err = i2c_new_master_bus(&cfg, &s_bus);
    if (err != ESP_OK) ESP_LOGE(TAG, "bus init failed: %s", esp_err_to_name(err));
    return err;
}

bool i2c_bus_device_present(uint8_t addr)
{
    return s_bus && i2c_master_probe(s_bus, addr, 50) == ESP_OK;
}

int i2c_bus_scan(uint8_t *found, size_t max) //test code not used in main
{
    int n = 0;
    for (uint8_t a = 0x08; a <= 0x77; a++) {
        if (i2c_bus_device_present(a)) {
            if ((size_t)n < max) found[n] = a;
            n++;
        }
    }
    return n;
}

static esp_err_t add_device(uint8_t addr, i2c_master_dev_handle_t *out)
{
    i2c_device_config_t dev = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = addr,
        .scl_speed_hz = I2C_FREQ_HZ,
    };
    return i2c_master_bus_add_device(s_bus, &dev, out);
}

/* ------------------------------------------------------------------ */
/* LCD1602 low level                                                   */
/* ------------------------------------------------------------------ */
static esp_err_t pcf_write(uint8_t b)
{
    return i2c_master_transmit(s_lcd, &b, 1, 100);
}

/* Put 4 bits on D4-D7, then pulse EN. */
static esp_err_t lcd_write_nibble(uint8_t nibble, uint8_t rs)
{
    uint8_t v = (uint8_t)((nibble << 4) | s_backlight | rs);
    esp_err_t err = pcf_write(v | LCD_EN);
    if (err != ESP_OK) return err;
    esp_rom_delay_us(1);                 /* EN pulse >= 450 ns */
    err = pcf_write(v & ~LCD_EN);
    esp_rom_delay_us(50);                /* command settle time */
    return err;
}

static esp_err_t lcd_write_byte(uint8_t b, uint8_t rs)
{
    esp_err_t err = lcd_write_nibble(b >> 4, rs);
    if (err != ESP_OK) return err;
    return lcd_write_nibble(b & 0x0F, rs);
}

static esp_err_t lcd_cmd(uint8_t c) { return lcd_write_byte(c, 0); }

/* ------------------------------------------------------------------ */
/* LCD1602 public API                                                  */
/* ------------------------------------------------------------------ */
uint8_t lcd_address(void) { return s_lcd_addr; }

esp_err_t lcd_init(void)
{
    if (!s_bus) return ESP_ERR_INVALID_STATE;

    if (i2c_bus_device_present(LCD_ADDR_A))      s_lcd_addr = LCD_ADDR_A;
    else if (i2c_bus_device_present(LCD_ADDR_B)) s_lcd_addr = LCD_ADDR_B;
    else {
        ESP_LOGE(TAG, "No LCD backpack at 0x%02X or 0x%02X", LCD_ADDR_A, LCD_ADDR_B);
        return ESP_ERR_NOT_FOUND;
    }
    if (!s_lcd) {
        esp_err_t e = add_device(s_lcd_addr, &s_lcd);
        if (e != ESP_OK) return e;
    }

    /* HD44780 "initialise by instruction" for 4-bit mode */
    vTaskDelay(pdMS_TO_TICKS(50));                 /* power-up wait */
    esp_err_t err = pcf_write(s_backlight);        /* all lines low, BL on */
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(5));
    lcd_write_nibble(0x03, 0); vTaskDelay(pdMS_TO_TICKS(5));
    lcd_write_nibble(0x03, 0); esp_rom_delay_us(150);
    lcd_write_nibble(0x03, 0); esp_rom_delay_us(150);
    lcd_write_nibble(0x02, 0);                     /* switch to 4-bit */

    if ((err = lcd_cmd(0x28)) != ESP_OK) return err;  /* 4-bit, 2 lines, 5x8 */
    lcd_cmd(0x08);                                    /* display off */
    lcd_clear();
    lcd_cmd(0x06);                                    /* entry mode: increment */
    return lcd_cmd(0x0C);                             /* display on, no cursor */
}

esp_err_t lcd_clear(void)
{
    esp_err_t err = lcd_cmd(0x01);
    vTaskDelay(pdMS_TO_TICKS(3));                  /* clear needs ~1.6 ms */
    return err;
}

esp_err_t lcd_set_cursor(uint8_t col, uint8_t row)
{
    static const uint8_t base[LCD_ROWS] = {0x00, 0x40};
    if (row >= LCD_ROWS) row = LCD_ROWS - 1;
    if (col >= LCD_COLS) col = LCD_COLS - 1;
    return lcd_cmd(0x80 | (base[row] + col));
}

esp_err_t lcd_write_char(char c) { return lcd_write_byte((uint8_t)c, LCD_RS); }

esp_err_t lcd_print(const char *s)
{
    esp_err_t err = ESP_OK;
    while (*s && err == ESP_OK) err = lcd_write_char(*s++);
    return err;
}

esp_err_t lcd_backlight(bool on)
{
    s_backlight = on ? 0x08 : 0x00;
    return pcf_write(s_backlight);
}

esp_err_t lcd_create_char(uint8_t slot, const uint8_t bitmap[8]) //test code not used in main
{
    esp_err_t err = lcd_cmd(0x40 | ((slot & 7) << 3));
    for (int i = 0; i < 8 && err == ESP_OK; i++) err = lcd_write_byte(bitmap[i], LCD_RS);
    lcd_cmd(0x80);                                 /* back to DDRAM */
    return err;
}

/* ------------------------------------------------------------------ */
/* MPU-6050 bus-sharing check                                          */
/* ------------------------------------------------------------------ */
esp_err_t mpu6050_read_whoami(uint8_t *id)
{
    if (!s_bus) return ESP_ERR_INVALID_STATE;
    if (!s_mpu) {
        esp_err_t e = add_device(MPU6050_ADDR, &s_mpu);
        if (e != ESP_OK) return e;
    }
    uint8_t reg = 0x75;                            /* WHO_AM_I */
    return i2c_master_transmit_receive(s_mpu, &reg, 1, id, 1, 100);
}

static esp_err_t mpu_ensure_dev(void)
{
    if (!s_bus) return ESP_ERR_INVALID_STATE;
    return s_mpu ? ESP_OK : add_device(MPU6050_ADDR, &s_mpu);
}

esp_err_t mpu6050_wake(void)
{
    esp_err_t e = mpu_ensure_dev();
    if (e != ESP_OK) return e;
    const uint8_t cmd[2] = {0x6B, 0x00};           /* PWR_MGMT_1 = 0 -> wake, internal 8 MHz osc */
    return i2c_master_transmit(s_mpu, cmd, 2, 100);
}

esp_err_t mpu6050_read(mpu6050_data_t *out)
{
    esp_err_t e = mpu_ensure_dev();
    if (e != ESP_OK) return e;
    uint8_t reg = 0x3B;                            /* ACCEL_XOUT_H, then temp, then gyro */
    uint8_t b[14];
    e = i2c_master_transmit_receive(s_mpu, &reg, 1, b, sizeof b, 100);
    if (e != ESP_OK) return e;
    int16_t r[7];
    for (int i = 0; i < 7; i++) r[i] = (int16_t)((b[2 * i] << 8) | b[2 * i + 1]);
    out->ax = r[0] / 16384.0f;  out->ay = r[1] / 16384.0f;  out->az = r[2] / 16384.0f;
    out->temp_c = r[3] / 340.0f + 36.53f;
    out->gx = r[4] / 131.0f;    out->gy = r[5] / 131.0f;    out->gz = r[6] / 131.0f;
    return ESP_OK;
}
