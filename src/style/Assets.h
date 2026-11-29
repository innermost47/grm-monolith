// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <JuceHeader.h>
#include <memory>
#include <vector>

namespace Assets
{
	std::unique_ptr<juce::XmlElement> svg(const char* file);
	std::vector<std::unique_ptr<juce::XmlElement>> xmlFiles(const char* extension);
}
