// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "../models/MixerChannel.hpp"
#include "Fader.h"
#include "ParamButton.h"
#include "ParamKnob.h"
#include "ParamValue.h"

// One source of the mixer, from top to bottom: its place, its fader and its meter, its mute and its solo, its name. Folded
// when there is no height: the name, the level lying down, the keys. A strip that carries nothing has a number and nothing
// to turn.
class MixerStrip final : public juce::Component
{
public:
	MixerStrip(UiContext &context, instrument::MixerChannel channel);

	ParamButton *getOutput() const { return output.get(); }

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &) override;

	static constexpr int STANDING_FROM = 160, OUTPUT_FROM = 280; // px

private:
	bool standing() const { return getHeight() >= STANDING_FROM; }
	juce::Rectangle<int> nameBounds() const;
	void carryModule();
	void carryMaster();
	void paintFree(juce::Graphics &g) const;

	UiContext &ui;
	const instrument::MixerChannel channel;
	std::unique_ptr<Fader> level;
	std::unique_ptr<ParamKnob> pan;
	std::unique_ptr<ParamValue> gain; // the master's
	std::unique_ptr<ParamButton> mute, solo, output; // in a host, whether the module's own output carries the room
};
