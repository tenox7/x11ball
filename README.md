# X11BALL

3D Pinball for Windows - Space Cadet in plain ANSI C (C89), for X11.
It runs on OpenVMS and old Unix.

![X11BALL on OpenVMS VAX 7.3](vms73.png)

X11BALL is a C conversion of [PINTBALL](https://github.com/tenox7/PINTBALL), which is
[SpaceCadetPinball](https://github.com/k4zmu2a/SpaceCadetPinball) by k4zmu2a.
That is the reverse engineered source of the game by Cinematronics for Microsoft.

## Platforms

| System | Compiler | Status |
|---|---|---|
| OpenVMS VAX 7.3 | Compaq C 6.4 | works |
| VAX/VMS 5.5-2, DECwindows XUI | DEC C 5.6 | works, also with 16 colors |
| macOS, Linux | cc, gcc | works |

## Quick start

1. Copy the data files of 3D Pinball (`PINBALL.DAT`, `FONT.DAT`, `SOUND*.WAV`) into a folder.
2. Run `x11ball -data FOLDER`. On VMS, define `X11BALL_DATA` as the folder, then run `X11BALL.EXE`.

## Keys

| Action | Key |
|---|---|
| Flippers | Z and / |
| Plunger | Space |
| Bump the table | X, . and Up |
| New game | F2 |
| Pause | F3 |
| Quit | Esc |

## Build

- Unix: `cd src; make`
- VMS: `SET DEFAULT [.SRC]`, then `@BUILD`

## License

MIT. The game data files are not included.
