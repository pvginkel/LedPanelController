#pragma once

#include <cstdint>
#include <vector>

#include "esp_err.h"
#include "led_strip.h"

// The panels' chain of WS2812B LEDs, on LED_GPIO, driven by espressif/led_strip over RMT. The RMT
// channel takes its symbols by DMA, so that a long chain's transmission does not hang on refill
// interrupts, which Wi-Fi's interrupts would delay into a glitch.
//
// The strip has room for MAX_SCREEN_PIXELS LEDs, the longest chain a layout describes, so that it
// can blank whatever chain is attached before the configuration says how long it is. A frame sends
// all of them: the LEDs past the layout's stay off.
class LedStrip {
    led_strip_handle_t _strip{};

public:
    // Creates the strip and blanks it.
    esp_err_t begin();

    // Sends the LEDs' red, green and blue, three bytes for each LED in the chain's order, and waits
    // until they are out.
    esp_err_t show(const std::vector<uint8_t>& leds);
};
