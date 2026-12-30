// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/pages/SitarKeyMenu.h"
#include "widgets/pages/TarabWire.h"

// The thirteen sympathetic strings side by side, each over the key that plucks it.
class TarabStrip final : public juce::Component
{
public:
	TarabStrip(UiContext &context, int module, SitarKeySet &keys);
	void setRaga(int raga, int tonic);
	void refreshKeys();
	bool isRetuned() const; // a string left the raga
	void followRaga();
	int sounding() const;
	TarabWire &wire(int index) { return *wires[static_cast<std::size_t>(index)]; }
	void resized() override;

private:
	juce::AudioProcessorValueTreeState &state;
	const juce::String prefix;
	std::vector<std::unique_ptr<TarabWire>> wires;
	std::vector<std::unique_ptr<SitarKeyMenu>> triggers;
};
