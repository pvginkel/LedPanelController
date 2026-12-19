#pragma once

#include "Animations.h"
#include "display/Screen.h"

// A frame of an animation on the layout's screen, which then renders like any screen: the room's
// factor, the gamma and the current cap, and no colour correction of its own. Each axis is placed
// on its own: on a screen at least ART_SIZE along it, the art is centred, (size - ART_SIZE) / 2
// rounded down from the start; on a smaller one, it starts at 0 and the rest is cropped. The
// pixels outside the art are off.
Screen egg_screen(const Animation& animation, int frame, int width, int height);
