// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/LampCard.h"
#include "PluginProcessor.h"
#include "core/midi/lights/PadMessage.h"
#include "core/tuning/Tuning.h"

using instrument::PadLamp;
using instrument::PadMessage;

namespace
{
	constexpr int PAD = 12, HEAD = 32, PILL = 30, NAME = 84, ROW = 30, GAP = 8, LABEL = 18, NUMBER = 34, FIRST = 92; // px
	juce::String valueName(std::size_t i) { return i < static_cast<std::size_t>(instrument::NUM_MODULES) ? juce::String(instrument::MODULE_NAMES[i]) : juce::String("Others"); }
}

LampCard::LampCard(UiContext &context, const juce::String &itsDevice)
	: ui(context), device(itsDevice), menu(context, itsDevice, [this](const PadLamp &lamp) { give(lamp); })
{
	setName("Lights of " + device);
	addAndMakeVisible(menu);
	for (auto *field : {&on, &off})
	{
		const bool dark = field == &off;
		field->setName(dark ? "Message that puts a pad out" : "Message that lights a pad");
		field->setTooltip("Bytes in hexadecimal. " + juce::String(PadMessage::LETTERS));
		field->setJustification(juce::Justification::centredLeft);
		field->setFont(juce::FontOptions(ui::Typography{}.regular));
		field->setTextToShowWhenEmpty(dark ? "The same, with a value of 0" : "No light", juce::Colour(ui::palette().mediumGrey));
		field->onReturnKey = [this, dark] { write(dark); };
		field->onFocusLost = [this, dark] { write(dark); };
		field->onEscapeKey = [this]
		{
			on.setText(juce::String(shown.lights), false);
			off.setText(juce::String(shown.darkens), false);
			repaint();
		};
		field->onTextChange = [this] { repaint(); };
		addAndMakeVisible(field);
	}
	const auto number = [this](NumberDrag &one, std::function<int &(PadLamp &)> of)
	{
		one.onPull = [this, of](int by, bool done)
		{
			auto lamp = lights().lampOf(device);
			if (!std::exchange(pulling, true))
				from = of(lamp);
			of(lamp) = juce::jlimit(0, 127, from + by);
			pulling = !done;
			give(lamp);
		};
		one.onType = [this, of](const juce::String &text)
		{
			auto lamp = lights().lampOf(device);
			if (text.containsAnyOf("0123456789"))
				of(lamp) = juce::jlimit(0, 127, text.retainCharacters("0123456789").getIntValue());
			give(lamp);
		};
		addAndMakeVisible(one);
	};
	first.setTooltip("The note, or the controller, of the first pad: P counts from there");
	number(first, [](PadLamp &lamp) -> int & { return lamp.first; });
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		values[i] = std::make_unique<NumberDrag>("Light of " + valueName(i));
		values[i]->setTooltip("The value sent when a button of " + valueName(i) + " is lit, from 0 to 127. For many controllers it chooses the colour.");
		number(*values[i], [i](PadLamp &lamp) -> int & { return lamp.values[i]; });
	}
	shown.first = -1;
	tell();
}

instrument::PadLights &LampCard::lights() const { return ui.processor.standalone()->lights; }

void LampCard::give(const PadLamp &lamp)
{
	if (lights().lampOf(device) != lamp)
		lights().setLamp(device, lamp);
	tell();
}

void LampCard::write(bool dark)
{
	auto lamp = lights().lampOf(device);
	const auto text = (dark ? off : on).getText().trim().toUpperCase().toStdString();
	if (!text.empty() && !PadMessage::isSound(text))
		return; // it stays there, and the card says so
	(dark ? lamp.darkens : lamp.lights) = text;
	give(lamp);
}

void LampCard::tell()
{
	const auto lamp = lights().lampOf(device);
	if (lamp == shown)
		return;
	shown = lamp;
	if (!on.hasKeyboardFocus(true) || PadMessage::isSound(on.getText().toStdString()) || on.isEmpty())
		on.setText(juce::String(lamp.lights), false);
	off.setText(juce::String(lamp.darkens), false);
	first.show(juce::String(instrument::Tuning::noteName(lamp.first)) + " (" + juce::String(lamp.first) + ")");
	for (std::size_t i = 0; i < values.size(); ++i)
		values[i]->show(juce::String(lamp.values[i]));
	repaint();
}

juce::String LampCard::said() const
{
	for (const auto *field : {&on, &off})
		if (!field->isEmpty() && !PadMessage::isSound(field->getText().toStdString()))
			return "This is not a MIDI message yet: nothing of it is sent.";
	return lights().isOpen(device) ? juce::String(PadMessage::LETTERS) : juce::String("Another application has its output: it cannot be lit.");
}

void LampCard::follow()
{
	tell();
	if (auto now = said(); now != told)
	{
		told = std::move(now);
		repaint();
	}
}

void LampCard::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.charcoalDark));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 14.0f);
	g.setColour(juce::Colour(p.goldLight));
	g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
	g.drawFittedText(device, getLocalBounds().reduced(PAD, 0).removeFromTop(HEAD + 4), juce::Justification::centredLeft, 1, 0.75f);
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	for (const auto &[text, part] : {std::pair<const char *, const juce::Component *>{"Lights it", &on}, {"Puts it out", &off}, {"First pad", &first}})
		g.drawText(text, part->getBounds().withX(PAD).withWidth(NAME), juce::Justification::centredLeft);
	g.setFont(juce::FontOptions(ui::Typography{}.info));
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		g.setColour(i < static_cast<std::size_t>(instrument::NUM_MODULES) ? ui::moduleInk(static_cast<int>(i)) : juce::Colour(p.warmWhite));
		g.drawText(valueName(i), values[i]->getBounds().translated(0, -LABEL).withHeight(LABEL).expanded(3, 0), juce::Justification::centred);
	}
	g.setColour(juce::Colour(p.mediumGrey).brighter(0.3f));
	g.drawFittedText(told, getLocalBounds().reduced(PAD, 6).withTop(values[0]->getBottom() + 6), juce::Justification::topLeft, 4, 0.9f);
}

void LampCard::resized()
{
	auto area = getLocalBounds().reduced(PAD, 0).withTrimmedTop(HEAD + 2);
	menu.setBounds(area.removeFromTop(PILL));
	for (auto *field : {&on, &off})
	{
		area.removeFromTop(GAP);
		field->setBounds(area.removeFromTop(ROW).withTrimmedLeft(NAME));
	}
	area.removeFromTop(GAP);
	first.setBounds(area.removeFromTop(ROW).withTrimmedLeft(NAME).removeFromLeft(FIRST));
	area.removeFromTop(LABEL + 2);
	auto row = area.removeFromTop(NUMBER);
	for (std::size_t i = 0; i < values.size(); ++i)
		values[i]->setBounds(row.removeFromLeft(row.getWidth() / static_cast<int>(values.size() - i)).reduced(3, 0));
}
