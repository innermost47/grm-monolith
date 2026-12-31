// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <functional>
#include <string>
#include <vector>
#include "models/modules/ControlView.hpp"
#include "models/midi/KeyMeaning.hpp"
#include "models/midi/Voicing.hpp"

// Watches what decides a module's knobs (its body, exciter, keytrack and voice style) and tells, on the message thread, when
// they change; then says what any knob of the module means (ModuleControls).
class ModuleControlWatcher : private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
public:
	ModuleControlWatcher(juce::AudioProcessorValueTreeState &apvts, const juce::String &prefix, std::function<void()> onChange);
	~ModuleControlWatcher() override;

	// False for a panel prefix that names no module (the room, the bridges).
	bool isModule() const { return module; }
	bool hasStringOptions() const;
	bool hasTarab() const; // sympathetic strings, or an instrument that is built with them: a sitar, a sarod
	bool hasPlayOptions() const;
	// Whether this knob is one of the body and of what excites it now: lips, mouth and snares come and go.
	bool owns(const std::string &suffix) const;
	bool usesLips() const;
	int exciter() const { return read("exciter"); }
	bool hasSnares() const;
	bool hasMouth() const; // the body is a player's mouth
	bool bodyOff() const;
	bool isPiano() const;
	bool takesBody() const; // hears the one that is picked: a piano without a name stands on its table until one is
	bool hasBody() const; // a string standing on one somebody built
	int body() const; // GEOM_OFF while the module is switched off
	int stringSet() const { return read("string_set"); }
	int drum() const;
	bool followsNotes() const { return read("keytrack") != 0; }
	bool hasDirectInput() const;
	bool isTanpura() const;
	bool playsItself() const; // a tanpura alone does
	bool blows() const;		  // its player has lungs
	bool isPipe() const;	  // a flute or an organ pipe
	bool isFlute() const;	  // blown by a mouth
	bool isSinger() const;	  // by folds
	bool isReed() const;	  // a pipe or a cone blown through a reed
	// Whether its keys play notes: a drum answers each of them with a stroke, and a tanpura alone plays itself.
	bool choosesVoicing() const;
	// What is heard of a way to share its notes: the strings that some ask for may not be there, or take one note each.
	instrument::Voicing heardVoicing(instrument::Voicing asked) const;
	// What its keys can be, none where its body leaves no choice, and what they are.
	std::vector<instrument::KeyMeaning> keyMeanings() const;
	instrument::KeyMeaning keyMeaning() const;
	bool saysWords() const; // a mouth that has consonants too
	juce::String instrument() const;   // what it is called by itself, "Off" while the module is silent
	juce::String asleep() const;	   // the same whether it is switched on or not, empty without a body
	juce::String instrumentId() const; // ModuleInstrument::id, empty then
	instrument::ControlView view(const std::string &suffix) const;

private:
	void parameterChanged(const juce::String &id, float value) override;
	void handleAsyncUpdate() override;
	int read(const char *suffix) const;
	float read(const char *suffix, float none) const; // as it is, or `none` when the module has no such knob

	juce::AudioProcessorValueTreeState &apvts;
	juce::String prefix;
	std::function<void()> onChange;
	bool module = false;
	std::atomic<bool> pickup{true}; // whether the string itself is heard
	std::atomic<bool> snares{false}; // whether they touch the head
	std::atomic<bool> vibrato{false}; // whether the breath of a flute has one

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModuleControlWatcher)
};
