---
name: cartoon-shorts
description: Makes animated vertical Shorts (1080x1920, 30 frames a second) in an inked cut-out cartoon style with real 3D sets, camera moves, cars, weather and acting. The person describes a scene in plain words, Claude writes the scene as a C++ file, the engine in this folder renders it to mp4. Use when somebody asks for a cartoon Short, an animated scene, a story with cartoon characters, a driving scene, a talking character, or wants to change, retime or re-render one made with this skill.
---

# Cartoon Shorts

You are the director, the animator and the camera. The person tells you what should happen; you write one C++ file per film and render it. They never have to read or write code, so talk to them about pictures and story, not about functions.

`SHORT` below means `python3 "<folder of this SKILL.md>/scripts/short.py"`. Keep the quotes: folders may have spaces. It works from any folder. If `python3` is not there or only answers that it was not found, use `python` or `py` instead.

## Before the first film

`SHORT check` looks for the compiler, FFmpeg and the graphics. If something is missing it prints what it is and the command that installs it. Show the person that line, let them agree, then run the check again. The first film also builds the engine once, which takes a minute or two.

## The way from an idea to a film

1. **Idea.** Get one sentence: who, where, what happens, how it ends. If the person gave that much, start; ask only when the story could go two very different ways. A Short needs one clear change: calm to panic, proud to embarrassed.
2. **Shot list.** Write it down in chat, one line per shot: name, seconds, what we see, where the camera stands. Shots of 1.5 to 4 seconds. The first picture already shows who and where, and something happens within the first second.
3. **Scene file.** `SHORT new walker my_film --to "<their folder>"` (on foot) or `driver` (in a car). It makes `my_film.cpp` and `my_film_timing.txt` in the person's own folder, never inside the skill. Change the copy. Read `reference/directing.md` before you write: it has the map of the street, the framing numbers and the timing of a reaction.
4. **Stills.** `SHORT stills my_film.cpp walk:0,walk:1.2,react:0.6`: a second inside a shot, `shot:second`. Then open the `sheet_stills.jpg` it names and look.
5. **Look and fix.** Go through the list under "What to look for". Name the worst thing, fix it, render the same seconds again. Expect three to six rounds. Do not show the person a picture you have not looked at yourself.
6. **Contact sheet.** `SHORT sheet my_film.cpp` shows the whole film in about 25 pictures, the first and the last frame of every shot included. This is where jumps, dead stretches and wrong order show.
7. **Preview.** `SHORT preview my_film.cpp` renders everything at half size. Give the person the file, ask for changes in their own words.
8. **Film.** `SHORT film my_film.cpp` renders full size: one mp4 per shot in `out/my_film/shots/` and the joined `out/my_film/my_film.mp4`. Shots that did not change are kept, so a second run is quick.

| Command | Does |
|---|---|
| `SHORT templates` | lists the templates |
| `SHORT new <template> <name> --to <folder>` | starts a film |
| `SHORT shots <scene.cpp>` | shows every shot and its place in the film |
| `SHORT stills <scene.cpp> 0,1.5,walk:0.4` | single pictures, half size; `--full` for full size |
| `SHORT sheet <scene.cpp>` | contact sheet; `--shot react`, `--every 0.1` for a closer look; also takes a finished `.mp4` |
| `SHORT shot <scene.cpp> react` | one shot as mp4; `--half` |
| `SHORT preview <scene.cpp>` / `SHORT film <scene.cpp>` | the whole film, half or full size; `--voice voice.mp3` lays a recording under it |

## How a scene is built

```cpp
#include "kit.h"                                                   // everything: street, cars, people, air, light
using namespace rk;
namespace {
std::shared_ptr<World> reactShot() {                                   // one function per shot, its clock starts at 0
  auto w = std::make_shared<World>("cityDay");                     // the light
  w->sun({0.45, 0.85, -0.75}); breathe(*w, {.place = "city"});     // where the sun stands, then the air
  w->add(cityStreet());                                            // the set
  auto a = w->keep(std::make_shared<Actor>("ivy", ActorOpt{.at = {-1, WALK_Y, 7.4}, .base = PI})); w->add(a->node);
  a->key({.t = 0, .dur = 0, .face = "content", .pose = "relaxed"});  // what is true at the start
  a->key({.t = 0.6, .dur = 0.06, .face = "shock", .pop = 1});         // only what changes
  a->live(*w);                                                     // once, after all keys
  w->nearShadow = {{-1, 0.5, 7}, 12};                              // crisp shadows around the action
  w->camera = cameraPath({{.t = 0, .p = {-0.35, 1.45, 4.6}, .look = vec3{-0.95, 1.3, 7.4}, .fov = 70, .creep = 0.2}});
  return w;
}
}
RK_SCENE(my_film) { return joinShots({{"react", 2.5, reactShot}}); }   // name of the file, then the shots: name, seconds, function
```

- Names of shot functions end in `Shot`. Short words like `wait` or `time` already belong to the system.
- Metres, y up, seconds. Everything is a function of the time `t`: no counters, no state from frame to frame. Frames are drawn in any order.
- Fields in `{.a = , .b = }` must stand in the order of the header. The compiler says "out of order" otherwise.
- Every `Actor` goes through `w->keep(...)`, its `node` into the world (or into the car), and gets `live(*w)` after the last key. Something that a `tick` changes is kept alive the same way or captured as a shared pointer.
- Names of faces, poses, looks, places and people: `reference/names.md`, with pictures in `reference/faces.jpg`, `poses.jpg`, `cast.jpg`. Look at the pictures when you choose.
- Functions: `reference/api.md`. Fields of a struct: the header it names, in `engine/src/`. Do not guess a field; the headers are short.
- Working examples for talk, two people, a story in fog, rain at night, a landscape, a room, a flash, a shockwave, camera moves: `reference/cookbook.md`, picture `reference/cookbook.jpg`. Finished films: `films/`.
- Never change files in `engine/`. A new prop or a new place belongs into the scene file (or into `my_film_props.cpp` next to it: every file that starts with the film's name is built with it).

## Changing the length without touching the scene

`my_film_timing.txt`, one line per shot: `name seconds speed`.

```
walk   3.2  1      # plays on after the last key
react  1.8  1      # loses its end
fall   2.0  0.5    # slow motion
extra  0           # left out
```

The order of the lines is the order of the film. For "make it a bit longer", "swap these two", "slow this down", change this file and run `SHORT preview` again.

## Voice and captions

- With a recording: get its length (`ffprobe`) and its pauses (`ffmpeg -i voice.mp3 -af silencedetect=noise=-35dB:d=0.2 -f null -`), set the shot lengths so that a new picture comes with a new thought, then `SHORT film my_film.cpp --voice voice.mp3`. The film decides the length; the command says when the voice is longer.
- Captions: `Film f = joinShots({...}); f.captions = {{"I", 0, 0.2}, {"found", 0.2, 0.45}}; return f;` in seconds of the film. One or two words, a new one about three times a second, no gaps. They stand at 70 % of the height: keep faces, hands and anything important out of the band from 62 to 78 %.

## The look

- One pen, flat figures, real 3D around them. Faces stay nearly white, shadows are blue, the sun is warm. No blur of any kind.
- A head is 15 to 40 % of the picture wide, usually a quarter, a little above the middle. Camera at chest height (1.3 to 1.5 m), lens 66 to 75.
- The camera rests or creeps while somebody acts, then flies to the next framing in about a second. In close shots it always pushes in a little.
- Something new in the acting every few frames: first the eyes, two or three frames later the head, then the arms. A change of face hides behind a blink. Nothing stops dead.
- One light per film, one place per shot, 10 to 28 separate things in a street picture. Close things carry detail, far things stay simple and sink into the haze.
- Weight: a braking car dives, somebody who is startled jumps up a little and settles.

## What to look for in your pictures

1. Can a stranger tell in one second who this is about and what they feel?
2. Is something in the way: a tree, a lamp, a parking meter, the edge of the picture through a head?
3. Head big enough, not cut, with room in the direction of the look?
4. Do feet stand on the ground, hands on the wheel, does the shadow join the feet?
5. Is the face bright? Grey means it stands in the shade: move it, or lift `w->look.face.cast`.
6. Does the background help (depth, a street that runs away) or is it a flat wall?
7. Two pictures next to each other that look the same mean nothing happens there. Shorten or add acting.
8. Caption band free?

If a scene does not compile, stops or looks wrong: `reference/troubleshooting.md`.

## What to tell the person

Short sentences about the film: what happens when, what you changed, where the file is (full path). Say what you would improve next. Offer the next step yourself: a second character, another weather, a longer pause before the punchline.
