# Converting a .cpp file to C (for the conversion agents)

Read first: AGENTS.md, NAMES.md, src/config.h, src/util.h, src/types.h, and the
headers of your files and of everything they call. The headers in src/ are the
API; they are done. The C++ source is SpaceCadetPinball in the PINTBALL repo
(read only).

- Convert line by line. Keep the order of statements, calls and evaluation,
  every constant, cast and float/double type. Do not simplify, merge, reorder
  or "fix" anything: a test compares every frame with the C++ game.
- C++ `bool`: when a C++ bool gets a value that may not be 0 or 1 (`bool b =
  x & 4;`, `bool b = ptr;`), C must write `!= 0`, because C++ makes it 1.
  The same for a bool parameter or return value.
- Float math: FSQRT, FSIN, FFABS... for a float argument, the double
  function for a double argument (see config.h). Write the literal as in
  C++: `1.0` is double, `1.0f` float. `std::abs(int)` is abs().
- C89: declarations at the start of a block (open a new `{ }` block if you
  need one in the middle), `/* */` comments, no `//`.
- Every file starts with a comment line: `/* name.c - what it is. Converted
  from Name.cpp of SpaceCadetPinball. */`
- Private static functions and data of a class: `static` in the .c file.
- Check each file: `cc -std=c89 -pedantic -Wall -Wextra
  -Wdeclaration-after-statement -DX11B_FLOATMATH -ffp-contract=off -c
  src/name.c -o /tmp/name.o` (run from the top folder of the repo). No
  warnings, no errors.
- You may change only your own .c files and the headers of your own files.
  If you need a change in another header, do not edit it: put a prototype
  or a note in your .c file with the comment `/* HEADER: ... */` and list it
  in your report.
- Do not run git. Do not change anything outside src/ (and your object
  folder).

Report (short): the files done, any header change you made, anything you
need from other headers, and anything you were unsure of (with file:line).
