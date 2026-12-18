#pragma once

#include <cstdint>
#include <vector>

#include "Screen.h"

// Corrects the brightness for the eye: a pixel's light is its channel times (its published
// brightness / 255 × the room's factor) to this power, so a half looks half as bright. The
// channels themselves pass as published.
constexpr double GAMMA = 2.2;

// The current a frame draws, estimated for the cap. Measured on the bench's 8x8 panel: 70 mA dark,
// and 230 mA in full white with every channel at 28, so 1.1 mA a LED off and 7.6 mA a channel at
// full, here 8, so that the estimate errs high. 64 LEDs at full white take 64 × 3 × 8 mA = 1.54 A,
// and 70 mA idle.
constexpr double IDLE_MA_PER_LED = 1.1;
constexpr double FULL_CHANNEL_MA = 8.0;

// What the renderer made of a frame.
struct FrameStats {
    // The frame's current as the screen and the factor have it, before the cap.
    double estimated_ma{};
    // What the cap scaled every channel by: 1 when the frame is within the budget.
    double cap_scale = 1;
    // The frame's current after the cap.
    double capped_ma{};

    bool is_capped() const { return cap_scale < 1; }
};

// Renders the screen onto the chain, as three bytes per LED, red, green and blue, in the chain's
// order: led_of_pixel has the LED of every pixel (Layout::map_pixels). First the brightness, each
// channel c becoming c × (a / 255 × factor)^GAMMA, rounded. Then the current cap: when the frame's
// estimate passes the budget, every channel is scaled, and rounded down, so that the channels' part
// fits the budget less the LEDs' idle draw. A frame with a few lit pixels stays within the budget,
// and keeps their full brightness.
FrameStats render(const std::vector<Rgba>& screen, double factor, int budget_ma,
                  const std::vector<uint16_t>& led_of_pixel, std::vector<uint8_t>& leds);
