// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/NotePreview.h"

void NotePreview::hear(int note, float velocity, const instrument::StepTouch &touch)
{
	if (on())
		key.press(note, velocity, 0.0, touch);
}

void NotePreview::move(int note, float velocity)
{
	if (key.note() != note)
		hear(note, velocity);
}

void NotePreview::slide(int note, float velocity)
{
	if (on())
		key.slide(note, velocity);
}

void NotePreview::once(int note, float velocity, const instrument::StepTouch &touch)
{
	if (on())
		key.press(note, velocity, HeldKey::SPEAKS, touch);
}
