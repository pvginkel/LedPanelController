# Five story animations for the 8×8 RGB matrix: the winter and stories sets

## The ask

Add five looping animations to the firmware's easter eggs, in two new sets:

| Set | Animation | What it shows | Frames |
|---|---|---|---|
| `winter` | `snowman` | snow piles up into a snowman, who melts in the sun | 30 |
| `stories` | `cat` | a cat walks in, sits down for a while and walks out | 30 |
| `stories` | `mouse` | a small mouse eats a piece of cheese and dashes off | 30 |
| `stories` | `fish` | a clownfish swims in, blows a bubble and swims out | 30 |
| `stories` | `ghost` | a ghost fades in, looks around, says boo and fades out | 31 |

The `christmas` set and its art in `docs/easter-eggs.md` stay as they are.

The artwork was made in the simulator, `assets/LED panel 8x8.html`, where it plays under "Little stories". Reproduce it exactly; do not redraw, smooth or recolour it.

### Requirements

- Play the frames in the order given and wrap from the last frame back to the first.
- Show each frame for 200 ms (5 frames per second). Keep that as one named constant per animation, as for the two Santas.
- The loops do not need a common length. The ghost has 31 frames and the others have 30, and later animations can have any number. A play still ends when `durationSeconds` are up, mid-loop or not.
- Keep every frame, including the empty ones at the end of each loop and the ones that repeat the frame before. They are the pauses.
- A `.` in the data is an LED that is fully off, not a dim background colour.
- Render the frames the way the firmware renders the other easter eggs: the room's factor, the gamma and the current cap, with no colour correction. The RGB values below are full-scale.

### Where it goes

- `main/eggs/Animations.h` and `Animations.cpp`: the frames, a frame time and an `Animation` for each, the new palette keys, and the sets `winter` and `stories` in `SETS`. The configuration, the schedule and the console take the sets from there.
- `test/EggAnimationsTest.cpp`: hold the new frames to the grids in this doc, as `TheFramesAreTheDocsGrids` does for `docs/easter-eggs.md`. `test/CMakeLists.txt` passes that doc's path in `EASTER_EGGS_DOC`, and this doc needs one too. In each animation's section below, every code block is one frame, in order, so `doc_grids` can read them as it is. The palette grows from 7 keys to 17, which `ThePaletteIsTheDocsAtFullScaleAndBrightness` counts.
- `docs/design.md`: the known sets in the configuration table, the table of animations, the paragraph on the art, and the `egg` command.

### Orientation

Every frame is 8 rows of 8 characters. The first row is the top of the panel and the first character of a row is the left edge, looking at the front of the panel.

Three checks that the picture is upright and not mirrored:

- Snowman, frame 19: the sun is in the top right corner.
- Cat, frame 8: the cat faces right, with its pink nose at the right edge and its tail at the left edge.
- Mouse, frame 1: the cheese is in the bottom right corner.

### Done when

- Each frame on the device matches its grid below, and a host test holds the firmware's frames to this doc.
- `"sets": ["winter", "stories"]` loads without a warning, and `egg` on the console lists both sets with their animations.
- All five animations loop without a visible hitch at the wrap.
- You have told me what looks wrong on the real LEDs, with the points below in mind. Do not change a colour or a frame for it without asking me.

### What to look at on the real LEDs

Nobody has seen the ten new colours on the panel yet. The simulator shows them as a screen does, while the firmware sends each channel to the LEDs in proportion, so the darker tones will look brighter and paler than they do in the simulator.

- **The ghost's fade in the dark.** At the default curve's darkest, 0.15, faint white comes out as 0, 0, 1, dim white as 1, 1, 1 and half white as 2, 2, 3, against 4, 4, 4 for white. The first step may not show, or show blue.
- **The ghost's fade in a bright room.** At full brightness and the default budget of 600 mA, the cap scales the full-white ghost to about 156, and leaves half white at 140 to 165. The last step of the fade may hardly show.
- **The current cap.** At full brightness the ghost's boo is estimated at 1192 mA and the snowman at up to 1034 mA, so the cap will act on both and log that it does. That is expected.
- **Dark orange.** It is the cat's stripes, its far paws and its shut eyes, and has to stand out from orange.
- **Mouse grey.** It is a bluish white at half strength, and has to look grey next to the pink.

## Palette

The keys `1`, `2` and `3` are characters like the others, not indices. Four of the keys are in the firmware already, with these same values.

| Key | Name | R | G | B | Hex | In the firmware | Used in |
|---|---|---|---|---|---|---|---|
| `.` | Off | 0 | 0 | 0 | #000000 | yes | all |
| `R` | Suit red | 255 | 20 | 24 | #FF1418 | yes | Snowman |
| `W` | White | 255 | 250 | 240 | #FFFAF0 | yes | Snowman, Cat, Fish, Ghost |
| `Y` | Buckle yellow | 255 | 190 | 20 | #FFBE14 | yes | Snowman, Mouse |
| `B` | Boot brown | 150 | 85 | 30 | #96551E | yes | Snowman |
| `O` | Orange | 255 | 110 | 10 | #FF6E0A | new | Snowman, Cat, Mouse, Fish |
| `D` | Dark orange | 150 | 50 | 5 | #963205 | new | Cat |
| `E` | Cat eye green | 90 | 255 | 60 | #5AFF3C | new | Cat |
| `P` | Pink | 255 | 90 | 130 | #FF5A82 | new | Cat, Mouse |
| `L` | Puddle blue | 30 | 110 | 255 | #1E6EFF | new | Snowman |
| `C` | Bubble blue | 90 | 210 | 255 | #5AD2FF | new | Fish |
| `N` | Mouse grey | 125 | 130 | 150 | #7D8296 | new | Mouse |
| `1` | White, faint | 28 | 30 | 36 | #1C1E24 | new | Ghost |
| `2` | White, dim | 70 | 74 | 86 | #464A56 | new | Ghost |
| `3` | White, half | 140 | 146 | 165 | #8C92A5 | new | Snowman, Ghost |

## Snowman (30 frames)

Set `winter`, animation `snowman`. Snow falls and piles up (1–9), and the pile gets a face (10), then a scarf and twig arms (11). He waves (13 and 15). The sun comes out (17–19) and he sinks into a puddle (19–24), which dries up with his scarf and carrot in it (25–29). Frame 30 is empty.

Frame 1

```
.3......
........
........
........
........
........
........
........
```

Frame 2

```
......3.
.3......
........
........
........
........
........
........
```

Frame 3

```
...3....
......3.
.3......
........
........
........
........
..WW....
```

Frame 4

```
........
...3....
......3.
.3......
........
........
..WWW...
.WWWWW..
```

Frame 5

```
.......3
........
...3....
......3.
.3......
..WWW...
.WWWWW..
WWWWWWW.
```

Frame 6

```
3.......
.......3
........
...3....
.WWWWW..
WWWWWWW.
WWWWWWW.
.WWWWW..
```

Frame 7

```
.....3..
3.......
.......3
..WWW...
.WWWWW..
WWWWWWW.
WWWWWWW.
.WWWWW..
```

Frame 8

```
..3.....
..WWW3..
3WWWWW..
..WWW..3
.WWWWW..
WWWWWWW.
WWWWWWW.
.WWWWW..
```

Frame 9

```
.3WWW...
.WWWWW..
.WWWWW..
..WWW...
.WWWWW.3
WWWWWWW.
WWWWWWW.
.WWWWW..
```

Frame 10

```
..WWW...
.W.W.W..
.WWOWW..
..WWW...
.WWWWW..
WWWWWWW3
WWWWWWW.
.WWWWW..
```

Frame 11

```
..WWW...
.W.W.W..
.WWOWW..
.RRRRR..
BWW.WRB.
WWWWWRW.
WWW.WWW3
.WWWWW..
```

Frame 12

```
..WWW...
.W.W.W..
.WWOWW..
.RRRRR..
BWW.WRB.
WWWWWRW.
WWW.WWW.
.WWWWW.3
```

Frame 13

```
..WWW...
.W.W.W..
.WWOWW..
.RRRRR.B
BWW.WRB.
WWWWWRW.
WWW.WWW.
.WWWWW..
```

Frame 14

```
..WWW...
.W.W.W..
.WWOWW..
.RRRRR..
BWW.WRB.
WWWWWRW.
WWW.WWW.
.WWWWW..
```

Frame 15

```
..WWW...
.W.W.W..
.WWOWW..
.RRRRR.B
BWW.WRB.
WWWWWRW.
WWW.WWW.
.WWWWW..
```

Frame 16

```
..WWW...
.W.W.W..
.WWOWW..
.RRRRR..
BWW.WRB.
WWWWWRW.
WWW.WWW.
.WWWWW..
```

Frame 17

```
..WWW..Y
.W.W.W..
.WWOWW..
.RRRRR..
BWW.WRB.
WWWWWRW.
WWW.WWW.
.WWWWW..
```

Frame 18

```
..WWW.YY
.W.W.W.Y
.WWOWW..
.RRRRR..
BWW.WRB.
WWWWWRW.
WWW.WWW.
.WWWWW..
```

Frame 19

```
.....YYY
..WWW.YY
.W.W.W.Y
.WWOWW..
.RRRRR..
BWW.WRB.
WWWWWRW.
LWWWWWL.
```

Frame 20

```
.....YYY
..WWW.YY
.W.W.W.Y
.WWOWW..
.RRRRR..
BWW.WRB.
WWWWWRW.
LWWWWWL.
```

Frame 21

```
.....YYY
......YY
.......Y
..WWW...
.W.W.W..
.WWOWW..
.RRRRR..
LWWWWRLL
```

Frame 22

```
.....YYY
......YY
.......Y
..WWW...
.W.W.W..
.WWOWW..
.RRRRR..
LWWWWRLL
```

Frame 23

```
.....YYY
......YY
.......Y
........
........
..WWW...
.W.O.W..
LRRRRRLL
```

Frame 24

```
.....YYY
......YY
.......Y
........
........
........
..WO....
LLRRRRLL
```

Frame 25

```
.....YYY
......YY
.......Y
........
........
........
........
LLRRLOLL
```

Frame 26

```
.....YYY
......YY
.......Y
........
........
........
........
LLRRLOLL
```

Frame 27

```
.....YYY
......YY
.......Y
........
........
........
........
.LLRLLL.
```

Frame 28

```
......YY
.......Y
........
........
........
........
........
..LLLL..
```

Frame 29

```
.......Y
........
........
........
........
........
........
...LL...
```

Frame 30

```
........
........
........
........
........
........
........
........
```

## Cat (30 frames)

Set `stories`, animation `cat`. It walks in from the left, one column a frame (1–8), crouches (9) and sits down (10). It turns to face you, flicks its tail and blinks once (11–18, the blink in 15). Then it turns back (19), gets up (20) and walks out on the right (21–28). Frames 29 and 30 are empty.

Frame 1

```
........
O.......
O.......
O.......
P.......
........
........
........
```

Frame 2

```
........
.O......
OO......
EO......
WP......
W.......
........
........
```

Frame 3

```
........
O.O.....
OOO.....
OEO.....
OWP.....
OW......
O.......
.D......
```

Frame 4

```
........
.O.O....
.OOO....
.OEO....
DOWP....
OOW.....
.O......
.O......
```

Frame 5

```
........
..O.O...
..OOO...
..OEO...
ODOWP...
OOOW....
..O.....
.D.O....
```

Frame 6

```
........
...O.O..
...OOO..
...OEO..
DODOWP..
OOOOW...
...O....
...O....
```

Frame 7

```
........
....O.O.
....OOO.
....OEO.
ODODOWP.
OOOOOW..
O...O...
.D.O.D..
```

Frame 8

```
........
.....O.O
O....OOO
O....OEO
.ODODOWP
.OOOOOW.
.O...O..
.O...O..
```

Frame 9

```
........
....O.O.
....OOO.
....OEO.
O.DODWP.
OOOOOW..
.OOO.O..
.OO..O..
```

Frame 10

```
....O.O.
....OOO.
....OEO.
....OWP.
...DOW..
..DOOW..
.OOOOO..
OOOO.O..
```

Frame 11

```
..O...O.
..OOOOO.
..OEOEO.
..OWPWO.
...DWW..
..DOWW..
.OOOOO..
OOOO.O..
```

Frame 12

```
..O...O.
..OOOOO.
..OEOEO.
..OWPWO.
...DWW..
..DOWW..
.OOOOO..
OOOO.O..
```

Frame 13

```
..O...O.
..OOOOO.
..OEOEO.
..OWPWO.
...DWW..
O.DOWW..
OOOOOO..
.OOO.O..
```

Frame 14

```
..O...O.
..OOOOO.
..OEOEO.
..OWPWO.
...DWW..
O.DOWW..
OOOOOO..
.OOO.O..
```

Frame 15

```
..O...O.
..OOOOO.
..ODODO.
..OWPWO.
...DWW..
..DOWW..
.OOOOO..
OOOO.O..
```

Frame 16

```
..O...O.
..OOOOO.
..OEOEO.
..OWPWO.
...DWW..
..DOWW..
.OOOOO..
OOOO.O..
```

Frame 17

```
..O...O.
..OOOOO.
..OEOEO.
..OWPWO.
...DWW..
O.DOWW..
OOOOOO..
.OOO.O..
```

Frame 18

```
..O...O.
..OOOOO.
..OEOEO.
..OWPWO.
...DWW..
O.DOWW..
OOOOOO..
.OOO.O..
```

Frame 19

```
....O.O.
....OOO.
....OEO.
....OWP.
...DOW..
..DOOW..
.OOOOO..
OOOO.O..
```

Frame 20

```
........
....O.O.
....OOO.
....OEO.
O.DODWP.
OOOOOW..
.OOO.O..
.OO..O..
```

Frame 21

```
........
.....O.O
O....OOO
O....OEO
.ODODOWP
.OOOOOW.
.O...O..
.O...O..
```

Frame 22

```
........
......O.
.O....OO
.O....OE
..ODODOW
..OOOOOW
..O...O.
.D.O.D.O
```

Frame 23

```
........
.......O
..O....O
..O....O
...ODODO
...OOOOO
...O...O
...O...O
```

Frame 24

```
........
........
...O....
...O....
....ODOD
....OOOO
....O...
...O.D.O
```

Frame 25

```
........
........
....O...
....O...
.....ODO
.....OOO
.....O..
.....O..
```

Frame 26

```
........
........
.....O..
.....O..
......OD
......OO
......O.
.....D.O
```

Frame 27

```
........
........
......O.
......O.
.......O
.......O
.......O
.......O
```

Frame 28

```
........
........
.......O
.......O
........
........
........
.......O
```

Frame 29

```
........
........
........
........
........
........
........
........
```

Frame 30

```
........
........
........
........
........
........
........
........
```

## Mouse (30 frames)

Set `stories`, animation `mouse`. The cheese lies there alone (1–2) until the mouse runs in, two columns a frame (3–4). It eats the cheese one column at a time, four frames for each (5–16). Then it rears up and looks right, left and right again (18–25), and dashes off on the right (26–28). Frames 29 and 30 are empty.

Frame 1

```
........
........
........
........
.......Y
......YY
.....YOY
.....YYY
```

Frame 2

```
........
........
........
........
.......Y
......YY
.....YOY
.....YYY
```

Frame 3

```
........
........
........
........
.......Y
......YY
.....YOY
P....YYY
```

Frame 4

```
........
........
........
........
.......Y
.P....YY
NN...YOY
NNP..YYY
```

Frame 5

```
........
........
........
........
.......Y
...P..YY
..NN.YOY
.PNNPYYY
```

Frame 6

```
........
........
........
........
.......Y
...P..YY
..NNPYOY
.PNN.YYY
```

Frame 7

```
........
........
........
........
.......Y
...P..YY
..NN.YOY
.PNNPYYY
```

Frame 8

```
........
........
........
........
.......Y
...P..YY
..NNPYOY
.PNN.YYY
```

Frame 9

```
........
........
........
........
.......Y
....P.YY
...NN.OY
..PNNPYY
```

Frame 10

```
........
........
........
........
.......Y
....P.YY
...NNPOY
..PNN.YY
```

Frame 11

```
........
........
........
........
.......Y
....P.YY
...NN.OY
..PNNPYY
```

Frame 12

```
........
........
........
........
.......Y
....P.YY
...NNPOY
..PNN.YY
```

Frame 13

```
........
........
........
........
.......Y
.....P.Y
....NN.Y
...PNNPY
```

Frame 14

```
........
........
........
........
.......Y
.....P.Y
....NNPY
...PNN.Y
```

Frame 15

```
........
........
........
........
.......Y
.....P.Y
....NN.Y
...PNNPY
```

Frame 16

```
........
........
........
........
.......Y
.....P.Y
....NNPY
...PNN.Y
```

Frame 17

```
........
........
........
........
........
.....P..
....NN..
...PNNP.
```

Frame 18

```
........
........
........
........
.....P..
....NNP.
....NN..
...PNN..
```

Frame 19

```
........
........
........
........
.....P..
....NNP.
....NN..
...PNN..
```

Frame 20

```
........
........
........
........
.....P..
....NNP.
....NN..
...PNN..
```

Frame 21

```
........
........
........
........
....P...
...PNN..
....NN..
....NNP.
```

Frame 22

```
........
........
........
........
....P...
...PNN..
....NN..
....NNP.
```

Frame 23

```
........
........
........
........
....P...
...PNN..
....NN..
....NNP.
```

Frame 24

```
........
........
........
........
.....P..
....NNP.
....NN..
...PNN..
```

Frame 25

```
........
........
........
........
.....P..
....NNP.
....NN..
...PNN..
```

Frame 26

```
........
........
........
........
........
.....P..
....NN..
...PNNP.
```

Frame 27

```
........
........
........
........
........
.......P
.....PNN
......NN
```

Frame 28

```
........
........
........
........
........
........
........
.......P
```

Frame 29

```
........
........
........
........
........
........
........
........
```

Frame 30

```
........
........
........
........
........
........
........
........
```

## Fish (30 frames)

Set `stories`, animation `fish`. It swims in from the left (1–7) and hovers with its tail beating (8–20). It blows a bubble that grows and floats up (10–16) and pops (17). Then it swims out on the right (21–27). Frames 28 to 30 are empty.

Frame 1

```
........
........
........
O.......
O.......
........
........
........
```

Frame 2

```
........
........
O.......
.O......
OO......
O.......
........
........
```

Frame 3

```
........
........
OO......
O.O.....
OOO.....
OO......
O.......
........
```

Frame 4

```
........
........
WOO.....
WO.O....
WOOO....
WOO.....
WO......
........
```

Frame 5

```
........
........
........
.WOO....
OWO.O...
OWOOO...
OWOO....
.WO.....
```

Frame 6

```
........
........
........
..WOO...
.OWO.O..
OOWOOO..
.OWOO...
..WO....
```

Frame 7

```
........
........
........
...WOO..
O.OWO.O.
OOOWOOO.
O.OWOO..
...WO...
```

Frame 8

```
........
........
........
...WOO..
..OWO.O.
OOOWOOO.
..OWOO..
...WO...
```

Frame 9

```
........
........
........
...WOO..
O.OWO.O.
OOOWOOO.
O.OWOO..
...WO...
```

Frame 10

```
........
........
........
...WOO..
..OWO.O.
OOOWOOOC
..OWOO..
...WO...
```

Frame 11

```
........
........
........
...WOO..
O.OWO.OC
OOOWOOO.
O.OWOO..
...WO...
```

Frame 12

```
........
........
......CC
...WOOCC
..OWO.O.
OOOWOOO.
..OWOO..
...WO...
```

Frame 13

```
........
......CC
......CC
...WOO..
O.OWO.O.
OOOWOOO.
O.OWOO..
...WO...
```

Frame 14

```
.....CCC
.....C.C
.....CCC
...WOO..
..OWO.O.
OOOWOOO.
..OWOO..
...WO...
```

Frame 15

```
.....CCC
.....C.C
.....CCC
...WOO..
O.OWO.O.
OOOWOOO.
O.OWOO..
...WO...
```

Frame 16

```
.....CCC
.....C.C
.....CCC
...WOO..
..OWO.O.
OOOWOOO.
..OWOO..
...WO...
```

Frame 17

```
.....C.C
........
.....C.C
...WOO..
O.OWO.O.
OOOWOOO.
O.OWOO..
...WO...
```

Frame 18

```
........
........
........
...WOO..
..OWO.O.
OOOWOOO.
..OWOO..
...WO...
```

Frame 19

```
........
........
........
...WOO..
O.OWO.O.
OOOWOOO.
O.OWOO..
...WO...
```

Frame 20

```
........
........
........
...WOO..
..OWO.O.
OOOWOOO.
..OWOO..
...WO...
```

Frame 21

```
........
........
........
....WOO.
.O.OWO.O
.OOOWOOO
.O.OWOO.
....WO..
```

Frame 22

```
........
........
........
.....WOO
....OWO.
..OOOWOO
....OWOO
.....WO.
```

Frame 23

```
........
........
......WO
...O.OWO
...OOOWO
...O.OWO
......WO
........
```

Frame 24

```
........
........
.......W
......OW
....OOOW
......OW
.......W
........
```

Frame 25

```
........
........
........
.....O.O
.....OOO
.....O.O
........
........
```

Frame 26

```
........
........
........
........
......OO
........
........
........
```

Frame 27

```
........
........
........
.......O
.......O
.......O
........
........
```

Frame 28

```
........
........
........
........
........
........
........
........
```

Frame 29

```
........
........
........
........
........
........
........
........
```

Frame 30

```
........
........
........
........
........
........
........
........
```

## Ghost (31 frames)

Set `stories`, animation `ghost`. He fades in through three dim whites (1–3) and looks ahead (4–5), then left (6–9), then right (10–16). He floats one column to the right in frames 11 to 17 and is back at the left from 18. He ducks (20), leaps up to fill the whole panel (21–26) and fades out (27–30). Frame 31 is empty.

Frame 1

```
..111...
.11111..
11.1.11.
11.1.11.
1111111.
1111111.
11.1.11.
........
```

Frame 2

```
..222...
.22222..
22.2.22.
22.2.22.
2222222.
2222222.
2.222.2.
........
```

Frame 3

```
........
..333...
.33333..
33.3.33.
33.3.33.
3333333.
3333333.
33.3.33.
```

Frame 4

```
........
..WWW...
.WWWWW..
WW.W.WW.
WW.W.WW.
WWWWWWW.
WWWWWWW.
W.WWW.W.
```

Frame 5

```
..WWW...
.WWWWW..
WW.W.WW.
WW.W.WW.
WWWWWWW.
WWWWWWW.
WW.W.WW.
........
```

Frame 6

```
..WWW...
.WWWWW..
W.W.WWW.
W.W.WWW.
WWWWWWW.
WWWWWWW.
W.WWW.W.
........
```

Frame 7

```
........
..WWW...
.WWWWW..
W.W.WWW.
W.W.WWW.
WWWWWWW.
WWWWWWW.
WW.W.WW.
```

Frame 8

```
........
..WWW...
.WWWWW..
W.W.WWW.
W.W.WWW.
WWWWWWW.
WWWWWWW.
W.WWW.W.
```

Frame 9

```
..WWW...
.WWWWW..
W.W.WWW.
W.W.WWW.
WWWWWWW.
WWWWWWW.
WW.W.WW.
........
```

Frame 10

```
..WWW...
.WWWWW..
WWW.W.W.
WWW.W.W.
WWWWWWW.
WWWWWWW.
WW.W.WW.
........
```

Frame 11

```
...WWW..
..WWWWW.
.WWW.W.W
.WWW.W.W
.WWWWWWW
.WWWWWWW
.W.WWW.W
........
```

Frame 12

```
........
...WWW..
..WWWWW.
.WWW.W.W
.WWW.W.W
.WWWWWWW
.WWWWWWW
.WW.W.WW
```

Frame 13

```
........
...WWW..
..WWWWW.
.WWW.W.W
.WWW.W.W
.WWWWWWW
.WWWWWWW
.W.WWW.W
```

Frame 14

```
...WWW..
..WWWWW.
.WWW.W.W
.WWW.W.W
.WWWWWWW
.WWWWWWW
.WW.W.WW
........
```

Frame 15

```
...WWW..
..WWWWW.
.WWW.W.W
.WWW.W.W
.WWWWWWW
.WWWWWWW
.W.WWW.W
........
```

Frame 16

```
........
...WWW..
..WWWWW.
.WWW.W.W
.WWW.W.W
.WWWWWWW
.WWWWWWW
.WW.W.WW
```

Frame 17

```
........
...WWW..
..WWWWW.
.WW.W.WW
.WW.W.WW
.WWWWWWW
.WWWWWWW
.W.WWW.W
```

Frame 18

```
........
..WWW...
.WWWWW..
WW.W.WW.
WW.W.WW.
WWWWWWW.
WWWWWWW.
W.WWW.W.
```

Frame 19

```
..WWW...
.WWWWW..
WW.W.WW.
WW.W.WW.
WWWWWWW.
WWWWWWW.
WW.W.WW.
........
```

Frame 20

```
........
........
........
.WWWWW..
WW.W.WW.
WWWWWWW.
WWWWWWW.
W.WWW.W.
```

Frame 21

```
.WWWWWW.
WWWWWWWW
W..WW..W
W..WW..W
WWWWWWWW
WWW..WWW
WWW..WWW
WW.WW.WW
```

Frame 22

```
.WWWWWW.
WWWWWWWW
W..WW..W
W..WW..W
WWWWWWWW
WWW..WWW
WWW..WWW
W.WWWW.W
```

Frame 23

```
.WWWWWW.
WWWWWWWW
W..WW..W
W..WW..W
WWWWWWWW
WWW..WWW
WWW..WWW
WW.WW.WW
```

Frame 24

```
.WWWWWW.
WWWWWWWW
W..WW..W
W..WW..W
WWWWWWWW
WWW..WWW
WWW..WWW
W.WWWW.W
```

Frame 25

```
.WWWWWW.
WWWWWWWW
W..WW..W
W..WW..W
WWWWWWWW
WWW..WWW
WWW..WWW
WW.WW.WW
```

Frame 26

```
.WWWWWW.
WWWWWWWW
W..WW..W
W..WW..W
WWWWWWWW
WWW..WWW
WWW..WWW
W.WWWW.W
```

Frame 27

```
..WWW...
.WWWWW..
WW.W.WW.
WW.W.WW.
WWWWWWW.
WWWWWWW.
WW.W.WW.
........
```

Frame 28

```
..333...
.33333..
33.3.33.
33.3.33.
3333333.
3333333.
3.333.3.
........
```

Frame 29

```
........
..222...
.22222..
22.2.22.
22.2.22.
2222222.
2222222.
22.2.22.
```

Frame 30

```
........
..111...
.11111..
11.1.11.
11.1.11.
1111111.
1111111.
1.111.1.
```

Frame 31

```
........
........
........
........
........
........
........
........
```
