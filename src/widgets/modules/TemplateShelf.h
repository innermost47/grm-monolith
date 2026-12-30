// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/sequencer/EditHistory.h"
#include "core/projects/PresetManager.h"
#include "widgets/modules/SoundShelf.h"

// The templates: the sound of the four modules, their sympathy and their room. The sequences and the look stay.
class TemplateShelf final : public SoundShelf
{
public:
	TemplateShelf(instrument::PresetManager &manager, instrument::EditHistory &history) : presets(manager), edits(history) {}
	juce::String thing() const override { return "template"; }
	juce::String keeping() const override { return "Save as a template"; }
	juce::String advice() const override { return "The sound of the four modules and their room. The sequences stay."; }
	std::vector<instrument::SoundEntry> entries() const override;
	Selection selection() const override
	{
		return [program = presets.currentProgram()](const instrument::SoundEntry &entry) { return entry.index == program; };
	}
	juce::String proposed() const override { return presets.isUserPreset() ? presets.currentName() : juce::String(); }
	bool take(const instrument::SoundEntry &entry) override;
	bool holds(const juce::String &name) const override { return presets.hasUserPreset(name); }
	bool save(const juce::String &name, const juce::String &category) override { return presets.saveUser(name, category); }
	bool rename(const juce::String &name, const juce::String &to) override { return presets.renameUser(name, to); }
	bool move(const juce::String &name, const juce::String &category) override { return presets.moveUser(name, category); }
	bool remove(const juce::String &name) override { return presets.removeUser(name); }

private:
	instrument::PresetManager &presets;
	instrument::EditHistory &edits;
};
