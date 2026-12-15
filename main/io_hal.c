/**
 * io_hal.c - 4x4 matrix keypad scanning with debounce
 *
 * Scan method: all rows idle HIGH; drive one row LOW at a time and read the
 * columns (pulled up internally). A LOW column means the key at that
 * row/column intersection is pressed.
 */
#include "io_hal.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"

static const gpio_num_t ROWS[4] = KEYPAD_ROW_GPIOS;
static const gpio_num_t COLS[4] = KEYPAD_COL_GPIOS;

static const char KEYMAP[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'},
};

#define DEBOUNCE_US 30000   /* a key must read identically for 30 ms */

esp_err_t keypad_init(void)
{
    for (int r = 0; r < 4; r++) {
        gpio_config_t io = {
            .pin_bit_mask = 1ULL << ROWS[r],
            .mode = GPIO_MODE_OUTPUT,
        };
        esp_err_t e = gpio_config(&io);
        if (e != ESP_OK) return e;
        gpio_set_level(ROWS[r], 1);               /* idle high */
    }
    for (int c = 0; c < 4; c++) {
        gpio_config_t io = {
            .pin_bit_mask = 1ULL << COLS[c],
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_ENABLE,
        };
        esp_err_t e = gpio_config(&io);
        if (e != ESP_OK) return e;
    }
    return ESP_OK;
}

/* One raw scan: returns the key currently held, or 0. (First one found wins.) */
static char scan_raw(void)
{
    char key = KEYPAD_NO_KEY;
    for (int r = 0; r < 4; r++) {
        gpio_set_level(ROWS[r], 0);
        esp_rom_delay_us(5);                       /* let the line settle */
        for (int c = 0; c < 4; c++) {
            if (gpio_get_level(COLS[c]) == 0 && key == KEYPAD_NO_KEY) {
#if KEYPAD_ROTATE_180
                key = KEYMAP[3 - r][3 - c];
#else
                key = KEYMAP[r][c];
#endif
            }
        }
        gpio_set_level(ROWS[r], 1);
    }
    return key;
}

char keypad_get_key(void)
{
    static char candidate = KEYPAD_NO_KEY;     /* what we're currently seeing   */
    static int64_t since_us = 0;               /* when candidate first appeared */
    static char reported = KEYPAD_NO_KEY;      /* last key already returned     */

    char raw = scan_raw();
    int64_t now = esp_timer_get_time();

    if (raw != candidate) {                    /* changed: restart debounce timer */
        candidate = raw;
        since_us = now;
        if (raw == KEYPAD_NO_KEY) reported = KEYPAD_NO_KEY;   /* released */
        return KEYPAD_NO_KEY;
    }
    if (candidate != KEYPAD_NO_KEY && candidate != reported &&
        (now - since_us) >= DEBOUNCE_US) {
        reported = candidate;                  /* stable press: report once */
        return candidate;
    }
    return KEYPAD_NO_KEY;
}

/* ------------------------------------------------------------------ */
/* RGB LED                                                             */
/* ------------------------------------------------------------------ */
static void rgb_set(int r, int g, int b)
{
    int on = RGB_COMMON_ANODE ? 0 : 1;             /* level that lights a leg */
    gpio_set_level(RGB_R_GPIO, r ? on : !on);
    gpio_set_level(RGB_G_GPIO, g ? on : !on);
    gpio_set_level(RGB_B_GPIO, b ? on : !on);
}

esp_err_t rgb_init(void)
{
    const gpio_num_t pins[3] = { RGB_R_GPIO, RGB_G_GPIO, RGB_B_GPIO };
    for (int i = 0; i < 3; i++) {
        gpio_config_t io = { .pin_bit_mask = 1ULL << pins[i], .mode = GPIO_MODE_OUTPUT };
        esp_err_t e = gpio_config(&io);
        if (e != ESP_OK) return e;
    }
    rgb_off();
    return ESP_OK;
}

void rgb_blue(void)  { rgb_set(0, 0, 1); }
void rgb_green(void) { rgb_set(0, 1, 0); }
void rgb_red(void)   { rgb_set(1, 0, 0); }
void rgb_off(void)   { rgb_set(0, 0, 0); }
