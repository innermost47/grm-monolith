// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/ClipTools.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr int GAP = 2, TOOLS = 5, NAME = 62;
}

ClipTools::ClipTools()
	: frame(ui::IconId::selectArea, "Select: a drag draws a frame around notes or steps instead of writing. Shift does it for one drag alone.", IconButton::Behaviour::toggle),
	  copy(ui::IconId::copySimple, "Copy what is selected, or the bars in sight (Ctrl+C)"), cut(ui::IconId::scissors, "Cut what is selected, or the bars in sight (Ctrl+X)"),
	  paste(ui::IconId::clipboard, "Paste on the selection, or from the first bar in sight: here, in another bar, on another track, in another scene (Ctrl+V)"),
	  duplicate(ui::IconId::duplicate, "Duplicate what is selected, or the bars in sight, right after (Ctrl+D). It grows longer if it has to.")
{
	setName("Clipboard");
	frame.setName("Select notes");
	frame.onClick = [this] { if (onFrame) onFrame(frame.getToggleState()); };
	const auto add = [this](IconButton &button, const char *name, instrument::ClipAct act)
	{
		button.setName(name);
		button.onClick = [this, act] { if (onAct) onAct(act); };
	};
	add(copy, "Copy", instrument::ClipAct::Copy);
	add(cut, "Cut", instrument::ClipAct::Cut);
	add(paste, "Paste", instrument::ClipAct::Paste);
	add(duplicate, "Duplicate", instrument::ClipAct::Duplicate);
	for (auto *button : {&frame, &copy, &cut, &paste, &duplicate})
	{
		button->setMouseClickGrabsKeyboardFocus(false); // the notes keep the arrows
		addAndMakeVisible(button);
	}
}

void ClipTools::allow(bool work, bool canPaste)
{
	for (auto *tool : {&frame, &copy, &cut, &duplicate})
		tool->setEnabled(work);
	paste.setEnabled(work && canPaste);
}

void ClipTools::showTrack(int module)
{
	if (std::exchange(track, module) != module)
		repaint();
}

void ClipTools::paint(juce::Graphics &g)
{
	g.setColour(ui::moduleInk(track));
	g.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
	g.drawText(instrument::MODULE_NAMES[track], getLocalBounds().removeFromLeft(NAME).withTrimmedRight(3 * GAP), juce::Justification::centredRight);
}

int ClipTools::widthFor(int side) { return NAME + TOOLS * side + (TOOLS - 1) * GAP; }

void ClipTools::resized()
{
	auto area = getLocalBounds().withTrimmedLeft(NAME);
	for (auto *button : {&frame, &copy, &cut, &paste, &duplicate})
	{
		button->setBounds(area.removeFromLeft(area.getHeight()));
		area.removeFromLeft(GAP);
	}
}
