// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/LegacySession.h"

namespace grmtest
{
	std::unique_ptr<juce::XmlElement> LegacySession::sequencerXml(const instrument::SequencerData &data, bool withSlides)
	{
		auto seqXml = std::make_unique<juce::XmlElement>("SEQUENCER");
		seqXml->setAttribute("bpm", static_cast<double>(data.bpm.load()));
		for (int t = 0; t < instrument::SEQ_TRACKS; ++t)
		{
			auto *trackXml = seqXml->createNewChildElement("TRACK");
			trackXml->setAttribute("index", t);
			trackXml->setAttribute("mute", data.tracks[t].mute.load() ? 1 : 0);
			trackXml->setAttribute("solo", data.tracks[t].solo.load() ? 1 : 0);
			for (int s = 0; s < instrument::SEQ_STEPS; ++s)
			{
				const auto &step = data.steps(t)[static_cast<size_t>(s)];
				auto *stepXml = trackXml->createNewChildElement("STEP");
				stepXml->setAttribute("index", s);
				stepXml->setAttribute("gate", step.gate.load() ? 1 : 0);
				if (withSlides)
					stepXml->setAttribute("slide", step.slide.load() ? 1 : 0);
				stepXml->setAttribute("vel", static_cast<double>(step.velocity.load()));
				stepXml->setAttribute("note", step.note.load());
			}
		}
		return seqXml;
	}
}
