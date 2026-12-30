// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/dice/KeyChoice.h"
#include "PluginProcessor.h"
#include "core/tuning/MusicalScales.h"
#include "core/tuning/Tuning.h"
#include "style/MenuPlace.h"

using instrument::MusicalScales;
using instrument::Tuning;

namespace
{
	constexpr int GAP = 2;
}

KeyChoice::KeyChoice(UiContext &context, const juce::String &prefix)
	: ui(context), data(context.processor.getSequencerData()), root("Root"), scale("Scale")
{
	setName(prefix + "key");
	root.setName(prefix + "key_root");
	scale.setName(prefix + "key_scale");
	root.setTooltip("The root for every Paint pattern and random notes. Existing Paint strokes follow the key.");
	scale.setTooltip("The scale and the mode for every Paint pattern and random notes. Existing Paint strokes follow the key.");
	root.onClick = [this] { showRoots(); };
	scale.onClick = [this] { showScales(); };
	for (auto *pill : {&root, &scale})
	{
		pill->setMouseClickGrabsKeyboardFocus(false);
		addAndMakeVisible(pill);
	}
	ui.frames.add(this);
	frame(0.0);
}

KeyChoice::~KeyChoice() { ui.frames.remove(this); }

void KeyChoice::frame(double)
{
	if (std::exchange(shownRoot, data.keyRoot.load()) != data.keyRoot.load())
		root.setChoice(juce::String(Tuning::pitchClassName(shownRoot)));
	if (std::exchange(shownScale, data.keyScale.load()) != data.keyScale.load())
		scale.setChoice(juce::String(MusicalScales::all()[static_cast<std::size_t>(shownScale)].shortName));
}

void KeyChoice::take(int newRoot, int newScale)
{
	ui.processor.edits().changeKey(newRoot, newScale);
	frame(0.0);
}

juce::String KeyChoice::notesOf(int index) const
{
	const auto &one = MusicalScales::all()[static_cast<std::size_t>(index)];
	juce::StringArray names;
	for (int i = 0; i < instrument::OCTAVE_SEMITONES; ++i)
		if (one.has(i))
			names.add(Tuning::pitchClassName(data.keyRoot.load() + i));
	return names.joinIntoString(" ");
}

void KeyChoice::showRoots()
{
	juce::PopupMenu menu;
	for (int i = 0; i < instrument::OCTAVE_SEMITONES; ++i)
		menu.addItem(i + 1, juce::String(Tuning::pitchClassName(i)), true, i == data.keyRoot.load());
	menu.showMenuAsync(ui::choiceOptions(root, menu), [self = juce::Component::SafePointer<KeyChoice>(this)](int result)
	{
		if (self != nullptr && result > 0)
			self->take(result - 1, self->data.keyScale.load());
	});
}

void KeyChoice::showScales()
{
	const auto &all = MusicalScales::all();
	juce::PopupMenu menu;
	for (std::size_t from = 0, to = 0; from < all.size(); from = to)
	{
		juce::PopupMenu family;
		bool holds = false;
		for (to = from; to < all.size() && all[to].family == all[from].family; ++to)
		{
			const bool chosen = static_cast<int>(to) == data.keyScale.load();
			juce::PopupMenu::Item item(juce::String(all[to].name));
			item.setID(static_cast<int>(to) + 1).setTicked(chosen);
			item.shortcutKeyDescription = notesOf(static_cast<int>(to));
			family.addItem(std::move(item));
			holds |= chosen;
		}
		menu.addSubMenu(juce::String(all[from].family), family, true, nullptr, holds);
	}
	menu.showMenuAsync(ui::choiceOptions(scale, menu), [self = juce::Component::SafePointer<KeyChoice>(this)](int result)
	{
		if (self != nullptr && result > 0)
			self->take(self->data.keyRoot.load(), result - 1);
	});
}

void KeyChoice::resized()
{
	auto area = getLocalBounds();
	root.setBounds(area.removeFromLeft(getWidth() / 4 - GAP / 2));
	scale.setBounds(area.withTrimmedLeft(GAP));
}
