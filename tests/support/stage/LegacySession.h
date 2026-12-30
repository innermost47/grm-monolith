// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <juce_core/juce_core.h>
#include "models/sequencer/SequencerData.h"

namespace grmtest
{
	// Sequencer XML as the versions before the scene bank saved it: one <TRACK index mute solo> per track at the
	// root, holding its <STEP index gate [slide] vel note/>. Written from the edited scene; withSlides false gives
	// the format from before the slide (ticket S1), whose steps carry no slide attribute.
	class LegacySession
	{
	public:
		static std::unique_ptr<juce::XmlElement> sequencerXml(const instrument::SequencerData &data, bool withSlides);
	};
}
