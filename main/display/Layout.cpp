#include "Layout.h"

#include <sstream>

std::optional<std::string> Layout::validate() const {
    const auto cells = panels_across * panels_down;

    if ((int)panels.size() != cells) {
        std::ostringstream why;
        why << "has " << panels.size() << (panels.size() == 1 ? " panel" : " panels") << ", where " << panels_across
            << " across by " << panels_down << " down need " << cells;
        return why.str();
    }

    std::vector<bool> taken(cells);

    for (size_t i = 0; i < panels.size(); i++) {
        const auto& panel = panels[i];

        if (panel.column >= panels_across || panel.row >= panels_down) {
            std::ostringstream why;
            why << "places panel " << i << " at column " << panel.column << ", row " << panel.row << ", outside "
                << panels_across << " across by " << panels_down << " down";
            return why.str();
        }

        const auto cell = panel.row * panels_across + panel.column;
        if (taken[cell]) {
            std::ostringstream why;
            why << "places panel " << i << " at column " << panel.column << ", row " << panel.row
                << ", where an earlier panel is";
            return why.str();
        }
        taken[cell] = true;

        if ((panel.rotation == 90 || panel.rotation == 270) && panel_width != panel_height) {
            std::ostringstream why;
            why << "turns panel " << i << " by " << panel.rotation << " degrees, which only a square panel takes, not "
                << panel_width << "x" << panel_height;
            return why.str();
        }
    }

    // The fields' ranges keep this product within an int: 480 by 480 cells of 64x64.
    if (pixel_count() > MAX_SCREEN_PIXELS) {
        std::ostringstream why;
        why << "makes a screen of " << width() << "x" << height() << ", " << pixel_count() << " pixels, over the "
            << MAX_SCREEN_PIXELS << " a screen payload fits";
        return why.str();
    }

    return std::nullopt;
}

int Layout::led_index(int x, int y) const {
    const auto column = x / panel_width;
    const auto row = y / panel_height;

    // The panel's pixel as the screen sees it, from the panel's top-left on the screen.
    const auto screen_x = x % panel_width;
    const auto screen_y = y % panel_height;

    size_t chain_position = 0;
    while (panels[chain_position].column != column || panels[chain_position].row != row) {
        chain_position++;
    }
    const auto& panel = panels[chain_position];

    // The same pixel in the panel's own frame, the one it has at rotation 0. A panel turned by 90 or
    // 270 degrees is square, so its own frame has the screen's width and height.
    int own_x;
    int own_y;
    switch (panel.rotation) {
        case 90:
            // Turned clockwise, the panel's own top-left is the screen's top-right, and its own rows
            // run down the screen.
            own_x = screen_y;
            own_y = panel_width - 1 - screen_x;
            break;
        case 180:
            own_x = panel_width - 1 - screen_x;
            own_y = panel_height - 1 - screen_y;
            break;
        case 270:
            // The panel's own top-left is the screen's bottom-left, and its own rows run up.
            own_x = panel_height - 1 - screen_y;
            own_y = screen_x;
            break;
        default:
            own_x = screen_x;
            own_y = screen_y;
            break;
    }

    if (panel.serpentine && own_y % 2 == 1) {
        own_x = panel_width - 1 - own_x;
    }

    return (int)chain_position * panel_width * panel_height + own_y * panel_width + own_x;
}

std::vector<uint16_t> Layout::map_pixels() const {
    std::vector<uint16_t> leds;
    leds.reserve(pixel_count());

    for (int y = 0; y < height(); y++) {
        for (int x = 0; x < width(); x++) {
            leds.push_back((uint16_t)led_index(x, y));
        }
    }

    return leds;
}

std::string Layout::describe() const {
    std::ostringstream description;
    description << panel_width << "x" << panel_height << " panels, " << panels_across << " across by " << panels_down
                << " down: screen " << width() << "x" << height() << ", " << pixel_count() << " LEDs";
    return description.str();
}
