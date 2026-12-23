// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/SequencerData.h"
#include <algorithm>
#include <random>
#include "core/CoreConstants.hpp"
#include "core/InstrumentNames.h"
#include "core/KnobRests.h"
#include "core/ParameterRegistry.h"
#include "core/PlaceConstants.hpp"
#include "core/PresetState.h"
#include "core/SavedParameters.h"
#include "core/StepCurves.h"
#include "models/LfoTarget.hpp"

namespace instrument
{
	namespace
	{
		bool isPattern(int pattern) { return pattern >= 0 && pattern < SEQ_PATTERNS; }
		bool isTrack(int trackIdx) { return trackIdx >= 0 && trackIdx < SEQ_TRACKS; }
	}

	SequencerData::SequencerData()
	{
		for (auto &position : phrasePositions)
			position.store(-1.0);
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

	void SequencerData::setVelocity(StepState &step, float velocity)
	{
		if (step.hardness.load() < 0.0f)
			step.hardness.store(static_cast<float>(std::pow(juce::jlimit(0.0f, 1.0f, step.velocity.load()), MIDI_VELOCITY_HARDNESS_CURVE)));
		step.velocity.store(juce::jlimit(0.05f, 1.0f, velocity));
	}

	StepTouch SequencerData::touch(int pattern, int trackIdx, int stepIdx) const
	{
		const auto &step = steps(pattern, trackIdx)[static_cast<size_t>(stepIdx)];
		const auto &targets = patterns[static_cast<size_t>(pattern)].curveTargets[static_cast<size_t>(trackIdx)];
		StepTouch touch;
		touch.strikeZone = step.strikeZone.load();
		touch.hardness = step.hardness.load();
		for (size_t c = 0; c < SEQ_CURVES; ++c)
			touch.knobs[c] = {targets[c].load(), step.curves[c].load()};
		return touch;
	}

	void SequencerData::straightenCurves(StepState &step)
	{
		for (auto &curve : step.curves)
			curve.store(SEQ_CURVE_DEFAULT);
	}

	void SequencerData::resetStep(StepState &step, int trackIdx)
	{
		step.gate.store(false);
		step.slide.store(false);
		step.hold.store(false);
		step.velocity.store(SEQ_DEFAULT_VELOCITY);
		step.note.store(SEQ_DEFAULT_NOTES[trackIdx]);
		step.strikeZone.store(SEQ_ARTICULATION_INHERIT);
		step.hardness.store(SEQ_ARTICULATION_INHERIT);
		straightenCurves(step);
	}

	bool SequencerData::isUntouched(const StepState &step, int trackIdx)
	{
		return !step.gate.load() && !step.slide.load() && !step.hold.load() && step.velocity.load() == SEQ_DEFAULT_VELOCITY &&
			   step.note.load() == SEQ_DEFAULT_NOTES[trackIdx] &&
			   step.strikeZone.load() == SEQ_ARTICULATION_INHERIT &&
			   step.hardness.load() == SEQ_ARTICULATION_INHERIT &&
			   std::all_of(step.curves.begin(), step.curves.end(), [](const auto &curve) { return curve.load() == SEQ_CURVE_DEFAULT; });
	}

	void SequencerData::selectPattern(int pattern)
	{
		if (!isPattern(pattern) || pattern == editedPattern.load())
			return;
		const int current = editedPattern.load();
		auto previous = patterns[current].timing.load();
		if (previous.tempo <= 0.f)
		{
			auto initialized = previous;
			initialized.tempo = bpm.load();
			if (patterns[current].timing.compare_exchange_strong(previous, initialized))
				previous = initialized;
		}
		previous.edited = false;
		auto target = patterns[pattern].timing.load();
		if (!target.edited && target.tempo <= 0.f)
			patterns[pattern].timing.compare_exchange_strong(target, previous);
		editedPattern.store(pattern);
	}

	void SequencerData::setTiming(PatternTiming value)
	{
		value.edited = true;
		patterns[editedPattern.load()].timing.store(value);
	}

	void SequencerData::resetPattern(int pattern)
	{
		if (!isPattern(pattern))
			return;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			for (auto &s : steps(pattern, t))
				resetStep(s, t);
			for (size_t c = 0; c < SEQ_CURVES; ++c)
				curveTargets(pattern, t)[c].store(StepCurves::DEFAULTS[c]);
		}
		sounds.clear(pattern);
		phrases.clear(pattern);
		patterns[pattern].timing.store({});
		for (auto &bars : patterns[pattern].bars)
			bars.store(1);
	}

	bool SequencerData::isEdited(int pattern) const
	{
		if (!isPattern(pattern))
			return false;
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (isTrackEdited(pattern, t))
				return true;
		return patterns[pattern].timing.load().edited;
	}

	bool SequencerData::isTrackEdited(int pattern, int trackIdx) const
	{
		const auto &where = patterns[static_cast<size_t>(pattern)];
		const auto t = static_cast<size_t>(trackIdx);
		if (where.bars[t].load() != 1 || phrases.get(pattern, trackIdx))
			return true;
		for (size_t c = 0; c < SEQ_CURVES; ++c)
			if (where.curveTargets[t][c].load() != StepCurves::DEFAULTS[c])
				return true;
		const auto &row = steps(pattern, trackIdx);
		return !std::all_of(row.begin(), row.end(), [trackIdx](const auto &step) { return isUntouched(step, trackIdx); });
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
		if (metronome.load())
			seqXml->setAttribute("metronome", 1);

		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			if (t >= place::SEATED && !tracks[t].mute.load() && !tracks[t].solo.load())
				continue; // nobody sits there yet
			auto *trackXml = seqXml->createNewChildElement("TRACK");
			trackXml->setAttribute("index", t);
			trackXml->setAttribute("mute", tracks[t].mute.load() ? 1 : 0);
			trackXml->setAttribute("running", tracks[t].requested.load());
			trackXml->setAttribute("solo", tracks[t].solo.load() ? 1 : 0);
		}
		for (int p = 0; p < SEQ_PATTERNS; ++p)
		{
			if (isEdited(p) || sounds.has(p) || (p == editedPattern.load() && patterns[p].timing.load().tempo > 0.f))
				writePatternXml(*seqXml, p);
		}
		return seqXml;
	}

	void SequencerData::writePatternXml(juce::XmlElement &parent, int pattern) const
	{
		auto *patternXml = parent.createNewChildElement("PATTERN");
		patternXml->setAttribute("index", pattern);
		const auto value = timing(pattern);
		patternXml->setAttribute("meter", static_cast<int>(value.meter));
		patternXml->setAttribute("triplets", value.triplets);
		patternXml->setAttribute("tempo", static_cast<double>(value.tempo));
		patternXml->setAttribute("timingEdited", value.edited);
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			if (t >= place::SEATED && !isTrackEdited(pattern, t))
				continue;
			auto *trackXml = patternXml->createNewChildElement("TRACK");
			trackXml->setAttribute("index", t);
			trackXml->setAttribute("bars", patterns[pattern].bars[static_cast<size_t>(t)].load());
			for (int c = 0; c < SEQ_CURVES; ++c)
			{
				const auto knob = StepCurves::suffix(patterns[static_cast<size_t>(pattern)].curveTargets[static_cast<size_t>(t)][static_cast<size_t>(c)].load());
				trackXml->setAttribute("curve" + juce::String(c + 1), knob.empty() ? juce::String("none") : juce::String(knob));
			}
			for (int s = 0; s < SEQ_CAPACITY; ++s)
			{
				const auto &step = steps(pattern, t)[static_cast<size_t>(s)];
				if (isUntouched(step, t))
					continue;
				auto *stepXml = trackXml->createNewChildElement("STEP");
				stepXml->setAttribute("index", s);
				stepXml->setAttribute("gate", step.gate.load() ? 1 : 0);
				stepXml->setAttribute("hold", step.hold.load());
				stepXml->setAttribute("slide", step.slide.load() ? 1 : 0);
				stepXml->setAttribute("vel", static_cast<double>(step.velocity.load()));
				stepXml->setAttribute("note", step.note.load());
				if (step.strikeZone.load() > SEQ_ARTICULATION_INHERIT)
					stepXml->setAttribute("zone", static_cast<double>(step.strikeZone.load()));
				if (step.hardness.load() >= 0.0f)
					stepXml->setAttribute("hard", static_cast<double>(step.hardness.load()));
				for (int c = 0; c < SEQ_CURVES; ++c)
					if (const float share = step.curves[static_cast<size_t>(c)].load(); share != SEQ_CURVE_DEFAULT)
						stepXml->setAttribute("c" + juce::String(c + 1), static_cast<double>(share));
			}
			if (const auto phrase = phrases.get(pattern, t))
				writePhraseXml(*trackXml, *phrase);
		}
		if (const auto sound = sounds.get(pattern))
			writeSoundXml(*patternXml, *sound);
	}

	static constexpr const char *ASIDES[] = {"NOTES_ASIDE", "LINE_ASIDE"}; // Phrase::asides

	static void writeNotes(juce::XmlElement &xml, const Phrase::Notes &notes)
	{
		for (const auto &n : notes)
		{
			auto *noteXml = xml.createNewChildElement("NOTE");
			noteXml->setAttribute("at", n.start);
			noteXml->setAttribute("length", n.length);
			noteXml->setAttribute("note", n.note);
			noteXml->setAttribute("vel", static_cast<double>(n.velocity));
			if (n.drift != 0.0 || n.held != 0.0)
			{
				noteXml->setAttribute("drift", n.drift);
				noteXml->setAttribute("held", n.held);
			}
			if (n.placed)
				noteXml->setAttribute("placed", true);
			if (n.tied)
				noteXml->setAttribute("tied", true);
		}
	}

	static Phrase::Notes readNotes(const juce::XmlElement &xml)
	{
		Phrase::Notes notes;
		for (auto *n : xml.getChildWithTagNameIterator("NOTE"))
			notes.push_back({n->getDoubleAttribute("at"), n->getDoubleAttribute("length"), n->getIntAttribute("note", 60),
				juce::jlimit(0.0f, 1.0f, static_cast<float>(n->getDoubleAttribute("vel", SEQ_DEFAULT_VELOCITY))),
				n->getDoubleAttribute("drift"), n->getDoubleAttribute("held"), n->getBoolAttribute("placed"), n->getBoolAttribute("tied")});
		return notes;
	}

	static juce::String pointsText(const Phrase::Curve &curve)
	{
		juce::StringArray points;
		for (const auto &p : curve)
			points.add(juce::String(p.time, 6) + " " + juce::String(p.value, 5) + (p.bend != 0.0f ? " " + juce::String(p.bend, 3) : juce::String()));
		return points.joinIntoString(";");
	}

	static Phrase::Curve readPoints(const juce::String &text)
	{
		Phrase::Curve curve;
		for (const auto &point : juce::StringArray::fromTokens(text, ";", ""))
		{
			const auto values = juce::StringArray::fromTokens(point.trim(), " ", "");
			if (values.size() >= 2)
				curve.push_back({values[0].getDoubleValue(), values[1].getFloatValue(), values[2].getFloatValue()});
		}
		return curve;
	}

	static juce::String laneId(int lane) { return lane == NOTE_LANE ? juce::String("notes") : juce::String(ParameterRegistry::lfoTargetSuffix(lane)); }

	// Curves are named after their knob: the order of the LFO targets may change, the ids never do.
	void SequencerData::writePhraseXml(juce::XmlElement &parent, const Phrase &phrase)
	{
		auto *xml = parent.createNewChildElement("PHRASE");
		xml->setAttribute("on", phrase.enabled);
		xml->setAttribute("moves", phrase.automates);
		if (phrase.drone)
			xml->setAttribute("drone", true);
		if (phrase.chords)
			xml->setAttribute("chords", true);
		xml->setAttribute("length", phrase.length);
		xml->setAttribute("loop", phrase.loop);
		xml->setAttribute("from", phrase.loopStart);
		xml->setAttribute("to", phrase.loopEnd);
		juce::StringArray locked;
		for (int lane = NOTE_LANE; lane < LfoRateBase; ++lane)
			if (phrase.locked[static_cast<size_t>(lane)])
				locked.add(laneId(lane));
		if (!locked.isEmpty())
			xml->setAttribute("locked", locked.joinIntoString(" "));
		if (phrase.quantize != Quantize{})
		{
			auto *grid = xml->createNewChildElement("QUANTIZE");
			grid->setAttribute("grid", phrase.quantize.grid);
			grid->setAttribute("triplets", phrase.quantize.triplets);
			grid->setAttribute("strength", static_cast<double>(phrase.quantize.strength));
			grid->setAttribute("swing", static_cast<double>(phrase.quantize.swing));
			grid->setAttribute("ends", phrase.quantize.ends);
		}
		writeNotes(*xml, phrase.notes);
		for (int target = LfoNone + 1; target < LfoRateBase; ++target)
		{
			if (phrase.curve(target).empty())
				continue;
			auto *curveXml = xml->createNewChildElement("CURVE");
			curveXml->setAttribute("knob", juce::String(ParameterRegistry::lfoTargetSuffix(target)));
			curveXml->addTextElement(pointsText(phrase.curve(target)));
		}
		for (std::size_t i = 0; i < phrase.asides.size(); ++i)
			if (const auto &aside = phrase.asides[i]; !aside.empty())
			{
				auto *asideXml = xml->createNewChildElement(ASIDES[i]);
				if (aside.chords)
					asideXml->setAttribute("chords", true);
				writeNotes(*asideXml, aside.notes);
				if (!aside.steps.empty())
					writeNotes(*asideXml->createNewChildElement("STEPS"), aside.steps);
				if (!aside.pitch.empty())
					asideXml->createNewChildElement("PITCH")->addTextElement(pointsText(aside.pitch));
			}
	}

	Phrase SequencerData::readPhraseXml(const juce::XmlElement &xml)
	{
		Phrase phrase;
		phrase.enabled = xml.getBoolAttribute("on");
		phrase.automates = xml.getBoolAttribute("moves");
		phrase.drone = xml.getBoolAttribute("drone");
		phrase.chords = xml.getBoolAttribute("chords"); // before chords, every overlap was a slide
		phrase.length = xml.getDoubleAttribute("length", PHRASE_DEFAULT_QUARTERS);
		phrase.loop = xml.getBoolAttribute("loop", true);
		phrase.loopStart = xml.getDoubleAttribute("from", 0.0);
		phrase.loopEnd = xml.getDoubleAttribute("to", phrase.length);
		const auto locked = juce::StringArray::fromTokens(xml.getStringAttribute("locked"), " ", "");
		for (int lane = NOTE_LANE; lane < LfoRateBase; ++lane)
			phrase.locked[static_cast<size_t>(lane)] = locked.contains(laneId(lane));
		if (const auto *grid = xml.getChildByName("QUANTIZE"))
		{
			phrase.quantize.grid = juce::jlimit(0.0, PHRASE_WIDEST_GRID, grid->getDoubleAttribute("grid"));
			phrase.quantize.triplets = grid->getBoolAttribute("triplets");
			phrase.quantize.strength = juce::jlimit(0.0f, 1.0f, static_cast<float>(grid->getDoubleAttribute("strength", 1.0)));
			phrase.quantize.swing = juce::jlimit(Quantize::STRAIGHT, Quantize::LONGEST_SWING, static_cast<float>(grid->getDoubleAttribute("swing", Quantize::STRAIGHT)));
			phrase.quantize.ends = grid->getBoolAttribute("ends");
		}
		phrase.notes = readNotes(xml);
		for (auto *curveXml : xml.getChildWithTagNameIterator("CURVE"))
			for (int target = LfoNone + 1; target < LfoRateBase; ++target)
			{
				if (curveXml->getStringAttribute("knob") == juce::String(ParameterRegistry::lfoTargetSuffix(target)))
					phrase.curve(target) = readPoints(curveXml->getAllSubText());
			}
		for (std::size_t i = 0; i < phrase.asides.size(); ++i)
			if (const auto *asideXml = xml.getChildByName(ASIDES[i]))
			{
				auto &aside = phrase.asides[i];
				aside.chords = asideXml->getBoolAttribute("chords");
				aside.notes = readNotes(*asideXml);
				if (const auto *steps = asideXml->getChildByName("STEPS"))
					aside.steps = readNotes(*steps);
				if (const auto *pitch = asideXml->getChildByName("PITCH"))
					aside.pitch = readPoints(pitch->getAllSubText());
			}
		return phrase;
	}

	void SequencerData::writeSoundXml(juce::XmlElement &parent, const PatternSound &sound)
	{
		const auto &defs = ParameterRegistry::definitions();
		auto *soundXml = parent.createNewChildElement("SOUND");
		soundXml->setAttribute(PRESET_NAME_ATTRIBUTE, sound.preset);
		soundXml->setAttribute(PRESET_DIRTY_ATTRIBUTE, sound.dirty);
		InstrumentNames::write(*soundXml, sound.names);
		for (size_t i = 0; i < defs.size(); ++i)
		{
			auto *param = soundXml->createNewChildElement(APVTS_PARAM_TAG);
			param->setAttribute(APVTS_PARAM_ID, juce::String(defs[i].id));
			param->setAttribute(APVTS_PARAM_VALUE, static_cast<double>(sound.values[i]));
		}
		KnobRests::write(*soundXml, sound.rests);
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
		sound.names = InstrumentNames::take(current);
		sound.rests = KnobRests::take(current);
		const SavedParameters parameters(current);
		for (const auto &def : defs)
			sound.values.push_back(static_cast<float>(parameters.value(def.id, def.defaultValue)));
		return sound;
	}

	void SequencerData::fromXml(const juce::XmlElement &seqXml)
	{
		bpm.store(juce::jlimit(SEQ_MIN_BPM, SEQ_MAX_BPM, static_cast<float>(seqXml.getDoubleAttribute("bpm", 120.0))));
		editedPattern.store(juce::jlimit(0, SEQ_PATTERNS - 1, seqXml.getIntAttribute("edited", 0)));
		liveMode.store(seqXml.getIntAttribute("liveMode", 0) != 0);
		metronome.store(seqXml.getIntAttribute("metronome", 0) != 0);
		livePendingPattern.store(-1);
		for (auto &track : tracks)
		{
			track.running = track.requested = true;
			track.mute = track.solo = false;
		}
		for (int p = 0; p < SEQ_PATTERNS; ++p)
			resetPattern(p);

		for (auto *trackXml : seqXml.getChildWithTagNameIterator("TRACK"))
		{
			const int t = trackXml->getIntAttribute("index", -1);
			if (!isTrack(t))
				continue;
			tracks[t].mute.store(trackXml->getIntAttribute("mute", 0) != 0);
			tracks[t].running = tracks[t].requested = trackXml->getBoolAttribute("running", true);
			tracks[t].solo.store(trackXml->getIntAttribute("solo", 0) != 0);
		}
		// A session from before the patterns kept its steps in the tracks themselves: they become pattern A1.
		readTracksXml(seqXml, 0);
		for (auto *patternXml : seqXml.getChildWithTagNameIterator("PATTERN"))
		{
			const int p = patternXml->getIntAttribute("index", -1);
			if (!isPattern(p))
				continue;
			const int saved = patternXml->getIntAttribute("meter");
			const auto tempo = static_cast<float>(patternXml->getDoubleAttribute("tempo", bpm.load()));
			patterns[p].timing.store({juce::jlimit(SEQ_MIN_BPM, SEQ_MAX_BPM, std::isfinite(tempo) && tempo > 0.0f ? tempo : bpm.load()),
				static_cast<std::int16_t>(SequencerGrid::valid(saved) ? saved : 0),
				patternXml->getBoolAttribute("triplets"), patternXml->getBoolAttribute("timingEdited")});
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
			patterns[pattern].bars[static_cast<size_t>(t)].store(juce::jlimit(1, SEQ_MAX_BARS, trackXml->getIntAttribute("bars", 1)));
			for (int c = 0; c < SEQ_CURVES; ++c)
				curveTargets(pattern, t)[static_cast<size_t>(c)].store(StepCurves::fromSuffix(trackXml->getStringAttribute("curve" + juce::String(c + 1)).toStdString()));
			if (const auto *phraseXml = trackXml->getChildByName("PHRASE"))
				phrases.set(pattern, t, readPhraseXml(*phraseXml));
			for (auto *stepXml : trackXml->getChildWithTagNameIterator("STEP"))
			{
				const int s = stepXml->getIntAttribute("index", -1);
				if (s < 0 || s >= SEQ_CAPACITY)
					continue;
				auto &step = steps(pattern, t)[static_cast<size_t>(s)];
				step.gate.store(stepXml->getIntAttribute("gate", 0) != 0);
				step.hold.store(stepXml->getBoolAttribute("hold"));
				step.slide.store(stepXml->getIntAttribute("slide", 0) != 0); // older projects: no slide
				step.velocity.store(static_cast<float>(stepXml->getDoubleAttribute("vel", SEQ_DEFAULT_VELOCITY)));
				step.note.store(stepXml->getIntAttribute("note", SEQ_DEFAULT_NOTES[t]));
				const float zone = static_cast<float>(stepXml->getDoubleAttribute("zone", SEQ_ARTICULATION_INHERIT));
				const float hard = static_cast<float>(stepXml->getDoubleAttribute("hard", SEQ_ARTICULATION_INHERIT));
				step.strikeZone.store(zone <= SEQ_ARTICULATION_INHERIT ? SEQ_ARTICULATION_INHERIT : juce::jlimit(-SEQ_ZONE_BEYOND, 1.0f + SEQ_ZONE_BEYOND, zone));
				step.hardness.store(hard < 0.0f ? SEQ_ARTICULATION_INHERIT : juce::jlimit(0.0f, 1.0f, hard));
				for (int c = 0; c < SEQ_CURVES; ++c)
					step.curves[static_cast<size_t>(c)].store(juce::jlimit(0.0f, 1.0f,
						static_cast<float>(stepXml->getDoubleAttribute("c" + juce::String(c + 1), SEQ_CURVE_DEFAULT))));
			}
			// An older project says nothing of a curve without a knob: one that was drawn stays without.
			for (size_t c = 0; c < SEQ_CURVES; ++c)
				if (!trackXml->hasAttribute("curve" + juce::String(static_cast<int>(c) + 1)))
				{
					const auto &all = steps(pattern, t);
					const bool flat = std::all_of(all.begin(), all.end(), [c](const auto &s) { return s.curves[c].load() == SEQ_CURVE_DEFAULT; });
					curveTargets(pattern, t)[c].store(flat ? StepCurves::DEFAULTS[c] : LfoNone);
				}
		}
	}

	void SequencerData::silence(StepState &step)
	{
		step.hold.store(false);
		step.slide.store(false);
		step.gate.store(false);
	}

	void SequencerData::setSlide(StepState &step, bool slides)
	{
		step.hold.store(false);
		step.slide.store(slides);
	}

	bool SequencerData::transposeTrack(int trackIdx, int semitones)
	{
		if (!isTrack(trackIdx))
			return false;

		auto &track = steps(trackIdx);
		const int count = trackGrid(trackIdx).count();
		for (int i = 0; i < count; ++i)
		{
			const auto &s = track[i];
			const int shifted = s.note.load() + semitones;
			if (shifted < SEQ_NOTE_MIN || shifted > SEQ_NOTE_MAX)
				return false;
		}
		for (int i = 0; i < count; ++i)
			track[i].note.store(track[i].note.load() + semitones);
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

		for (int i = 0, count = trackGrid(trackIdx).count(); i < count; ++i)
		{
			auto &s = steps(trackIdx)[i];
			s.hold.store(false);
			s.gate.store(gateDist(gen) < 45);
			s.slide.store(s.gate.load() && slideDist(gen));
			s.velocity.store(velDist(gen));
			s.note.store(baseNote + scaleIntervals[scaleDist(gen)]);
			straightenCurves(s);
			s.strikeZone.store(SEQ_ARTICULATION_INHERIT);
			s.hardness.store(SEQ_ARTICULATION_INHERIT);
		}
	}

	void SequencerData::clearTrack(int trackIdx)
	{
		if (!isTrack(trackIdx))
			return;

		// The eraser silences the steps and keeps their melody.
		for (int i = 0, count = trackGrid(trackIdx).count(); i < count; ++i)
		{
			auto &s = steps(trackIdx)[i];
			s.hold.store(false);
			s.gate.store(false);
			s.slide.store(false);
			straightenCurves(s);
			s.velocity.store(SEQ_DEFAULT_VELOCITY);
			s.strikeZone.store(SEQ_ARTICULATION_INHERIT);
			s.hardness.store(SEQ_ARTICULATION_INHERIT);
		}
	}

	// Those that are shown: a track nobody sees never fills up behind the composer's back.
	void SequencerData::randomizeAll()
	{
		for (int t = 0; t < place::SEATED; ++t)
			randomizeTrack(t);
	}

	void SequencerData::clearAll()
	{
		for (int t = 0; t < place::SEATED; ++t)
			clearTrack(t);
	}
}
