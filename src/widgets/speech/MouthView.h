// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include "core/player/speech/MouthStance.h"
#include "widgets/bodies/BodyMotion.h"

// The mouth of a module that sings, as it is drawn everywhere: what it does now or, asked to stay on one sound, how it stands there.
class MouthView final : public juce::Component
{
public:
	MouthView(UiContext &context, int module);

	void advance(double elapsedSeconds, const std::optional<instrument::Syllable::Sound> &still); // none: it follows whoever sings
	void paint(juce::Graphics &g) override;
	const ui::BodyPose &pose() const { return shown; }

private:
	UiContext &ui;
	const int module;
	BodyMotion motion;
	instrument::MouthStance stance;
	std::optional<instrument::Syllable::Sound> held;
	ui::BodyPose shown;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MouthView)
};
