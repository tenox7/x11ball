# X11BALL

3D Pinball for Windows - Space Cadet in plain ANSI C (C89), for X11.
It runs on OpenVMS and old Unix.

![X11BALL on OpenVMS VAX 7.3](vms73.png)
![X11BALL on HP-UX 9.07](hpux9.png)
![X11BALL on IRIX 6.5, with the Game menu](irix65.png)

X11BALL is a C conversion of [PINTBALL](https://github.com/tenox7/PINTBALL), which is
[SpaceCadetPinball](https://github.com/k4zmu2a/SpaceCadetPinball) by k4zmu2a.
That is the reverse engineered source of the game by Cinematronics for Microsoft.

## Platforms

| System | Compiler | Status |
|---|---|---|
| OpenVMS VAX 7.3 | Compaq C 6.4 | works |
| VAX/VMS 5.5-2, DECwindows XUI | DEC C 5.6 | works, also with 16 colors |
| HP-UX 9.07 | HP C (`cc -Aa`), gcc 3.3 | works |
| Digital UNIX 3.2G (Alpha) | DEC C (`cc -std1`) | works |
| Tru64 UNIX 5.1B (Alpha) | Compaq C 6.5 (`cc -std1`) | works |
| AIX 4.3.3 (PowerPC) | gcc 4.2 | works |
| AIX 5.1 (PowerPC) | gcc 4.5 | works |
| SunOS 4.1.4, OpenWindows | gcc 3.0 | works |
| Solaris 9 (SPARC), CDE | Sun C 5.8, gcc 3.4 | works |
| IRIX 6.5 (MIPS) | MIPSpro 7.4 | works |
| macOS, Linux | cc, gcc | works |

Binaries are in the [releases](https://github.com/tenox7/x11ball/releases).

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
| Show or hide the menu bar | F9 |
| Quit | Esc |

## Options

| Option | Use |
|---|---|
| `-demo` | The game plays by itself |
| `-scale N` | Make the window N times larger (1 to 4) |
| `-mono` | Black and white |
| `-colors N` | Use at most N colormap cells on an 8-bit screen (64 by default) |
| `-private` | Use a colormap of its own on an 8-bit screen |
| `-gamma G` | Make the colors darker (G > 1) or lighter (G < 1) |

## Build

- Unix: `cd src; make`
- VMS: `SET DEFAULT [.SRC]`, then `@BUILD`

## License

MIT. The game data files are not included.
