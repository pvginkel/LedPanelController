# Two Santa animations for the 8×8 RGB matrix

## The ask

Add two looping animations to the firmware of my 8×8 RGB LED matrix device:

- **Booty shake**: a stick-figure Santa swinging his hips, 8 frames.
- **Santa head**: a Santa head swaying and bobbing, 4 frames.

The artwork was designed and approved in a simulator. Reproduce it exactly; do not redraw, smooth or recolour it.

### Requirements

- Play the frames in the order given and wrap from the last frame back to the first, forever.
- Show each frame for 200 ms (5 frames per second). Keep that as one named constant per animation so I can tune it.
- Update all 64 LEDs of a frame in one refresh, so there is no tearing between frames.
- A `.` in the data is an LED that is fully off, not a dim background colour.
- Fit the animations into whatever the firmware already uses to choose what the matrix shows. If there is no such mechanism, make them two separately selectable animations and tell me how to switch between them.
- Apply the brightness limit and colour correction that the firmware already applies to everything else. The RGB values below are full-scale screen colours.

### Orientation

Every frame is 8 rows of 8 characters. The first row is the top of the panel and the first character of a row is the left edge, looking at the front of the panel. The data is not in LED-chain order: map it through the pixel layout the firmware already uses (wiring order, serpentine rows, rotation).

Two checks that the picture is upright and not mirrored:

- Booty shake, frame 3: the hips are at the right of the panel and the white pom-pom is left of the hat.
- Santa head, frame 1: the head touches the left edge and the top row, and the white pom-pom is on the right end of the hat.

### Done when

- Each frame on the device matches its grid below pixel for pixel.
- Both animations loop without a visible hitch at the wrap.
- You have told me which colours, if any, you had to adjust for the real LEDs. I expect skin and boot brown to need it: dark brown tends to show as dim orange on LEDs.

## Palette

Index 0 is off. The indices are the ones used in the C tables.

| Index | Key | Name | R | G | B | Hex | Used in |
|---|---|---|---|---|---|---|---|
| 0 | `.` | Off | 0 | 0 | 0 | #000000 | both |
| 1 | `R` | Suit red | 255 | 20 | 24 | #FF1418 | both |
| 2 | `W` | White | 255 | 250 | 240 | #FFFAF0 | both |
| 3 | `S` | Skin | 255 | 170 | 110 | #FFAA6E | both |
| 4 | `G` | Mitten green | 20 | 220 | 70 | #14DC46 | Booty shake |
| 5 | `Y` | Buckle yellow | 255 | 190 | 20 | #FFBE14 | Booty shake |
| 6 | `B` | Boot brown | 150 | 85 | 30 | #96551E | Booty shake |
| 7 | `M` | Mouth | 200 | 30 | 50 | #C81E32 | Santa head |

## Booty shake (8 frames)

His head and boots stay put while his hips swing two pixels out to each side. The arms rise as the hips reach the end of each swing.

Frame 1

```
...RW...
...S....
GRRWRRG.
...R....
..RYR...
..R.R...
..R.R...
..B.B...
```

Frame 2

```
..WR....
G..S..G.
.RRWRR..
...R....
...RYR..
...R.R..
..R.R...
..B.B...
```

Frame 3

```
G.WR..G.
.R.S.R..
..RWR...
....R...
....RYR.
....R.R.
...R.R..
..B.B...
```

Frame 4

```
..WR....
G..S..G.
.RRWRR..
...R....
...RYR..
...R.R..
..R.R...
..B.B...
```

Frame 5

```
..WR....
...S....
GRRWRRG.
...R....
..RYR...
..R.R...
..R.R...
..B.B...
```

Frame 6

```
...RW...
G..S..G.
.RRWRR..
...R....
.RYR....
.R.R....
..R.R...
..B.B...
```

Frame 7

```
G..RW.G.
.R.S.R..
..RWR...
..R.....
RYR.....
R.R.....
.R.R....
..B.B...
```

Frame 8

```
...RW...
G..S..G.
.RRWRR..
...R....
.RYR....
.R.R....
..R.R...
..B.B...
```

## Santa head (4 frames)

The head sways one pixel left and right and bobs one row, with the pom-pom trailing behind.

Frame 1

```
..RRW...
.RRRR...
WWWWWW..
S.SS.S..
WSSSSW..
WWMMWW..
.WWWW...
........
```

Frame 2

```
........
...RW...
..RRRR..
.WWWWWW.
.S.SS.S.
.WSSSSW.
.WWMMWW.
..WWWW..
```

Frame 3

```
...WRR..
...RRRR.
..WWWWWW
..S.SS.S
..WSSSSW
..WWMMWW
...WWWW.
........
```

Frame 4

```
........
...WR...
..RRRR..
.WWWWWW.
.S.SS.S.
.WSSSSW.
.WWMMWW.
..WWWW..
```

## The same data as C tables

These hold the same frames as the grids above, as palette indices in `[frame][row][col]` order with row 0 at the top and column 0 at the left. Use them as they are, or convert them to whatever format the firmware prefers. If a table and a grid ever disagree, the grid is right.

```c
#define BOOTY_SHAKE_FRAME_MS 200
#define SANTA_HEAD_FRAME_MS 200

static const uint8_t SANTA_PALETTE[8][3] = {
  {0, 0, 0},        // 0 off
  {255, 20, 24},    // 1 suit red
  {255, 250, 240},  // 2 white
  {255, 170, 110},  // 3 skin
  {20, 220, 70},    // 4 mitten green
  {255, 190, 20},   // 5 buckle yellow
  {150, 85, 30},    // 6 boot brown
  {200, 30, 50},    // 7 mouth
};

static const uint8_t BOOTY_SHAKE_FRAMES[8][8][8] = {
  { // frame 1
    {0, 0, 0, 1, 2, 0, 0, 0},
    {0, 0, 0, 3, 0, 0, 0, 0},
    {4, 1, 1, 2, 1, 1, 4, 0},
    {0, 0, 0, 1, 0, 0, 0, 0},
    {0, 0, 1, 5, 1, 0, 0, 0},
    {0, 0, 1, 0, 1, 0, 0, 0},
    {0, 0, 1, 0, 1, 0, 0, 0},
    {0, 0, 6, 0, 6, 0, 0, 0},
  },
  { // frame 2
    {0, 0, 2, 1, 0, 0, 0, 0},
    {4, 0, 0, 3, 0, 0, 4, 0},
    {0, 1, 1, 2, 1, 1, 0, 0},
    {0, 0, 0, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 5, 1, 0, 0},
    {0, 0, 0, 1, 0, 1, 0, 0},
    {0, 0, 1, 0, 1, 0, 0, 0},
    {0, 0, 6, 0, 6, 0, 0, 0},
  },
  { // frame 3
    {4, 0, 2, 1, 0, 0, 4, 0},
    {0, 1, 0, 3, 0, 1, 0, 0},
    {0, 0, 1, 2, 1, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0},
    {0, 0, 0, 0, 1, 5, 1, 0},
    {0, 0, 0, 0, 1, 0, 1, 0},
    {0, 0, 0, 1, 0, 1, 0, 0},
    {0, 0, 6, 0, 6, 0, 0, 0},
  },
  { // frame 4
    {0, 0, 2, 1, 0, 0, 0, 0},
    {4, 0, 0, 3, 0, 0, 4, 0},
    {0, 1, 1, 2, 1, 1, 0, 0},
    {0, 0, 0, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 5, 1, 0, 0},
    {0, 0, 0, 1, 0, 1, 0, 0},
    {0, 0, 1, 0, 1, 0, 0, 0},
    {0, 0, 6, 0, 6, 0, 0, 0},
  },
  { // frame 5
    {0, 0, 2, 1, 0, 0, 0, 0},
    {0, 0, 0, 3, 0, 0, 0, 0},
    {4, 1, 1, 2, 1, 1, 4, 0},
    {0, 0, 0, 1, 0, 0, 0, 0},
    {0, 0, 1, 5, 1, 0, 0, 0},
    {0, 0, 1, 0, 1, 0, 0, 0},
    {0, 0, 1, 0, 1, 0, 0, 0},
    {0, 0, 6, 0, 6, 0, 0, 0},
  },
  { // frame 6
    {0, 0, 0, 1, 2, 0, 0, 0},
    {4, 0, 0, 3, 0, 0, 4, 0},
    {0, 1, 1, 2, 1, 1, 0, 0},
    {0, 0, 0, 1, 0, 0, 0, 0},
    {0, 1, 5, 1, 0, 0, 0, 0},
    {0, 1, 0, 1, 0, 0, 0, 0},
    {0, 0, 1, 0, 1, 0, 0, 0},
    {0, 0, 6, 0, 6, 0, 0, 0},
  },
  { // frame 7
    {4, 0, 0, 1, 2, 0, 4, 0},
    {0, 1, 0, 3, 0, 1, 0, 0},
    {0, 0, 1, 2, 1, 0, 0, 0},
    {0, 0, 1, 0, 0, 0, 0, 0},
    {1, 5, 1, 0, 0, 0, 0, 0},
    {1, 0, 1, 0, 0, 0, 0, 0},
    {0, 1, 0, 1, 0, 0, 0, 0},
    {0, 0, 6, 0, 6, 0, 0, 0},
  },
  { // frame 8
    {0, 0, 0, 1, 2, 0, 0, 0},
    {4, 0, 0, 3, 0, 0, 4, 0},
    {0, 1, 1, 2, 1, 1, 0, 0},
    {0, 0, 0, 1, 0, 0, 0, 0},
    {0, 1, 5, 1, 0, 0, 0, 0},
    {0, 1, 0, 1, 0, 0, 0, 0},
    {0, 0, 1, 0, 1, 0, 0, 0},
    {0, 0, 6, 0, 6, 0, 0, 0},
  },
};

static const uint8_t SANTA_HEAD_FRAMES[4][8][8] = {
  { // frame 1
    {0, 0, 1, 1, 2, 0, 0, 0},
    {0, 1, 1, 1, 1, 0, 0, 0},
    {2, 2, 2, 2, 2, 2, 0, 0},
    {3, 0, 3, 3, 0, 3, 0, 0},
    {2, 3, 3, 3, 3, 2, 0, 0},
    {2, 2, 7, 7, 2, 2, 0, 0},
    {0, 2, 2, 2, 2, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
  },
  { // frame 2
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 1, 2, 0, 0, 0},
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 2, 2, 2, 2, 2, 2, 0},
    {0, 3, 0, 3, 3, 0, 3, 0},
    {0, 2, 3, 3, 3, 3, 2, 0},
    {0, 2, 2, 7, 7, 2, 2, 0},
    {0, 0, 2, 2, 2, 2, 0, 0},
  },
  { // frame 3
    {0, 0, 0, 2, 1, 1, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0},
    {0, 0, 2, 2, 2, 2, 2, 2},
    {0, 0, 3, 0, 3, 3, 0, 3},
    {0, 0, 2, 3, 3, 3, 3, 2},
    {0, 0, 2, 2, 7, 7, 2, 2},
    {0, 0, 0, 2, 2, 2, 2, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
  },
  { // frame 4
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 2, 1, 0, 0, 0},
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 2, 2, 2, 2, 2, 2, 0},
    {0, 3, 0, 3, 3, 0, 3, 0},
    {0, 2, 3, 3, 3, 3, 2, 0},
    {0, 2, 2, 7, 7, 2, 2, 0},
    {0, 0, 2, 2, 2, 2, 0, 0},
  },
};
```
