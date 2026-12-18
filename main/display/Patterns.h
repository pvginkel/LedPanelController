#pragma once

#include "Screen.h"

// The console's patterns, which hold over the published screen until `pattern off`.

// The screen's top-left pixel red, the rest of the top row green and the rest of the left column
// blue, both fading away from the corner, so that a layout's rotation and placement read off the
// panels: a panel turned the wrong way shows the red corner or a fade where it should not be. The
// fades go from 255 down to 64 and not further, so the far end still shows at a dim room's factor.
Screen orientation_pattern(int width, int height);

// Every pixel full white at brightness 255, through the brightness and the current cap like any
// screen: it exercises the cap.
Screen white_pattern(int width, int height);
