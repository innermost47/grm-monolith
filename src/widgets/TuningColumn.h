// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "UiContext.h"

// The twelve notes of the octave, each tuned in commas: a column of keys, their colour going aside as they leave equal temperament.
class TuningColumn final : public juce::Component
{
public:
	static constexpr int WIDTH = 68;
	explicit TuningColumn(UiContext &context);
	~TuningColumn() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	class Key;
	std::vector<std::unique_ptr<Key>> keys;
};
