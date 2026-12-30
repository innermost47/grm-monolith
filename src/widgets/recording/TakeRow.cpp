// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakeRow.h"
#include "widgets/recording/TakeClock.h"

namespace
{
	constexpr int KEY = 28, LENGTH = 62, GAP = 6;
}

TakeRow::TakeRow()
{
	for (auto *one : {&play, &stop, &bin})
		addChildComponent(one);
	bin.setVisible(true);
	bin.setFaint(true);
	play.onClick = stop.onClick = [this] { onPlay(row); };
	bin.onClick = [this] { onDelete(row); };
	name.setInterceptsMouseClicks(false, true); // the row itself is chosen; the text is open once it is being written
	name.setFont(juce::FontOptions(ui::Typography{}.regular));
	name.setMinimumHorizontalScale(0.8f);
	name.onEditorShow = [this]
	{
		name.getCurrentTextEditor()->setText(entry.file.getFileNameWithoutExtension(), false); // its whole name, not how the list tells it
		name.getCurrentTextEditor()->selectAll();
	};
	name.onTextChange = [this] { onName(row, name.getText()); };
	addAndMakeVisible(name);
}

void TakeRow::show(int index, const instrument::TakeEntry &take, const juce::String &told, bool chosen, bool playing)
{
	row = index;
	if (isRenamed() && take.file == entry.file)
		return;
	name.hideEditor(true);
	entry = take;
	lit = chosen;
	sounding = playing;
	setName("Take " + take.file.getFileNameWithoutExtension());
	name.setText(told, juce::dontSendNotification);
	name.setColour(juce::Label::textColourId, juce::Colour(playing ? ui::palette().gold : ui::palette().warmWhite));
	play.setVisible(!playing);
	stop.setVisible(playing);
	repaint();
}

void TakeRow::rename() { name.showEditor(); }

void TakeRow::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	if (lit)
	{
		g.setColour(juce::Colour(p.gold).withAlpha(0.16f));
		g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(0.0f, 1.0f), 9.0f);
	}
	g.setColour(juce::Colour(p.mediumGrey).brighter(0.3f));
	g.setFont(juce::FontOptions(ui::Typography{}.info));
	g.drawText(ui::takeClock(entry.seconds), getLocalBounds().withTrimmedRight(KEY + 2 * GAP).removeFromRight(LENGTH), juce::Justification::centredRight);
}

void TakeRow::resized()
{
	auto area = getLocalBounds().reduced(GAP, 0);
	const auto key = [](juce::Rectangle<int> place) { return place.withSizeKeepingCentre(juce::jmin(KEY, place.getHeight()), juce::jmin(KEY, place.getHeight())); };
	const auto first = key(area.removeFromLeft(KEY));
	play.setBounds(first);
	stop.setBounds(first);
	bin.setBounds(key(area.removeFromRight(KEY)));
	name.setBounds(area.withTrimmedLeft(GAP).withTrimmedRight(LENGTH + GAP));
}

void TakeRow::mouseDown(const juce::MouseEvent &e)
{
	onChoose(row);
	if (e.mods.isPopupMenu())
		onMenu(row);
}

void TakeRow::mouseDoubleClick(const juce::MouseEvent &e)
{
	if (!e.mods.isPopupMenu())
		rename();
}
