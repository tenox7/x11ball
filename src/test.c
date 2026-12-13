/* test.c - runs the game without X for some frames, and prints a checksum
   of each frame. The same test as ref.cpp, the C++ reference: the outputs
   must be the same.

     x11btest DATADIR FRAMES [-s SCRIPT] [-p N,N,...] [-o OUTDIR] [-t MS]

   Init as game.c does, without sound or music; then rand_seed(1); then the
   demo (no script) or a new game (with a script). Each frame n: the script
   lines of frame n, pb_frame(MS) (default 10), the dialogs, then one line:

     F n CRC SCORE

   CRC: CRC-32 of the vscreen, row by row, 3 bytes per pixel: R, G, B.
   SCORE: pb_MainTable->CurScore.

   Script lines: "FRAME down BINDING" or "FRAME up BINDING", with BINDING
   one of LeftFlipper RightFlipper Plunger LeftTableBump RightTableBump
   BottomTableBump. -p: at these frames, also write OUTDIR/frameN.ppm.
   ANSI C89. */

#include "config.h"
#include "util.h"
#include "fullscrn.h"
#include "game.h"
#include "gdrv.h"
#include "highscor.h"
#include "options.h"
#include "pb.h"
#include "plat.h"
#include "render.h"
#include "sound.h"
#include "tpbtable.h"

#define MAXEVENTS 4096
#define MAXPPM 64

typedef struct script_event
{
	int Frame;
	int Down;
	int Binding;
} script_event;

static const struct
{
	const char *Name;
	int Binding;
} BindingNames[] = {
	{"LeftFlipper", GameBindings_LeftFlipper},
	{"RightFlipper", GameBindings_RightFlipper},
	{"Plunger", GameBindings_Plunger},
	{"LeftTableBump", GameBindings_LeftTableBump},
	{"RightTableBump", GameBindings_RightTableBump},
	{"BottomTableBump", GameBindings_BottomTableBump}};

static script_event events[MAXEVENTS];
static int eventCount;
static u32 crcTable[256];

/* plat.h: the test has no window. */
void plat_message_box(const char *title, const char *text)
{
	fprintf(stderr, "x11btest: %s: %s\n", title, text);
}

int plat_confirm(const char *title, const char *text)
{
	(void)title;
	(void)text;
	return 1;
}

void plat_set_title(const char *text)
{
	(void)text;
}

int plat_high_score_dialog(int position, char *name, int nameSize, int score)
{
	(void)position;
	(void)score;
	strncpy(name, "TEST", nameSize - 1);
	name[nameSize - 1] = 0;
	return 1;
}

void plat_request_quit(void)
{
}

void plat_set_fullscreen(int on)
{
	(void)on;
}

static void crc_init(void)
{
	u32 n, c;
	int k;
	for (n = 0; n < 256; n++)
	{
		c = n;
		for (k = 0; k < 8; k++)
			c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
		crcTable[n] = c;
	}
}

static void get_row(const gdrv_bitmap8 *bmp, int y, u8 *out)
{
	const ColorRgba *row = bmp->BmpBufPtr1 + y * bmp->Stride;
	int x;
	for (x = 0; x < bmp->Width; x++)
	{
		out[3 * x + 0] = (u8)(row[x] >> 16 & 0xFF);
		out[3 * x + 1] = (u8)(row[x] >> 8 & 0xFF);
		out[3 * x + 2] = (u8)(row[x] & 0xFF);
	}
}

static u32 vscreen_crc(u8 *row)
{
	gdrv_bitmap8 *bmp = render_vscreen;
	u32 crc = 0xFFFFFFFFu;
	int y, i, n = bmp->Width * 3;
	for (y = 0; y < bmp->Height; y++)
	{
		get_row(bmp, y, row);
		for (i = 0; i < n; i++)
			crc = crcTable[(crc ^ row[i]) & 0xFF] ^ (crc >> 8);
	}
	return crc ^ 0xFFFFFFFFu;
}

static int write_ppm(const char *path, u8 *row)
{
	gdrv_bitmap8 *bmp = render_vscreen;
	FILE *file = fopen(path, "wb");
	int y;
	if (!file)
		return 0;
	fprintf(file, "P6\n%d %d\n255\n", bmp->Width, bmp->Height);
	for (y = 0; y < bmp->Height; y++)
	{
		get_row(bmp, y, row);
		fwrite(row, 1, (size_t)bmp->Width * 3, file);
	}
	return fclose(file) == 0;
}

static int read_script(const char *path)
{
	FILE *file = fopen(path, "r");
	char line[256], action[16], binding[32];
	char *start;
	int lineNumber = 0, ok = 1, frame, i, j, found;
	script_event ev;

	if (!file)
	{
		fprintf(stderr, "x11btest: cannot open script %s\n", path);
		return 0;
	}
	while (fgets(line, sizeof line, file))
	{
		lineNumber++;
		start = line;
		while (*start == ' ' || *start == '\t')
			start++;
		if (*start == '#' || *start == '\n' || *start == '\r' || *start == 0)
			continue;
		if (sscanf(start, "%d %15s %31s", &frame, action, binding) != 3 || frame < 1 ||
		    (strcmp(action, "down") != 0 && strcmp(action, "up") != 0))
		{
			fprintf(stderr, "x11btest: %s:%d: bad line\n", path, lineNumber);
			ok = 0;
			continue;
		}
		found = 0;
		for (i = 0; i < (int)(sizeof BindingNames / sizeof BindingNames[0]); i++)
		{
			if (strcmp(BindingNames[i].Name, binding) == 0 && eventCount < MAXEVENTS)
			{
				events[eventCount].Frame = frame;
				events[eventCount].Down = strcmp(action, "down") == 0;
				events[eventCount].Binding = BindingNames[i].Binding;
				eventCount++;
				found = 1;
				break;
			}
		}
		if (!found)
		{
			fprintf(stderr, "x11btest: %s:%d: unknown binding %s\n", path, lineNumber, binding);
			ok = 0;
		}
	}
	fclose(file);
	/* Stable sort by frame: the events of one frame keep their order. */
	for (i = 1; i < eventCount; i++)
	{
		ev = events[i];
		for (j = i; j > 0 && ev.Frame < events[j - 1].Frame; j--)
			events[j] = events[j - 1];
		events[j] = ev;
	}
	return ok;
}

static int parse_frames(const char *text, int *frames, int *count)
{
	const char *p = text;
	char *end;
	long value;
	while (*p)
	{
		value = strtol(p, &end, 10);
		if (end == p || value < 1 || *count >= MAXPPM)
			return 0;
		frames[(*count)++] = (int)value;
		p = end;
		if (*p == ',')
			p++;
		else if (*p)
			return 0;
	}
	return 1;
}

static void usage(void)
{
	fprintf(stderr, "usage: x11btest DATADIR FRAMES [-s SCRIPT] [-p N,N,...] [-o OUTDIR] [-t MS]\n");
}

int main(int argc, char *argv[])
{
	char dataDir[512], path[600];
	const char *scriptPath = NULL, *outDir = ".", *searchPaths[1];
	int ppmFrames[MAXPPM], ppmCount = 0, frameCount, frame, i, len, nextEvent = 0;
	float frameTime = 10.0f;
	u8 *row;
	GameInput input;

	if (argc < 3)
	{
		usage();
		return 2;
	}
	frameCount = atoi(argv[2]);
	for (i = 3; i < argc; i++)
	{
		if (!strcmp(argv[i], "-s") && i + 1 < argc)
			scriptPath = argv[++i];
		else if (!strcmp(argv[i], "-p") && i + 1 < argc)
		{
			if (!parse_frames(argv[++i], ppmFrames, &ppmCount))
			{
				fprintf(stderr, "x11btest: bad frame list %s\n", argv[i]);
				return 2;
			}
		}
		else if (!strcmp(argv[i], "-o") && i + 1 < argc)
			outDir = argv[++i];
		else if (!strcmp(argv[i], "-t") && i + 1 < argc)
			frameTime = (float)strtod(argv[++i], NULL);
		else
		{
			usage();
			return 2;
		}
	}
	if (frameCount < 0 || !(frameTime > 0.0f) || strlen(argv[1]) > sizeof dataDir - 2)
	{
		usage();
		return 2;
	}
	if (scriptPath && !read_script(scriptPath))
		return 2;

	strcpy(dataDir, argv[1]);
#ifndef __VMS
	if (!dataDir[0] || dataDir[strlen(dataDir) - 1] != '/')
		strcat(dataDir, "/");
#endif

	/* Init as winmain does, in the same order, as ref.cpp. */
	pb_quickFlag = 0;
	options_InitPrimary("");
	searchPaths[0] = dataDir;
	pb_SelectDatFile(searchPaths, 1);
	options_InitSecondary();
	/* As ref.cpp: no sound, no music. */
	sound_Init(0, options_Options.SoundChannels, options_Options.Sounds, options_Options.SoundVolume);
	options_Options.Sounds = 0;
	midi_music_init(0, options_Options.MusicVolume);
	options_Options.Music = 0;
	if (pb_init())
	{
		fprintf(stderr, "x11btest: could not load the game data in %s\n", dataDir);
		return 1;
	}
	fullscrn_init();
	pb_reset_table();
	pb_firsttime_setup();
	fullscrn_set_screen_mode(options_Options.FullScreen);
	fullscrn_window_size_changed();

	rand_seed(1);

	if (!scriptPath)
		pb_toggle_demo();
	else
		game_new_game();

	crc_init();
	row = (u8 *)xmalloc((size_t)render_vscreen->Width * 3);
	for (frame = 1; frame <= frameCount; frame++)
	{
		for (; nextEvent < eventCount && events[nextEvent].Frame <= frame; nextEvent++)
		{
			if (events[nextEvent].Frame < frame)
				continue;
			input = options_Options.Key[events[nextEvent].Binding].Defaults[0];
			if (events[nextEvent].Down)
				pb_InputDown(input);
			else
				pb_InputUp(input);
		}

		pb_frame(frameTime);

		/* As ref.cpp: the high score dialog closes at once. */
		high_score_RenderDialog();

		printf("F %d %08x %d\n", frame, (unsigned)vscreen_crc(row), pb_MainTable->CurScore);

		for (i = 0; i < ppmCount; i++)
			if (ppmFrames[i] == frame)
			{
				/* No '/' after a VMS directory (":" or "]"). */
				len = (int)strlen(outDir);
				sprintf(path, "%.500s%sframe%d.ppm", outDir,
				        len && (outDir[len - 1] == ':' || outDir[len - 1] == ']') ? "" : "/", frame);
				if (!write_ppm(path, row))
					fprintf(stderr, "x11btest: cannot write %s\n", path);
			}
	}
	fflush(stdout);
	return 0;
}
