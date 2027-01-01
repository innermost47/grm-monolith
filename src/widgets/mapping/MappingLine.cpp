// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/MappingLine.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "widgets/mapping/MappingNames.h"

using instrument::MappingLink;
using instrument::MappingTarget;

namespace
{
	constexpr int PAD = 8, TITLE = 26, ROW = 32, CROSS = 20, INVERT = 54, NUMBER = 62, GAP = 4; // px

	juce::Colour colourOf(const MappingTarget &target)
	{
		const int module = MappingNames::moduleOf(target);
		return module >= 0 ? ui::moduleColour(module) : juce::Colour(ui::palette().gold);
	}
}

MappingLine::MappingLine(UiContext &context, const MappingLink &wanted)
	: ui(context), link(wanted), colour(colourOf(wanted.target)), bar(MappingNames::of(context, wanted.target) + " range", colour)
{
	setName(MappingNames::of(ui, link.target));
	forget.setName("Forget " + getName());
	forget.onClick = [this] { if (onForget) onForget(); };
	addAndMakeVisible(forget);
	if (link.target.isKnob())
	{
		parameter = ui.state.getParameter(instrument::ParameterRegistry::definitions()[static_cast<std::size_t>(link.target.index)].id);
		bar.onPull = [this](const RangeBar::Range &range) { set(range.low, range.high, range.reversed); };
		bar.onHold = [this](bool held) { hold(held); };
		for (auto *number : {&least, &most})
		{
			const bool low = number == &least;
			number->setName(getName() + (low ? " min" : " max"));
			number->setTooltip(juce::String(low ? "Where it is when the control is at its lowest" : "Where it is when the control is at its highest") + ", the other way round when inverted. A drag or the wheel changes it, a double-click types it.");
			number->onPull = [this, low](int by, bool done) { pull(low, by, done); };
			number->onType = [this, low](const juce::String &text) { type(low, text); };
			addAndMakeVisible(number);
		}
		invert.setName("Invert " + getName());
		invert.setTooltip("The control turns up, this goes down");
		invert.setClickingTogglesState(true);
		invert.setColour(juce::TextButton::buttonOnColourId, juce::Colour(ui::palette().gold));
		invert.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
		invert.onClick = [this] { set(link.low, link.high, invert.getToggleState()); };
		addAndMakeVisible(bar);
		addAndMakeVisible(invert);
	}
	else if (instrument::midibutton::isLasting(link.target.index))
	{
		mode = std::make_unique<Segments>("Mode of " + getName(), juce::StringArray{"Latch", "Trigger"});
		mode->setTooltip("Latch: a hit turns it over. Trigger: it is on while the pad is held.");
		mode->onChoose = [this](int chosen) { ui.processor.getMidiLearnManager().buttons().setTriggers(link.target.index, chosen == 1); };
		addAndMakeVisible(*mode);
	}
	for (int i = 0; i < getNumChildComponents(); ++i)
		getChildComponent(i)->addMouseListener(this, true);
	tell();
	follow();
}

int MappingLine::height() const { return PAD + TITLE + (parameter != nullptr || mode != nullptr ? ROW : 0); }

void MappingLine::point()
{
	if (std::exchange(pointed, isMouseOver(true)) == isMouseOver(true))
		return;
	repaint();
	if (onPoint)
		onPoint(pointed ? link.target : MappingTarget{});
}

void MappingLine::show(const MappingLink &now)
{
	if (now == link)
		return;
	link = now;
	tell();
}

void MappingLine::tell()
{
	if (parameter == nullptr)
		return;
	bar.show({link.low, link.high, link.reversed});
	least.show(MappingNames::value(ui, link.target.index, link.low));
	most.show(MappingNames::value(ui, link.target.index, link.high));
	invert.setToggleState(link.reversed, juce::dontSendNotification);
}

void MappingLine::follow()
{
	if (parameter != nullptr)
		bar.place(parameter->getValue());
	if (mode != nullptr)
		mode->choose(ui.processor.getMidiLearnManager().buttons().triggers(link.target.index) ? 1 : 0, false);
}

void MappingLine::hold(bool held)
{
	ui.processor.edits().holdMappings(held);
	if (!held)
		ui.processor.edits().captureMappings();
}

void MappingLine::set(float low, float high, bool reversed)
{
	link.low = low;
	link.high = high;
	link.reversed = reversed;
	ui.processor.getMidiLearnManager().setRange(link);
	tell();
}

void MappingLine::pull(bool low, int by, bool done)
{
	if (!std::exchange(pulling, true))
	{
		from = low ? link.low : link.high;
		hold(true);
	}
	const float wanted = from + static_cast<float>(by) * MappingNames::stepOf(link.target.index);
	low ? set(juce::jlimit(0.0f, link.high, wanted), link.high, link.reversed) : set(link.low, juce::jlimit(link.low, 1.0f, wanted), link.reversed);
	if (!done)
		return;
	pulling = false;
	hold(false);
}

// The one that is typed has the last word: the other end goes with it when they would cross.
void MappingLine::type(bool low, const juce::String &text)
{
	if (const auto share = MappingNames::read(ui, link.target.index, text))
		low ? set(*share, juce::jmax(*share, link.high), link.reversed) : set(juce::jmin(*share, link.low), *share, link.reversed);
	tell();
}

void MappingLine::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	if (pointed)
	{
		g.setColour(juce::Colour(p.warmWhite).withAlpha(0.06f));
		g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f, 1.0f), 10.0f);
	}
	auto title = getLocalBounds().withTrimmedTop(PAD / 2).removeFromTop(TITLE).reduced(PAD, 0).withTrimmedRight(CROSS + GAP);
	g.setColour(colour);
	g.fillEllipse(title.removeFromLeft(14).toFloat().withSizeKeepingCentre(8.0f, 8.0f).translated(-3.0f, 0.0f));
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawFittedText(getName(), title, juce::Justification::centredLeft, 1, 0.75f);
}

void MappingLine::resized()
{
	auto area = getLocalBounds().reduced(PAD, 0).withTrimmedTop(PAD / 2);
	forget.setBounds(area.removeFromTop(TITLE).removeFromRight(CROSS).withSizeKeepingCentre(CROSS, CROSS));
	auto row = area.removeFromTop(ROW).withSizeKeepingCentre(area.getWidth(), ROW - 4);
	if (mode != nullptr)
		mode->setBounds(row.removeFromLeft(150));
	if (parameter == nullptr)
		return;
	invert.setBounds(row.removeFromRight(INVERT).reduced(0, 2));
	row.removeFromRight(GAP);
	least.setBounds(row.removeFromLeft(NUMBER));
	most.setBounds(row.removeFromRight(NUMBER));
	bar.setBounds(row.reduced(2, 0));
}
