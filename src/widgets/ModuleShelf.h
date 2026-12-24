// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include "../models/ModuleSound.hpp"
#include "SoundShelf.h"
#include "UiContext.h"

// The sounds of one module: those of the modules of the factory templates, and the user's.
class ModuleShelf final : public SoundShelf
{
public:
	ModuleShelf(UiContext &context, int m) : ui(context), module(m) {}
	juce::String thing() const override { return "sound"; }
	juce::String keeping() const override { return "Save this sound"; }
	juce::String advice() const override { return "This module alone. Its place, its keys, its scale and what plays it stay as they are."; }
	std::vector<instrument::SoundEntry> entries() const override;
	bool isCurrent(const instrument::SoundEntry &) const override { return false; } // it is turned at once: nothing says which it was
	juce::String proposed() const override;
	bool take(const instrument::SoundEntry &entry) override;
	bool holds(const juce::String &name) const override;
	bool save(const juce::String &name, const juce::String &category) override;
	bool rename(const juce::String &name, const juce::String &to) override;
	bool move(const juce::String &name, const juce::String &category) override;
	bool remove(const juce::String &name) override;

private:
	UiContext &ui;
	const int module;
};
