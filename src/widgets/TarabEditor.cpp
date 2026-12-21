// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/TarabEditor.h"
#include <algorithm>
#include <cmath>
#include "core/Tuning.h"

#include "widgets/PitchMenu.hpp"

using namespace instrument;

TarabEditor::TarabEditor(juce::AudioProcessorValueTreeState &state, const juce::String &prefix)
	: parameters(state), enableLink(state, prefix + tarab::ENABLE_ID, enable),
	  soloLink(state, prefix + tarab::SOLO_ID, solo), playLink(state, prefix + tarab::PLAY_ID, play),
	  sweepLink(state, prefix + tarab::SWEEP_ID, sweep), autoLink(state, prefix + tarab::AUTO_ID, automatic),
	  levelLink(state, prefix + tarab::LEVEL_ID, level), gapLink(state, prefix + tarab::GAP_ID, gap)
{
	setName("Tarab");
	addAndMakeVisible(enable);
	addAndMakeVisible(solo);
	addAndMakeVisible(play);
	addAndMakeVisible(sweep);
	addAndMakeVisible(automatic);
	addAndMakeVisible(gap);
	sweep.setTooltip("One little-finger stroke per key press. See Play for forward and reverse keys. Play tarab is independent.");
	automatic.setTooltip("Higher velocity sweeps faster. Turn off to set the time between adjacent rows.");
	gap.setName("Tarab gap");
	gap.setSliderStyle(juce::Slider::LinearHorizontal);
	gap.setTextBoxStyle(juce::Slider::TextBoxRight, false, sizes.tarabControlWidth / 2, sizes.buttonHeight);
	gap.setTextValueSuffix(" ms");
	gap.setNumDecimalPlacesToDisplay(1);
	gap.setDoubleClickReturnValue(true, tarab::DEFAULT_GAP_MS);
	gap.setTooltip("Time per row. Muted rows still take time to cross.");
	play.setTooltip("Pluck the sympathetic wires with the little fingernail. Enable keyboard and keytrack. Muted rows stay silent.");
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
	for (auto *toggle : {&enable, &sweep, &automatic})
		toggle->onStateChange = [this] { refresh(); };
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
		pitchMenu::addPitches(menu, firstPitch, choices);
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
	play.setEnabled(enable.getToggleState());
	sweep.setEnabled(enable.getToggleState());
	automatic.setEnabled(sweep.isEnabled() && sweep.getToggleState());
	gap.setEnabled(automatic.isEnabled() && !automatic.getToggleState());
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
	const int height = std::max(0, getHeight() - header - 3 * sizes.modalRow);
	const int start = index * height / tarab::CAPACITY;
	const int end = (index + 1) * height / tarab::CAPACITY;
	return {0, header + start, getWidth(), end - start};
}

void TarabEditor::resized()
{
	auto top = getLocalBounds().removeFromTop(sizes.modalRow);
	auto stroke = getLocalBounds().removeFromBottom(3 * sizes.modalRow).removeFromTop(sizes.modalRow);
	sweep.setBounds(stroke.removeFromLeft(sizes.tarabControlWidth));
	stroke.removeFromLeft(2 * sizes.tarabControlWidth);
	automatic.setBounds(stroke.removeFromLeft(sizes.tarabControlWidth / 2));
	gap.setBounds(stroke);
	play.setBounds(getLocalBounds().removeFromBottom(2 * sizes.modalRow).removeFromTop(sizes.modalRow).removeFromLeft(sizes.tarabControlWidth));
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
	const auto trigger = area.removeFromLeft(sizes.tarabIndexWidth + spacing.lg);
	g.drawText(header ? "KEY" : juce::String(Tuning::noteName(triggers[sitar::ROW + index])), trigger, juce::Justification::centredLeft);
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
	auto footer = getLocalBounds().removeFromBottom(3 * sizes.modalRow);
	auto keys = footer.removeFromTop(sizes.modalRow).withTrimmedLeft(sizes.tarabControlWidth);
	g.setFont(juce::FontOptions(type.info));
	g.drawText(juce::String(TarabTuning::noteLabel(triggers[sitar::ROW - 2])) + " forward    " +
		juce::String(TarabTuning::noteLabel(triggers[sitar::ROW - 1])) + " reverse", keys.removeFromLeft(2 * sizes.tarabControlWidth),
		juce::Justification::centredLeft);
	g.setColour(juce::Colour(colours.mediumGrey));
	g.setFont(juce::FontOptions(type.info));
	g.drawText("KEY plucks a row. Set triggers in Play. Muted rows stay silent.",
		footer.removeFromTop(sizes.modalRow).withTrimmedLeft(sizes.tarabControlWidth), juce::Justification::centredLeft);
	g.drawText("Equal temperament. Without a moving soundboard, the wires use the guitar plate model.",
		footer, juce::Justification::centredLeft);
}
