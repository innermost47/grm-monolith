// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/MappingCard.h"
#include "PluginProcessor.h"
#include "core/midi/ControllerInputs.h"
#include "style/MenuPlace.h"
#include "widgets/mapping/MappingNames.h"
#include "widgets/shell/Deletion.h"

using instrument::MappingLink;
using instrument::MidiButtons;
using instrument::MidiLearnManager;
using instrument::MidiRoutes;

namespace
{
	constexpr int HEAD = 40, FOOT = 6, PAD = 10, BUTTON = 24; // px
	constexpr double FADE = 0.6;							  // s
}

MappingCard::MappingCard(UiContext &context, int itsControl, const std::vector<MappingLink> &links) : ui(context), control(itsControl)
{
	const auto &learn = ui.processor.getMidiLearnManager();
	const int packed = MidiLearnManager::packedOf(control);
	title = learn.label(control);
	setName(title);
	if (packed >= 0)
	{
		const auto *from = ui.processor.midiRoutes().deviceOf(MidiButtons::sourceOf(packed));
		device = "Channel " + juce::String(MidiButtons::channelOf(packed)) + ", " + (from != nullptr ? from->name : juce::String("any controller"));
	}
	else
		device = "Any channel, any controller";
	more.setName("Menu of " + title);
	more.onClick = [this]
	{
		auto menu = choices();
		menu.showMenuAsync(ui::menuOptions(more));
	};
	addAndMakeVisible(more);
	for (const auto &link : links)
	{
		auto line = std::make_unique<MappingLine>(ui, link);
		line->onPoint = [this](const auto &target) { if (onPoint) onPoint(target); };
		line->onForget = [this, one = line.get()] { forgetOne(*one); };
		addAndMakeVisible(*line);
		lines.push_back(std::move(line));
	}
}

int MappingCard::height() const
{
	int all = HEAD + FOOT;
	for (const auto &line : lines)
		all += line->height();
	return all;
}

juce::PopupMenu MappingCard::choices()
{
	const juce::Component::SafePointer<MappingCard> safe(this);
	juce::PopupMenu menu;
	menu.addSectionHeader(title);
	menu.addItem("Learn another control in its place", [safe] { if (safe != nullptr && safe->onReplace) safe->onReplace(); });
	if (const int packed = MidiLearnManager::packedOf(control); packed >= 0)
	{
		auto &routes = ui.processor.midiRoutes();
		auto devices = ui.processor.standalone() != nullptr ? instrument::ControllerInputs::plugged() : juce::Array<instrument::MidiDevice>{};
		if (const auto *own = routes.deviceOf(MidiButtons::sourceOf(packed)))
			devices.addIfNotAlreadyThere(*own);
		const auto hear = [safe, packed](int source)
		{
			if (safe == nullptr)
				return;
			auto &processor = safe->ui.processor;
			processor.getMidiLearnManager().rebind(safe->control, MidiLearnManager::controlOf(MidiButtons::withSource(packed, source)));
			processor.edits().captureMappings();
		};
		juce::PopupMenu from;
		from.addItem("Any controller", true, MidiButtons::sourceOf(packed) == MidiRoutes::HOST, [hear] { hear(MidiRoutes::HOST); });
		for (const auto &one : devices)
			from.addItem(one.name, true, routes.sourceOf(one) == MidiButtons::sourceOf(packed), [hear, source = routes.sourceOf(one)] { hear(source); });
		menu.addSubMenu("Hear it from", from);
	}
	menu.addSeparator();
	menu.addItem("Forget it", [safe] { if (safe != nullptr) safe->forgetAll(); });
	return menu;
}

void MappingCard::forgetAll()
{
	const auto what = lines.size() == 1 ? lines.front()->getName() : juce::String(lines.size()) + " settings";
	Deletion::ask(ui, *this, "MIDI mapping", "Forget " + title + ", which moves " + what + "?" + Deletion::UNDO, [this]
	{
		auto &learn = ui.processor.getMidiLearnManager();
		for (const auto &line : lines)
			learn.forget(line->getLink().target, control);
		ui.processor.edits().captureMappings();
	}, "Forget");
}

void MappingCard::forgetOne(const MappingLine &line)
{
	Deletion::ask(ui, *this, "MIDI mapping", title + " will not move " + line.getName() + " any more?" + Deletion::UNDO, [this, target = line.getLink().target]
	{
		ui.processor.getMidiLearnManager().forget(target, control);
		ui.processor.edits().captureMappings();
	}, "Forget");
}

void MappingCard::follow(double elapsed)
{
	for (auto &line : lines)
		line->follow();
	if (light <= 0.0f)
		return;
	light = juce::jmax(0.0f, light - static_cast<float>(elapsed / FADE));
	repaint();
}

void MappingCard::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto area = getLocalBounds().toFloat().reduced(0.5f);
	g.setColour(juce::Colour(p.charcoalDark));
	g.fillRoundedRectangle(area, 14.0f);
	g.setColour(juce::Colour(p.gold).withAlpha(0.18f + 0.82f * light));
	g.drawRoundedRectangle(area, 14.0f, 1.0f + light);
	auto head = getLocalBounds().removeFromTop(HEAD).reduced(PAD + 2, 4).withTrimmedRight(BUTTON + 4);
	g.setColour(juce::Colour(p.goldLight));
	g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
	g.drawText(title, head.removeFromLeft(74), juce::Justification::centredLeft);
	g.setColour(juce::Colour(p.mediumGrey).brighter(0.3f));
	g.setFont(juce::FontOptions(ui::Typography{}.info));
	g.drawFittedText(device, head, juce::Justification::centredLeft, 2, 0.85f);
}

void MappingCard::resized()
{
	auto area = getLocalBounds();
	more.setBounds(area.removeFromTop(HEAD).removeFromRight(BUTTON + PAD).withSizeKeepingCentre(BUTTON, BUTTON));
	area.reduce(4, 0);
	for (auto &line : lines)
		line->setBounds(area.removeFromTop(line->height()));
}
