#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// The most pixels a screen has, which is also the most LEDs the chain has: a screen payload of this
// many pixels has to fit esp-mqtt-support's MQTT packet of 4096 bytes (MAXIMUM_PACKET_SIZE), which
// takes no message in chunks. 480 pixels are 3840 hex digits, which leaves 256 bytes for the rest of
// the PUBLISH packet the broker sends the device: the fixed header (3), the topic with its length
// (44 for led_panel_controller/0x<12 hex digits>/screen), the properties a publisher sets (its
// payload format, expiry or content type: tens of bytes) and the JSON around the hex
// ({"width": 60, "height": 8, "pixels": ""}, about 40). Four 8x8 panels are 256 pixels.
constexpr int MAX_SCREEN_PIXELS = 480;

// One panel of the chain: where it sits in the grid of panels, and how it is turned.
struct PanelPlacement {
    int column = 0;
    int row = 0;
    // Clockwise, in degrees: 0, 90, 180 or 270. At 0, the panel's LED 0 is its top-left and its
    // rows run left to right; at 90, LED 0 is at the top-right and the rows run down.
    int rotation = 0;
    // Alternate rows run back: the second row right to left, the third left to right again.
    bool serpentine = false;

    bool operator==(const PanelPlacement&) const = default;
};

// The configuration's layout: the panels' size, the grid they make, and each panel in the chain's
// order. The screen is the grid's pixels, row by row from the top left.
struct Layout {
    int panel_width = 8;
    int panel_height = 8;
    int panels_across = 1;
    int panels_down = 1;
    std::vector<PanelPlacement> panels = {PanelPlacement{}};

    bool operator==(const Layout&) const = default;

    int width() const { return panels_across * panel_width; }
    int height() const { return panels_down * panel_height; }
    // The screen's pixels, and the chain's LEDs.
    int pixel_count() const { return width() * height(); }

    // Why the layout cannot be used, as the rest of a sentence that starts "layout ", or none when
    // it can: the panels fill the grid's every cell once, a turned panel is square, and the screen
    // fits MAX_SCREEN_PIXELS. The fields' own ranges are DeviceSettings' to check.
    std::optional<std::string> validate() const;

    // The LED in the chain that shows the screen's pixel at x, y. For a valid layout only.
    int led_index(int x, int y) const;

    // The LED of every pixel of the screen, row by row from the top left. For a valid layout only.
    std::vector<uint16_t> map_pixels() const;

    // The layout in a few words, for the log and the console: "8x8 panels, 2 across by 2 down:
    // screen 16x16, 256 LEDs".
    std::string describe() const;
};
