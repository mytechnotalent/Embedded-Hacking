/**
 * @file lcd_1602.c
 * @brief Implementation of PCF8574-backed HD44780 (16x2) LCD driver
 * @author Kevin Thomas
 * @date 2025
 *
 * MIT License
 *
 * Copyright (c) 2025 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "lcd_1602.h"
#include <stdint.h>
#include <string.h>

// I2C instance the PCF8574 backpack is attached to.
static i2c_inst_t *lcd_i2c = NULL;
// I2C address of the PCF8574 backpack.
static uint8_t lcd_addr = 0x27;
// Bit shift positioning a nibble on the PCF8574 data pins.
static int lcd_nibble_shift = 4;
// PCF8574 bit mask that turns the LCD backlight on.
static uint8_t lcd_backlight_mask = 0x08;

// PCF8574 pin: register select (0 = command, 1 = data).
#define PIN_RS 0x01
// PCF8574 pin: read/write select (always written low here).
#define PIN_RW 0x02
// PCF8574 pin: enable strobe.
#define PIN_EN 0x04

/**
 * @brief Write one byte to the PCF8574 expander
 *
 * Sends a single byte over I2C to the backpack. Does nothing until
 * lcd_i2c_init() has stored a valid I2C instance.
 *
 * @param data Byte to clock out to the PCF8574
 */
static void pcf_write_byte(uint8_t data) {
  if (!lcd_i2c)
    return;
  i2c_write_blocking(lcd_i2c, lcd_addr, &data, 1, false);
}

/**
 * @brief Pulse the LCD enable pin for one expander byte
 *
 * Drives the enable bit high for 1 us and low again, latching the
 * nibble presented on the data pins by the HD44780 controller.
 *
 * @param data Expander byte with enable bit initially low
 */
static void pcf_pulse_enable(uint8_t data) {
  pcf_write_byte(data | PIN_EN);
  sleep_us(1);
  pcf_write_byte(data & ~PIN_EN);
  sleep_us(50);
}

/**
 * @brief Send one 4-bit nibble to the HD44780 controller
 *
 * Places the nibble on the data pins, applies the register-select
 * mode and backlight bits, then pulses enable to latch it.
 *
 * @param nibble Nibble value (low 4 bits used)
 * @param mode Nonzero for data (RS high), zero for command (RS low)
 */
static void lcd_write4(uint8_t nibble, uint8_t mode) {
  // Expander byte assembled for this nibble.
  uint8_t data = (nibble & 0x0F) << lcd_nibble_shift;
  data |= mode ? PIN_RS : 0;
  data |= lcd_backlight_mask;
  pcf_pulse_enable(data);
}

/**
 * @brief Send one byte to the HD44780 controller as two nibbles
 *
 * @param value Byte to send, high nibble first
 * @param mode Nonzero for data (RS high), zero for command (RS low)
 */
static void lcd_send(uint8_t value, uint8_t mode) {
  lcd_write4((value >> 4) & 0x0F, mode);
  lcd_write4(value & 0x0F, mode);
}

void lcd_i2c_init(i2c_inst_t *i2c, uint8_t pcf_addr, int nibble_shift,
                  uint8_t backlight_mask) {
  lcd_i2c = i2c;
  lcd_addr = pcf_addr;
  lcd_nibble_shift = nibble_shift;
  lcd_backlight_mask = backlight_mask;
  lcd_write4(0x03, 0);
  sleep_ms(5);
  lcd_write4(0x03, 0);
  sleep_us(150);
  lcd_write4(0x03, 0);
  sleep_us(150);
  lcd_write4(0x02, 0);
  sleep_us(150);
  lcd_send(0x28, 0);
  lcd_send(0x0C, 0);
  lcd_send(0x01, 0);
  sleep_ms(2);
  lcd_send(0x06, 0);
}

void lcd_clear(void) {
  lcd_send(0x01, 0);
  sleep_ms(2);
}

void lcd_set_cursor(int line, int position) {
  // DDRAM row start offsets for lines 0 and 1.
  const uint8_t row_offsets[] = {0x00, 0x40};
  if (line > 1)
    line = 1;
  lcd_send(0x80 | (position + row_offsets[line]), 0);
}

void lcd_puts(const char *s) {
  while (*s) {
    lcd_send((uint8_t)*s++, 1);
  }
}
