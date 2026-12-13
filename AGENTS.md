# X11BALL: rules for agents

X11BALL is 3D Pinball for Windows - Space Cadet in plain ANSI C (C89), with an
Xlib front end. It must build on vintage Unix (SunOS, Ultrix, HP-UX, AIX, IRIX,
OSF/1) and on OpenVMS (VAX, Alpha, Itanium, x86), with the compilers of the time.

It is a conversion of the C++14 source of PINTBALL (tenox7/PINTBALL, commit
3447786), which is SpaceCadetPinball by k4zmu2a, ported to Win32. The C++ source
is `SpaceCadetPinball` in the PINTBALL repo (read only: never change it).

The game must play exactly as the C++ game: the same physics, scores, rules,
timers and pictures. A test runs both games for thousands of frames with the
same input and compares every frame. So convert; do not rewrite, simplify,
"fix" or reorder the game logic, the math or the order of calls.

## Language: ANSI C89 only

- Comments `/* */` only. No `//`.
- Declarations only at the start of a block, before any statement.
- No `inline`, `bool`, `<stdbool.h>`, `<stdint.h>`, `long long`, variadic
  macros, designated initializers, compound literals, `snprintf`,
  `vsnprintf`, `strdup`, `strcasecmp`, `round`, `M_PI`, `sqrtf` and the other
  float math functions, `isnan`, `NAN`, `INFINITY`.
- Types: `u8 i8 u16 i16 u32 i32` from `config.h`. Flags (`bool`) are `int`,
  or `char` when the C++ has `char`. `long` is not 32 bits everywhere.
- `char` is signed on some hosts and unsigned on others. When a `char` holds a
  negative number, write `signed char`.
- Float literals keep their `f` suffix, as in the C++.
- No NaN and no infinity: the VAX traps on them. The C++ game has none.
- Every source includes `config.h` (directly or through another header) first.
- Identifiers: every external name (function, global variable) must be
  unique in its first 31 characters, ignoring case (the VMS linker). Keep
  all identifiers at 31 characters or less where you can. Never use a name of
  the C library, POSIX, Xlib or VMS for a global: `index`, `remove`, `time`,
  `random`, `round`, `abs`, `min`, `max`, `signal`, `exp`, `log`, `delete`.
  Functions used in one file only are `static`.

## File names

8.3, lower case, as in this table. Headers have the same name with `.h`.

| C++ | C | C++ | C |
|---|---|---|---|
| control | control | TFlipperEdge | tflipedg |
| fullscrn | fullscrn | TGate | tgate |
| gdrv | gdrv | THole | thole |
| GroupData | grpdata | timer | timer |
| high_score | highscor | TKickback | tkickbck |
| loader | loader | TKickout | tkickout |
| maths | maths | TLight | tlight |
| nudge | nudge | TLightBargraph | tlightbg |
| options | options | TLightGroup | tlightgr |
| partman | partman | TLightRollover | tlightro |
| pb | pb | TLine | tline |
| proj | proj | TOneway | toneway |
| render | render | TPinballComponent | tpbcomp |
| score | score | TPinballTable | tpbtable |
| Sound | sound | TPlunger | tplunger |
| TBall | tball | TPopupTarget | tpoptgt |
| TBlocker | tblocker | TRamp | tramp |
| TBumper | tbumper | translations | translat |
| TCircle | tcircle | TRollover | trollovr |
| TCollisionComponent | tcollcmp | TSink | tsink |
| TComponentGroup | tcompgrp | TSoloTarget | tsolotgt |
| TDemo | tdemo | TSound | tsound |
| TDrain | tdrain | TTableLayer | ttbllay |
| TEdgeBox (header) | tedgebox | TTextBox | ttextbox |
| TEdgeManager | tedgemgr | TTextBoxMessage | ttbmsg |
| TEdgeSegment | tedgeseg | TTimer | ttimer |
| TFlagSpinner | tflagspn | TTripwire | ttripwir |
| TFlipper | tflipper | TWall | twall |
| zdrv | zdrv | | |

Not converted: winmain, wintext, splash, midi, SpaceCadetPinball.cpp,
EmbeddedData, DebugOverlay, font_selection, imgui*. Their parts that the game
needs are in `game.c` (see Platform).

## Classes

A class becomes a struct with the same name and fields, and functions named
`Class_method(Class *self, ...)`. `this->X` and a bare field `X` become
`self->X`.

- Fields of base classes: each class has a macro with all its fields,
  including the fields of its bases, so `self->ActiveFlag` works at every
  level, and a pointer to any component casts to `TPinballComponent *`:

  ```c
  #define TPINBALLCOMPONENT_FIELDS \
      const component_vtbl *vt; \
      char UnusedBaseFlag; \
      char ActiveFlag; \
      ...
  struct TPinballComponent { TPINBALLCOMPONENT_FIELDS };
  #define TCOLLISIONCOMPONENT_FIELDS TPINBALLCOMPONENT_FIELDS \
      ptrvec EdgeList; \
      float Elasticity; \
      ...
  struct TBumper { TCOLLISIONCOMPONENT_FIELDS int BmpIndex; ... };
  ```

- Virtual functions: one `component_vtbl` struct (in `tpbcomp.h`) for all
  classes derived from TPinballComponent. It has a slot for every virtual
  function of that hierarchy, and two type fields: `kind` (a `KIND_` enum, one
  value per class) and `is_collision` (the class derives from
  TCollisionComponent). Each class defines `const component_vtbl
  Class_vtbl = { ... };` in its `.c` file; a slot the class does not override
  holds the base function. Call a virtual function through a macro of
  `tpbcomp.h`, for example `COMP_MESSAGE(comp, code, value)`, which does
  `(comp)->vt->Message((TPinballComponent *)(comp), code, value)`.
  `TEdgeSegment` and its classes have `edge_vtbl` the same way (`tedgeseg.h`).
- A call to a base class version (`TPinballComponent::Message(code, value)`)
  calls that function directly: `TPinballComponent_Message(...)`.
- Constructors: `Class *Class_new(args)` allocates with `xcalloc` and calls
  `void Class_init(Class *self, args)`. `Class_init` first calls the init of
  the base class, then sets `self->vt = &Class_vtbl`, then does the body of
  the C++ constructor (member initializers first, in declaration order). So
  a virtual call inside a base constructor goes to the base version, as in
  C++.
- Destructors: the `destroy` slot does the body of the C++ destructor, then
  calls the destroy of the base class. It does not free the struct.
  `delete comp` becomes `comp_delete(comp)` (destroy, then free). A class
  without virtual functions has `Class_destroy` and `Class_delete` the same
  way.
- `dynamic_cast<TLight *>(comp)` becomes a check of `comp->vt->kind` (macro
  `COMP_AS(comp, KIND_TLight, TLight)` gives NULL when the kind differs).
  `dynamic_cast<TCollisionComponent *>` checks `vt->is_collision`.
- TBall derives from TCollisionComponent and from TEdgeSegment. In C, TBall
  has the component fields first, and a `TEdgeSegment EdgeSeg` field.
  `&ball->EdgeSeg` is the edge; `BALL_FROM_EDGE(edge)` gets the ball back
  (with `offsetof`).
- Static members become globals named `class_member` (`pb::MainTable` is
  `pb_MainTable`), static functions `class_function` (`pb::frame` is
  `pb_frame`). Overloaded functions get a suffix (`maths_cross_v2`,
  `maths_cross_v3`).
- References (`T&`) become pointers. Default arguments become explicit.
- `operator==` and other operators become functions (`vector2_eq`).
- Templates become one function per type that the game uses.

## Enums

`enum class X { Y }` becomes `enum X { X_Y }`, and `X::Y` becomes `X_Y`.
`MessageCode` is the exception, because it is long: `MessageCode::Reset` is
`MC_Reset`. The type of a variable or parameter is `int`.

## Library

- `std::vector<T *>`: `ptrvec` of `util.h`. Other vectors: a pointer and a
  count (`T *Items; int Count;`), or a fixed array when the size is known.
- `std::string`: `char *` (`xstrdup`, freed by its owner), or a `char`
  buffer of a size that is always big enough.
- `std::sort`: `sort_ptrs` of `util.h` (stable). `std::min`, `std::max`,
  `Clamp`, `Sign`, `RandFloat`: `min_i`, `max_f`, `clamp_i`, `sign_f`,
  `rand_float` of `util.h`, with the types of the C++ call. `rand()`:
  `rand_int` of `util.h` (never the C library's: it differs between hosts).
- `new`, `delete`: `xmalloc`, `xcalloc`, `free`. `{}` member initializers
  are zero: use `xcalloc`.
- Math: when C++ calls `sqrt`, `sin`, `std::abs` and the others with a float,
  it calls the float version. In C, use `FSQRT`, `FSIN`, `FFABS` and the
  other macros of `config.h` for a float argument, the double function for a
  double argument, and `abs` for an int. Keep every cast, every `f` suffix,
  and float or double exactly as in the C++: the results must be the same
  bit for bit.
- `assert` and `assertm`: `assert` of `<assert.h>`.

## Data files

The DAT file is little-endian, with IEEE floats. The hosts differ in byte
order, struct padding and float format (the VAX has no IEEE floats). So read
every number in the file with `rd_u16le`, `rd_i32le`, `rd_f32le` and the
others of `util.h`. Never `fread` into a struct or an array of numbers, and
never cast file bytes to a struct or to `float *`. Byte data (8-bit bitmaps,
strings) can be copied as it is.

## Pixels

`ColorRgba` is `u32`: A<<24 | R<<16 | G<<8 | B, with macros in `gdrv.h`.
The vscreen is an array of `ColorRgba`. The front end converts it for the
X server.

## Platform

The game calls no Win32, no Xlib and no OS function (except the C library).
What winmain did that is not Win32 is in `game.c` / `game.h`: the start, the
game loop step, the game key bindings, and the globals that the game reads
(`winmain::single_step` is `game_single_step`). The front end `xmain.c` (Xlib)
and the test program `test.c` call `game.h`, and give the functions that
`plat.h` lists (message box, the high score name, time). Sound and music are
functions in `sound.c` that do nothing for now. Options are in `options.c`:
the values in a text file `x11ball.ini`, no dialogs.

## Text

English only: `translat.c` keeps the English strings. The text boxes use the
bitmap font of the game (`PB_MSGFT.bin`, a C array in `msgfont.c`), never a
system font.

## Build and test

- `make` builds with `cc`. See `Makefile`. `@BUILD` builds on VMS.
- Test build: `cc -std=c89 -pedantic -Wall -Wextra -Wdeclaration-after-statement -DX11B_FLOATMATH`.
  No warnings.
- `tools/symcheck.sh` checks the 31-character rule for external names.
- `x11btest DATADIR FRAMES [-t MS] [-s SCRIPT] [-p FRAME -o DIR]` prints
  `F frame crc score` for each frame. On IEEE hosts it must match the C++ game
  for every frame (tested: macOS, Linux gcc, HP-UX 9.07 HP C and gcc,
  Digital UNIX 3.2G DEC C `-std1`, Tru64 5.1B Compaq C 6.5 `-std1`, AIX 4.3.3 gcc 4.2 `-mcpu=powerpc
  -mno-fused-madd`, SunOS 4.1.4 gcc 3.0, Solaris 9 Sun C 5.8 and gcc 3.4,
  IRIX 6.5 MIPSpro 7.4.4m `-n32 -mips3`). On the
  VAX (F_float) it matches for about 1400 frames at `-t 9`, then the ball moves
  1 pixel off: float rounding, not a bug.
- clang on arm64 (macOS) fuses multiply and add at `-O`; the frames then
  differ. Test with `-ffp-contract=off`.
- Digital UNIX DEC C: use `-std1`. Without it (K&R mode) float math is done in
  double, and the frames differ from frame 1450.
- AIX gcc: the default `-mcpu=common` has no single-precision instructions, so
  float math is done in double (and fused), and the frames differ from frame
  1401. `-mcpu=powerpc -mno-fused-madd` fixes it. The AIX 4 and AIX 5 release
  binaries keep the default, so they also run on POWER (RS/6000) CPUs; the
  game plays the same, only the rounding differs.
- Release binaries: on each system, `make x11ball x11btest`, run the test,
  then strip x11ball. AIX 5.1 uses gcc 4.5.4 from /opt/freeware.
- DATADIR for the test must have the `SOUND*.WAV` files too: the light show
  timer is as long as a sound (5.0 s when the file is missing), and the frames
  then differ from frame 557.
- A shared colormap of 256 cells or less (an 8-bit screen, the 16 colors of a
  VAXstation GPX): xvideo.c takes at most 64 free cells (`-colors N`), so the
  desktop keeps the others. It fills them with a palette made from the first
  table picture (median cut), shares the colors the other programs have, and
  dithers (4x4 ordered). Before 2026-12-13 it took a cell for each new color,
  and on IRIX the desktop then had no cells left and got wrong colors.
  `-private` makes a colormap of its own; then it takes a cell for each color.
- xmenu.c draws the menu bar (Game, Options, Help) and the message boxes
  (About, High Scores, Keys) with Xlib in the game window, over the
  picture: no toolkit, no other windows (VMS has XUI only). Menus and boxes
  have their own event loops; they pass focus changes and key releases on
  to xmain.c. Without that, 4Dwm (click to focus) sends FocusIn while the
  menu is open, the game does not see it, and it stays paused. The game
  runs only while its window has the focus, as on Windows. xmain.c ignores
  focus events of window manager grabs and of the pointer, as SDL does.
- IRIX brightens the screen (system gamma 1.7, in
  /etc/config/system.glGammaVal), so the colors looked pale. xvideo.c darkens
  them by the same gamma (read at start on IRIX, `-gamma G` anywhere). The
  game core and x11btest do not see it.
