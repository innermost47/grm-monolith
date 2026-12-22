// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/SitarEditor.h"
#include "widgets/PitchMenu.hpp"
#include "core/StringSetConstants.hpp"
#include "models/StringSet.hpp"

using namespace instrument;

SitarEditor::SitarEditor(juce::AudioProcessorValueTreeState &state, const juce::String &prefix, bool startRhythm)
	: tarabPanel(state, prefix),
	  enableLink(state, prefix + chikari::ENABLE_ID, enable),
	  paLink(state, prefix + chikari::PA_ID, pa),
	  layoutLink(*state.getParameter(prefix + "string_set"), [this](float value)
	  {
		  tabs[rhythm].setEnabled(courses::hasChikari(static_cast<StringSet>(juce::roundToInt(value))));
		  if (!tabs[rhythm].isEnabled() && page == rhythm)
			  select(tuning);
	  })
{
	const char *names[pages]{"Tarab", "Chikari", "Play"};
	for (int i = 0; i < pages; ++i)
	{
		auto &tab = tabs[i];
		addAndMakeVisible(tab);
		tab.setButtonText(names[i]);
		tab.setColour(juce::TextButton::buttonOnColourId, juce::Colour(ui::defaultPalette.gold));
		tab.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::defaultPalette.obsidian));
		tab.onClick = [this, i] { select(static_cast<Page>(i)); };
	}
	tabs[rhythm].setTooltip("Select the Sitar or Sarod string set in Body to enable these rhythm strings.");
	addChildComponent(tarabPanel);
	addChildComponent(enable);
	addChildComponent(pa);
	addChildComponent(reset);
	for (int i = 0; i < count; ++i)
	{
		auto &menu = menus[i];
		addChildComponent(menu);
		auto &parameter = *state.getParameter(prefix + juce::String(sitar::id(i)));
		menu.setName(parameter.getName(128));
		pitchMenu::addPitches(menu, 0, parameter.getAllValueStrings());
		links[i] = std::make_unique<juce::ParameterAttachment>(parameter, [this, i](float value)
		{
			keys[i] = juce::roundToInt(value);
			menus[i].setSelectedId(keys[i] + 1, juce::dontSendNotification);
			tarabPanel.setTrigger(i, keys[i]);
			repaint();
		});
		links[i]->sendInitialUpdate();
		menu.onChange = [this, i] { assign(i, menus[i].getSelectedId() - 1); };
	}
	reset.onClick = [this]
	{
		for (int i = 0; i < count; ++i)
			links[i]->setValueAsCompleteGesture(static_cast<float>(sitar::defaultKey(i)));
	};
	layoutLink.sendInitialUpdate();
	select(startRhythm && tabs[rhythm].isEnabled() ? rhythm : tuning);
}

void SitarEditor::assign(int gesture, int key)
{
	if (key < MIDI_NOTE_MIN || key > MIDI_NOTE_MAX || keys[gesture] == key)
		return;
	const int previous = keys[gesture];
	for (int i = 0; i < count; ++i)
		if (keys[i] == key)
		{
			links[i]->setValueAsCompleteGesture(static_cast<float>(previous));
			break;
		}
	links[gesture]->setValueAsCompleteGesture(static_cast<float>(key));
}

void SitarEditor::select(Page next)
{
	page = next;
	for (int i = 0; i < pages; ++i)
		tabs[i].setToggleState(i == page, juce::dontSendNotification);
	tarabPanel.setVisible(page == tuning);
	enable.setVisible(page == rhythm);
	pa.setVisible(page == rhythm);
	reset.setVisible(page == play);
	for (auto &menu : menus)
		menu.setVisible(page == play);
	resized();
	repaint();
}

juce::Rectangle<int> SitarEditor::keyRow(int gesture) const
{
	auto area = getLocalBounds().withTrimmedTop(sizes.sitarTabs + sizes.sitarDiagram + sizes.modalRow);
	auto left = area.removeFromLeft(area.getWidth() / 2);
	const bool row = gesture >= sitar::ROW;
	auto column = (row ? area : left).reduced(space.lg, 0);
	const int height = area.getHeight() / tarab::CAPACITY;
	return column.withY(column.getY() + (row ? gesture - sitar::ROW : gesture) * height).withHeight(height);
}

void SitarEditor::resized()
{
	auto area = getLocalBounds();
	auto nav = area.removeFromTop(sizes.sitarTabs).withTrimmedBottom(space.sm);
	for (int i = 0; i < pages; ++i)
		tabs[i].setBounds(nav.removeFromLeft(nav.getWidth() / (pages - i)).reduced(space.xs, 0));
	tarabPanel.setBounds(area);
	for (int i = 0; i < count; ++i)
		menus[i].setBounds(keyRow(i).removeFromRight(sizes.tarabChoiceWidth).reduced(0, space.xs));
	reset.setBounds(keyRow(sitar::ROW - 1).translated(0, keyRow(0).getHeight() * 5).withWidth(sizes.tarabChoiceWidth));
	area.removeFromTop(sizes.sitarDiagram + sizes.modalRow);
	enable.setBounds(area.removeFromTop(sizes.modalRow));
	pa.setBounds(area.removeFromTop(sizes.modalRow));
}

void SitarEditor::diagram(juce::Graphics &g, juce::Rectangle<int> area)
{
	const auto &p = ui::defaultPalette;
	g.setColour(juce::Colour(p.charcoalDark));
	g.fillRoundedRectangle(area.toFloat(), 6.f);
	// Schematic longitudinal section, with the bridge at the right.
	const float w = static_cast<float>(area.getWidth());
	const float y = static_cast<float>(area.getY());
	const float bridge = w * 0.55f;
	g.setColour(juce::Colour(p.charcoalLight));
	g.fillRoundedRectangle(20.f, y + 112.f, bridge + 42.f, 14.f, 5.f);
	g.setColour(juce::Colour(p.coolGrey));
	for (int fret = 0; fret < 6; ++fret)
	{
		const float x = 56.f + fret * 53.f;
		g.drawLine(x, y + 73.f, x, y + 112.f, 3.f);
		g.fillEllipse(x - 5.f, y + 68.f, 10.f, 10.f);
	}
	g.fillRoundedRectangle(bridge - 73.f, y + 92.f, 50.f, 21.f, 4.f);
	g.fillRoundedRectangle(bridge, y + 43.f, 58.f, 70.f, 5.f);
	g.setFont(juce::FontOptions(type.regular));
	auto wire = [&](float start, float height, float end, juce::uint32 colour, const char *label)
	{
		g.setColour(juce::Colour(colour));
		const bool lower = end < bridge;
		const float stop = lower ? end : bridge;
		g.drawLine(start, y + height, stop, y + (lower ? height : 43.f), 2.f);
		g.fillEllipse(start - 3.f, y + height - 3.f, 6.f, 6.f);
		g.drawText(label, area.withTrimmedLeft(static_cast<int>(bridge) + 78).withY(area.getY() + static_cast<int>(height) - 10).withHeight(20),
			juce::Justification::centredLeft);
	};
	wire(28, 26, bridge + 58, p.goldLight, "Chikari   /   open rhythm strings");
	wire(28, 52, bridge + 58, p.warmWhite, "Melody   /   stopped on the frets");
	wire(28, 92, bridge - 23, p.teal, "Tarab   /   beneath the frets");
	g.setFont(juce::FontOptions(type.small));
	g.setColour(juce::Colour(p.mediumGrey));
	auto captions = area.removeFromBottom(28);
		g.drawText("SIDE VIEW", captions.withTrimmedLeft(20), juce::Justification::centredLeft);
		g.drawText("Frets", captions.withTrimmedLeft(166), juce::Justification::centredLeft);
		g.drawText("Lower bridge", captions.withTrimmedLeft(static_cast<int>(bridge) - 93), juce::Justification::centredLeft);
		g.drawText("Main bridge", captions.withTrimmedLeft(static_cast<int>(bridge) + 2), juce::Justification::centredLeft);
}

void SitarEditor::paint(juce::Graphics &g)
{
	if (page == tuning)
		return;
	const auto &p = ui::defaultPalette;
	auto area = getLocalBounds().withTrimmedTop(sizes.sitarTabs);
	diagram(g, area.removeFromTop(sizes.sitarDiagram));
	auto line = [&](juce::Rectangle<int> box, const juce::String &text, juce::uint32 colour)
	{
		g.setFont(juce::FontOptions(type.regular));
		g.setColour(juce::Colour(colour));
		g.drawText(text, box, juce::Justification::centredLeft);
	};
	auto heading = area.removeFromTop(sizes.modalRow).reduced(space.lg, 0);
	if (page == rhythm)
	{
		line(heading, "RHYTHM   /   MAIN BRIDGE", p.goldLight);
		area.removeFromTop(3 * sizes.modalRow);
		for (int i = 0; i < sitar::ROW - 2; ++i)
		{
			auto row = area.removeFromTop(sizes.modalRow).reduced(space.lg, 0);
			line(row.removeFromLeft(sizes.tarabControlWidth), TarabTuning::noteLabel(keys[i]), p.goldLight);
			line(row, sitar::label(i), p.warmWhite);
		}
		area.removeFromTop(sizes.modalRow);
		for (auto text : {"Brush the open strings with the mizrab. A soft stroke catches only the upper Sa.",
			"Play harder to reach the lower strings. Melody bends leave their tuning unchanged.",
			"Choose Sa and the raga in Tarab. Lower Pa is silent when the raga omits it.",
			"Change the trigger keys in Play. Enable keyboard input and keytrack in Body."})
			line(area.removeFromTop(sizes.modalRow).reduced(space.lg, 0), text, p.warmWhite);
		return;
	}
	line(heading.removeFromLeft(heading.getWidth() / 2), "RHYTHM   /   SWEEPS", p.goldLight);
	line(heading, "TARAB   /   INDIVIDUAL STRINGS", p.teal);
	bool conflict = false;
	for (int i = 0; i < count; ++i)
	{
		auto row = keyRow(i);
		if ((i < sitar::ROW ? i : i - sitar::ROW) % 2 == 0)
		{
			g.setColour(juce::Colour(p.charcoal));
			g.fillRoundedRectangle(row.toFloat(), 4.f);
		}
		bool duplicate = false;
		for (int j = 0; j < count; ++j)
			duplicate |= j != i && keys[j] == keys[i];
		conflict |= duplicate;
		line(row.withTrimmedLeft(space.sm), sitar::label(i), duplicate ? p.terracottaLight : p.warmWhite);
	}
	auto help = keyRow(sitar::ROW - 1);
	for (auto text : {"Enable each gesture in Tarab or Chikari.",
		"Sweep with the little fingernail in row order.",
		"Auto follows velocity. Manual sets ms per row.",
		conflict ? "Duplicate keys in red. First active gesture wins." : "Choosing an occupied key swaps both triggers."})
	{
		help.translate(0, help.getHeight());
		line(help, text, p.mediumGrey);
	}
}
