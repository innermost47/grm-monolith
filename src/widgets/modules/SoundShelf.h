// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include "models/scenes/SoundEntry.hpp"

// What a browser of sounds shows and does, whatever a sound is there: that of a module, or a template of the four.
class SoundShelf
{
public:
	virtual ~SoundShelf() = default;
	virtual juce::String thing() const = 0;	   // "template"
	virtual juce::String keeping() const = 0;  // the gesture that makes a new one of what is heard
	virtual juce::String advice() const = 0;   // what taking one does, and leaves alone
	virtual std::vector<instrument::SoundEntry> entries() const = 0; // the factory's in the order of its shelves, then the user's
	using Selection = std::function<bool(const instrument::SoundEntry &)>;
	virtual Selection selection() const = 0; // one snapshot for the whole list
	virtual juce::String proposed() const = 0; // the name a new one is given first
	virtual bool take(const instrument::SoundEntry &entry) = 0; // false, for all of them: it could not be done
	virtual bool holds(const juce::String &name) const = 0;		// one of the user's
	virtual bool save(const juce::String &name, const juce::String &category) = 0;
	// The gesture that keeps all that the musician plays, empty when it is one thing.
	virtual juce::String keepingTogether() const { return {}; }
	virtual bool saveTogether(const juce::String &, const juce::String &) { return false; }
	virtual juce::String asks(const instrument::SoundEntry &) const { return {}; } // before it is taken: what would be replaced elsewhere
	virtual bool rename(const juce::String &name, const juce::String &to) = 0;
	virtual bool move(const juce::String &name, const juce::String &category) = 0;
	virtual bool remove(const juce::String &name) = 0;
};
