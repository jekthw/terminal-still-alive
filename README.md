# terminal-still-alive

A pure C recreation of *Portal* end credits sequence (*"Still Alive"*) running in Windows Terminal with synchronized audio.

- Responsive terminal window with live resizing and an optional 4:3 aspect ratio lock
- 5 color palettes to choose from at launch (including **Portal 1** dark grey/amber and **Portal 2** orange/amber themes using 24-bit ANSI RGB colors)

## Requirements

- Windows (uses `windows.h`, `conio.h`, and `winmm`)
- A terminal with 24-bit ANSI color support (**Windows Terminal** recommended)
- GCC (MinGW-w64)

## Build & Run

Clone the repository and enter the project folder:

```bash
git clone [https://github.com/jekthw/terminal-still-alive.git](https://github.com/jekthw/terminal-still-alive.git)
cd terminal-still-alive
```

Compile and run:

```bash
gcc still_alive.c -o still_alive.exe -lwinmm && still_alive.exe
```

*(Make sure `images.txt`, `lyrics.txt`, `credits.txt`, and `still_alive.mp3` stay in the same directory as the executable.)*

At startup, choose whether to lock the layout to a **4:3 aspect ratio** (`Y`/`N`) and pick a **color mode** (`0`–`4`). Press `Ctrl+C` at any time to quit cleanly.

## Asset File Format

- **`lyrics.txt` / `credits.txt`** — One entry per line:
  ```text
  start|end|content
  ```
  Times are in seconds. Use `/cls` as content in `lyrics.txt` to clear the lyrics pane.
- **`images.txt`** — ASCII frames separated by a line containing `end`.

## Credits

- **"Still Alive"** © Valve Corporation
- Written by **Jonathan Coulton**
- Vocals by **Ellen McLain**
- All rights reserved.

This project is an unofficial fan recreation for educational and entertainment purposes.
