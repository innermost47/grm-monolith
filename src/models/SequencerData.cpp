// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/SequencerData.h"
#include <random>

namespace instrument
{
	SequencerData::SequencerData()
	{
		tracks[0].exciterType.store(ExciterStrike);
		tracks[1].exciterType.store(ExciterPluck);
		tracks[2].exciterType.store(ExciterStrike);
		tracks[3].exciterType.store(ExciterBow);

		for (int i = 0; i < SEQ_STEPS; ++i)
		{
			tracks[0].steps[i].note.store(48);
			tracks[1].steps[i].note.store(60);
			tracks[2].steps[i].note.store(67);
			tracks[3].steps[i].note.store(72);
		}
	}

	void SequencerData::saveToXml(juce::XmlElement &xml) const
	{
		auto *seqXml = xml.createNewChildElement("SEQUENCER");
		seqXml->setAttribute("bpm", static_cast<double>(bpm.load()));
		seqXml->setAttribute("syncToHost", syncToHost.load() ? 1 : 0);

		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			auto *trackXml = seqXml->createNewChildElement("TRACK");
			trackXml->setAttribute("index", t);
			trackXml->setAttribute("mute", tracks[t].mute.load() ? 1 : 0);
			trackXml->setAttribute("exciter", tracks[t].exciterType.load());

			for (int s = 0; s < SEQ_STEPS; ++s)
			{
				auto *stepXml = trackXml->createNewChildElement("STEP");
				stepXml->setAttribute("index", s);
				stepXml->setAttribute("gate", tracks[t].steps[s].gate.load() ? 1 : 0);
				stepXml->setAttribute("vel", static_cast<double>(tracks[t].steps[s].velocity.load()));
				stepXml->setAttribute("note", tracks[t].steps[s].note.load());
			}
		}
	}

	void SequencerData::loadFromXml(const juce::XmlElement &xml)
	{
		auto *seqXml = xml.getChildByName("SEQUENCER");
		if (seqXml == nullptr)
			return;

		bpm.store(static_cast<float>(seqXml->getDoubleAttribute("bpm", 120.0)));
		syncToHost.store(seqXml->getIntAttribute("syncToHost", 1) != 0);

		for (auto *trackXml : seqXml->getChildIterator())
		{
			if (!trackXml->hasTagName("TRACK"))
				continue;

			int t = trackXml->getIntAttribute("index", -1);
			if (t < 0 || t >= SEQ_TRACKS)
				continue;

			tracks[t].mute.store(trackXml->getIntAttribute("mute", 0) != 0);
			tracks[t].exciterType.store(trackXml->getIntAttribute("exciter", 0));

			for (auto *stepXml : trackXml->getChildIterator())
			{
				if (!stepXml->hasTagName("STEP"))
					continue;

				int s = stepXml->getIntAttribute("index", -1);
				if (s < 0 || s >= SEQ_STEPS)
					continue;

				tracks[t].steps[s].gate.store(stepXml->getIntAttribute("gate", 0) != 0);
				tracks[t].steps[s].velocity.store(static_cast<float>(stepXml->getDoubleAttribute("vel", 0.8)));
				tracks[t].steps[s].note.store(stepXml->getIntAttribute("note", 60));
			}
		}
	}

	void SequencerData::randomizeTrack(int trackIdx)
	{
		if (trackIdx < 0 || trackIdx >= SEQ_TRACKS)
			return;

		std::random_device rd;
		std::mt19937 gen(rd());
		std::uniform_int_distribution<> gateDist(0, 100);
		std::uniform_real_distribution<float> velDist(0.4f, 1.0f);

		static const int scaleIntervals[] = {0, 3, 5, 7, 10, 12, 15, 17, 19, 24};
		std::uniform_int_distribution<> scaleDist(0, 9);
		int baseNote = (trackIdx == 0) ? 48 : ((trackIdx == 1) ? 60 : ((trackIdx == 2) ? 67 : 55));

		for (auto &s : tracks[trackIdx].steps)
		{
			s.gate.store(gateDist(gen) < 45);
			s.velocity.store(velDist(gen));
			s.note.store(baseNote + scaleIntervals[scaleDist(gen)]);
		}
	}

	void SequencerData::clearTrack(int trackIdx)
	{
		if (trackIdx < 0 || trackIdx >= SEQ_TRACKS)
			return;

		for (auto &s : tracks[trackIdx].steps)
		{
			s.gate.store(false);
			s.velocity.store(0.8f);
		}
	}

	void SequencerData::randomizeAll()
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
			randomizeTrack(t);
	}

	void SequencerData::clearAll()
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
			clearTrack(t);
	}
}
