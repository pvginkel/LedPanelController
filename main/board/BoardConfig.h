#pragma once

// Every pin of the LedPanelController board: the GestureDevice's board, a Waveshare ESP32-S3-Tiny,
// repurposed. Its pin names are GPIO numbers (docs/design.md, "The hardware"). The board's own RGB
// LED is left alone.

#include "driver/gpio.h"

// The panels' data line: through about 330 Ohm to the first panel's DIN. The panels take its 3.3 V
// over a short wire; a 74AHCT125 goes in if they flicker.

constexpr gpio_num_t LED_GPIO = GPIO_NUM_12;

// The LDR, wired as the GestureDevice has it: from 3.3 V to this pin, 20 kOhm from the pin to
// ground, and a capacitor on the pin. ADC1, channel 0, which Wi-Fi leaves alone.

constexpr gpio_num_t LDR_GPIO = GPIO_NUM_1;

// The LDR's divider and its curve, the GestureDevice's: 25 kOhm at 10 lux, gamma 0.75.

constexpr float LDR_DIVIDER_RESISTOR = 20'000.0f;
constexpr float LDR_RESISTANCE_AT_10_LUX = 25'000.0f;
constexpr float LDR_GAMMA = 0.75f;
