# Nios Orbit

Avinav Bhandari and I built a rocket flight simulator in C for the Nios II processor on a DE1-SoC board. You set the launch parameters and watch the rocket's path on the VGA display. The graph shows how high the rocket gets and how its horizontal and vertical velocity change during flight.

[Watch our demo recording (MOV, 37 MB)](https://raw.githubusercontent.com/DarsanQi/darsanqi.github.io/9bfa38ebeea6c2a43629fbc47daa935702d4cd66/my-app/public/assets/project_assets/Nios%20Orbit%20Video.mov) · [See a flight-path screenshot](https://raw.githubusercontent.com/DarsanQi/darsanqi.github.io/9bfa38ebeea6c2a43629fbc47daa935702d4cd66/my-app/public/assets/project_assets/Nios_Orbit_Screenshot.png)

## What I worked on

I worked on the PS/2 keyboard and mouse. I decoded keyboard scan codes into typed numbers and turned the movement bytes from the mouse into cursor coordinates. Watching the coordinates update on the display gave me a way to check what the board was actually reading. Avinav worked on the graphics, including the VGA buffers and the rotating rocket. [My keyboard and mouse work](https://github.com/DarsanQi/-nios-orbit/commit/b0247284e023a5cde3a45c89a0795f92f0716611) · [Avinav's VGA work](https://github.com/DarsanQi/-nios-orbit/commit/b085aeb3db919561e499fc86bef817dc5af48729) · [Rocket rotation](https://github.com/DarsanQi/-nios-orbit/commit/c02d29795a39086edeea73308327c2099e42ecfd)

## What's in this repo

This is our earlier input and graphics prototype. Its main loop polls the mouse and keyboard, draws the launch screen on Mars, and swaps the VGA buffers. The recording and screenshot above show the later flight simulation.

- [`main.c`](main.c) contains the prototype's main loop, VGA drawing functions, and PS/2 input handling. Start at `main()` and follow `drawCurrentScene`, `getKeyBoardData`, or `getMouseData`.
- [`assets/bitmaps.inc`](assets/bitmaps.inc) holds the RGB565 pixels for the planets, rocket, and cursor. The compiler includes them directly in `main.c`.
- [`ps2interrupttest.c`](ps2interrupttest.c) is a separate input experiment with its own `main()`. Build it separately if you want to explore that code.

## Using the prototype source

Use `main.c` as the program entry point in a Nios II DE1-SoC project and keep the adjacent `assets/` directory in place. The code accesses the board's VGA and PS/2 registers directly. For a single-file editor, run the command below and open the resulting C file. It combines the current prototype and its bitmap data.

```sh
sh tools/single-file.sh > /tmp/nios-orbit.c
```
