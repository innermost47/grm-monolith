// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/SequencerData.h"
#include <random>
#include "core/CoreConstants.hpp"
#include "core/ParameterRegistry.h"
#include "core/PresetState.h"

namespace instrument
{
	namespace
	{
		bool isPattern(int pattern) { return pattern >= 0 && pattern < SEQ_PATTERNS; }
		bool isTrack(int trackIdx) { return trackIdx >= 0 && trackIdx < SEQ_TRACKS; }
	}

	SequencerData::SequencerData()
	{
		for (int p = 0; p < SEQ_PATTERNS; ++p)
			resetPattern(p);
	}

	SequencerData::TrackSteps &SequencerData::steps(int pattern, int trackIdx)
	{
		return patterns[static_cast<size_t>(pattern)].tracks[static_cast<size_t>(trackIdx)];
	}

	const SequencerData::TrackSteps &SequencerData::steps(int pattern, int trackIdx) const
	{
		return patterns[static_cast<size_t>(pattern)].tracks[static_cast<size_t>(trackIdx)];
	}

	SequencerData::TrackSteps &SequencerData::steps(int trackIdx) { return steps(editedPattern.load(), trackIdx); }

	const SequencerData::TrackSteps &SequencerData::steps(int trackIdx) const { return steps(editedPattern.load(), trackIdx); }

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

	void SequencerData::resetStep(StepState &step, int trackIdx)
	{
		step.gate.store(false);
		step.slide.store(false);
		step.velocity.store(SEQ_DEFAULT_VELOCITY);
		step.note.store(SEQ_DEFAULT_NOTES[trackIdx]);
		step.strikeZone.store(SEQ_ARTICULATION_INHERIT);
		step.hardness.store(SEQ_ARTICULATION_INHERIT);
	}

	bool SequencerData::isUntouched(const StepState &step, int trackIdx)
	{
		return !step.gate.load() && !step.slide.load() && step.velocity.load() == SEQ_DEFAULT_VELOCITY &&
			   step.note.load() == SEQ_DEFAULT_NOTES[trackIdx] &&
			   step.strikeZone.load() == SEQ_ARTICULATION_INHERIT &&
			   step.hardness.load() == SEQ_ARTICULATION_INHERIT;
	}

	void SequencerData::resetPattern(int pattern)
	{
		if (!isPattern(pattern))
			return;
		for (int t = 0; t < SEQ_TRACKS; ++t)
			for (auto &s : steps(pattern, t))
				resetStep(s, t);
		sounds.clear(pattern);
	}

	bool SequencerData::isEdited(int pattern) const
	{
		if (!isPattern(pattern))
			return false;
		for (int t = 0; t < SEQ_TRACKS; ++t)
			for (const auto &s : steps(pattern, t))
				if (!isUntouched(s, t))
					return true;
		return false;
	}

	// <SEQUENCER bpm edited> <TRACK index mute solo/>... <PATTERN index> <TRACK index> <STEP .../>... </TRACK>...
	// [<SOUND preset> <PARAM id value/>... </SOUND>] </PATTERN>... </SEQUENCER>. Only the patterns edited or
	// holding a sound are written; the others are untouched.
	std::unique_ptr<juce::XmlElement> SequencerData::toXml() const
	{
		auto seqXml = std::make_unique<juce::XmlElement>("SEQUENCER");
		seqXml->setAttribute("bpm", static_cast<double>(bpm.load()));
		seqXml->setAttribute("edited", editedPattern.load());
		seqXml->setAttribute("liveMode", liveMode.load() ? 1 : 0);

		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			auto *trackXml = seqXml->createNewChildElement("TRACK");
			trackXml->setAttribute("index", t);
			trackXml->setAttribute("mute", tracks[t].mute.load() ? 1 : 0);
			trackXml->setAttribute("solo", tracks[t].solo.load() ? 1 : 0);
		}
		for (int p = 0; p < SEQ_PATTERNS; ++p)
		{
			if (isEdited(p) || sounds.has(p))
				writePatternXml(*seqXml, p);
		}
		return seqXml;
	}

	void SequencerData::writePatternXml(juce::XmlElement &parent, int pattern) const
	{
		auto *patternXml = parent.createNewChildElement("PATTERN");
		patternXml->setAttribute("index", pattern);
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			auto *trackXml = patternXml->createNewChildElement("TRACK");
			trackXml->setAttribute("index", t);
			for (int s = 0; s < SEQ_STEPS; ++s)
			{
				const auto &step = steps(pattern, t)[static_cast<size_t>(s)];
				auto *stepXml = trackXml->createNewChildElement("STEP");
				stepXml->setAttribute("index", s);
				stepXml->setAttribute("gate", step.gate.load() ? 1 : 0);
				stepXml->setAttribute("slide", step.slide.load() ? 1 : 0);
				stepXml->setAttribute("vel", static_cast<double>(step.velocity.load()));
				stepXml->setAttribute("note", step.note.load());
				if (step.strikeZone.load() >= 0.0f)
					stepXml->setAttribute("zone", static_cast<double>(step.strikeZone.load()));
				if (step.hardness.load() >= 0.0f)
					stepXml->setAttribute("hard", static_cast<double>(step.hardness.load()));
			}
		}
		if (const auto sound = sounds.get(pattern))
			writeSoundXml(*patternXml, *sound);
	}

	void SequencerData::writeSoundXml(juce::XmlElement &parent, const PatternSound &sound)
	{
		const auto &defs = ParameterRegistry::definitions();
		auto *soundXml = parent.createNewChildElement("SOUND");
		soundXml->setAttribute(PRESET_NAME_ATTRIBUTE, sound.preset);
		soundXml->setAttribute(PRESET_DIRTY_ATTRIBUTE, sound.dirty);
		for (size_t i = 0; i < defs.size(); ++i)
		{
			auto *param = soundXml->createNewChildElement(APVTS_PARAM_TAG);
			param->setAttribute(APVTS_PARAM_ID, juce::String(defs[i].id));
			param->setAttribute(APVTS_PARAM_VALUE, static_cast<double>(sound.values[i]));
		}
	}

	// Use the same migration rules as presets and host sessions.
	PatternSound SequencerData::readSoundXml(const juce::XmlElement &soundXml)
	{
		const auto &defs = ParameterRegistry::definitions();
		juce::XmlElement current(soundXml);
		PresetState::upgrade(current);
		PatternSound sound;
		sound.preset = current.getStringAttribute(PRESET_NAME_ATTRIBUTE);
		sound.dirty = current.getBoolAttribute(PRESET_DIRTY_ATTRIBUTE);
		sound.values.resize(defs.size());
		for (size_t i = 0; i < defs.size(); ++i)
		{
			const auto *param = current.getChildByAttribute(APVTS_PARAM_ID, juce::String(defs[i].id));
			sound.values[i] = param != nullptr ? static_cast<float>(param->getDoubleAttribute(APVTS_PARAM_VALUE, defs[i].defaultValue))
											   : defs[i].defaultValue;
		}
		return sound;
	}

	void SequencerData::fromXml(const juce::XmlElement &seqXml)
	{
		bpm.store(juce::jlimit(SEQ_MIN_BPM, SEQ_MAX_BPM, static_cast<float>(seqXml.getDoubleAttribute("bpm", 120.0))));
		editedPattern.store(juce::jlimit(0, SEQ_PATTERNS - 1, seqXml.getIntAttribute("edited", 0)));
		liveMode.store(seqXml.getIntAttribute("liveMode", 0) != 0);
		livePendingPattern.store(-1);
		for (int p = 0; p < SEQ_PATTERNS; ++p)
			resetPattern(p);

		for (auto *trackXml : seqXml.getChildWithTagNameIterator("TRACK"))
		{
			const int t = trackXml->getIntAttribute("index", -1);
			if (!isTrack(t))
				continue;
			tracks[t].mute.store(trackXml->getIntAttribute("mute", 0) != 0);
			tracks[t].solo.store(trackXml->getIntAttribute("solo", 0) != 0);
		}
		// A session from before the patterns kept its steps in the tracks themselves: they become pattern A1.
		readTracksXml(seqXml, 0);
		for (auto *patternXml : seqXml.getChildWithTagNameIterator("PATTERN"))
		{
			const int p = patternXml->getIntAttribute("index", -1);
			if (!isPattern(p))
				continue;
			readTracksXml(*patternXml, p);
			if (const auto *soundXml = patternXml->getChildByName("SOUND"))
				sounds.set(p, readSoundXml(*soundXml));
		}
	}

	void SequencerData::readTracksXml(const juce::XmlElement &parent, int pattern)
	{
		for (auto *trackXml : parent.getChildWithTagNameIterator("TRACK"))
		{
			const int t = trackXml->getIntAttribute("index", -1);
			if (!isTrack(t))
				continue;
			for (auto *stepXml : trackXml->getChildWithTagNameIterator("STEP"))
			{
				const int s = stepXml->getIntAttribute("index", -1);
				if (s < 0 || s >= SEQ_STEPS)
					continue;
				auto &step = steps(pattern, t)[static_cast<size_t>(s)];
				step.gate.store(stepXml->getIntAttribute("gate", 0) != 0);
				step.slide.store(stepXml->getIntAttribute("slide", 0) != 0); // older projects: no slide
				step.velocity.store(static_cast<float>(stepXml->getDoubleAttribute("vel", SEQ_DEFAULT_VELOCITY)));
				step.note.store(stepXml->getIntAttribute("note", SEQ_DEFAULT_NOTES[t]));
				const float zone = static_cast<float>(stepXml->getDoubleAttribute("zone", SEQ_ARTICULATION_INHERIT));
				const float hard = static_cast<float>(stepXml->getDoubleAttribute("hard", SEQ_ARTICULATION_INHERIT));
				step.strikeZone.store(zone < 0.0f ? SEQ_ARTICULATION_INHERIT : juce::jlimit(0.0f, 1.0f, zone));
				step.hardness.store(hard < 0.0f ? SEQ_ARTICULATION_INHERIT : juce::jlimit(0.0f, 1.0f, hard));
			}
		}
	}

	void SequencerData::cycleStep(int trackIdx, int stepIdx)
	{
		if (!isTrack(trackIdx) || stepIdx < 0 || stepIdx >= SEQ_STEPS)
			return;

		auto &s = steps(trackIdx)[static_cast<size_t>(stepIdx)];
		const bool gate = s.gate.load(), slide = s.slide.load();
		s.slide.store(gate && !slide);
		s.gate.store(!(gate && slide));
	}

	bool SequencerData::transposeTrack(int trackIdx, int semitones)
	{
		if (!isTrack(trackIdx))
			return false;

		auto &track = steps(trackIdx);
		for (const auto &s : track)
		{
			const int shifted = s.note.load() + semitones;
			if (shifted < SEQ_NOTE_MIN || shifted > SEQ_NOTE_MAX)
				return false;
		}
		for (auto &s : track)
			s.note.store(s.note.load() + semitones);
		return true;
	}

	void SequencerData::randomizeTrack(int trackIdx)
	{
		if (!isTrack(trackIdx))
			return;

		std::random_device rd;
		std::mt19937 gen(rd());
		std::uniform_int_distribution<> gateDist(0, 100);
		std::uniform_real_distribution<float> velDist(0.4f, 1.0f);
		std::bernoulli_distribution slideDist(SEQ_RANDOM_SLIDE_CHANCE);

		static const int scaleIntervals[] = {0, 3, 5, 7, 10, 12, 15, 17, 19, 24};
		std::uniform_int_distribution<> scaleDist(0, 9);
		int baseNote = (trackIdx == 0) ? 48 : ((trackIdx == 1) ? 60 : ((trackIdx == 2) ? 67 : 55));

		for (auto &s : steps(trackIdx))
		{
			s.gate.store(gateDist(gen) < 45);
			s.slide.store(s.gate.load() && slideDist(gen));
			s.velocity.store(velDist(gen));
			s.note.store(baseNote + scaleIntervals[scaleDist(gen)]);
			s.strikeZone.store(SEQ_ARTICULATION_INHERIT);
			s.hardness.store(SEQ_ARTICULATION_INHERIT);
		}
	}

	void SequencerData::clearTrack(int trackIdx)
	{
		if (!isTrack(trackIdx))
			return;

		// The eraser silences the steps and keeps their melody.
		for (auto &s : steps(trackIdx))
		{
			s.gate.store(false);
			s.slide.store(false);
			s.velocity.store(SEQ_DEFAULT_VELOCITY);
			s.strikeZone.store(SEQ_ARTICULATION_INHERIT);
			s.hardness.store(SEQ_ARTICULATION_INHERIT);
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
