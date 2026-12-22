// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "KeyboardDock.h"
#include "../PluginProcessor.h"
#include "../core/KeyRangeConstants.hpp"
#include "../core/ParameterRegistry.h"
#include "../core/Tuning.h"
#include "../models/ui.hpp"

namespace
{
	constexpr int FIRST = 21, LAST = 108; // the keys of a piano
	constexpr int KEYS_HEIGHT = 74, RANGE = 7;
	constexpr float PAD = 14.0f;

	bool isBlack(int note) { return juce::MidiMessage::isMidiNoteBlack(note); }
	int whitesBefore(int note)
	{
		int count = 0;
		for (int n = FIRST; n < note; ++n)
			count += isBlack(n) ? 0 : 1;
		return count;
	}
	const int WHITES = whitesBefore(LAST + 1);
}

KeyboardDock::KeyboardDock(UiContext &context) : ui(context)
{
	setName("Keyboard dock");
	lit.fill(-1);
	ui.frames.add(this);
}

KeyboardDock::~KeyboardDock()
{
	press(-1, 0.0f);
	ui.frames.remove(this);
}

int KeyboardDock::preferredHeight() { return 10 + instrument::NUM_MODULES * RANGE + 4 + KEYS_HEIGHT + 10; }

juce::RangedAudioParameter &KeyboardDock::range(int module, bool high) const
{
	return *ui.state.getParameter(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + (high ? instrument::keyrange::HIGH_ID : instrument::keyrange::LOW_ID));
}

int KeyboardDock::limit(int module, bool high) const
{
	const auto &parameter = range(module, high);
	return juce::roundToInt(parameter.convertFrom0to1(parameter.getValue()));
}

juce::Rectangle<float> KeyboardDock::keyBounds(int note) const
{
	const float width = (static_cast<float>(getWidth()) - 2.0f * PAD) / static_cast<float>(WHITES), top = static_cast<float>(getHeight() - KEYS_HEIGHT - 10);
	const float x = PAD + width * static_cast<float>(whitesBefore(note));
	if (isBlack(note))
		return {x - width * 0.31f, top, width * 0.62f, KEYS_HEIGHT * 0.6f};
	return juce::Rectangle<float>(x, top, width, KEYS_HEIGHT).reduced(0.8f, 0.0f);
}

juce::Rectangle<float> KeyboardDock::rangeBounds(int module) const
{
	const auto low = keyBounds(juce::jlimit(FIRST, LAST, limit(module, false))), high = keyBounds(juce::jlimit(FIRST, LAST, limit(module, true)));
	return juce::Rectangle<float>::leftTopRightBottom(low.getX(), 0.0f, juce::jmax(low.getRight(), high.getRight()), 4.0f).translated(0.0f, 10.0f + static_cast<float>(module * RANGE));
}

int KeyboardDock::keyAt(juce::Point<float> position) const
{
	for (const bool black : {true, false})
		for (int note = FIRST; note <= LAST; ++note)
			if (isBlack(note) == black && keyBounds(note).contains(position))
				return note;
	return -1;
}

KeyboardDock::End KeyboardDock::endAt(juce::Point<float> position) const
{
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		const auto bar = rangeBounds(m);
		if (std::abs(position.y - bar.getCentreY()) > RANGE * 0.5f)
			continue;
		for (const bool high : {false, true})
			if (std::abs(position.x - (high ? bar.getRight() : bar.getX())) < 12.0f)
				return {m, high};
	}
	return {};
}

void KeyboardDock::frame(double)
{
	if (!isShowing())
		return;
	std::array<int, 128> now;
	now.fill(-1);
	std::vector<int> ends;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		for (int voice = 0; voice < instrument::RENDER_VOICES; ++voice)
			if (const int key = juce::roundToInt(ui.processor.roomNote(m, voice)); key >= 0 && key < 128)
				now[static_cast<std::size_t>(key)] = m;
		ends.push_back(limit(m, false));
		ends.push_back(limit(m, true));
	}
	if (now == lit && ends == limits)
		return;
	lit = now;
	limits = std::move(ends);
	repaint();
}

void KeyboardDock::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		const auto bar = rangeBounds(m);
		g.setColour(ui::moduleColour(m));
		g.fillRoundedRectangle(bar, 2.0f);
		g.setColour(juce::Colour(p.warmWhite));
		g.fillRoundedRectangle(bar.withWidth(12.0f), 2.0f);
		g.fillRoundedRectangle(bar.withLeft(bar.getRight() - 12.0f), 2.0f);
	}
	for (const bool black : {false, true})
		for (int note = FIRST; note <= LAST; ++note)
		{
			if (isBlack(note) != black)
				continue;
			const auto key = keyBounds(note);
			const int module = lit[static_cast<std::size_t>(note)];
			g.setColour(module >= 0 ? ui::moduleColour(module) : note == pressed ? juce::Colour(p.gold) : juce::Colour(black ? p.obsidian : p.warmWhite).withMultipliedBrightness(black ? 1.0f : 0.92f));
			g.fillRoundedRectangle(key, 3.0f);
			if (black)
			{
				g.setColour(juce::Colour(p.darkGrey));
				g.drawRoundedRectangle(key.reduced(0.5f), 3.0f, 1.0f);
			}
			else if (note % instrument::OCTAVE_SEMITONES == 0)
			{
				g.setColour(juce::Colour(p.darkGrey));
				g.setFont(juce::FontOptions(12.0f));
				g.drawFittedText(juce::String(instrument::Tuning::noteName(note)), key.withTop(key.getBottom() - 17.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
			}
		}
}

void KeyboardDock::press(int note, float velocity)
{
	if (note == pressed)
		return;
	if (pressed >= 0)
		ui.processor.screenKeys().play(pressed, 0.0f);
	pressed = note;
	if (note >= 0)
		ui.processor.screenKeys().play(note, velocity);
	repaint();
}

void KeyboardDock::mouseMove(const juce::MouseEvent &e)
{
	const auto end = endAt(e.position);
	setMouseCursor(end.module >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
	setTooltip(end.module < 0 ? juce::String() : juce::String(instrument::MODULE_NAMES[end.module]) + (end.high ? ", last key: " : ", first key: ") +
		juce::String(instrument::Tuning::noteName(limit(end.module, end.high))));
}

void KeyboardDock::mouseDown(const juce::MouseEvent &e)
{
	pulled = endAt(e.position);
	if (pulled.module >= 0)
	{
		if (e.mods.isPopupMenu())
		{
			if (ui.learn)
				ui.learn(range(pulled.module, pulled.high).getParameterID(), this);
			pulled = {};
			return;
		}
		range(pulled.module, pulled.high).beginChangeGesture();
		return;
	}
	mouseDrag(e);
}

void KeyboardDock::mouseDrag(const juce::MouseEvent &e)
{
	if (pulled.module >= 0)
	{
		const int key = keyAt({juce::jlimit(PAD + 1.0f, static_cast<float>(getWidth()) - PAD - 2.0f, e.position.x), keyBounds(FIRST).getBottom() - 4.0f});
		if (key < 0)
			return;
		const int other = limit(pulled.module, !pulled.high);
		const int wanted = pulled.high ? (key >= LAST ? 127 : juce::jmax(key, other)) : (key <= FIRST ? 0 : juce::jmin(key, other));
		auto &parameter = range(pulled.module, pulled.high);
		parameter.setValueNotifyingHost(parameter.convertTo0to1(static_cast<float>(wanted)));
		return;
	}
	const int note = keyAt(e.position);
	if (note < 0)
		return press(-1, 0.0f);
	const auto key = keyBounds(note);
	press(note, juce::jlimit(0.15f, 1.0f, (e.position.y - key.getY()) / key.getHeight() + 0.1f)); // stronger towards the edge
}

void KeyboardDock::mouseUp(const juce::MouseEvent &)
{
	if (pulled.module >= 0)
		range(pulled.module, pulled.high).endChangeGesture();
	pulled = {};
	press(-1, 0.0f);
}
