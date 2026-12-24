# Cartoon Shorts

A skill for Claude Code that makes animated vertical Shorts. You describe the scene, Claude directs it, and the C++ engine in this folder renders the video.

## Set it up

1. Put the folder `cartoon-shorts` into `~/.claude/skills/`.
2. Start Claude Code in the folder where your films should go.
3. Say: "Check whether everything for cartoon shorts is installed."

It needs Python 3.9 or newer, a C++20 compiler, FFmpeg with x264, and graphics with OpenGL 4.1. The check tells you what is missing and how to get it.

## Make a film

Say what should happen, for example:

- "Make a short: Ivy waits at a bus stop in the rain, hears something, turns round and gets the shock of her life."
- "Leo drives through the city, very pleased with himself, until he sees something on the road."
- "Make the pause before her reaction longer." "Let it snow." "Closer on his face at the end."

Claude shows you pictures first, then a small preview, then the finished film: 1080 x 1920, 30 frames a second. You can hand over a voice recording and it goes under the film.

## What is inside

| Folder | |
|---|---|
| `SKILL.md`, `reference/` | how Claude works with it; pictures of all faces, poses and people |
| `templates/`, `cookbook/`, `films/` | small and finished scenes |
| `scripts/short.py` | the one command behind everything |
| `engine/` | the engine: light, people, street, cars, air, and the fonts with their licence |
