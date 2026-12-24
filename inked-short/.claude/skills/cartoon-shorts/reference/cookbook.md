# Cookbook

Small scenes that work as they stand. Each one is also a file in `cookbook/`. Take the part you need into your own scene. Pictures of all of them: `reference/cookbook.jpg`, in the same order, two recipes to a row.

## camera_moves: Camera moves

The camera rests or creeps, then flies to the next framing in about a second. `t` is the moment it arrives, `move` how long it flies, `ease` "soft" starts and stops gently.
`via` bends the way (round a person), `roll` leans a little, `creep` is metres a second toward the picture after the arrival (minus = away).

```cpp
RK_SCENE(camera_moves) {
  Film f; f.to = 5; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city", .time = "morning"}); w->add(cityStreet());
  auto ivy = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {-1, WALK_Y, 7.4}, .base = PI})); w->add(ivy->node);
  ivy->key({.t = 0, .dur = 0, .face = "content", .pose = "handOnHip"}).key({.t = 1.9, .dur = 0.08, .face = "spot"}).key({.t = 3.6, .dur = 0.1, .face = "laugh", .pose = "relaxed", .tilt = 5}); ivy->live(*w);
  w->add(parked({{-9, 0, 4.35, 0, "#1f4fa8", "sedan"}, {8, 0, 4.35, 0, "#8a1a26", "van"}})); w->nearShadow = {{-1, 0.5, 7}, 14};
  w->camera = cameraPath({
      {.t = 0, .p = {3.5, 4.6, -3.5}, .look = vec3{-1, 1.6, 8}, .fov = 72},                                                       // high and wide: where are we
      {.t = 1.4, .p = {-0.2, 1.45, 4.2}, .look = vec3{-1, 1.3, 7.4}, .fov = 70, .move = 1.2, .creep = 0.15, .ease = "soft"},          // down to her
      {.t = 3.0, .p = {-2.9, 1.5, 5.6}, .look = vec3{-1, 1.35, 7.4}, .roll = 0.02, .fov = 70, .move = 0.9, .creep = 0.05, .ease = "soft", .via = vec3{-1.9, 1.45, 4.6}},  // round her
      {.t = 4.2, .p = {-1.35, 1.5, 5.75}, .look = vec3{-1, 1.42, 7.4}, .fov = 68, .move = 0.8, .creep = 0.1, .ease = "soft"}});     // close
  return f;
}
```

## flash: A flash, and everybody reacts

A flash is one full frame and four that die away. It lights the star, a short lamp and a little of the whole picture. Pigeons take off, the face follows two frames later.
`track` is a smooth value through (second, value) pairs: handy for anything that moves.

```cpp
namespace {
constexpr double FLASH = 0.8;
double flashAt(double t, double f) { static const double left[] = {1, 0.62, 0.34, 0.15, 0.05}; int n = (int)std::floor((t - f) * 30 + 1e-6); return t < f || n > 4 ? 0 : left[n]; }
double track(const std::vector<std::pair<double, double>>& k, double t) { if (t <= k.front().first) return k.front().second; for (size_t i = 1; i < k.size(); i++) if (t < k[i].first) return lerp(k[i - 1].second, k[i].second, smoothstep(k[i - 1].first, k[i].first, t)); return k.back().second; }
}  // namespace

RK_SCENE(flash) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"}); w->add(cityStreet());
  auto box = std::make_shared<SpeedCamera>(speedCamera(2.3, 0.35)); box->node->pos = {-1.5, WALK_Y, -7.0}; w->add(box->node);
  auto birds = pigeons({{0.4, WALK_Y, -7.3}, {-0.4, WALK_Y, -7.9}, {1.4, WALK_Y, -8.0}}); w->add(birds.node); auto star = std::make_shared<Star>(8, true); w->add(star->node);
  auto max = w->keep(std::make_shared<Actor>("max", ActorOpt{.at = {1.1, WALK_Y, -7.0}, .base = PI / 2 + 0.3})); w->add(max->node);
  max->key({.t = 0, .dur = 0, .face = "content", .pose = "pockets", .yaw = 0.2}).key({.t = FLASH + 0.07, .dur = 0.06, .face = "shock", .pop = 1}).key({.t = FLASH + 0.1, .dur = 0.14, .ease = "back", .pose = "armsUp", .lean = 6});
  max->key({.t = 1.7, .dur = 0.12, .face = "angry", .yaw = -0.5}).key({.t = 1.75, .dur = 0.16, .pose = "hipsHands", .lean = 0}); max->blink({0.4, 1.68}); max->live(*w);
  w->tick([=](double t, World& q) { double k = flashAt(t, FLASH); birds.put(t, FLASH); box->flash(k); q.flash = 0.3 * k; q.lamps.clear(); if (k > 0) q.lamps.push_back({box->node->pos + box->node->rot * (box->lens + vec3{0.8, 0, 0}), {0.9, 0.95, 1}, 7 * k, 8}); });
  w->lateTick([=](double t, World& q) { star->show(flashAt(t, FLASH), box->node->pos + box->node->rot * box->lens, 1.4, q, 0.12); });   // late = after the camera is placed
  w->nearShadow = {{0, 0.5, -7}, 12};
  w->camera = [](double t, Camera& c) { double k = track({{1.0, 0}, {1.7, 1}}, t); c.pos = mix(vec3{2.9, 1.5, -3.6}, vec3{2.35, 1.5, -4.9}, k); c.lookAt(mix(vec3{0.0, 1.5, -7}, vec3{0.95, 1.38, -7}, k)); c.fov = 70; };
  return f;
}
```

## foggy_morning: A whole little story in fog, four shots

Ivy waits, hears steps, a dark shape comes out of the fog, she panics. It is only Gus, and he waves.
The dark shape: heavier fog (`strength` 2.4), dark face colours for this shot, the sun behind him. Everybody who is not in a shot is parked 40 m away.

```cpp
namespace {
constexpr double Z = -7.4;   // the pavement by the square
struct Stage { std::shared_ptr<World> w; std::shared_ptr<Actor> ivy, gus; };

Stage stage(vec3 ivyAt, double ivyBase, vec3 gusAt, double fog = 1) {
  Stage s; s.w = std::make_shared<World>("dawn"); World& w = *s.w;
  w.sun({0.5, 0.35, -0.6}); breathe(w, {.place = "city", .time = "morning", .weather = "foggy", .strength = fog});
  w.add(cityStreet()); w.add(parked({{-9, 0, 4.35, 0, "#1f4fa8", "sedan"}, {-2, 0, 4.35, 0, "#8a1a26", "estate"}}));
  s.ivy = w.keep(std::make_shared<Actor>("ivy", ActorOpt{.at = ivyAt, .base = ivyBase})); w.add(s.ivy->node);
  s.gus = w.keep(std::make_shared<Actor>("gus", ActorOpt{.at = gusAt, .base = PI / 2})); w.add(s.gus->node);
  w.nearShadow = {{ivyAt.x, 0.5, Z}, 12}; return s;
}
void run(Stage& s, std::vector<Stop> cam) { s.ivy->live(*s.w); s.gus->live(*s.w); s.w->camera = cameraPath(std::move(cam)); }

std::shared_ptr<World> waitShot() {
  Stage s = stage({0, WALK_Y, Z}, PI / 2, {-40, WALK_Y, Z});
  s.ivy->key({.t = 0, .dur = 0, .face = "tired", .pose = "holdPhone", .gaze = vec2{0, 0.6}, .pitch = 0.3});
  s.ivy->key({.t = 1.2, .dur = 0.08, .face = "suspicious", .gaze = vec2{-0.9, 0}}).key({.t = 1.28, .dur = 0.18, .ease = "back", .yaw = -0.7, .pitch = 0, .tilt = -3});
  s.ivy->blink({0.5, 1.17}); run(s, {{.t = 0, .p = {2.6, 1.4, Z - 0.7}, .look = vec3{0, 1.25, Z}, .fov = 70, .creep = 0.12}}); return s.w;
}
std::shared_ptr<World> shapeShot() {
  Stage s = stage({40, WALK_Y, Z}, PI / 2, {-20, WALK_Y, Z}, 2.4); FaceLight& F = s.w->look.face; F.key = "#3a3a46"; F.shade = "#22222c"; F.body = 1; F.bodyCol = "#14141c"; F.cast = "#000000"; F.amt = 1; s.w->sun({-0.8, 0.5, 0.2});   // only a dark shape
  s.gus->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "relaxed"}).key({.t = 0.001, .dur = 3, .ease = "linear", .at = vec3{-14.6, WALK_Y, Z}, .walk = 1});
  s.w->nearShadow = {{-15, 0.5, Z}, 14}; run(s, {{.t = 0, .p = {-10.6, 1.0, Z - 0.3}, .look = vec3{-15, 1.35, Z - 0.05}, .fov = 66, .creep = 0.1}}); return s.w;
}
std::shared_ptr<World> panicShot() {
  Stage s = stage({0, WALK_Y, Z}, PI / 2, {-40, WALK_Y, Z});
  s.ivy->key({.t = 0, .dur = 0, .face = "spot", .pose = "relaxed", .gaze = vec2{-0.7, 0}, .yaw = -0.5});
  s.ivy->key({.t = 0.45, .dur = 0.06, .face = "shock", .pop = 1}).key({.t = 0.5, .dur = 0.16, .ease = "back", .pose = "armsUp", .lean = 5}).key({.t = 1.1, .dur = 0.08, .face = "nervousPeak", .sweat = 1, .shake = 1.4});
  s.ivy->blink({0.42}); run(s, {{.t = 0, .p = {1.75, 1.45, Z - 0.7}, .look = vec3{0, 1.3, Z}, .fov = 70, .creep = 0.12}}); return s.w;
}
std::shared_ptr<World> reliefShot() {
  Stage s = stage({-1.0, WALK_Y, Z + 0.55}, 0.4, {-3.6, WALK_Y, Z - 0.35});
  s.gus->key({.t = 0, .dur = 0, .face = "happy", .pose = "relaxed"}).key({.t = 0.001, .dur = 0.9, .ease = "linear", .at = vec3{-2.4, WALK_Y, Z - 0.35}, .walk = 1}).key({.t = 0.95, .dur = 0.16, .pose = "wave", .talk = "happy", .pop = 0.4});
  s.ivy->key({.t = 0, .dur = 0, .face = "nervousPeak", .pose = "armsUp", .yaw = 0.3, .shake = 1}).key({.t = 1.35, .dur = 0.12, .face = "relieved", .sweat = 0, .shake = 0}).key({.t = 1.42, .dur = 0.25, .pose = "slump"});
  s.ivy->blink({1.32}); run(s, {{.t = 0, .p = {1.15, 1.4, Z - 0.75}, .look = vec3{-1.6, 1.2, Z + 0.12}, .fov = 70, .creep = 0.08}}); return s.w;
}
}  // namespace

RK_SCENE(foggy_morning) { return joinShots({{"wait", 2.0, waitShot}, {"shape", 2.2, shapeShot}, {"panic", 1.8, panicShot}, {"relief", 2.6, reliefShot}}); }
```

## own_place: A place of your own, outdoors

Big ground, a path, a few trees, a fence that runs to the horizon and stones: enough for a landscape. Sizes are metres. `bake` joins everything that never moves.
Close things carry the detail, far things stay simple. Something that repeats into the distance shows the depth.

```cpp
RK_SCENE(own_place) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("golden"); w->sun({0.7, 0.4, 0.5});
  breathe(*w, {.place = "field"});
  Mat grass = surf("#6f8a35", {.pattern = Pat::Grass}), earth = surf("#a9794a", {.pattern = Pat::Dirt}), wood = surf("#6b4d36", {.pattern = Pat::Planks}), rock = surf("#8b8f94", {.pattern = Pat::Rock});
  N set = group(); rng r(4);
  set->add(box({700, 0.4, 700}, {0, -0.2, 0}, grass)); set->add(box({2.4, 0.4, 300}, {-0.4, -0.185, -140}, earth));   // the path lies 1.5 cm higher
  for (int i = 0; i < 26; i++) { double z = 1 - i * 2.6; set->add(box({0.14, 1.15, 0.14}, {2.1, 0.57, z}, wood)); if (i) for (double y : {0.45, 0.9}) set->add(box({0.06, 0.12, 2.6}, {2.1, y, z + 1.3}, wood)); }
  for (int i = 0; i < 30; i++) { double s = 0.12 + 0.3 * r(); auto m = mesh(sphereGeo(1, 9, 6), rock, {(r() < 0.5 ? -1 : 1) * (2.6 + 9 * r()), s * 0.2, 1 - 40 * r()}); m->scl = {s * 1.4, s * 0.8, s}; m->rot = euler(0, r() * 6, 0); set->add(m); }
  w->add(bake(set));
  for (int i = 0; i < 9; i++) w->add(tree({(i % 2 ? 1 : -1) * (4.5 + 5 * r()), 0, -6.0 - 8 * i}, {.h = 5 + 2 * r(), .seed = i + 2., .detail = i < 2 ? 0.8 : 0.4}));
  auto gus = w->keep(std::make_shared<Actor>("gus", ActorOpt{.at = {-0.4, 0, -2.4}})); w->add(gus->node);
  gus->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed"}).key({.t = 0.001, .dur = 2, .ease = "linear", .at = vec3{-0.4, 0, -0.2}, .walk = 1});
  gus->key({.t = 2.05, .dur = 0.16, .face = "happy", .pose = "hipsHands", .pop = 0.5}); gus->live(*w);
  w->nearShadow = {{0, 0, -1}, 14}; w->farShadow = {{0, 0, -40}, 130, 420};
  w->camera = cameraPath({{.t = 0, .p = {0.5, 1.35, 3.6}, .look = vec3{-0.3, 1.45, -3}, .fov = 68, .creep = -0.1}});   // a slow pull keeps his feet and head in the picture
  return f;
}
```

## rainy_night: Night, rain and lamplight

The look "street" is a city at night. `w->lamps` are small lights with a visible pool: at most eight, warm against the blue. Rain comes from the air.
Other weather in the same place: "foggy", "snow", "windy", "hazy". Other hours: look "dawn", "golden", "dusk" with the same street.

```cpp
RK_SCENE(rainy_night) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("street");
  w->look.face.cast = "#f3dcc4";                                                                                  // he walks in the shade of the awnings: this keeps his face bright and warm
  breathe(*w, {.place = "city", .time = "night", .weather = "rain", .strength = 1.4}); w->add(cityStreet());
  for (double x : {-9., -2.8, 0.2, 9.}) w->lamps.push_back({{x, 2.7, 6.7}, hex("#ffc070"), 3.4, 9});            // over the pavement, in front of the shops
  auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {-3.2, WALK_Y, 8.3}, .base = PI / 2})); w->add(leo->node);
  leo->key({.t = 0, .dur = 0, .face = "tired", .pose = "pockets"}).key({.t = 0.001, .dur = 3, .ease = "linear", .at = vec3{0.1, WALK_Y, 8.3}, .walk = 1});
  leo->key({.t = 1.5, .dur = 0.1, .face = "stern", .gaze = vec2{0, -0.9}}).key({.t = 1.6, .dur = 0.2, .pitch = -0.3}); leo->blink({0.8, 1.48}); leo->live(*w);
  w->add(parked({{-9, 0, 4.35, 0, "#1f4fa8", "sedan"}, {7, 0, 4.35, 0, "#8a1a26", "estate"}})); w->nearShadow = {{-1, 0.5, 7}, 14};
  w->camera = [](double t, Camera& c) { double x = -3.2 + 1.1 * t; c.pos = {x + 2.1, 1.35, 6.4}; c.lookAt({x + 0.1, 1.3, 8.3}); c.fov = 72; };   // walks along with him
  return f;
}
```

## room: A room, and somebody at a table

Four walls are not needed: build only what the camera sees. The look "roomNight" is blue, one warm lamp on the table makes the picture. Air "room" adds specks in the light.
`gripR` pins a hand to a point in the room, here the mug.

```cpp
RK_SCENE(room) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("roomNight"); breathe(*w, {.place = "room"});
  Mat paint = surf("#7d8fb0"), floor = surf("#8a5a3c", {.pattern = Pat::Planks, .w = 1.8, .h = 0.16}), wood = surf("#9a6a42", {.pattern = Pat::Planks, .w = 1.6, .h = 0.2}), dark = surf("#3a2a28"), white = surf("#f2ead8"), red = surf("#d8432e");
  N set = group();
  set->add(box({9, 0.2, 9}, {0, -0.1, 0}, floor)); set->add(box({9, 0.14, 0.05}, {0, 0.07, -2.17}, white));                     // floor and skirting board
  set->add(wall(-4.5, 4.5, 0, 4.4, -2.2, {{0.75, 1.0, 2.1, 2.5}}, 0.2, paint));                                                  // back wall with a hole for the window
  for (double x : {0.75, 1.425, 2.1}) set->add(box({0.07, 1.57, 0.08}, {x, 1.75, -2.18}, white)); for (double y : {1.0, 1.75, 2.5}) set->add(box({1.42, 0.07, 0.08}, {1.425, y, -2.18}, white));
  Tex poster = tex(256, 360, [](Canvas& c) { c.fillStyle("#f0c33c"); c.fillRect(0, 0, 256, 360); c.fillStyle("#b8342f"); c.beginPath(); c.arc(128, 135, 78, 0, 2 * PI); c.fill(); c.font("Anton-Regular", 74); c.textAlign("center"); c.fillStyle("#23202c"); c.fillText("SOUP", 128, 310); });
  set->add(box({0.72, 1.0, 0.03}, {-1.35, 1.95, -2.18}, dark)); set->add(decal(poster, 0.64, 0.92, {-1.35, 1.95, -2.16}));
  set->add(box({1.9, 0.07, 0.85}, {0, 0.76, 0.35}, wood, {.r = 0.02})); for (double x : {-0.85, 0.85}) for (double z : {0.02, 0.68}) set->add(box({0.07, 0.74, 0.07}, {x, 0.37, z}, dark));
  set->add(mesh(cylinderGeo(0.055, 0.05, 0.12, 20), red, {0.27, 0.855, 0.42}));                                                  // the mug
  set->add(mesh(cylinderGeo(0.09, 0.10, 0.03, 20), dark, {-0.62, 0.81, 0.3})); set->add(bar({-0.62, 0.8, 0.3}, {-0.62, 1.12, 0.3}, 0.025, dark, true)); set->add(mesh(coneGeo(0.17, 0.2, 24, true), surf("#ffd68a", {.emit = 0.7, .side = Side::Double}), {-0.62, 1.2, 0.3}));
  w->add(bake(set)); w->lamps = {{{-0.6, 1.3, 0.55}, hex("#ffb45e"), 0.75, 5}};
  auto leo = w->keep(std::make_shared<Actor>("leo", ActorOpt{.at = {0, 0, -0.25}})); w->add(leo->node);                          // he stands behind the table
  leo->key({.t = 0, .dur = 0, .face = "tired", .pose = "relaxed", .gripR = vec3{0.27, 0.86, 0.45}});
  leo->key({.t = 1.0, .dur = 0.08, .face = "spot", .gaze = vec2{0.95, -0.3}}).key({.t = 1.08, .dur = 0.16, .ease = "back", .yaw = 0.6, .tilt = -4}).key({.t = 1.9, .dur = 0.1, .face = "nervous", .shake = 1});
  leo->blink({0.5, 0.97, 1.88}); leo->live(*w); w->nearShadow = {{0, 0.5, 0}, 10};
  w->camera = cameraPath({{.t = 0, .p = {0.25, 1.5, 2.75}, .look = vec3{0, 1.28, 0}, .fov = 64, .creep = 0.14}});
  return f;
}
```

## shockwave: A shockwave that everybody feels

`Shockwave` races over the ground, `Debris` whirls away when the front gets there, `Kick` shoves the camera. `reaches(place)` tells when the front is at somebody: that is when the reaction starts.
The same parts (and dust for wheels, streaks for a fast car) are in `kit/blast.h`.

```cpp
RK_SCENE(shockwave) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"}); w->add(cityStreet());
  const vec3 home{-1.0, WALK_Y, 7.6}, lens{-0.5, 1.45, 3.9};
  auto wave = w->keep(std::make_shared<Shockwave>(ShockOpt{.at = {9, 0, 1.0}, .start = 0.7})); w->add(wave->node);
  auto bits = w->keep(std::make_shared<Debris>(DebrisOpt{.at = {0, 0, 5}, .half = {8, 4}, .lens = lens}, *wave)); w->add(bits->node);
  const double hit = wave->reaches(home); const Kick kick{.at = wave->reaches(lens), .power = 0.1};
  auto gus = w->keep(std::make_shared<Actor>("gus", ActorOpt{.at = home, .base = PI})); w->add(gus->node);
  gus->key({.t = 0, .dur = 0, .face = "content", .pose = "pockets"}).key({.t = hit - 0.12, .dur = 0.08, .face = "spot", .gaze = vec2{-0.9, 0}});   // -0.9: +x is on the left here
  gus->key({.t = hit, .dur = 0.06, .face = "wince", .pop = 1}).key({.t = hit, .dur = 0.12, .ease = "back", .pose = "armsUp", .tilt = 9, .lean = 16, .wind = 1});
  gus->key({.t = hit + 0.8, .dur = 0.2, .pose = "slump", .tilt = 0, .lean = 0, .wind = 0}).key({.t = hit + 0.85, .dur = 0.08, .face = "notice"}); gus->live(*w);
  w->lateTick([=](double t, World& q) { wave->show(t, q); bits->show(t, q); }); w->nearShadow = {{-1, 0.5, 6.5}, 14};
  w->camera = [=](double t, Camera& c) { c.pos = lens + kick(t); c.lookAt({-0.95, 1.25, 7.6}, kick.roll(t)); c.fov = 70; };
  return f;
}
```

## talk: Somebody tells us something

`talk` moves the mouth, about eight shapes a second. Small head moves every half second keep the figure alive, the camera pushes in slowly and evenly (`creep`).
The caption changes with the voice: one or two words, seconds of the film.

```cpp
RK_SCENE(talk) {
  Film f; f.to = 3; auto w = f.world = std::make_shared<World>("cityDay");
  w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"}); w->add(cityStreet());
  auto ivy = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {-1, WALK_Y, 7.4}, .base = PI})); w->add(ivy->node);   // base = PI: she faces the road, and us
  ivy->key({.t = 0, .dur = 0, .face = "talk", .pose = "relaxed", .talk = "calm"});
  ivy->key({.t = 0.4, .dur = 0.16, .yaw = 0.2, .tilt = 4}).key({.t = 0.9, .dur = 0.14, .pose = "point", .yaw = 0.35, .tilt = -2});
  ivy->key({.t = 1.6, .dur = 0.16, .pose = "handOnHip", .yaw = -0.1, .tilt = 3});
  ivy->key({.t = 2.2, .dur = 0.08, .face = "smug", .talk = "off"});                                 // done talking: a look that says it all
  ivy->blink({0.7, 2.18}); ivy->live(*w);
  w->nearShadow = {{-1, 0.5, 7}, 12};
  w->camera = cameraPath({{.t = 0, .p = {-0.35, 1.45, 4.6}, .look = vec3{-0.95, 1.3, 7.4}, .fov = 70, .creep = 0.2}});
  f.captions = {{"I", 0, 0.2}, {"found", 0.2, 0.45}, {"the best", 0.45, 0.9}, {"bakery", 0.9, 1.35}, {"in town.", 1.35, 2.2}};
  return f;
}
```

## two_people: Two people, three shots

Each shot is its own world with its own clock. A shared function builds the place and both people, so nothing jumps at a cut.
Lengths and speeds stand in two_people_timing.txt. Whoever listens keeps acting: a blink, a glance, an eyebrow.

```cpp
namespace {
struct Stage { std::shared_ptr<World> w; std::shared_ptr<Actor> max, gus; };
/** The pavement in front of a bakery with both of them. Looking toward +z, +x is on the left of the picture. Keys are added per shot. */
Stage stage() {
  Stage s; s.w = std::make_shared<World>("taxiDay"); World& w = *s.w; w.sun({0.6, 0.55, -0.65});
  breathe(w, {.place = "city", .time = "golden"}); w.add(cityStreet());
  s.max = w.keep(std::make_shared<Actor>("max", ActorOpt{.at = {-1.75, WALK_Y, 7.3}, .base = PI - 0.9}));   // turned toward each other and a little toward us
  s.gus = w.keep(std::make_shared<Actor>("gus", ActorOpt{.at = {-0.25, WALK_Y, 7.3}, .base = PI + 0.9}));
  w.add(s.max->node); w.add(s.gus->node); w.nearShadow = {{-1, 0.5, 7}, 12}; return s;
}
void run(Stage& s, std::vector<Stop> camera) { s.max->live(*s.w); s.gus->live(*s.w); s.w->camera = cameraPath(std::move(camera)); }

std::shared_ptr<World> bothShot() {
  Stage s = stage();
  s.max->key({.t = 0, .dur = 0, .face = "happy", .pose = "wave", .yaw = -0.6, .talk = "happy"}).key({.t = 1.0, .dur = 0.16, .pose = "relaxed"});
  s.gus->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "pockets", .yaw = 0.6}).key({.t = 1.2, .dur = 0.14, .face = "suspicious", .tilt = 5});
  run(s, {{.t = 0, .p = {-0.8, 1.4, 4.0}, .look = vec3{-1, 1.2, 7.3}, .fov = 68, .creep = 0.15}}); return s.w;
}
std::shared_ptr<World> maxCloseShot() {
  Stage s = stage();
  s.max->key({.t = 0, .dur = 0, .face = "grin", .pose = "relaxed", .yaw = -0.45}).key({.t = 0.5, .dur = 0.16, .pose = "shrug", .tilt = -5});
  s.gus->key({.t = 0, .dur = 0, .face = "suspicious", .pose = "pockets", .yaw = 0.6}); s.max->blink({0.35});
  run(s, {{.t = 0, .p = {-1.0, 1.5, 5.5}, .look = vec3{-1.62, 1.42, 7.3}, .fov = 66, .creep = 0.12}}); return s.w;
}
std::shared_ptr<World> gusCloseShot() {
  Stage s = stage();
  s.max->key({.t = 0, .dur = 0, .face = "grin", .pose = "shrug", .yaw = -0.45});
  s.gus->key({.t = 0, .dur = 0, .face = "deadpan", .pose = "pockets", .yaw = 0.5}).key({.t = 0.7, .dur = 0.1, .ease = "back", .face = "surprised", .pop = 0.6}); s.gus->blink({0.66});
  run(s, {{.t = 0, .p = {-0.9, 1.45, 5.5}, .look = vec3{-0.32, 1.3, 7.3}, .fov = 66, .creep = 0.12}}); return s.w;
}
}  // namespace

RK_SCENE(two_people) { return joinShots({{"both", 1.8, bothShot}, {"max", 1.3, maxCloseShot}, {"gus", 1.5, gusCloseShot}}); }
```
