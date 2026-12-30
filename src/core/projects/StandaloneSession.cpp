// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/StandaloneSession.h"
#include <algorithm>
#include "core/feel/AttackField.h"

namespace instrument
{
	void StandaloneSession::changeListenerCallback(juce::ChangeBroadcaster *)
	{
		auto *device = devices.getCurrentAudioDevice();
		const int out = device ? device->getOutputLatencyInSamples() : 0, in = device ? device->getInputLatencyInSamples() : 0;
		link->latencySamples.store(out);
		const double rate = device ? std::max(1.0, device->getCurrentSampleRate()) : 1.0;
		data.feel.delayed(out / rate, (out + in) / rate);
	}
}
