// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakeTools.h"
#include "core/recording/TakeSession.h"

namespace
{
	constexpr int KEY = 30, PLAY = 38, GAP = 8, RULE = 14, MEASURE = 106; // px
	using Sign = ui::IconId;
}

using instrument::TakeAct;

TakeTools::TakeTools(instrument::TakeSession &session) : take(session)
{
	setName("Take tools");
	const auto key = [](Sign icon, const juce::String &name, std::optional<Sign> on = {}) { return std::make_unique<IconButton>(icon, name, IconButton::Behaviour::momentary, on); };
	const auto word = [](const juce::String &text) { return std::make_unique<juce::TextButton>(text); };
	const auto tool = [this](TakeAct act, const juce::String &text, Sign icon, const juce::String &tip)
	{
		auto made = std::make_unique<TakeTool>(text, icon);
		const int width = made->usualWidth();
		add(act, std::move(made), width, tip);
	};
	auto &play = add(TakeAct::Play, key(Sign::play, "Play the take (Space)", Sign::stop), PLAY, "Play the take, or stop it there (Space)", true);
	for (const auto id : {juce::TextButton::buttonColourId, juce::TextButton::buttonOnColourId})
		play.setColour(id, juce::Colour(ui::palette().warmWhite));
	for (const auto id : {juce::TextButton::textColourOffId, juce::TextButton::textColourOnId})
		play.setColour(id, juce::Colour(ui::palette().obsidian));
	auto &loop = add(TakeAct::Loop, key(Sign::loop, "Loop the selection"), KEY, "Play the selection again and again, or the whole take (L)", true);
	loop.setColour(juce::TextButton::buttonOnColourId, juce::Colour(ui::palette().gold));
	add(TakeAct::Original, word("Original"), 74, "Hear and see the take as it was played", true);
	add(TakeAct::Alone, word("Alone"), 62, "What is played falls silent while a take is heard. Off, the two add up", true);
	rule();
	add(TakeAct::Undo, key(Sign::arrowCounterClockwise, "Undo this edit"), KEY, "Undo what was done to this take (Ctrl+Z)");
	add(TakeAct::Redo, key(Sign::arrowClockwise, "Redo this edit"), KEY, "Do it again (Ctrl+Y)");
	rule();
	tool(TakeAct::CutOut, "Cut out", Sign::scissors, "Take the selection out (Delete). A double click on it brings it back");
	tool(TakeAct::KeepOnly, "Keep only", Sign::frameModules, "Keep the selection, take the rest out");
	tool(TakeAct::Silence, "Silence", Sign::speakerSlash, "Silence the selection: its length stays. A double click brings it back");
	add(TakeAct::Copy, key(Sign::copySimple, "Copy the selection"), KEY, "Copy the selection (Ctrl+C)");
	add(TakeAct::Paste, key(Sign::clipboard, "Paste into the take"), KEY, "Paste where the playhead stands, or over the selection (Ctrl+V)");

	add(TakeAct::Farther, key(Sign::minus, "See more of the take"), KEY, "See more of it (Ctrl+wheel, or -)");
	right.push_back(tools.size() - 1);
	add(TakeAct::Closer, key(Sign::plus, "Come closer to the take"), KEY, "Come closer (Ctrl+wheel, or +)");
	right.push_back(tools.size() - 1);
	add(TakeAct::Fit, key(Sign::fitWidth, "Fit the take"), KEY, "See the selection, or the whole take (Ctrl+0)");
	right.push_back(tools.size() - 1);
	add(TakeAct::Follow, word("Follow"), 66, "The take goes where the playhead is. Off, it stays where it is left", true);
	right.push_back(tools.size() - 1);
	measure.onChoose = [this](int wanted)
	{
		if ((wanted == 1) != take.is(TakeAct::Bars))
			press(TakeAct::Bars);
	};
	addAndMakeVisible(measure);
	refresh();
}

juce::Button &TakeTools::add(TakeAct act, std::unique_ptr<juce::Button> button, int width, const juce::String &tip, bool lights)
{
	button->setTooltip(tip);
	button->onClick = [this, act] { press(act); };
	addAndMakeVisible(*button);
	tools.push_back({act, std::move(button), width, lights});
	return *tools.back().button;
}

void TakeTools::rule() { rules.push_back(tools.size()); }

void TakeTools::press(TakeAct act)
{
	take.act(act);
	refresh();
	if (onAct)
		onAct();
}

void TakeTools::refresh()
{
	for (auto &one : tools)
	{
		one.button->setEnabled(take.can(one.act));
		if (one.lights)
			one.button->setToggleState(take.is(one.act), juce::dontSendNotification);
	}
	const auto why = take.whyNoBars();
	measure.choose(take.is(TakeAct::Bars) ? 1 : 0, false);
	measure.button(1).setEnabled(why.isEmpty());
	measure.button(0).setTooltip("Minutes and seconds");
	measure.button(1).setTooltip(why.isNotEmpty() ? why : juce::String("The bars it was played on: the selection holds to them"));
}

void TakeTools::resized()
{
	auto area = getLocalBounds();
	int wide = MEASURE + static_cast<int>(rules.size()) * RULE;
	for (const auto &one : tools)
		wide += one.width + GAP;
	const bool tight = wide > getWidth(); // the tools keep their icon alone
	const auto widthOf = [&](const One &one) { return tight && dynamic_cast<TakeTool *>(one.button.get()) != nullptr ? KEY : one.width; };
	const auto put = [&](One &one, juce::Rectangle<int> place) { one.button->setBounds(place.withSizeKeepingCentre(widthOf(one), one.act == TakeAct::Play ? PLAY : KEY)); };
	for (auto i = right.rbegin(); i != right.rend(); ++i)
	{
		put(tools[*i], area.removeFromRight(tools[*i].width));
		area.removeFromRight(GAP);
	}
	measure.setBounds(area.removeFromRight(MEASURE).withSizeKeepingCentre(MEASURE, KEY));
	lines.clear();
	for (std::size_t i = 0; i < right.front(); ++i)
	{
		if (std::find(rules.begin(), rules.end(), i) != rules.end())
			lines.push_back(area.removeFromLeft(RULE).getX() + (RULE - GAP) / 2);
		put(tools[i], area.removeFromLeft(widthOf(tools[i])));
		area.removeFromLeft(GAP);
	}
}

void TakeTools::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().mediumGrey).withAlpha(0.5f));
	for (const int x : lines)
		g.fillRect(static_cast<float>(x), 0.5f * static_cast<float>(getHeight()) - 11.0f, 1.0f, 22.0f);
}
