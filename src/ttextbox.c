/* ttextbox.c - TTextBox: a text box of the table (info and mission text). Converted from TTextBox.cpp of SpaceCadetPinball. */

#include "ttextbox.h"

#include "control.h"
#include "fullscrn.h"
#include "loader.h"
#include "pb.h"
#include "render.h"
#include "score.h"
#include "timer.h"

/* The private struct LayoutResult */
typedef struct TTextBoxLayoutResult
{
	char *Start, *End;
	int Width;
} TTextBoxLayoutResult;

static void TTextBox_TimerExpired(int timerId, void *caller);
static void TTextBox_Draw(TTextBox *self);
static void TTextBox_DrawSystemText(TTextBox *self, const char *text);
static TTextBoxLayoutResult TTextBox_LayoutTextLine(const TTextBox *self, char *textStart);

const component_vtbl TTextBox_vtbl =
{
	KIND_TTextBox,
	0,
	TTextBox_destroy,
	TTextBox_Message,
	TPinballComponent_port_draw,
	TPinballComponent_get_coords,
	NULL,
	NULL,
	NULL
};

TTextBox *TTextBox_new(TPinballTable *table, int groupIndex)
{
	TTextBox *self = (TTextBox *)xcalloc(sizeof(TTextBox));
	TTextBox_init(self, table, groupIndex);
	return self;
}

void TTextBox_init(TTextBox *self, TPinballTable *table, int groupIndex)
{
	TPinballComponent_init((TPinballComponent *)self, table, groupIndex, 1);
	self->vt = &TTextBox_vtbl;

	self->OffsetX = 0;
	self->OffsetY = 0;
	self->Width = 0;
	self->Height = 0;
	self->BgBmp = render_background_bitmap;
	self->Font = score_msg_fontp;
	self->CurrentMessage = NULL;
	self->PreviousMessage = NULL;
	self->Timer = 0;

	if (groupIndex > 0)
	{
		/*Full tilt: text box dimensions index is offset by resolution*/
		int arrLength;
		i16 *dimensions = loader_query_iattribute(groupIndex + fullscrn_GetResolution(), 1500, &arrLength);
		self->OffsetX = dimensions[0];
		self->OffsetY = dimensions[1];
		self->Width = dimensions[2];
		self->Height = dimensions[3];
	}
}

void TTextBox_destroy(TPinballComponent *comp)
{
	TTextBox *self = (TTextBox *)comp;
	if (self->Timer)
	{
		if (self->Timer != -1)
			timer_kill(self->Timer);
		self->Timer = 0;
	}
	while (self->CurrentMessage)
	{
		TTextBoxMessage *message = self->CurrentMessage;
		TTextBoxMessage *nextMessage = message->NextMessage;
		TTextBoxMessage_delete(message);
		self->CurrentMessage = nextMessage;
	}

	TPinballComponent_destroy(comp);
}

int TTextBox_Message(TPinballComponent *self, int code, float value)
{
	(void)self;
	(void)code;
	(void)value;
	return 0;
}

static void TTextBox_TimerExpired(int timerId, void *caller)
{
	TTextBox *tb = (TTextBox *)caller;
	TTextBoxMessage *message = tb->CurrentMessage;
	(void)timerId;
	tb->Timer = 0;
	if (message)
	{
		TTextBoxMessage *nextMessage = message->NextMessage;
		TTextBoxMessage_delete(message);
		tb->CurrentMessage = nextMessage;
		TTextBox_Draw(tb);
		control_handler(MC_ControlTimerExpired, (TPinballComponent *)tb);
	}
}

void TTextBox_Clear(TTextBox *self, int lowPriorityOnly)
{
	gdrv_bitmap8 *bmp = self->BgBmp;
	if (bmp)
		gdrv_copy_bitmap(
			render_vscreen,
			self->Width,
			self->Height,
			self->OffsetX,
			self->OffsetY,
			bmp,
			self->OffsetX,
			self->OffsetY);
	else
		gdrv_fill_bitmap(render_vscreen, self->Width, self->Height, self->OffsetX, self->OffsetY, 0);
	if (self->Timer)
	{
		if (self->Timer != -1)
			timer_kill(self->Timer);
		self->Timer = 0;
	}
	while (self->CurrentMessage && (!lowPriorityOnly || self->CurrentMessage->LowPriority))
	{
		TTextBoxMessage *message = self->CurrentMessage;
		self->CurrentMessage = message->NextMessage;
		TTextBoxMessage_delete(message);
	}
	if (self->CurrentMessage)
		TTextBox_Draw(self);
}

void TTextBox_Display(TTextBox *self, const char *text, float time, int lowPriority)
{
	if (!text)
		return;

	if (self->CurrentMessage && !strcmp(text, self->PreviousMessage->Text))
	{
		TTextBoxMessage_Refresh(self->PreviousMessage, time);
		if (self->PreviousMessage == self->CurrentMessage)
		{
			if (self->Timer && self->Timer != -1)
				timer_kill(self->Timer);
			if (time == -1.0f)
				self->Timer = -1;
			else
				self->Timer = timer_set(time, self, TTextBox_TimerExpired);
		}
	}
	else
	{
		TTextBoxMessage *message;

		if (self->Timer == -1)
			TTextBox_Clear(self, 0);

		message = TTextBoxMessage_new(text, time, lowPriority);
		if (message->Text)
		{
			if (self->CurrentMessage)
				self->PreviousMessage->NextMessage = message;
			else
				self->CurrentMessage = message;
			self->PreviousMessage = message;
			if (self->Timer == 0)
				TTextBox_Draw(self);
		}
		else
		{
			TTextBoxMessage_delete(message);
		}
	}
}

/* Full Tilt has no bitmap font: C++ drew the text with a GDI font into the
   vscreen. 3D Pinball always has the bitmap font (score_msg_fontp), so this
   draws nothing. */
static void TTextBox_DrawSystemText(TTextBox *self, const char *text)
{
	(void)self;
	(void)text;
}

static void TTextBox_Draw(TTextBox *self)
{
	gdrv_bitmap8 *bmp = self->BgBmp;
	int display;

	if (bmp)
		gdrv_copy_bitmap(
			render_vscreen,
			self->Width,
			self->Height,
			self->OffsetX,
			self->OffsetY,
			bmp,
			self->OffsetX,
			self->OffsetY);
	else
		gdrv_fill_bitmap(render_vscreen, self->Width, self->Height, self->OffsetX, self->OffsetY, 0);

	display = 0;
	while (self->CurrentMessage)
	{
		TTextBoxMessage *tmp;
		if (self->CurrentMessage->Time == -1.0f)
		{
			if (!self->CurrentMessage->NextMessage)
			{
				self->Timer = -1;
				display = 1;
				break;
			}
		}
		else if (TTextBoxMessage_TimeLeft(self->CurrentMessage) >= -2.0f)
		{
			self->Timer = timer_set(max_f(TTextBoxMessage_TimeLeft(self->CurrentMessage), 0.25f), self,
			                        TTextBox_TimerExpired);
			display = 1;
			break;
		}

		tmp = self->CurrentMessage;
		self->CurrentMessage = self->CurrentMessage->NextMessage;
		TTextBoxMessage_delete(tmp);
	}

	if (display)
	{
		/* std::vector<LayoutResult> lines */
		TTextBoxLayoutResult *lines = NULL;
		int lineCount = 0, lineCap = 0;
		int textHeight;
		char *text;
		int offY;
		int index;

		if (!self->Font)
		{
			TTextBox_DrawSystemText(self, self->CurrentMessage->Text);
			return;
		}

		textHeight = 0;
		for (text = self->CurrentMessage->Text; ; textHeight += self->Font->Height)
		{
			TTextBoxLayoutResult line;
			if (!text[0] || textHeight + self->Font->Height > self->Height)
				break;

			line = TTextBox_LayoutTextLine(self, text);
			if (line.Start == line.End)
				break;
			if (lineCount == lineCap)
			{
				lineCap = lineCap ? lineCap * 2 : 8;
				lines = (TTextBoxLayoutResult *)xrealloc(lines, sizeof(TTextBoxLayoutResult) * (size_t)lineCap);
			}
			lines[lineCount++] = line;
			text = line.End;
		}

		/* Textboxes in FT display texts centered */
		offY = self->OffsetY;
		if (pb_FullTiltMode)
			offY += (self->Height - textHeight) / 2;
		for (index = 0; index < lineCount; index++)
		{
			TTextBoxLayoutResult line = lines[index];
			int offX = self->OffsetX;
			if (pb_FullTiltMode)
				offX += (self->Width - line.Width) / 2;
			for (text = line.Start; text < line.End; text++)
			{
				gdrv_bitmap8 *charBmp = self->Font->Chars[*text & 0x7F];
				if (charBmp)
				{
					int height = charBmp->Height;
					int width = charBmp->Width;
					if (render_background_bitmap)
						gdrv_copy_bitmap_w_transparency(render_vscreen, width, height, offX, offY, charBmp, 0,
						                                0);
					else
						gdrv_copy_bitmap(render_vscreen, width, height, offX, offY, charBmp, 0, 0);
					offX += charBmp->Width + self->Font->GapWidth;
				}
			}
			offY += self->Font->Height;
		}

		if (lines)
			free(lines);
	}
}

static TTextBoxLayoutResult TTextBox_LayoutTextLine(const TTextBox *self, char *textStart)
{
	int lineWidth = 0, wordWidth = 0;
	char *wordBoundary = NULL, *textEnd;
	TTextBoxLayoutResult result;
	for (textEnd = textStart; ; ++textEnd)
	{
		int maskedChar = textEnd[0] & 0x7F;
		gdrv_bitmap8 *charBmp;
		int width;
		if (!maskedChar || maskedChar == '\n')
			break;

		charBmp = self->Font->Chars[maskedChar];
		if (!charBmp)
			continue;

		width = lineWidth + charBmp->Width + self->Font->GapWidth;
		if (width > self->Width)
		{
			if (wordBoundary)
			{
				textEnd = wordBoundary;
				lineWidth = wordWidth;
			}
			break;
		}
		if (maskedChar == ' ')
		{
			wordBoundary = textEnd;
			wordWidth = width;
		}
		lineWidth = width;
	}

	while ((*textEnd & 0x7F) == ' ')
		++textEnd;
	if ((*textEnd & 0x7F) == '\n')
		++textEnd;
	result.Start = textStart;
	result.End = textEnd;
	result.Width = lineWidth;
	return result;
}
