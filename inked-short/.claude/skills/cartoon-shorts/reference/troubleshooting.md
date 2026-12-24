# When something goes wrong

| What you see | Why | What to do |
|---|---|---|
| `designator order` or `out of order` | fields in `{.a = , .b = }` stand in another order than in the header | sort them as in the header |
| `no matching constructor`, `no viable conversion` for `.look`, `.gaze`, `.at` | optional fields need their type | `.look = vec3{0, 1.3, 7}`, `.gaze = vec2{0.5, 0}` |
| `no matching function for call to 'joinShots'` | a shot function is called like something in the system (`wait`, `time`, `pause`, `link`) or does not return `std::shared_ptr<World>` | let its name end in `Shot`: `waitShot` |
| `no face called ...`, `no pose called ...`, `no look called ...` | the name does not exist | the message lists all of them; also in `names.md` |
| `there is no shot called ...` in the timing file | a shot was renamed in one place only | same name in the timing file and in `joinShots` |
| the scene compiles, then stops at once | an actor is used after its shot function ended | `w->keep(std::make_shared<Actor>(...))`; capture shared pointers in ticks by value `[=]`, never `[&]` |
| nobody in the picture | node not added, or `live(*w)` missing | `w->add(a->node)`, then keys, then `a->live(*w)` |
| somebody floats or sinks | wrong ground | `WALK_Y` on the pavement, 0 on the road and on your own ground at y = 0 |
| only a wall, a tree or a lamp in the picture | the camera stands behind it | list of things on the pavement in `directing.md` |
| left and right are swapped | the camera looks toward +z | there +x is on the left |
| face grey | it stands in the shade | move the person into the sun, or `w->look.face.cast = "#f3dcc4"` |
| shadows blurred or missing near the action | the crisp shadow box is elsewhere | `w->nearShadow = {{x, 0.5, z}, 12}`, moved along in a tick |
| white parts glow | light too strong | weaker lamp, another look, or `w->look.bloom = 0.1` |
| everything pale | thick air | `.strength = 0.6`, or `w->look.hazeLen` larger |
| the driver looks out through the roof or misses the wheel | `seatDriver` missing or too early | after the keys, before `live` |
| a jump at a cut | the shots start from different places | build both from one shared function |
| `FFmpeg`, `compiler` or `graphics` missing | set-up | `short.py check` |
| a change does not show | the wrong file | the command prints the full path of what it built |

**Speed.** Stills are the cheapest look, a contact sheet costs about 25 stills, a preview is several times quicker than the full film. Shots that did not change are not rendered again. If a scene is slow, `bake()` the parts that never move and use `many()` for copies.

**Clean start.** Delete the folder `out` next to the scene. Everything in it is made again.
