// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/modules/ParameterSource.h"

namespace instrument
{
	// ParameterSource backed by the plugin's AudioProcessorValueTreeState.
	// Raw value pointers are resolved once at construction: no string lookup afterwards.
	class ApvtsParameterSource final : public ParameterSource
	{
	public:
		explicit ApvtsParameterSource(juce::AudioProcessorValueTreeState &apvts);
		float valueAt(std::size_t index) const override;

	private:
		std::vector<std::atomic<float> *> rawValues;
	};
}
