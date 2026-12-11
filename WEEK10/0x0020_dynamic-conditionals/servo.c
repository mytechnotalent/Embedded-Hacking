/**
 * @file servo.c
 * @brief Implementation of a simple SG90 servo driver using PWM (50Hz)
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

#include "servo.h"
#include "hardware/clocks.h"
#include "hardware/pwm.h"
#include "pico/stdlib.h"

// Default minimum servo pulse width in microseconds (SG90 typical).
static const uint16_t SERVO_DEFAULT_MIN_US = 1000;
// Default maximum servo pulse width in microseconds (SG90 typical).
static const uint16_t SERVO_DEFAULT_MAX_US = 2000;

// GPIO pin driving the servo signal.
static uint8_t servo_pin = 0;
// PWM slice driving the servo pin, set by servo_init().
static uint servo_slice = 0;
// PWM channel driving the servo pin, set by servo_init().
static uint servo_chan = 0;
// PWM counter wrap; 20000 counts at 1 count per us gives a 50 Hz frame.
static uint32_t servo_wrap = 20000 - 1;
// PWM frame frequency in hertz.
static float servo_hz = 50.0f;

/**
 * @brief Convert a pulse width in microseconds to a PWM level
 *
 * Scales the requested pulse by the counter wrap and frame period
 * so the result can be passed straight to pwm_set_chan_level().
 *
 * @param pulse_us Desired pulse width in microseconds
 * @return PWM level (counter counts) for the pulse high time
 */
static uint32_t pulse_us_to_level(uint32_t pulse_us) {
  // Frame period in microseconds (20000 us at 50 Hz).
  const float period_us = 1000000.0f / servo_hz;
  // Counter counts per microsecond of pulse.
  float counts_per_us = (servo_wrap + 1) / period_us;
  return (uint32_t)(pulse_us * counts_per_us + 0.5f);
}

void servo_init(uint8_t pin) {
  servo_pin = pin;
  gpio_set_function(servo_pin, GPIO_FUNC_PWM);
  servo_slice = pwm_gpio_to_slice_num(servo_pin);
  servo_chan = pwm_gpio_to_channel(servo_pin);
  // PWM slice configuration, clock divider and wrap set below.
  pwm_config config = pwm_get_default_config();
  // System clock frequency in hertz, source for the divider math.
  const uint32_t sys_clock_hz = clock_get_hz(clk_sys);
  // Clock divider that yields servo_hz with the chosen wrap.
  float clock_div = (float)sys_clock_hz / (servo_hz * (servo_wrap + 1));
  pwm_config_set_clkdiv(&config, clock_div);
  pwm_config_set_wrap(&config, servo_wrap);
  pwm_init(servo_slice, &config, true);
}

void servo_set_pulse_us(uint16_t pulse_us) {
  if (servo_pin == 0)
    return;
  if (pulse_us < SERVO_DEFAULT_MIN_US)
    pulse_us = SERVO_DEFAULT_MIN_US;
  if (pulse_us > SERVO_DEFAULT_MAX_US)
    pulse_us = SERVO_DEFAULT_MAX_US;
  // PWM level (counter counts) for the clamped pulse width.
  uint32_t level = pulse_us_to_level(pulse_us);
  pwm_set_chan_level(servo_slice, servo_chan, level);
}

void servo_set_angle(float degrees) {
  if (degrees < 0.0f)
    degrees = 0.0f;
  if (degrees > 180.0f)
    degrees = 180.0f;
  // Angle as a fraction of full travel (0.0 to 1.0).
  float ratio = degrees / 180.0f;
  // Pulse width in microseconds mapped from the fraction.
  uint16_t pulse =
      (uint16_t)(SERVO_DEFAULT_MIN_US +
                 ratio * (SERVO_DEFAULT_MAX_US - SERVO_DEFAULT_MIN_US) + 0.5f);
  servo_set_pulse_us(pulse);
}
