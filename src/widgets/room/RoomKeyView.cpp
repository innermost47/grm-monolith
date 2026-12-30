// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/room/RoomKeyView.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/room/keys/RoomKeyDesign.h"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"
#include "style/BrushStroke.h"

namespace
{
	constexpr float STROKE = 4.6f, OTHERS = 1.8f, RING = 4.0f, NOTE = 4.5f, EDGE = 8.0f;
	constexpr double SAMPLED = 0.5; // keys between two points of a curve
	constexpr int LABEL = 78, LABEL_HEIGHT = 17;
	constexpr const char *HINT = "A drag draws how far this module stands for each key. Double-click: its zone.", *OFF_HINT = "The keys move nothing: each module stays where the room has it";
	constexpr const char *ROOM_SIZE_ID = "coup_room", *PAN_ID = "pan";
}

RoomKeyView::RoomKeyView(UiContext &context) : ui(context), moved(context.state)
{
	using namespace instrument;
	setName("Key distances");
	for (auto &row : notes)
		std::fill_n(row, RENDER_VOICES, -1.0f);
	for (const auto *id : {ROOM_KEY_DEPTH_ID, ROOM_KEY_PHASE_ID, ROOM_SIZE_ID})
		moved.add(id);
	for (int m = 0; m < NUM_MODULES; ++m)
	{
		const juce::String prefix(ParameterRegistry::modulePrefix(m));
		for (const auto *id : {roomkeys::CURVE_ID, roomkeys::PHASE_ID, roomkeys::REPEATS_ID, PAN_ID})
			moved.add(prefix + id);
		for (int k = 0; k < RoomKeyShape::POINTS; ++k)
			moved.add(prefix + juce::String(roomkeys::pointId(k)));
	}
	enablementChanged();
	ui.frames.add(this);
}

RoomKeyView::~RoomKeyView()
{
	lift();
	ui.frames.remove(this);
}

void RoomKeyView::enablementChanged()
{
	lift();
	setTooltip(isEnabled() ? HINT : OFF_HINT);
	setMouseCursor(isEnabled() ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor);
	repaint();
}

juce::Rectangle<float> RoomKeyView::plot() const { return getLocalBounds().toFloat().reduced(linedUp ? 0.0f : EDGE, juce::jmin(EDGE, EDGE * static_cast<float>(getHeight()) / HEIGHT)); }

void RoomKeyView::lineUp(KeyScale keys)
{
	scale = std::move(keys);
	linedUp = true;
	measure();
}

void RoomKeyView::resized()
{
	if (!linedUp)
		scale = KeyScale::even(instrument::MIDI_NOTE_MIN, instrument::MIDI_NOTE_MAX, plot().getX(), plot().getRight());
	measure();
}

juce::Point<float> RoomKeyView::at(int module, double key) const
{
	const auto area = plot();
	const double height = 1.0 - instrument::RoomKeyDesign::proximity(module, key, shapes[static_cast<std::size_t>(module)]);
	return {scale.place(key), area.getBottom() - area.getHeight() * static_cast<float>(height)};
}

void RoomKeyView::measure()
{
	shownModule = ui.view.module.load();
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		shapes[static_cast<std::size_t>(m)] = instrument::RoomKeyPen::read(ui.state, m);
	if (scale.isEmpty())
		return;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		juce::Path curve;
		curve.startNewSubPath(at(m, scale.first() - SAMPLED));
		for (double key = scale.first(); key <= scale.last() + SAMPLED; key += SAMPLED)
			curve.lineTo(at(m, key));
		strokes[static_cast<std::size_t>(m)] = BrushStroke::along(curve, m == shownModule ? STROKE : OTHERS);
	}
	repaint();
}

void RoomKeyView::frame(double)
{
	if (!isShowing())
		return;
	if (moved.moved() | (shownModule != ui.view.module.load()))
		measure();
	bool changed = false;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		for (int voice = 0; voice < instrument::RENDER_VOICES; ++voice)
		{
			const float note = isEnabled() ? ui.processor.roomNote(m, voice) : -1.0f;
			changed |= std::exchange(notes[m][voice], note) != note;
		}
	if (changed)
		repaint();
}

juce::String RoomKeyView::distanceAt(int module, double height) const
{
	const auto read = [this](const juce::String &id) { return static_cast<double>(ui.state.getRawParameterValue(id)->load()); };
	const double metres = instrument::RoomKeyDesign::metres(instrument::RoomGeometry(read(ROOM_SIZE_ID)), read(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + PAN_ID),
															height * read(instrument::ROOM_KEY_DEPTH_ID));
	return juce::String(metres, 1) + " m";
}

void RoomKeyView::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto area = plot(), whole = getLocalBounds().toFloat();
	g.setColour(juce::Colour(p.obsidian));
	g.fillRoundedRectangle(whole, ui::CONTROL_CORNER);
	if (scale.isEmpty())
		return;
	g.reduceClipRegion(getLocalBounds());
	g.setColour(juce::Colour(p.darkGrey).withAlpha(0.45f));
	for (int note = scale.first(); note <= scale.last(); ++note)
		if (note % instrument::OCTAVE_SEMITONES == 0)
			g.fillRect(juce::Rectangle<float>(scale.place(note) - 0.5f, whole.getY() + 4.0f, 1.0f, whole.getHeight() - 8.0f));
	const float alpha = isEnabled() ? 1.0f : 0.3f;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		if (m != shownModule)
		{
			g.setColour(ui::moduleColour(m).withMultipliedAlpha(0.6f * alpha));
			g.fillPath(strokes[static_cast<std::size_t>(m)]);
		}
	const auto own = ui::moduleColour(shownModule);
	g.setColour(own.withMultipliedAlpha(alpha));
	g.fillPath(strokes[static_cast<std::size_t>(shownModule)]);
	const ui::Typography type;
	g.setFont(juce::FontOptions(type.regular));
	if (!isEnabled())
	{
		g.setColour(juce::Colour(p.warmWhite).withAlpha(0.8f));
		g.drawFittedText(OFF_HINT, getLocalBounds().reduced(12, 0), juce::Justification::centred, 1, 0.8f);
		return;
	}
	const auto &shape = shapes[static_cast<std::size_t>(shownModule)];
	if (shape.curve == instrument::RoomKeyDrawn)
		for (int k = 0; k < instrument::RoomKeyShape::POINTS; ++k)
		{
			const double first = instrument::RoomKeyDesign::keyOf(k, shape);
			for (double key = first + std::ceil((scale.first() - 0.5 - first) / shape.period) * shape.period; key <= scale.last() + 0.5; key += shape.period)
			{
				const float radius = juce::jmin(RING, 0.32f * static_cast<float>(shape.period) / instrument::RoomKeyShape::POINTS * (scale.place(key + 1.0) - scale.place(key)));
				const auto spot = juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(at(shownModule, key));
				g.setColour(juce::Colour(p.obsidian));
				g.fillEllipse(spot);
				g.setColour(own.brighter(0.4f));
				g.drawEllipse(spot, 1.6f);
			}
		}
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		for (const float note : notes[m])
			if (note >= static_cast<float>(scale.first()) && note <= static_cast<float>(scale.last()))
			{
				const auto spot = at(m, note);
				g.setColour(juce::Colour(p.obsidian));
				g.fillEllipse(juce::Rectangle<float>(2.0f * NOTE + 3.0f, 2.0f * NOTE + 3.0f).withCentre(spot));
				g.setColour(ui::moduleColour(m).brighter(0.3f));
				g.fillPath(BrushStroke::drop(spot, NOTE, m));
			}
	const auto told = area.reduced(8.0f, 0.0f).toNearestInt();
	const auto write = [&](const juce::String &text, juce::Justification where, juce::Colour ink)
	{
		const auto place = where.appliedToRectangle(juce::Rectangle<int>(juce::jmin(told.getWidth(), LABEL), LABEL_HEIGHT), told);
		g.setColour(juce::Colour(p.obsidian).withAlpha(0.65f)); // over the curves
		g.fillRoundedRectangle(place.toFloat().expanded(4.0f, 0.0f), 4.0f);
		g.setColour(ink);
		g.drawText(text, place, juce::Justification::centredLeft);
	};
	if (probe < 0.0)
	{
		write("Far, " + distanceAt(shownModule, 1.0), juce::Justification::topLeft, juce::Colour(p.mediumGrey));
		write("Near, " + distanceAt(shownModule, 0.0), juce::Justification::bottomLeft, juce::Colour(p.mediumGrey));
		return;
	}
	const auto spot = at(shownModule, probe);
	g.setColour(juce::Colour(p.mediumGrey));
	g.fillRect(juce::Rectangle<float>(spot.x - 0.5f, whole.getY() + 4.0f, 1.0f, whole.getHeight() - 8.0f));
	write(juce::String(instrument::Tuning::noteName(juce::roundToInt(probe))) + ", " + distanceAt(shownModule, (area.getBottom() - spot.y) / area.getHeight()),
		  spot.x < whole.getCentreX() ? juce::Justification::topRight : juce::Justification::topLeft, juce::Colour(p.warmWhite)); // away from the mouse
}

RoomKeyView::Spot RoomKeyView::spotAt(juce::Point<float> position) const
{
	const auto area = plot();
	return {juce::jlimit(scale.first() - 0.5, scale.last() + 0.5, scale.keyAt(position.x)), juce::jlimit(0.0, 1.0, static_cast<double>((area.getBottom() - position.y) / area.getHeight()))};
}

void RoomKeyView::mouseMove(const juce::MouseEvent &e)
{
	if (!isEnabled() || scale.isEmpty())
		return;
	const double under = juce::jlimit(static_cast<double>(scale.first()), static_cast<double>(scale.last()), std::round(scale.keyAt(e.position.x)));
	if (std::exchange(probe, under) != under)
		repaint();
}

void RoomKeyView::mouseExit(const juce::MouseEvent &)
{
	if (std::exchange(probe, -1.0) >= 0.0)
		repaint();
}

void RoomKeyView::mouseDown(const juce::MouseEvent &e)
{
	if (!isEnabled() || scale.isEmpty() || !e.mods.isLeftButtonDown())
		return;
	lift();
	ui.processor.edits().beginSound();
	pen = std::make_unique<instrument::RoomKeyPen>(ui.state, ui.view.module.load());
	last = spotAt(e.position);
	pen->draw(last.key, last.height, last.key, last.height);
}

void RoomKeyView::mouseDrag(const juce::MouseEvent &e)
{
	if (pen == nullptr)
		return;
	const auto spot = spotAt(e.position);
	pen->draw(last.key, last.height, spot.key, spot.height);
	last = spot;
	mouseMove(e);
}

void RoomKeyView::lift()
{
	if (pen == nullptr)
		return;
	pen.reset();
	ui.processor.edits().endSound();
}

void RoomKeyView::mouseUp(const juce::MouseEvent &) { lift(); }

void RoomKeyView::mouseDoubleClick(const juce::MouseEvent &)
{
	lift();
	if (isEnabled())
		ui.processor.edits().changeSound([this] { instrument::RoomKeyPen(ui.state, ui.view.module.load()).reset(); });
}
