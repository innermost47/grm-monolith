// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "RoomKeyView.h"
#include "../PluginProcessor.h"
#include "core/ParameterRegistry.h"
#include "core/RoomKeyConstants.hpp"
#include "core/RoomKeyDesign.h"
#include "models/ui.hpp"

RoomKeyView::RoomKeyView(juce::AudioProcessorValueTreeState &state)
{
	setTooltip("Distance of each module along the keyboard. Click a curve to set it.");
	for (auto &row : notes)
		std::fill_n(row, instrument::RENDER_VOICES, -1.0f);
	follow(state, instrument::ROOM_KEY_DEPTH_ID, [this](float value) { depth = value; });
	follow(state, instrument::ROOM_KEY_PHASE_ID, [this](float value) { roomPhase = value; });
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		const juce::String prefix(instrument::ParameterRegistry::modulePrefix(m));
		follow(state, prefix + instrument::roomkeys::CURVE_ID, [this, m](float value) { shapes[m].curve = juce::roundToInt(value); });
		follow(state, prefix + instrument::roomkeys::PHASE_ID, [this, m](float value) { shapes[m].phaseDegrees = value; });
	}
}

void RoomKeyView::follow(juce::AudioProcessorValueTreeState &state, const juce::String &id, std::function<void(float)> store)
{
	links.push_back(std::make_unique<juce::ParameterAttachment>(*state.getParameter(id), [this, store = std::move(store)](float value)
	{
		store(value);
		repaint();
	}));
	links.back()->sendInitialUpdate();
}

void RoomKeyView::mouseUp(const juce::MouseEvent &event)
{
	if (!event.mouseWasClicked() || !contains(event.getPosition()) || !onPick)
		return;
	const auto area = plot();
	const double note = instrument::MIDI_NOTE_NUMBER_MAX * juce::jlimit(0.0f, 1.0f, (event.position.x - area.getX()) / area.getWidth());
	int nearest = 0;
	for (int m = 1; m < instrument::NUM_MODULES; ++m)
		if (std::abs(point(m, note).y - event.position.y) < std::abs(point(nearest, note).y - event.position.y))
			nearest = m;
	onPick(nearest);
}

void RoomKeyView::updateNotes(const GrmMonolithAudioProcessor &processor)
{
	bool changed = false;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		for (int i = 0; i < instrument::RENDER_VOICES; ++i)
		{
			const float value = isEnabled() ? processor.roomNote(m, i) : -1.0f;
			changed |= notes[m][i] != value;
			notes[m][i] = value;
		}
	if (changed)
		repaint();
}

juce::Rectangle<float> RoomKeyView::plot() const
{
	return getLocalBounds().toFloat().withTrimmedLeft(25).withTrimmedRight(9).withTrimmedTop(7).withTrimmedBottom(16);
}

juce::Point<float> RoomKeyView::point(int module, double note) const
{
	const auto area = plot();
	auto shape = shapes[module];
	shape.phaseDegrees += roomPhase;
	return {area.getX() + area.getWidth() * static_cast<float>(note / instrument::MIDI_NOTE_NUMBER_MAX),
			area.getY() + area.getHeight() * static_cast<float>(instrument::RoomKeyDesign::position(module, note, depth, shape))};
}

void RoomKeyView::mouseMove(const juce::MouseEvent &event)
{
	const auto area = plot();
	const auto fraction = juce::jlimit(0.0f, 1.0f, (event.position.x - area.getX()) / area.getWidth());
	probe = juce::roundToInt(fraction * instrument::MIDI_NOTE_NUMBER_MAX);
	repaint();
}

void RoomKeyView::mouseExit(const juce::MouseEvent &)
{
	probe = -1;
	repaint();
}

void RoomKeyView::paint(juce::Graphics &g)
{
	const auto &palette = ui::palette();
	const auto area = plot();
	g.setColour(juce::Colour(palette.charcoalDark));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 4.0f);
	g.setColour(juce::Colour(palette.darkGrey).withAlpha(0.55f));
	for (int m = 0; m <= instrument::NUM_MODULES; ++m)
		g.drawVerticalLine(juce::roundToInt(area.getX() + area.getWidth() * m / instrument::NUM_MODULES), area.getY(), area.getBottom());
	g.drawHorizontalLine(juce::roundToInt(area.getCentreY()), area.getX(), area.getRight());
	g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
	g.setColour(juce::Colour(palette.mediumGrey));
	g.drawText("Near", 1, 1, 23, 12, juce::Justification::centred);
	g.drawText("Far", 1, getHeight() - 22, 23, 12, juce::Justification::centred);
	const bool probing = isEnabled() && probe >= 0;
	const auto caption = getLocalBounds().removeFromBottom(13);
	if (probing)
		g.drawVerticalLine(juce::roundToInt(point(0, probe).x), area.getY(), area.getBottom());
	g.drawText(!isEnabled() ? "Manual" : probing ? "MIDI " + juce::String(probe) : juce::String("MIDI  0 - 127"),
			   caption, juce::Justification::centred);

	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		const auto colour = ui::moduleColour(m);
		juce::Path curve;
		curve.startNewSubPath(point(m, instrument::MIDI_NOTE_MIN));
		for (int n = instrument::MIDI_NOTE_MIN + 1; n <= instrument::MIDI_NOTE_MAX; ++n)
			curve.lineTo(point(m, n));
		g.setColour(colour.withAlpha(isEnabled() ? 0.93f : 0.28f));
		g.strokePath(curve, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved));
	}
	if (!isEnabled())
		return;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		const auto marker = [&](float note)
		{
			const auto p = point(m, note);
			g.setColour(juce::Colour(palette.obsidian));
			g.fillEllipse(p.x - 3.5f, p.y - 3.5f, 7, 7);
			g.setColour(ui::moduleColour(m));
			g.fillEllipse(p.x - 2.5f, p.y - 2.5f, 5, 5);
		};
		if (probing)
			marker(static_cast<float>(probe));
		for (float note : notes[m])
			if (note >= 0.0f)
				marker(note);
	}
}
