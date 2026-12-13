# Makefile for X11BALL. Plain make syntax, for old make programs too.
#
# Set CC, CFLAGS and the X11 paths for your system. Examples:
#   Linux, BSD, macOS (XQuartz) : make
#   Solaris                     : make XLIBS="-lX11 -lsocket -lnsl"
#   HP-UX 9/10                  : make XINC=-I/usr/include/X11R5 XLIBS="-L/usr/lib/X11R5 -lX11"
#   SunOS 4                     : make CC=gcc
#   AIX                         : make CC=xlc

CC = cc
CFLAGS = -O
XINC = -I/usr/X11R6/include -I/opt/X11/include -I/opt/homebrew/include
XLIBS = -L/usr/X11R6/lib -L/opt/X11/lib -L/opt/homebrew/lib -lX11
LIBS = -lm

CORE = control.o fullscrn.o game.o gdrv.o grpdata.o highscor.o loader.o \
	maths.o msgfont.o nudge.o options.o partman.o pb.o proj.o render.o \
	score.o sound.o tball.o tblocker.o tbumper.o tcircle.o tcollcmp.o \
	tcompgrp.o tdemo.o tdrain.o tedgemgr.o tedgeseg.o tflagspn.o \
	tflipedg.o tflipper.o tgate.o thole.o timer.o tkickbck.o tkickout.o \
	tlight.o tlightbg.o tlightgr.o tlightro.o tline.o toneway.o tpbcomp.o \
	tpbtable.o tplunger.o tpoptgt.o tramp.o translat.o trollovr.o tsink.o \
	tsolotgt.o tsound.o ttbllay.o ttbmsg.o ttextbox.o ttimer.o ttripwir.o \
	twall.o util.o zdrv.o

XOBJS = xmain.o xvideo.o ostime.o

all: x11ball

x11ball: $(CORE) $(XOBJS)
	$(CC) $(CFLAGS) -o x11ball $(CORE) $(XOBJS) $(XLIBS) $(LIBS)

# The test program: no X, runs the game for some frames and prints a
# checksum of each frame.
x11btest: $(CORE) test.o
	$(CC) $(CFLAGS) -o x11btest $(CORE) test.o $(LIBS)

xmain.o: xmain.c
	$(CC) $(CFLAGS) $(XINC) -c xmain.c

xvideo.o: xvideo.c
	$(CC) $(CFLAGS) $(XINC) -c xvideo.c

ostime.o: ostime.c
	$(CC) $(CFLAGS) $(XINC) -c ostime.c

.c.o:
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o x11ball x11btest
