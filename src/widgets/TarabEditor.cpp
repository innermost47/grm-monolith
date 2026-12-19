// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/TarabEditor.h"
#include <algorithm>
#include <cmath>
#include "core/Tuning.h"

namespace
{
	using namespace instrument;

	// Pitch choices are grouped by octave but keep the same stable IDs as
	// the flat host parameter. A pinned pitch is absolute, even when Sa moves.
	void addPitches(juce::ComboBox &menu, int first, const juce::StringArray &items)
	{
		for (int i = 0; i < first; ++i)
			menu.addItem(items[i], i + 1);
		if (first)
			menu.addSeparator();
		for (int start = 0; start < MIDI_KEY_COUNT; start += OCTAVE_SEMITONES)
		{
			juce::PopupMenu octave;
			const int end = std::min(start + OCTAVE_SEMITONES, MIDI_KEY_COUNT);
			for (int n = start; n < end; ++n)
				octave.addItem(first + n + 1, items[first + n]);
			const auto range = Tuning::noteName(start) + " - " + Tuning::noteName(end - 1);
			menu.getRootMenu()->addSubMenu(juce::String(range), octave);
		}
	}
}

TarabEditor::TarabEditor(juce::AudioProcessorValueTreeState &state, const juce::String &prefix)
	: parameters(state), enableLink(state, prefix + tarab::ENABLE_ID, enable),
	  soloLink(state, prefix + tarab::SOLO_ID, solo), levelLink(state, prefix + tarab::LEVEL_ID, level)
{
	setName("Tarab");
	addAndMakeVisible(enable);
	addAndMakeVisible(solo);
	addAndMakeVisible(level);
	addAndMakeVisible(follow);
	level.setName("Tarab pickup");
	level.setSliderStyle(juce::Slider::LinearHorizontal);
	level.setTextBoxStyle(juce::Slider::TextBoxRight, false, sizes.tarabControlWidth / 2, sizes.buttonHeight);
	level.setDoubleClickReturnValue(true, 0.0);
	level.textFromValueFunction = [](double db)
	{
		return db <= -tarab::PICKUP_LIMIT_DB ? juce::String("Mute") : juce::String(db, 1) + " dB";
	};
	level.valueFromTextFunction = [](const juce::String &value)
	{
		return value.trim().equalsIgnoreCase("Mute") ? -tarab::PICKUP_LIMIT_DB : value.getDoubleValue();
	};
	level.updateText();
	level.setTooltip("Close pickup on the sympathetic wires. Mute leaves the bridge return. Double-click for unity.");
	solo.setTooltip("Hear only the sympathetic pickup for this module.");
	attach(raga, prefix + tarab::RAGA_ID);
	attach(tonic, prefix + tarab::TONIC_ID, 0);
	for (int i = 0; i < tarab::CAPACITY; ++i)
		attach(wires[i], prefix + juce::String(TarabTuning::wireId(i)), tarab::FIRST_PIN);
	follow.onClick = [this] { followRaga(); };
	enable.onStateChange = [this] { refresh(); };
	for (auto &link : links)
		link->sendInitialUpdate();
	refresh();
}

void TarabEditor::attach(juce::ComboBox &menu, const juce::String &id, int firstPitch)
{
	auto &parameter = *parameters.getParameter(id);
	menu.setName(parameter.getName(128));
	addAndMakeVisible(menu);
	const auto choices = parameter.getAllValueStrings();
	if (firstPitch < 0)
		menu.addItemList(choices, 1);
	else
		addPitches(menu, firstPitch, choices);
	auto &link = links.emplace_back(std::make_unique<juce::ParameterAttachment>(parameter, [this, &menu](float value)
	{
		menu.setSelectedId(1 + juce::roundToInt(value), juce::dontSendNotification);
		refresh();
	}));
	menu.onChange = [target = link.get(), &menu]
	{
		if (menu.getSelectedId() > 0)
			target->setValueAsCompleteGesture(static_cast<float>(menu.getSelectedId() - 1));
	};
}

int TarabEditor::pitch(int slot) const
{
	return TarabTuning::pitch(raga.getSelectedId() - 1, tonic.getSelectedId() - 1, slot, wires[slot].getSelectedId() - 1);
}

void TarabEditor::refresh()
{
	int active = 0;
	bool edited = false;
	for (int i = 0; i < tarab::CAPACITY; ++i)
	{
		const int note = pitch(i);
		const auto description = note < 0 ? juce::String("Silent") :
			juce::String(TarabTuning::swara(note, tonic.getSelectedId() - 1)) + " / " +
			juce::String::fromUTF8(TarabTuning::solfege(note).c_str()) + " / " + juce::String(TarabTuning::noteLabel(note));
		wires[i].setDescription(description);
		wires[i].setTooltip(description);
		active += note >= 0;
		edited |= wires[i].getSelectedId() > 1;
	}
	follow.setEnabled(edited);
	level.setEnabled(active && enable.getToggleState());
	solo.setEnabled(level.isEnabled());
	repaint();
}

void TarabEditor::followRaga()
{
	for (auto &wire : wires)
		wire.setSelectedId(1 + tarab::AUTOMATIC, juce::sendNotificationSync);
}

TarabEditor::Rectangle TarabEditor::row(int index) const
{
	const int header = 3 * sizes.modalRow + 2 * spacing.lg;
	const int height = std::max(0, getHeight() - header - 2 * sizes.modalRow);
	const int start = index * height / tarab::CAPACITY;
	const int end = (index + 1) * height / tarab::CAPACITY;
	return {0, header + start, getWidth(), end - start};
}

void TarabEditor::resized()
{
	auto top = getLocalBounds().removeFromTop(sizes.modalRow);
	enable.setBounds(top.removeFromLeft(sizes.tarabControlWidth));
	solo.setBounds(top.removeFromLeft(sizes.tarabControlWidth));
	top.removeFromLeft(sizes.tarabIndexWidth + spacing.xl);
	level.setBounds(top);
	auto controls = getLocalBounds().withTrimmedTop(sizes.modalRow + spacing.lg).removeFromTop(sizes.modalRow);
	follow.setBounds(controls.removeFromRight(sizes.tarabControlWidth));
	controls.removeFromRight(spacing.lg);
	tonic.setBounds(controls.removeFromRight(sizes.tarabControlWidth));
	controls.removeFromRight(sizes.tarabIndexWidth);
	controls.removeFromLeft(sizes.tarabIndexWidth);
	raga.setBounds(controls);
	for (int i = 0; i < tarab::CAPACITY; ++i)
		wires[i].setBounds(row(i).removeFromRight(sizes.tarabChoiceWidth).reduced(0, spacing.xs));
}

void TarabEditor::drawRow(juce::Graphics &g, int index) const
{
	const bool header = index < 0;
	auto area = header ? row(0).withY(row(0).getY() - sizes.modalRow).withHeight(sizes.modalRow) : row(index);
	const auto &colours = ui::defaultPalette;
	if (!header && index % 2 == 0)
	{
		g.setColour(juce::Colour(colours.charcoal));
		g.fillRect(area);
	}
	const int note = header ? -1 : pitch(index);
	const bool silent = !header && note < 0;
	const auto label = juce::Colour(header || silent ? colours.mediumGrey : colours.warmWhite);
	g.setColour(label);
	g.setFont(juce::FontOptions(header ? type.small : type.regular));
	const auto choice = area.removeFromRight(sizes.tarabChoiceWidth);
	if (header)
		g.drawText("TUNING", choice, juce::Justification::centredLeft);
	g.drawText(header ? "#" : juce::String(index + 1), area.removeFromLeft(sizes.tarabIndexWidth), juce::Justification::centred);
	if (silent)
	{
		g.drawText("Silent", area, juce::Justification::centredLeft);
		return;
	}
	const auto midi = area.removeFromRight(sizes.tarabIndexWidth + spacing.xl);
	const auto degree = area.removeFromLeft(sizes.tarabControlWidth);
	const auto syllable = area.removeFromLeft(area.getWidth() / 2);
	if (!header)
		g.setColour(juce::Colour(colours.goldLight));
	g.drawText(header ? "SWARA" : TarabTuning::swara(note, tonic.getSelectedId() - 1), degree, juce::Justification::centredLeft);
	g.setColour(label);
	g.drawText(header ? juce::String("SOLFEGE") : juce::String::fromUTF8(TarabTuning::solfege(note).c_str()),
		syllable, juce::Justification::centredLeft);
	g.drawText(header ? juce::String("LETTER") : juce::String(Tuning::noteName(note)), area, juce::Justification::centredLeft);
	g.drawText(header ? "MIDI" : juce::String(note), midi, juce::Justification::centredLeft);
}

void TarabEditor::paint(juce::Graphics &g)
{
	const auto &colours = ui::defaultPalette;
	g.setColour(juce::Colour(colours.warmWhite));
	g.setFont(juce::FontOptions(type.regular));
	const auto caption = [&](juce::Component &control, const char *name)
	{
		const int w = sizes.tarabIndexWidth;
		g.drawText(name, control.getX() - w, control.getY(), w, control.getHeight(), juce::Justification::centred);
	};
	caption(level, "Pickup");
	caption(raga, "Raga");
	caption(tonic, "Sa");
	for (int i = -1; i < tarab::CAPACITY; ++i)
		drawRow(g, i);
	auto footer = getLocalBounds().removeFromBottom(2 * sizes.modalRow);
	g.setColour(juce::Colour(colours.mediumGrey));
	g.setFont(juce::FontOptions(type.info));
	g.drawText("Follow raga tracks Sa. Choosing a note pins it across changes. Mute frees a slot.",
		footer.removeFromTop(sizes.modalRow), juce::Justification::centredLeft);
	g.drawText("Equal temperament. Without a moving soundboard, the wires use the guitar plate model.",
		footer, juce::Justification::centredLeft);
}
