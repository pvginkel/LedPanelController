#include "LedStrip.h"

#include "board/BoardConfig.h"
#include "display/Layout.h"
#include "support.h"

LOG_TAG(LedStrip);

// 10 MHz: the WS2812B's 0.4 and 0.8 us pulses are 4 and 8 ticks.
static constexpr uint32_t RMT_RESOLUTION_HZ = 10 * 1000 * 1000;

// The DMA buffer, in RMT symbols of one bit each: 1024 is led_strip's advice for DMA, 42 LEDs a
// buffer, refilled a half at a time, every 640 us, where the channel's own memory of 48 symbols
// would need a refill every 30 us.
static constexpr size_t RMT_DMA_SYMBOLS = 1024;

esp_err_t LedStrip::begin() {
    const led_strip_config_t strip_config = {
        .strip_gpio_num = LED_GPIO,
        .max_leds = MAX_SCREEN_PIXELS,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
        .flags =
            {
                .invert_out = false,
            },
    };

    const led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = RMT_RESOLUTION_HZ,
        .mem_block_symbols = RMT_DMA_SYMBOLS,
        .flags =
            {
                .with_dma = true,
            },
    };

    ESP_ERROR_RETURN(led_strip_new_rmt_device(&strip_config, &rmt_config, &_strip));

    ESP_ERROR_RETURN(led_strip_clear(_strip));

    ESP_LOGI(TAG, "Strip of %d LEDs on GPIO %d blanked", MAX_SCREEN_PIXELS, (int)LED_GPIO);

    return ESP_OK;
}

esp_err_t LedStrip::show(const std::vector<uint8_t>& leds) {
    for (size_t i = 0; i < leds.size() / 3; i++) {
        ESP_ERROR_RETURN(led_strip_set_pixel(_strip, i, leds[i * 3], leds[i * 3 + 1], leds[i * 3 + 2]));
    }

    return led_strip_refresh(_strip);
}
