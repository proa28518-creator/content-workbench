# Directing

## Where things are

Metres. `x` runs along the street, `y` is up, `z` runs across it. The camera looks where you point it.

**Left and right.** Looking toward +z (at the shops), +x is on the LEFT of the picture. Looking toward -z (at the square), +x is on the right. Looking toward -x (down the street), +z is on the left.

### The street, `cityStreet()`

Road surface y = 0, pavement `WALK_Y` = 0.15. One-way: all traffic runs toward +x.

| z | What |
|---|---|
| 9.7 | the sunny shop fronts (from x = -39 to 61), seen by a camera that looks toward +z |
| 5.5 to 9.7 | pavement in front of the shops. Good place for people: z = 7.2 to 8.4 |
| 4.35 | parked cars, `parked({{x, 0, 4.35, 0, "#1f4fa8", "sedan"}})` |
| 0.25 | far lane |
| -3.35 | near lane, for the hero's car |
| -5.5 to -9.7 | pavement by the square. Good place for people: z = -6.6 to -8 |
| -11 and beyond | square with lawn, trees and a railing, from x = -11 to 44 |

Cross streets at x = -44 and x = 66.

Shops from x = -12 on: books (-12 to -5), bakery (-5 to 2), socks (2 to 9), flowers (9 to 16), tools (16 to 24), records (24 to 32), tailor (32 to 39), noodles (39 to 46).

**What stands on the pavements** (keep people, cars and the camera's line of sight clear of it):

- Shop side: trees at z 6.85, x = -23, -13, -3, 7.5, 18, 28.5, 39. Lamps at z 6.1, x = -8, 23, 45. Parking meters at z 5.9, every 6.2 m: x = -11.4, -5.2, 1, 7.2, 13.4, 19.6, 25.8. Benches at z 6.5, x = 12.5, 44.5. Letter box x = 3.5, bin x = -5.6, hydrant x = 26.
- Square side: trees at z -6.85, x = -20, -8.5, 25.5, 36.5. Lamps at z -6.1, x = -26, 5.6, 32.5. Hydrant x = 3.6, bin x = 7.4 and 30, letter box x = 10.8, newspaper box x = 15.2, speed sign x = 19.5, meters x = -14.5, 13, 38.5 (all at z about -6.4). Speed camera spot, kept free: (0, 0.15, -6.15).

Free stretches: shop side x = -2.2 to 0.5 (bakery) and 9 to 12; square side x = -7 to 2.5.

### Other places

Build them in the scene from `box`, `bar`, `wall`, `mesh(...)`, `tree(...)`, and `bake()` what never moves. Three things make a place: a ground with a pattern, one row that runs to the horizon (posts, trees, houses), two or three close things. `cookbook/own_place.cpp` and `cookbook/room.cpp` show both kinds. Buildings also exist one by one: `front`, `building`, `tower` in `kit/city.h`.

## Framing

People are about 1.85 m tall with hair; the middle of the head is at 1.5 m above the ground they stand on (1.4 for gus and ivy). A head is 0.6 m wide.

Width of the picture at distance `d`: `1.125 * tan(fov / 2) * d`. With `.fov = 70` that is `0.79 * d`:

| Shot | Distance | Head in the picture |
|---|---|---|
| the place, somebody small in it | 7 m and more | under 11 % |
| whole figure with room around it, two people | 3.5 m | 22 % |
| whole figure, for walking, talk and gestures | 2.6 m | 29 % |
| cut below the knees, for a reaction | 1.9 m | 40 % |
| face, for one short beat | 1.4 m | 54 % |

- Camera height 1.3 to 1.5 m. Look at a point a little below the face (y = 1.2 to 1.35 for a standing person): then the head sits just above the middle and the captions have room.
- Stand the camera a little to the side (0.4 to 0.8 m), never exactly in front: depth shows and the wall behind runs away.
- Down the street is the deepest background: camera and person on the pavement, look along x.
- Two people: both turned toward each other and a little to us, 1.5 m apart, camera 3.3 m away. For their close shots stay on the same side of the line between them.

## People

`max` teal jacket, copper hair, glasses. `ivy` coral coat, dark bob. `gus` bald, moustache, mustard cardigan. `leo` curls, striped shirt.

`ActorOpt.base` is where the body faces: 0 = +z, PI / 2 = +x, PI = -z, -PI / 2 = -x. Figures turn most of the way to the camera by themselves.

A key holds only what changes from second `t` on, over `dur` seconds:

| Field | Meaning |
|---|---|
| `.face`, `.pose` | from the library. `.eyes`, `.brows`, `.mouth` change one part |
| `.gaze = vec2{x, y}` | pupils: x -1 = left of the picture, 1 = right; y -1 = up, 1 = down |
| `.yaw`, `.pitch`, `.tilt`, `.lean` | head: yaw -1.5 left to 1.5 right, pitch negative = up, tilt and lean in degrees |
| `.browL`, `.browR` | lift one eyebrow; -26 holds a raised one down for a moment |
| `.at = vec3{...}, .walk = 1` | walk there in `dur` seconds. 1.2 m a second is a stroll, 2 a hurry. Use `.ease = "linear"` |
| `.talk = "calm"` | mouth moves until `"off"`. Also `happy`, `angry`, `shout`, `worried` |
| `.pop = 1` | the head jumps up and settles. For every fright |
| `.sweat`, `.shake`, `.squeeze`, `.wind` | drop at the temple, tremble, hands press the wheel, hair in the wind |
| `.gripL`, `.gripR = vec3{...}` | the hand holds a point in the world: a mug, a door handle, a railing |
| `.handL`, `.handR = vec2{...}` | hand target in figure units from the neck (100 units = 0.28 m) |

Blinks come by themselves. As soon as you place some with `a->blink({0.5, 1.6})`, only yours happen.

People in the background take one line: `walker(*w, "gus", {-12, WALK_Y, 7.2}, {-2, WALK_Y, 7.2}, 1.0);`

### A reaction, frame by frame

30 frames a second, so 0.033 s is one frame.

| When | What | Key |
|---|---|---|
| 0.00 | the eyes find it | `.dur = 0.08, .face = "spot", .gaze = ...` |
| +0.07 | the head follows, a little too far | `.dur = 0.16, .ease = "back", .yaw = ..., .tilt = -3` |
| +0.5 | shut lids for two frames | in `blink({...})`, 0.03 before the next key |
| +0.53 | the face changes | `.dur = 0.06, .face = "shock", .pop = 1` |
| +0.6 | arms and body | `.dur = 0.16, .ease = "back", .pose = "armsUp", .lean = -5` |
| +1.6 | what is left of it | `.face = "nervous", .sweat = 1, .shake = 1` |

Give the audience half a second of nothing before the big face, and hold the last face for a second: that is where they laugh.

## Cars and drivers

`auto c = car({.col = "#d9482f"}); w->add(c->node);` The nose points to +x, the driver sits on the -z side. The driver goes into the car, not into the world: `ActorOpt{.at = c->hip, .seated = true, .armsFront = 0.12}`, `c->node->add(a->node)`, pose `drive`, then `seatDriver(*a, *c)` after the keys and before `live`. His hands follow the wheel by themselves.

Every frame, in `w->tick`: `c->put(x, 0, LANE, 0); c->roll(x); c->spinBlur(Car::spinAt(speed)); c->steer(...)`, a bump of 4 mm so the car lives, and `nearShadow.at` goes along with it. A brake: `brakelights(1)` and a dive, `c->node->rot = quat::axis({0, 0, 1}, -0.1 * k)`.

Cameras that work: at the kerb, 5 m ahead of the car, turning with it (template `driver`, shot `pass`); through the open window at `{x + 0.40, 1.40, LANE - 1.20}` looking at `{x + 0.02, 1.06, LANE - 0.33}` (shot `window`). For the window shot set `look.hazeLen = 38` and `look.hazeFrom = look.hazeThin = 0`, so that the background turns pale and the face stays clear. Speeds: 6 slow, 9 normal, 14 too fast.

Traffic: `parked({...})` for the kerb, `trafficCar("van", "#d3d6de")` for one that you move in a tick.

## Things that happen

`Star` (`kit/fx.h`) is a flash or a glint of the sun; `pigeons` (`kit/city.h`) fly off when something scares them; blasts, dust, papers and hats that whirl away and a kicked camera are in `kit/blast.h`. Each has a recipe in the cookbook. Cause first, then the reaction: 2 to 4 frames later for the eyes, more for people further away.

## Camera

`cameraPath({...})` takes stops. `.t` = moment of arrival, `.move` = seconds of flight, `.creep` = metres a second toward the picture afterwards, `.ease = "soft"` for flights, `.via` bends the way. Good values: a flight 0.8 to 1.2 s, creep 0.1 to 0.2, a push that makes everything one and a half times as large, roll up to 0.03.

For a camera tied to something that moves, write a function: `w->camera = [=](double t, Camera& c) { c.pos = ...; c.lookAt(...); c.fov = 70; };`

Between shots: change the size of the picture clearly (whole figure, then face) or the direction by more than 30 degrees. Two shots that are nearly the same look like a mistake.

A shake: add `0.02 * std::sin(47 * t) * std::exp(-6 * (t - hit))` to the position after the hit.

## Light and air

| Mood | Look | Sun | Air |
|---|---|---|---|
| sunny city | `cityDay` | `{0.45, 0.85, -0.75}` | `{.place = "city"}` |
| warm low sun in the street | `taxiDay` | `{0.6, 0.55, -0.65}` | `{.place = "city", .time = "golden"}` |
| foggy morning street | `cityDay` or `dawn` | `{0.5, 0.35, -0.6}` | `{.place = "city", .time = "morning", .weather = "foggy"}` |
| rainy night | `street` | leave it | `{.place = "city", .time = "night", .weather = "rain"}` plus `w->lamps` |
| snow | `cityDay` | leave it | `{.place = "city", .weather = "snow"}` |
| country | `country` | `{0.5, 0.75, 0.55}` | `{.place = "field"}` |
| evening on the land | `golden` | `{0.7, 0.4, 0.5}` | `{.place = "field"}` |
| office, room at night | `office`, `roomNight` | leave it | `{.place = "room"}` |

- `w->sun(...)` is the direction toward the sun. On the street keep its z negative: then the shop fronts are lit.
- Call `breathe` after the look and the sun are set. `.strength = 1.4` is heavier, `0.6` lighter.
- `w->lamps`: at most eight, `{place, hex("#ffb45e"), strength 0.7 to 3.5, reach in metres}`. Keep one a good metre away from white things, they burn out first.
- A dark, unknown figure: thick fog (`.strength = 2.4`), the sun behind it, and dark face colours for that shot, `FaceLight& F = w->look.face; F.key = "#3a3a46"; F.shade = "#22222c"; F.body = 1; F.bodyCol = "#14141c"; F.cast = "#000000"; F.amt = 1;` as in `cookbook/foggy_morning.cpp`.
- `golden` has a very strong sun: fine for land, too much for white awnings.

## Props and signs

Build from simple bodies with a small rounding: `box({.4, .3, .3}, {x, y, z}, surf("#c83a2e"), {.r = 0.02})`. Patterns are in metres: `surf("#9a6a42", {.pattern = Pat::Planks, .w = 1.6, .h = 0.2})`; add `.local = true` for things that move. Letters: `decal(tex(256, 128, [](Canvas& c) { ... }), width, height, place)`, fonts `ArchivoBlack-Regular`, `Anton-Regular`, `ArchivoNarrow-Bold`, `BarlowCondensed-ExtraBold`, `Arimo-Bold`. Invent names for shops and brands.

Something that moves is its own node and is not baked: keep the `N`, set `node->pos` and `node->rot` in a `tick`. Something thrown: `pos = p0 + v * t + vec3{0, -4.9 * t * t, 0}` until it lands.
