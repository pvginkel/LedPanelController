#include "Renderer.h"

#include <algorithm>
#include <cmath>

namespace {

double estimate_ma(size_t leds, uint32_t channel_sum) {
    return leds * IDLE_MA_PER_LED + channel_sum / 255.0 * FULL_CHANNEL_MA;
}

}  // namespace

FrameStats render(const std::vector<Rgba>& screen, double factor, int budget_ma,
                  const std::vector<uint16_t>& led_of_pixel, std::vector<uint8_t>& leds) {
    factor = std::clamp(factor, 0.0, 1.0);

    // A frame's pixels share 256 brightnesses at most, so each is raised to the power once.
    float scale_of[256];
    for (int a = 0; a < 256; a++) {
        scale_of[a] = (float)std::pow(a / 255.0 * factor, GAMMA);
    }

    leds.assign(led_of_pixel.size() * 3, 0);

    uint32_t channel_sum = 0;

    for (size_t i = 0; i < screen.size() && i < led_of_pixel.size(); i++) {
        const auto& pixel = screen[i];
        const auto scale = scale_of[pixel.a];
        const auto led = &leds[led_of_pixel[i] * 3];

        led[0] = (uint8_t)std::lround(pixel.r * scale);
        led[1] = (uint8_t)std::lround(pixel.g * scale);
        led[2] = (uint8_t)std::lround(pixel.b * scale);

        channel_sum += led[0] + led[1] + led[2];
    }

    const auto count = led_of_pixel.size();

    FrameStats stats;
    stats.estimated_ma = estimate_ma(count, channel_sum);
    stats.capped_ma = stats.estimated_ma;

    if (stats.estimated_ma <= budget_ma) {
        return stats;
    }

    // What the channels may draw. Less than nothing is a chain whose idle draw alone passes the
    // budget: it shows nothing.
    const auto channels_ma = stats.estimated_ma - count * IDLE_MA_PER_LED;
    const auto available_ma = budget_ma - count * IDLE_MA_PER_LED;
    stats.cap_scale = std::max(available_ma, 0.0) / channels_ma;

    channel_sum = 0;
    for (auto& channel : leds) {
        channel = (uint8_t)std::floor(channel * stats.cap_scale);
        channel_sum += channel;
    }

    stats.capped_ma = estimate_ma(count, channel_sum);

    return stats;
}
