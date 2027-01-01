// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/RecordMark.h"
#include "PluginProcessor.h"
#include "style/TextWidth.h"
#include "widgets/recording/TakeClock.h"

RecordMark::RecordMark(UiContext &context) : ui(context)
{
	setName("Recording mark");
	setInterceptsMouseClicks(false, false);
	ui.frames.add(this);
}
RecordMark::~RecordMark() { ui.frames.remove(this); }

void RecordMark::frame(double)
{
	auto *alone = ui.processor.standalone();
	juce::String now;
	if (alone != nullptr && alone->recorder.isRecording())
		now = ui::takeClock(alone->recorder.seconds());
	else if (alone != nullptr && alone->film.state() == instrument::FilmRecorder::State::Filming)
		now = ui::takeClock(alone->film.seconds());
	else if (alone != nullptr && (alone->recorder.problem().isNotEmpty() || alone->film.problem().isNotEmpty()) && !ui.view.showsMaster())
		now = "stopped";
	if (now == text)
		return;
	const bool was = shows();
	text = now;
	if (was != shows() && onChange)
		onChange();
	repaint();
}

void RecordMark::paint(juce::Graphics &g)
{
	if (!shows())
		return;
	constexpr float DROP = 8.0f, GAP = 5.0f;
	const juce::Font font{juce::FontOptions(ui::Typography{}.info)};
	const float width = static_cast<float>(ui::textWidth(font, text));
	auto area = getLocalBounds().toFloat().withSizeKeepingCentre(juce::jmin(static_cast<float>(getWidth()), DROP + GAP + width + 2.0f), static_cast<float>(getHeight()));
	g.setColour(juce::Colour(ui::palette().terracotta));
	g.fillEllipse(area.removeFromLeft(DROP).withSizeKeepingCentre(DROP, DROP));
	g.setColour(juce::Colour(ui::palette().warmWhite));
	g.setFont(font);
	g.drawFittedText(text, area.withTrimmedLeft(GAP).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
}
