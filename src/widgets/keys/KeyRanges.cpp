// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/KeyRanges.h"
#include "widgets/mapping/MappingNames.h"
#include <numeric>
#include "PluginProcessor.h"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"
#include "style/BrushStroke.h"
#include "style/TextWidth.h"

namespace
{
	constexpr float THICK = 5.0f, CHOSEN = 8.0f, HANDLE = 5.0f, REACH = 11.0f, LANE = 14.0f; // px, in lanes of that height
	constexpr float THICKEST = 1.5f;														 // times that, in taller ones
	constexpr float WORDS = 18.0f;																 // px, over the stroke
	constexpr int LOWEST = instrument::MIDI_NOTE_MIN, HIGHEST = instrument::MIDI_NOTE_MAX;

	// What stands past the ends of the keyboard is drawn at its last key.
	int shown(int note) { return juce::jlimit(PianoLayout::FIRST, PianoLayout::LAST, note); }
	// The last key of the screen means the end of the range.
	int meant(int note) { return note <= PianoLayout::FIRST ? LOWEST : note >= PianoLayout::LAST ? HIGHEST : note; }
}

KeyRanges::KeyRanges(UiContext &context) : ui(context), moved(context.state)
{
	setName("Key ranges");
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		for (const bool high : {false, true})
		{
			moved.add(limit(m, high).getParameterID());
			ui.spots.add(*this, MappingNames::knob(limit(m, high).getParameterID()), [this, m, high]
			{
				const auto lane = bar(m);
				return juce::Rectangle<float>(3.0f * HANDLE, lane.getHeight()).withCentre({high ? lane.getRight() - HANDLE : lane.getX() + HANDLE, lane.getCentreY()}).toNearestInt();
			});
		}
	ui.frames.add(this);
}

KeyRanges::~KeyRanges()
{
	release();
	ui.frames.remove(this);
}

juce::RangedAudioParameter &KeyRanges::limit(int module, bool high) const
{
	return *ui.state.getParameter(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + (high ? instrument::keyrange::HIGH_ID : instrument::keyrange::LOW_ID));
}

int KeyRanges::key(int module, bool high) const
{
	const auto &parameter = limit(module, high);
	return juce::roundToInt(parameter.convertFrom0to1(parameter.getValue()));
}

juce::String KeyRanges::span(int module) const
{
	return juce::String(instrument::Tuning::noteName(key(module, false))) + " to " + juce::String(instrument::Tuning::noteName(key(module, true)));
}

void KeyRanges::lineUp(const PianoLayout &keys)
{
	piano = keys;
	scale = piano.scale();
	repaint();
}

void KeyRanges::frame(double)
{
	if (isShowing() && (moved.moved() | (std::exchange(shownModule, ui.view.module.load()) != ui.view.module.load()) | (std::exchange(names, ui.modules.version()) != ui.modules.version())))
		repaint();
}

juce::Rectangle<float> KeyRanges::bar(int module) const
{
	const float lane = static_cast<float>(getHeight()) / static_cast<float>(instrument::NUM_MODULES);
	const auto [low, high] = std::minmax(key(module, false), key(module, true));
	const float from = piano.key(shown(low), 1.0f).getX(), to = piano.key(shown(high), 1.0f).getRight();
	return {from, lane * static_cast<float>(module), juce::jmax(2.0f * HANDLE, to - from), lane};
}

void KeyRanges::paint(juce::Graphics &g)
{
	const int chosen = ui.view.module.load();
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		const auto area = bar(m);
		const bool own = m == chosen, told = area.getHeight() >= WORDS + LANE;
		const float y = area.getCentreY() + (told ? 0.5f * WORDS : 0.0f), fine = juce::jmin(THICKEST, (area.getHeight() - (told ? WORDS : 0.0f)) / LANE);
		const auto ink = ui::moduleColour(m).withMultipliedAlpha(own ? 1.0f : 0.55f);
		if (told)
		{
			const juce::Font font(juce::FontOptions(ui::Typography{}.regular));
			const std::pair<juce::String, juce::Colour> written[] = {{instrument::MODULE_NAMES[m], ui::moduleInk(m)}, {ui.modules.nameOf(m), juce::Colour(ui::palette().warmWhite)}, {span(m), juce::Colour(ui::palette().mediumGrey)}};
			const auto width = [&font](const juce::String &text) { return static_cast<float>(ui::textWidth(font, text) + 9); };
			const float all = std::accumulate(std::begin(written), std::end(written), 0.0f, [&width](float sum, const auto &one) { return sum + width(one.first); });
			auto words = juce::Rectangle<float>(area.getX(), y - fine * HANDLE - WORDS, all, WORDS).constrainedWithin(getLocalBounds().toFloat());
			g.setFont(font);
			for (const auto &[text, colour] : written)
			{
				g.setColour(colour);
				g.drawText(text, words.removeFromLeft(width(text)), juce::Justification::centredLeft);
			}
		}
		g.setColour(ink);
		g.fillPath(BrushStroke::line({area.getX() + HANDLE, y}, {area.getRight() - HANDLE, y}, fine * (own ? CHOSEN : THICK)));
		for (const float x : {area.getX() + HANDLE, area.getRight() - HANDLE})
		{
			g.setColour(own ? juce::Colour(ui::palette().warmWhite) : ink);
			g.fillPath(BrushStroke::drop({x, y}, fine * (own ? HANDLE : HANDLE - 1.0f), m));
		}
	}
}

KeyRanges::Hold KeyRanges::holdAt(juce::Point<float> position) const
{
	const int module = juce::jlimit(0, instrument::NUM_MODULES - 1, static_cast<int>(position.y * instrument::NUM_MODULES / juce::jmax(1.0f, static_cast<float>(getHeight()))));
	const auto area = bar(module);
	// Two ends that touch: the one on the side of the mouse.
	const float fromLow = std::abs(position.x - area.getX() - HANDLE), fromHigh = std::abs(position.x - area.getRight() + HANDLE);
	if (juce::jmin(fromLow, fromHigh) < REACH)
		return {module, fromLow < fromHigh ? Part::Low : Part::High};
	return {module, area.contains(position) ? Part::Whole : Part::None};
}

void KeyRanges::mouseMove(const juce::MouseEvent &e)
{
	const auto [module, part] = holdAt(e.position);
	setMouseCursor(part == Part::None ? juce::MouseCursor::NormalCursor : part == Part::Whole ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::LeftRightResizeCursor);
	setTooltip(juce::String(instrument::MODULE_NAMES[module]) + " (" + ui.modules.nameOf(module) + "): " + span(module) + ". An end or the whole can be pulled; a double-click gives the whole keyboard.");
}

void KeyRanges::mouseDown(const juce::MouseEvent &e)
{
	release();
	held = holdAt(e.position);
	ui.view.module.store(held.module);
	if (e.mods.isPopupMenu())
	{
		if (ui.learn && (held.part == Part::Low || held.part == Part::High))
			ui.learn(limit(held.module, held.part == Part::High).getParameterID(), this);
		held = {};
		return;
	}
	if (held.part == Part::None)
		return;
	grabbed = juce::roundToInt(scale.keyAt(e.position.x));
	lowBefore = key(held.module, false);
	highBefore = key(held.module, true);
	ui.processor.edits().beginSound();
	for (const bool high : {false, true})
		limit(held.module, high).beginChangeGesture();
}

void KeyRanges::place(int module, int low, int high)
{
	for (const auto &[parameter, value] : {std::pair{&limit(module, false), low}, {&limit(module, true), high}})
		if (key(module, parameter == &limit(module, true)) != value)
			parameter->setValueNotifyingHost(parameter->convertTo0to1(static_cast<float>(value)));
}

void KeyRanges::mouseDrag(const juce::MouseEvent &e)
{
	const int note = juce::jlimit(PianoLayout::FIRST, PianoLayout::LAST, juce::roundToInt(scale.keyAt(e.position.x)));
	switch (held.part)
	{
	case Part::None: return;
	case Part::Low: return place(held.module, juce::jmin(meant(note), highBefore), highBefore);
	case Part::High: return place(held.module, lowBefore, juce::jmax(meant(note), lowBefore));
	case Part::Whole:
	{
		const int by = juce::jlimit(LOWEST - lowBefore, HIGHEST - highBefore, note - grabbed);
		return place(held.module, lowBefore + by, highBefore + by);
	}
	}
}

void KeyRanges::release()
{
	if (held.part == Part::None)
		return;
	for (const bool high : {false, true})
		limit(held.module, high).endChangeGesture();
	ui.processor.edits().endSound();
	held = {};
}

void KeyRanges::mouseUp(const juce::MouseEvent &) { release(); }

void KeyRanges::mouseDoubleClick(const juce::MouseEvent &e)
{
	release();
	const int module = holdAt(e.position).module;
	ui.processor.edits().changeSound([this, module] { place(module, LOWEST, HIGHEST); });
}
