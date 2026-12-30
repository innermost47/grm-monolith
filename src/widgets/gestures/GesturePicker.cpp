// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/gestures/GesturePicker.h"
#include "PluginProcessor.h"
#include "widgets/gestures/GestureNames.h"
#include "widgets/gestures/TargetSwitch.h"

namespace
{
	constexpr int SIDE = 252, APART = 14, TABS = 38, ROW = 34, GAP = 3, COLUMNS = 3, WORD = 58, DONE = 40;
	juce::String gestureOf(int gesture) { return "Gesture " + juce::String(1 + gesture % instrument::LFOS_PER_MODULE) + " of " + instrument::MODULE_NAMES[gesture / instrument::LFOS_PER_MODULE]; }
}

GesturePicker::GesturePicker(UiContext &context, int m, int s) : ui(context), module(m), slot(s), moves(context.state, m, s), list(context, m, s)
{
	setName("Gesture picker");
	for (int other = 0; other < instrument::NUM_MODULES; ++other)
	{
		tabs.push_back(std::make_unique<juce::TextButton>(instrument::MODULE_NAMES[other]));
		auto &tab = *tabs.back();
		tab.setName("Pick in " + juce::String(instrument::MODULE_NAMES[other]));
		tab.setColour(juce::TextButton::buttonColourId, juce::Colour(ui::palette().charcoalDark));
		tab.setColour(juce::TextButton::buttonOnColourId, ui::moduleColour(other));
		tab.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
		tab.setColour(juce::TextButton::textColourOffId, ui::moduleInk(other));
		tab.onClick = [this, other] { show(other); };
		addAndMakeVisible(tab);
	}
	done.setColour(juce::TextButton::buttonColourId, juce::Colour(ui::palette().warmWhite));
	done.setColour(juce::TextButton::textColourOffId, juce::Colour(ui::palette().obsidian));
	done.onClick = [this]
	{
		if (onDone)
			onDone();
	};
	addAndMakeVisible(done);
	addAndMakeVisible(list);
	list.onChange = [this] { repaint(side); };
	setSize(WIDTH, HEIGHT);
	const auto taken = moves.taken();
	show(taken.empty() ? module : moves.at(taken.front()).module);
	ui.frames.add(this);
}

GesturePicker::~GesturePicker() { ui.frames.remove(this); }

std::unique_ptr<Popover> GesturePicker::open(UiContext &context, juce::Component &from, int module, int slot)
{
	auto content = std::make_unique<GesturePicker>(context, module, slot);
	auto &picker = *content;
	auto popover = std::make_unique<Popover>(from, std::move(content));
	picker.onDone = [window = popover.get()] { window->close(); };
	return popover;
}

void GesturePicker::add(int target, std::unique_ptr<juce::Button> button)
{
	auto &group = !gestureNames::isGesture(target) ? knobs : target < instrument::LfoDepthBase ? paces : reaches;
	button->setName(gestureNames::knob(ui.modules, shown, target));
	button->onClick = [this, target] { ui.processor.edits().changeSound([&] { moves.toggle(shown, target); }); };
	addAndMakeVisible(*button);
	group.push_back({target, std::move(button)});
}

void GesturePicker::show(int other)
{
	shown = other;
	names = ui.modules.version();
	for (auto *group : {&knobs, &paces, &reaches})
		group->clear();
	const auto &controls = ui.modules.of(other);
	const auto routing = ui.gestures.routing();
	for (int t = instrument::LfoNone + 1; t < instrument::LfoRateBase; ++t)
	{
		const auto suffix = instrument::ParameterRegistry::lfoTargetSuffix(t);
		if ((controls.owns(suffix) && controls.view(suffix).heard) || routing.owner(other, t) >= 0)
			add(t, std::make_unique<TargetSwitch>(other, gestureNames::knob(ui.modules, other, t), gestureNames::icon(ui.modules, other, t)));
	}
	if (!controls.bodyOff() || routing.owner(other, instrument::LfoDistance) >= 0)
		add(instrument::LfoDistance, std::make_unique<TargetSwitch>(other, gestureNames::knob(ui.modules, other, instrument::LfoDistance), gestureNames::icon(ui.modules, other, instrument::LfoDistance)));
	if (!controls.bodyOff())
		for (int t = instrument::LfoRateBase; t < instrument::LfoDistance; ++t)
		{
			auto number = std::make_unique<juce::TextButton>(juce::String(1 + (t - instrument::LfoRateBase) % instrument::LFOS_PER_MODULE));
			number->setColour(juce::TextButton::buttonColourId, juce::Colour(ui::palette().charcoalDark));
			number->setColour(juce::TextButton::buttonOnColourId, ui::moduleColour(other));
			number->setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
			add(t, std::move(number));
		}
	for (std::size_t i = 0; i < tabs.size(); ++i)
		tabs[i]->setToggleState(static_cast<int>(i) == other, juce::dontSendNotification);
	resized();
	frame(0.0);
	repaint();
}

juce::String GesturePicker::whyNot(int target, int owner, bool full) const
{
	const int me = instrument::GesturePlan::indexOf(module, slot);
	if (owner >= 0 && owner != me)
		return gestureOf(owner) + " moves it";
	if (owner == me)
		return {};
	if (gestureNames::isGesture(target) && !ui.gestures.routing().available(me, shown, target))
		return "It would come back to itself";
	return full ? "A gesture moves " + juce::String(instrument::gestures::ROUTES) + " things at most" : juce::String();
}

void GesturePicker::frame(double)
{
	if (names != ui.modules.version())
		return show(shown);
	const auto routing = ui.gestures.routing();
	const int me = instrument::GesturePlan::indexOf(module, slot);
	const auto taken = moves.taken();
	const bool full = moves.full();
	for (auto *group : {&knobs, &paces, &reaches})
		for (auto &[target, button] : *group)
		{
			const int owner = routing.owner(shown, target);
			const bool mine = moves.find(shown, target) >= 0;
			button->setToggleState(mine, juce::dontSendNotification);
			button->setEnabled(mine || (!full && routing.available(me, shown, target)));
			button->setTooltip(whyNot(target, owner, full));
			if (auto *knob = dynamic_cast<TargetSwitch *>(button.get()))
				knob->setLamp(owner >= 0 ? owner / instrument::LFOS_PER_MODULE : -1);
		}
	for (int other = 0; other < static_cast<int>(tabs.size()); ++other)
	{
		const auto there = std::count_if(taken.begin(), taken.end(), [&](int route) { return moves.at(route).module == other; });
		tabs[static_cast<std::size_t>(other)]->setButtonText(juce::String(instrument::MODULE_NAMES[other]) + (there > 0 ? " " + juce::String(static_cast<int>(there)) : juce::String()));
	}
}

void GesturePicker::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto write = [&](const juce::String &text, juce::Rectangle<int> where, juce::Colour ink, bool bold)
	{
		g.setColour(ink);
		g.setFont(juce::FontOptions(ui::Typography{}.regular, bold ? juce::Font::bold : juce::Font::plain));
		g.drawFittedText(text, where, juce::Justification::centredLeft, 3);
	};
	write(gestureOf(instrument::GesturePlan::indexOf(module, slot)) + " moves", side.withHeight(TABS), ui::moduleInk(module), true);
	if (list.rows() == 0)
		write("Nothing yet. The artist chooses knobs or gestures here, in any module.", side.withTrimmedTop(TABS + 4).withHeight(44), juce::Colour(p.mediumGrey), false);
	if (ui.modules.of(shown).bodyOff())
		write(juce::String(instrument::MODULE_NAMES[shown]) + " is off", grid.withHeight(ROW).withTrimmedLeft(8), juce::Colour(p.mediumGrey), false);
	for (const auto &[text, group] : {std::pair<const char *, const std::vector<Choice> *>{"Pace", &paces}, {"Reach", &reaches}})
		if (!group->empty())
			write(text, group->front().button->getBounds().withX(grid.getX() + 8).withWidth(WORD), juce::Colour(p.mediumGrey), false);
}

void GesturePicker::resized()
{
	auto area = getLocalBounds();
	side = area.removeFromRight(SIDE);
	area.removeFromRight(APART);
	auto row = area.removeFromTop(TABS);
	const auto across = [](juce::Rectangle<int> line, int i, int count) { return juce::Rectangle<int>::leftTopRightBottom(line.getX() + line.getWidth() * i / count, line.getY(), line.getX() + line.getWidth() * (i + 1) / count, line.getBottom()); };
	for (int i = 0; i < static_cast<int>(tabs.size()); ++i)
		tabs[static_cast<std::size_t>(i)]->setBounds(across(row, i, static_cast<int>(tabs.size())).reduced(3, 0));
	area.removeFromTop(10);
	grid = area;
	for (std::size_t i = 0; i < knobs.size(); ++i)
		knobs[i].button->setBounds(across(area.withHeight(ROW).translated(0, static_cast<int>(i) / COLUMNS * (ROW + GAP)), static_cast<int>(i) % COLUMNS, COLUMNS).reduced(2, 0));
	auto foot = area.removeFromBottom(2 * ROW + GAP);
	for (auto *group : {&paces, &reaches})
	{
		const auto line = foot.removeFromTop(ROW).withTrimmedLeft(WORD + 8);
		foot.removeFromTop(GAP);
		for (std::size_t i = 0; i < group->size(); ++i)
			(*group)[i].button->setBounds(across(line, static_cast<int>(i), static_cast<int>(group->size())).reduced(3, 2));
	}
	auto right = side.withTrimmedTop(TABS + 4);
	done.setBounds(right.removeFromBottom(DONE));
	list.setBounds(right);
}
