// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/midi/PadLight.hpp"
#include "widgets/projects/LibraryPill.h"

// How a controller lights its pads, by name: those that are known, and the artist's.
class LampMenu final : public LibraryPill<instrument::PadLampProfile>
{
public:
	LampMenu(UiContext &context, const juce::String &device, std::function<void(const instrument::PadLamp &)> give);

private:
	bool changed() override;
	instrument::PadLamp seen;
};
