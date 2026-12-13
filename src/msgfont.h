/* msgfont.h - the message font of the game (PB_MSGFT.bin), built in. ANSI
   C89. New: replaces the IDR_PB_MSGFT resource of the Win32 game. The
   layout is in grpdata.h (MSGFONT_OFS_*). msgfont.c is generated from
   PB_MSGFT.bin. */

#ifndef MSGFONT_H
#define MSGFONT_H

#include "config.h"

extern const unsigned char msgfont_data[];
extern const unsigned int msgfont_size;

#endif
