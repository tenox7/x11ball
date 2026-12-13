/* ttbmsg.c - TTextBoxMessage: one message in the queue of a TTextBox. Converted from TTextBoxMessage.cpp of SpaceCadetPinball. */

#include "ttbmsg.h"
#include "pb.h"

TTextBoxMessage *TTextBoxMessage_new(const char *text, float time, int lowPriority)
{
	TTextBoxMessage *self = (TTextBoxMessage *)xcalloc(sizeof(TTextBoxMessage));
	TTextBoxMessage_init(self, text, time, lowPriority);
	return self;
}

void TTextBoxMessage_init(TTextBoxMessage *self, const char *text, float time, int lowPriority)
{
	self->NextMessage = NULL;
	self->Time = time;
	self->EndTicks = pb_time_ticks + (int)(time * 1000.0f);
	self->LowPriority = lowPriority != 0;
	if (text)
	{
		const size_t textLen = strlen(text) + 1;
		self->Text = (char *)xmalloc(textLen);
		if (self->Text)
			strncpy(self->Text, text, textLen);
	}
	else
		self->Text = NULL;
}

void TTextBoxMessage_destroy(TTextBoxMessage *self)
{
	if (self->Text)
		free(self->Text);
}

void TTextBoxMessage_delete(TTextBoxMessage *self)
{
	if (!self)
		return;
	TTextBoxMessage_destroy(self);
	free(self);
}

float TTextBoxMessage_TimeLeft(const TTextBoxMessage *self)
{
	return (float)(self->EndTicks - pb_time_ticks) * 0.001f;
}

void TTextBoxMessage_Refresh(TTextBoxMessage *self, float time)
{
	self->Time = time;
	self->EndTicks = pb_time_ticks + (int)(time * 1000.0f);
}
