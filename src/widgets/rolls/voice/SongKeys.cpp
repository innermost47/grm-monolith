// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/SongKeys.h"
#include "PluginProcessor.h"
#include "core/modules/InstrumentBuilder.h"
#include "core/modules/ParameterRegistry.h"
#include "core/winds/VocalConstants.hpp"
#include "models/window/ui.hpp"
#include "widgets/modules/ModuleControlWatcher.h"

using instrument::KeyMeaning;
using instrument::ParameterRegistry;

namespace { constexpr int TITLE = 24, BUTTON = 26, ROW = 26, GAP = 4; } // px

SongKeys::SongKeys(UiContext &context, int m) : ui(context), module(m), ties(context, ParameterRegistry::modulePrefix(m) + instrument::vocal::TIED_KEYS_ID, ui::moduleColour(m)),
	rests(context, ParameterRegistry::modulePrefix(m) + instrument::vocal::REST_LINE_ID, ui::moduleColour(m))
{
	const auto &p = ui::palette();
	keys.setName(keys.getButtonText());
	keys.setMouseClickGrabsKeyboardFocus(false);
	keys.setColour(juce::TextButton::buttonOnColourId, juce::Colour(p.goldLight));
	keys.setColour(juce::TextButton::textColourOnId, juce::Colour(p.obsidian));
	keys.setTooltip("Each key sings the next syllable, at its own height, on the keyboard or on a controller. A click on a syllable chooses the next one.");
	keys.onClick = [this]
	{
		const instrument::KnobWriter knobs(ui.state, ParameterRegistry::modulePrefix(module), &ui.processor.knobRests());
		const auto wanted = sing() ? KeyMeaning::Notes : KeyMeaning::Words;
		ui.processor.edits().changeSound([&] { instrument::InstrumentBuilder::keys(knobs, wanted); }, 1u << module);
		refresh();
	};
	ties.setCaption("Tied keys hold the vowel");
	ties.getButton().setTooltip("A key taken before the other is left goes on with its vowel. Off, it sings the next syllable.");
	rests.setCaption("A rest begins the next line");
	rests.getButton().setTooltip("After a silence, the keys leave the end of the line and begin the next one");
	for (auto *part : std::initializer_list<juce::Component *>{&keys, &ties, &rests})
		addAndMakeVisible(part);
	refresh();
}

void SongKeys::refresh()
{
	const bool words = ui.modules.of(module).keyMeaning() == KeyMeaning::Words;
	keys.setToggleState(words, juce::dontSendNotification);
	ties.setEnabled(words);
	rests.setEnabled(words);
}

void SongKeys::resized()
{
	auto area = getLocalBounds().withTrimmedTop(TITLE);
	keys.setBounds(area.removeFromTop(BUTTON).withWidth(juce::jmin(area.getWidth(), 168)));
	area.removeFromTop(GAP);
	ties.setBounds(area.removeFromTop(ROW));
	rests.setBounds(area.removeFromTop(ROW));
}

void SongKeys::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.darkGrey));
	g.fillRect(getLocalBounds().removeFromTop(1));
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawText("Keys", getLocalBounds().removeFromTop(TITLE), juce::Justification::centredLeft);
}
