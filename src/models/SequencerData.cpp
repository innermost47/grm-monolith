// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/SequencerData.h"
#include <random>

namespace instrument
{
	SequencerData::SequencerData()
	{

		for (int i = 0; i < SEQ_STEPS; ++i)
		{
			tracks[0].steps[i].note.store(48);
			tracks[1].steps[i].note.store(60);
			tracks[2].steps[i].note.store(67);
			tracks[3].steps[i].note.store(72);
		}
	}

	bool SequencerData::isAudible(int trackIdx) const
	{
		const auto &track = tracks[static_cast<size_t>(trackIdx)];
		if (track.mute.load())
			return false;
		if (track.solo.load())
			return true;
		for (const auto &other : tracks)
			if (other.solo.load())
				return false;
		return true;
	}

	std::unique_ptr<juce::XmlElement> SequencerData::toXml() const
	{
		auto seqXml = std::make_unique<juce::XmlElement>("SEQUENCER");
		seqXml->setAttribute("bpm", static_cast<double>(bpm.load()));

		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			auto *trackXml = seqXml->createNewChildElement("TRACK");
			trackXml->setAttribute("index", t);
			trackXml->setAttribute("mute", tracks[t].mute.load() ? 1 : 0);
			trackXml->setAttribute("solo", tracks[t].solo.load() ? 1 : 0);

			for (int s = 0; s < SEQ_STEPS; ++s)
			{
				auto *stepXml = trackXml->createNewChildElement("STEP");
				stepXml->setAttribute("index", s);
				stepXml->setAttribute("gate", tracks[t].steps[s].gate.load() ? 1 : 0);
				stepXml->setAttribute("slide", tracks[t].steps[s].slide.load() ? 1 : 0);
				stepXml->setAttribute("vel", static_cast<double>(tracks[t].steps[s].velocity.load()));
				stepXml->setAttribute("note", tracks[t].steps[s].note.load());
			}
		}
		return seqXml;
	}

	void SequencerData::fromXml(const juce::XmlElement &seqXml)
	{
		bpm.store(juce::jlimit(SEQ_MIN_BPM, SEQ_MAX_BPM, static_cast<float>(seqXml.getDoubleAttribute("bpm", 120.0))));

		for (auto *trackXml : seqXml.getChildIterator())
		{
			if (!trackXml->hasTagName("TRACK"))
				continue;

			int t = trackXml->getIntAttribute("index", -1);
			if (t < 0 || t >= SEQ_TRACKS)
				continue;

			tracks[t].mute.store(trackXml->getIntAttribute("mute", 0) != 0);
			tracks[t].solo.store(trackXml->getIntAttribute("solo", 0) != 0);

			for (auto *stepXml : trackXml->getChildIterator())
			{
				if (!stepXml->hasTagName("STEP"))
					continue;

				int s = stepXml->getIntAttribute("index", -1);
				if (s < 0 || s >= SEQ_STEPS)
					continue;

				tracks[t].steps[s].gate.store(stepXml->getIntAttribute("gate", 0) != 0);
				tracks[t].steps[s].slide.store(stepXml->getIntAttribute("slide", 0) != 0); // older projects: no slide
				tracks[t].steps[s].velocity.store(static_cast<float>(stepXml->getDoubleAttribute("vel", 0.8)));
				tracks[t].steps[s].note.store(stepXml->getIntAttribute("note", 60));
			}
		}
	}

	void SequencerData::cycleStep(int trackIdx, int stepIdx)
	{
		if (trackIdx < 0 || trackIdx >= SEQ_TRACKS || stepIdx < 0 || stepIdx >= SEQ_STEPS)
			return;

		auto &s = tracks[trackIdx].steps[stepIdx];
		const bool gate = s.gate.load(), slide = s.slide.load();
		s.slide.store(gate && !slide);
		s.gate.store(!(gate && slide));
	}

	bool SequencerData::transposeTrack(int trackIdx, int semitones)
	{
		if (trackIdx < 0 || trackIdx >= SEQ_TRACKS)
			return false;

		auto &steps = tracks[trackIdx].steps;
		for (const auto &s : steps)
		{
			const int shifted = s.note.load() + semitones;
			if (shifted < SEQ_NOTE_MIN || shifted > SEQ_NOTE_MAX)
				return false;
		}
		for (auto &s : steps)
			s.note.store(s.note.load() + semitones);
		return true;
	}

	void SequencerData::randomizeTrack(int trackIdx)
	{
		if (trackIdx < 0 || trackIdx >= SEQ_TRACKS)
			return;

		std::random_device rd;
		std::mt19937 gen(rd());
		std::uniform_int_distribution<> gateDist(0, 100);
		std::uniform_real_distribution<float> velDist(0.4f, 1.0f);
		std::bernoulli_distribution slideDist(SEQ_RANDOM_SLIDE_CHANCE);

		static const int scaleIntervals[] = {0, 3, 5, 7, 10, 12, 15, 17, 19, 24};
		std::uniform_int_distribution<> scaleDist(0, 9);
		int baseNote = (trackIdx == 0) ? 48 : ((trackIdx == 1) ? 60 : ((trackIdx == 2) ? 67 : 55));

		for (auto &s : tracks[trackIdx].steps)
		{
			s.gate.store(gateDist(gen) < 45);
			s.slide.store(s.gate.load() && slideDist(gen));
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
			s.slide.store(false);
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
