// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

namespace grmtest
{
	class HostClock final : public juce::AudioPlayHead
	{
	public:
		PositionInfo position;
		juce::Optional<PositionInfo> getPosition() const override { return position; }
	};
}
