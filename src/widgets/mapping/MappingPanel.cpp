// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/MappingPanel.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "widgets/mapping/MappingNames.h"

using instrument::MappingTarget;
using instrument::MidiLearnManager;

namespace
{
	constexpr int PAD = 12, HEAD = 40, ROW = 32, GAP = 8, WORDS = 52, BUTTON = 26; // px
	constexpr double REMEMBERED = 4.0;											   // s: how long the panel speaks of a control that moved
}

MappingPanel::MappingPanel(UiContext &context) : ui(context), menu(context), list(context), lamps(context), heardAt(context.processor.getMidiLearnManager().heard().times)
{
	setName("Mapping panel");
	close.setName("Close the mapping");
	close.onClick = [this] { if (onClose) onClose(); };
	sides.onChoose = [this](int side) { show(static_cast<Side>(side)); };
	list.onPoint = [this](const MappingTarget &target) { if (onPoint) onPoint(target); };
	list.onReplace = [this](int control) { replace(control); };
	forget.onClick = [this] { list.forgetAll(); };
	for (auto *part : std::initializer_list<juce::Component *>{&close, &menu, &sides, &forget})
		addAndMakeVisible(part);
	addChildComponent(list);
	addChildComponent(lamps);
	show(Links);
}

MappingPanel::~MappingPanel()
{
	auto &learn = ui.processor.getMidiLearnManager();
	learn.cancelLearn();
	learn.buttons().cancel();
}

void MappingPanel::show(Side side)
{
	sides.choose(side, false);
	list.setVisible(side == Links);
	lamps.setVisible(side == Lights);
	replaced = -1;
	follow(0.0);
}

void MappingPanel::replace(int control)
{
	auto &learn = ui.processor.getMidiLearnManager();
	learn.cancelLearn();
	learn.buttons().cancel();
	replaced = control;
	replacedAt = learn.heard().times;
}

void MappingPanel::reveal(const MappingTarget &target)
{
	show(Links);
	list.reveal(target);
}

void MappingPanel::follow(double elapsed)
{
	auto &learn = ui.processor.getMidiLearnManager();
	const auto heard = learn.heard();
	quiet = std::exchange(heardAt, heard.times) != heard.times ? 0.0 : quiet + elapsed;
	if (learn.isLearning())
		replaced = -1; // another question was asked since
	if (replaced >= 0 && heard.times != replacedAt)
	{
		learn.rebind(std::exchange(replaced, -1), heard.control);
		ui.processor.edits().captureMappings();
	}
	if (list.isVisible())
		list.follow(elapsed);
	else
		lamps.follow();
	forget.setVisible(list.isVisible() && !list.isEmpty());
	if (auto now = said(); now != told)
	{
		told = std::move(now);
		repaint(words);
	}
}

juce::String MappingPanel::said() const
{
	const auto &learn = ui.processor.getMidiLearnManager();
	if (lamps.isVisible())
		return ui.processor.standalone() == nullptr ? "In a DAW the controllers belong to the host: the application alone can light their pads."
			   : lamps.isEmpty()					? "No controller that can be lit is plugged in. One that comes later shows here at once."
													: "A pad lights up with the button it presses. A change here shows on the pads that are linked.";
	if (replaced >= 0)
		return "Move the control that takes the place of " + learn.label(replaced) + ". Escape gives up.";
	if (learn.isLearning())
	{
		const int knob = learn.getLearningParamIndex();
		return "Move a control, or hit a pad, for " + MappingNames::of(ui, knob >= 0 ? MappingTarget::knob(knob) : MappingTarget::button(learn.buttons().learned())) + ". Escape gives up.";
	}
	if (const auto heard = learn.heard(); heard.control >= 0 && quiet < REMEMBERED)
	{
		const auto table = learn.table();
		const int packed = MidiLearnManager::packedOf(heard.control);
		if (std::none_of(table.begin(), table.end(), [&](const auto &link) { return learn.matches(link.control, packed); }))
			return learn.label(heard.control, true) + " moves nothing yet.";
	}
	return list.isEmpty() ? "Nothing is linked yet. A click on anything lit in the window, then a move of a control or a hit on a pad, links the two."
						  : "A click on anything lit in the window, then a move of a control, links the two.";
}

bool MappingPanel::giveUp() { return std::exchange(replaced, -1) >= 0; }

void MappingPanel::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	g.setColour(juce::Colour(p.gold));
	g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
	g.drawText("Mapping", getLocalBounds().reduced(PAD + 2, 0).removeFromTop(HEAD + 4), juce::Justification::centredLeft);
	const bool waits = replaced >= 0 || ui.processor.getMidiLearnManager().isLearning();
	g.setColour(waits ? juce::Colour(p.amber) : juce::Colour(p.mediumGrey).brighter(0.3f));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawFittedText(told, words, juce::Justification::centredLeft, 3, 0.85f);
}

void MappingPanel::resized()
{
	auto area = getLocalBounds().reduced(PAD, 0).withTrimmedBottom(PAD);
	auto head = area.removeFromTop(HEAD + 4);
	close.setBounds(head.removeFromRight(BUTTON).withSizeKeepingCentre(BUTTON, BUTTON));
	menu.setBounds(area.removeFromTop(ROW));
	area.removeFromTop(GAP);
	sides.setBounds(area.removeFromTop(ROW));
	words = area.removeFromTop(WORDS).reduced(2, 2);
	auto foot = area;
	forget.setBounds(foot.removeFromBottom(ROW));
	list.setBounds(foot.withTrimmedBottom(GAP));
	lamps.setBounds(area);
}
