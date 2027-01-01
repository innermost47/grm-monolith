// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/sequencer/SequencerData.h"
#include <algorithm>
#include "core/engine/CoreConstants.hpp"
#include "core/feel/AttackField.h"
#include "core/modules/InstrumentKnobs.h"
#include "core/modules/InstrumentNames.h"
#include "core/gestures/KnobRests.h"
#include "core/gestures/PhraseLane.h"
#include "core/tuning/MusicalScales.h"
#include "core/modules/ParameterRegistry.h"
#include "core/sequencer/PatternInstruments.h"
#include "core/modules/PlaceConstants.hpp"
#include "core/player/speech/SyllableSigns.h"
#include "core/projects/PresetState.h"
#include "core/rolls/RollSwitch.h"
#include "core/rolls/tongue/TongueStore.h"
#include "core/scenes/SavedParameters.h"
#include "core/gestures/StepCurves.h"
#include "models/gestures/LfoTarget.hpp"

namespace instrument
{
	namespace
	{
		bool isScene(int scene) { return scene >= 0 && scene < SEQ_SCENES; }
		bool isTrack(int trackIdx) { return trackIdx >= 0 && trackIdx < SEQ_TRACKS; }
	}

	SequencerData::~SequencerData() = default;

	SequencerData::SequencerData()
		: field(std::make_unique<AttackField>(&keyRoot, &keyScale)), feel(*field)
	{
		keyScale.store(MusicalScales::usual());
		for (auto &position : phrasePositions)
			position.store(-1.0);
		for (auto *each : {&heard, &places})
			for (auto &one : *each)
				one.store(-1);
		for (int p = 0; p < SEQ_SCENES; ++p)
			resetScene(p);
	}

	void SequencerData::setKey(int root, int scale)
	{
		if (root < 0 || root >= OCTAVE_SEMITONES || scale < 0 || scale >= static_cast<int>(MusicalScales::all().size()))
			return;
		if (root == keyRoot.load() && scale == keyScale.load())
			return;
		keyRoot.store(root);
		keyScale.store(scale);
		phrases.retune();
	}

	SequencerData::ScenePatterns SequencerData::chosenIn(int scene) const
	{
		ScenePatterns all;
		for (int t = 0; t < SEQ_TRACKS; ++t)
			all[static_cast<size_t>(t)] = chosen(scene, t);
		return all;
	}

	Lineup SequencerData::lineupIn(int scene) const
	{
		auto patterns = chosenIn(scene);
		for (auto &id : patterns)
			if (const auto plays = runningPattern(id.track); plays.scene == scene)
				id = plays;
		return sounds.lineup(patterns);
	}

	void SequencerData::choose(PatternId id)
	{
		if (id.valid())
			scenes[id.scene].chosen[static_cast<size_t>(id.track)].store(id.pattern);
	}

	void SequencerData::show(PatternId id)
	{
		if (!launches(id))
			choose(id);
	}

	PatternId SequencerData::shown(int track) const
	{
		if (const auto id = PatternId::at((*held)[static_cast<size_t>(track)].pattern.load()); id.valid())
			return id;
		const auto wanted = chosen(editedScene.load(), track), plays = runningPattern(track);
		return liveMode.load() && plays.scene == wanted.scene ? plays : wanted; // at rest nothing is heard, and no scene is that one
	}

	bool SequencerData::isHeard() const
	{
		return std::any_of(heard.begin(), heard.end(), [](const auto &one) { return one.load() >= 0; });
	}

	bool SequencerData::together(PatternId id) const
	{
		return isHeard() ? hears(id) : id.valid() && tracks[static_cast<size_t>(id.track)].requested.load() && id == chosen(editedScene.load(), id.track);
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

	void SequencerData::setVelocity(StepState &step, float velocity)
	{
		if (step.hardness.load() < 0.0f)
			step.hardness.store(static_cast<float>(std::pow(juce::jlimit(0.0f, 1.0f, step.velocity.load()), MIDI_VELOCITY_HARDNESS_CURVE)));
		step.velocity.store(juce::jlimit(0.05f, 1.0f, velocity));
	}

	StepTouch SequencerData::touch(PatternId id, int stepIdx) const
	{
		const auto &pattern = patterns.read(id);
		const auto &step = pattern.steps[static_cast<size_t>(stepIdx)];
		const auto &targets = pattern.curveTargets;
		StepTouch touch;
		touch.strikeZone = step.strikeZone.load();
		touch.hardness = step.hardness.load();
		for (size_t c = 0; c < SEQ_CURVES; ++c)
			touch.knobs[c] = {targets[c].load(), step.curves[c].load()};
		return touch;
	}

	void SequencerData::selectScene(int scene)
	{
		if (!isScene(scene) || scene == editedScene.load())
			return;
		const int current = editedScene.load();
		auto previous = scenes[current].timing.load();
		if (previous.tempo <= 0.f)
		{
			auto initialized = previous;
			initialized.tempo = bpm.load();
			if (scenes[current].timing.compare_exchange_strong(previous, initialized))
				previous = initialized;
		}
		previous.edited = false;
		auto target = scenes[scene].timing.load();
		if (!target.edited && target.tempo <= 0.f)
			scenes[scene].timing.compare_exchange_strong(target, previous);
		editedScene.store(scene);
	}

	void SequencerData::setTiming(SceneTiming value)
	{
		value.edited = true;
		scenes[editedScene.load()].timing.store(value);
	}

	void SequencerData::resetScene(int scene)
	{
		if (!isScene(scene))
			return;
		for (int t = 0; t < SEQ_TRACKS; ++t)
			for (int p = 0; p < SEQ_PATTERNS; ++p)
				resetPattern({scene, t, p});
		for (auto &one : scenes[scene].chosen)
			one.store(0);
		sounds.clear(scene);
		scenes[scene].timing.store({});
	}

	void SequencerData::resetPattern(PatternId id)
	{
		patterns.reset(id);
		drawOf(id) = DrawRules{};
		phrases.restore(id, nullptr);
	}

	RollKind SequencerData::rollOf(PatternId id) const { return RollSwitch::of(phrases.get(id).get()); }

	bool SequencerData::hasSettings(PatternId id) const
	{
		const auto &pattern = patterns.read(id);
		static const DrawRules defaults;
		return pattern.configured.load() || !(drawOf(id) == (pattern.lentBars.load() ? pattern.lentDraw : defaults));
	}

	void SequencerData::inherit(PatternId id, PatternId from)
	{
		if (!from.valid() || !id.valid() || id == from || isEdited(id) || hasSettings(id))
			return;
		// A new scene has its own grids. Only the kind of editor follows across scenes.
		if (from.scene != id.scene)
		{
			if (const auto kind = rollOf(from); choseRoll(from) && (kind != rollOf(id) || !choseRoll(id)))
				lendRoll(id, kind);
			return;
		}
		// Choosing a sound or turning a module knob also fixes the borrowed grid.
		if (id.pattern > 0 && id.track < NUM_MODULES)
			if (auto sound = sounds.get(id.scene); sound && sound->instruments[static_cast<size_t>(id.track)].isSettled(id.pattern))
				return;
		const auto &source = patterns.read(from);
		auto &target = patterns.write(id);
		target.bars.store(source.bars.load());
		for (size_t c = 0; c < SEQ_CURVES; ++c)
			target.curveTargets[c].store(source.curveTargets[c].load());
		drawOf(id) = drawOf(from);
		target.borrow(drawOf(id));
		const auto kind = rollOf(from);
		if (kind == RollKind::Steps)
			return choseRoll(from) ? lendRoll(id, kind) : phrases.restore(id, nullptr);
		auto blank = RollSwitch::blank(kind, trackGrid(id));
		if (const auto phrase = phrases.get(from))
		{
			blank.length = phrase->length;
			blank.chords = phrase->chords;
			blank.detached = phrase->detached;
			blank.paintStep = phrase->paintStep;
			blank.loop = phrase->loop;
			blank.loopStart = phrase->loopStart;
			blank.loopEnd = phrase->loopEnd;
			blank.quantize = phrase->quantize;
			blank.locked = phrase->locked;
		}
		phrases.lend(id, std::move(blank));
	}

	void SequencerData::lendRoll(PatternId id, RollKind kind)
	{
		phrases.lend(id, kind == RollKind::Steps ? Phrase{} : RollSwitch::blank(kind, trackGrid(id)));
	}

	void SequencerData::clearPattern(PatternId id)
	{
		const auto kind = rollOf(id);
		const bool chose = choseRoll(id);
		resetPattern(id);
		if (chose)
			lendRoll(id, kind);
	}

	void SequencerData::clearScene(int scene)
	{
		if (!isScene(scene))
			return;
		std::array<std::optional<RollKind>, SEQ_TRACKS> kinds;
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (const auto id = chosen(scene, t); choseRoll(id))
				kinds[static_cast<size_t>(t)] = rollOf(id);
		resetScene(scene);
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (const auto kind = kinds[static_cast<size_t>(t)])
				lendRoll(chosen(scene, t), *kind);
	}

	bool SequencerData::isEdited(int scene) const
	{
		if (!isScene(scene))
			return false;
		for (int t = 0; t < SEQ_TRACKS; ++t)
			for (int p = 0; p < SEQ_PATTERNS; ++p)
				if (const PatternId id{scene, t, p}; isEdited(id) || hasSettings(id))
					return true;
		return scenes[scene].timing.load().edited;
	}

	bool SequencerData::isEdited(PatternId id) const { return !patterns.isUntouched(id) || phrases.holds(id); }

	// <SEQUENCER bpm edited> <TRACK index mute solo/>... <PATTERN index chosen> <TRACK index pattern> <STEP .../>... </TRACK>...
	// [<SOUND preset> <PARAM id value/>... </SOUND>] </PATTERN>... </SEQUENCER>. A scene was called a pattern, and still is
	// here: only those edited or holding a sound are written, with the first pattern of each track and those of its others that
	// are edited.
	std::unique_ptr<juce::XmlElement> SequencerData::toXml(bool workAlone) const
	{
		auto seqXml = std::make_unique<juce::XmlElement>("SEQUENCER");
		if (!workAlone)
		{
			seqXml->setAttribute("bpm", static_cast<double>(bpm.load()));
			seqXml->setAttribute("edited", editedScene.load());
			seqXml->setAttribute("liveMode", liveMode.load() ? 1 : 0);
			if (metronome.load())
				seqXml->setAttribute("metronome", 1);
		}
		if (keyRoot.load() != 0)
			seqXml->setAttribute("root", keyRoot.load());
		if (keyScale.load() != MusicalScales::usual())
			seqXml->setAttribute("scale", juce::String(MusicalScales::all()[static_cast<std::size_t>(keyScale.load())].name));

		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			if (t >= place::SEATED && !tracks[t].mute.load() && !tracks[t].solo.load())
				continue; // nobody sits there yet
			auto *trackXml = seqXml->createNewChildElement("TRACK");
			trackXml->setAttribute("index", t);
			trackXml->setAttribute("mute", tracks[t].mute.load() ? 1 : 0);
			trackXml->setAttribute("running", tracks[t].requested.load());
			trackXml->setAttribute("solo", tracks[t].solo.load() ? 1 : 0);
			if (!workAlone && tracks[t].armed.load())
				trackXml->setAttribute("armed", 1);
		}
		for (int p = 0; p < SEQ_SCENES; ++p)
		{
			const auto &chosen = scenes[p].chosen;
			if (isEdited(p) || (!workAlone && (sounds.has(p) || (p == editedScene.load() && scenes[p].timing.load().tempo > 0.f) ||
				std::any_of(chosen.begin(), chosen.end(), [](const auto &one) { return one.load() != 0; }))))
				writeSceneXml(*seqXml, p, workAlone);
		}
		return seqXml;
	}

	void SequencerData::writeSceneXml(juce::XmlElement &parent, int scene, bool workAlone) const
	{
		auto *sceneXml = parent.createNewChildElement("PATTERN");
		sceneXml->setAttribute("index", scene);
		const auto value = timing(scene);
		sceneXml->setAttribute("meter", static_cast<int>(value.meter));
		sceneXml->setAttribute("triplets", value.triplets);
		sceneXml->setAttribute("tempo", static_cast<double>(value.tempo));
		sceneXml->setAttribute("timingEdited", value.edited);
		juce::StringArray played;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			bool written = false;
			for (int p = 0; p < SEQ_PATTERNS; ++p)
			{
				const PatternId id{scene, t, p};
				const bool owns = isEdited(id) || hasSettings(id);
				written |= owns;
				if (owns || (!workAlone && (patterns.read(id).lentBars.load() || (p == 0 && t < place::SEATED) || phrases.isLent(id))))
					writeTrackXml(*sceneXml, id);
			}
			played.add(juce::String(workAlone && !written ? 0 : chosen(scene, t).pattern)); // among blank ones, it is only looked at
		}
		if (played.joinIntoString("").containsAnyOf("123456789"))
			sceneXml->setAttribute("chosen", played.joinIntoString(" "));
		if (const auto sound = workAlone ? std::nullopt : sounds.get(scene))
		{
			writeSoundXml(*sceneXml, *sound);
			writeInstrumentsXml(*sceneXml, *sound);
		}
	}

	void SequencerData::writeTrackXml(juce::XmlElement &parent, PatternId id) const
	{
		const int t = id.track;
		const auto &pattern = patterns.read(id);
		auto *trackXml = parent.createNewChildElement("TRACK");
		trackXml->setAttribute("index", t);
		if (id.pattern > 0)
			trackXml->setAttribute("pattern", id.pattern);
		trackXml->setAttribute("bars", pattern.bars.load());
		const auto &draw = drawOf(id);
		if (pattern.lentBars.load() && !isEdited(id) && !hasSettings(id))
			trackXml->setAttribute("borrowed", true);
		else if (hasSettings(id))
			trackXml->setAttribute("configured", true);
		if (draw.what.load() != DrawAll)
			trackXml->setAttribute("draws", draw.what.load());
		if (draw.track.load() != DrawRules::ALONE)
			trackXml->setAttribute("listens", draw.track.load());
		if (draw.beside.load() != DrawAnswers)
			trackXml->setAttribute("beside", draw.beside.load());
		if (!draw.joins.load())
			trackXml->setAttribute("joins", false);
		if (draw.follow.load())
			trackXml->setAttribute("follows", true);
		for (int c = 0; c < SEQ_CURVES; ++c)
		{
			const auto knob = StepCurves::suffix(pattern.curveTargets[static_cast<size_t>(c)].load());
			trackXml->setAttribute("curve" + juce::String(c + 1), knob.empty() ? juce::String("none") : juce::String(knob));
		}
		for (int s = 0; s < SEQ_CAPACITY; ++s)
		{
			const auto &step = pattern.steps[static_cast<size_t>(s)];
			if (TrackPattern::isUntouched(step, t))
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
		if (const auto phrase = phrases.get(id))
			writePhraseXml(*trackXml, *phrase);
	}

	static constexpr const char *ASIDES[] = {"NOTES_ASIDE", "LINE_ASIDE", "PAINT_ASIDE"}; // Phrase::asides

	static juce::String pointsText(const Phrase::Curve &curve);
	static Phrase::Curve readPoints(const juce::String &text);

	static void writeWord(juce::XmlElement &note, const SungWord &word)
	{
		if (word == SungWord{})
			return;
		note.setAttribute("sings", juce::String(juce::CharPointer_UTF8(word.text.c_str())));
		if (!word.sounds.silent())
			note.setAttribute("sounds", SyllableSigns::write(word.sounds));
		for (const auto &[id, on] : {std::pair{"joins", word.joins}, {"holds", word.holds}, {"chosen", word.chosen}, {"parted", word.parted}})
			if (on)
				note.setAttribute(id, true);
		if (word.stress > 0.0f)
			note.setAttribute("stress", word.stress);
		if (word.line > 0)
			note.setAttribute("line", word.line);
	}

	static void writeNotes(juce::XmlElement &xml, const Phrase::Notes &notes)
	{
		for (const auto &n : notes)
		{
			auto *noteXml = xml.createNewChildElement("NOTE");
			noteXml->setAttribute("at", n.start);
			noteXml->setAttribute("length", n.length);
			noteXml->setAttribute("note", n.note);
			noteXml->setAttribute("vel", static_cast<double>(n.velocity));
			if (n.brush != PhraseNote::Brush::Plain)
				noteXml->setAttribute("brush", static_cast<int>(n.brush));
			if (!n.contour.empty())
				noteXml->setAttribute("contour", pointsText(n.contour));
			if (n.strokeId > 0)
				noteXml->setAttribute("strokeId", n.strokeId);
			if (n.flow)
				noteXml->setAttribute("flow", true);
			if (n.contact >= 0.0f)
				noteXml->setAttribute("contact", static_cast<double>(n.contact));
			if (n.harmony)
				noteXml->setAttribute("harmony", static_cast<int>(n.harmony));
			if (n.flexible())
			{
				noteXml->setAttribute("pinA", n.pinA);
				noteXml->setAttribute("pinB", n.pinB);
			}
			if (!n.ink.empty())
			{
				juce::StringArray ink;
				for (const auto &point : n.ink)
					ink.add(juce::String(point.quarter, InkPoint::DIGITS) + " " + juce::String(point.pitch, InkPoint::DIGITS) + " " + juce::String(point.elapsed, InkPoint::DIGITS));
				noteXml->setAttribute("ink", ink.joinIntoString(";"));
			}
			if (!n.degrees.empty())
			{
				juce::StringArray degrees;
				for (int degree : n.degrees)
					degrees.add(juce::String(degree));
				noteXml->setAttribute("degrees", degrees.joinIntoString(" "));
				noteXml->setAttribute("scaleSize", n.degreesPerOctave);
			}
			if (n.drift != 0.0 || n.held != 0.0)
			{
				noteXml->setAttribute("drift", n.drift);
				noteXml->setAttribute("held", n.held);
			}
			if (n.uncutLength > 0.0)
				noteXml->setAttribute("uncut", n.uncutLength);
			if (n.placed)
				noteXml->setAttribute("placed", true);
			if (n.tied)
				noteXml->setAttribute("tied", true);
			writeWord(*noteXml, n.word);
		}
	}

	static SungWord readWord(const juce::XmlElement &note)
	{
		SungWord word;
		word.text = note.getStringAttribute("sings").toStdString();
		word.sounds = SyllableSigns::read(note.getStringAttribute("sounds"));
		word.holds = word.sounds.tied = note.getBoolAttribute("holds");
		word.joins = note.getBoolAttribute("joins");
		word.chosen = note.getBoolAttribute("chosen");
		word.parted = note.getBoolAttribute("parted");
		word.stress = juce::jlimit(0.0f, 1.0f, static_cast<float>(note.getDoubleAttribute("stress")));
		word.line = juce::jlimit(0, SungWord::MOST_LINES - 1, note.getIntAttribute("line"));
		return word;
	}

	static Phrase::Notes readNotes(const juce::XmlElement &xml)
	{
		Phrase::Notes notes;
		for (auto *n : xml.getChildWithTagNameIterator("NOTE"))
		{
			notes.push_back({n->getDoubleAttribute("at"), n->getDoubleAttribute("length"), n->getIntAttribute("note", 60),
				juce::jlimit(0.0f, 1.0f, static_cast<float>(n->getDoubleAttribute("vel", SEQ_DEFAULT_VELOCITY))),
				n->getDoubleAttribute("drift"), n->getDoubleAttribute("held"), n->getBoolAttribute("placed"), n->getBoolAttribute("tied"), n->getDoubleAttribute("uncut")});
			auto &note = notes.back();
			note.word = readWord(*n);
			note.strokeId = std::max(0, n->getIntAttribute("strokeId"));
			note.flow = n->getBoolAttribute("flow");
			note.harmony = static_cast<unsigned>(n->getIntAttribute("harmony")) & PhraseNote::INTERVALS;
			const double left = n->getDoubleAttribute("pinA"), right = n->getDoubleAttribute("pinB");
			if (left >= 0.0 && right <= 1.0 && left < right)
			{
				note.pinA = left;
				note.pinB = right;
			}
			const double contact = n->getDoubleAttribute("contact", SEQ_ARTICULATION_INHERIT);
			if (contact >= 0.0 && contact <= 1.0)
				note.contact = static_cast<float>(contact);
			note.brush = static_cast<PhraseNote::Brush>(juce::jlimit(0, static_cast<int>(PhraseNote::Brush::Staccato), n->getIntAttribute("brush")));
			for (const auto &point : readPoints(n->getStringAttribute("contour")))
				if (point.time >= 0.0 && point.time <= 1.0 && std::abs(point.value) <= MIDI_KEY_COUNT &&
					(note.contour.empty() || point.time >= note.contour.back().time))
					note.contour.push_back(point);
			const int count = n->getIntAttribute("scaleSize");
			for (const auto &entry : juce::StringArray::fromTokens(n->getStringAttribute("ink"), ";", ""))
			{
				const auto fields = juce::StringArray::fromTokens(entry, " ", "");
				if (fields.size() != 3)
					continue;
				const auto point = InkPoint::sample(fields[0].getDoubleValue(), fields[1].getDoubleValue(), fields[2].getDoubleValue());
				if (std::isfinite(point.quarter) && std::isfinite(point.pitch) && std::isfinite(point.elapsed) &&
					point.elapsed >= (note.ink.empty() ? 0.0 : note.ink.back().elapsed))
					note.ink.push_back(point);
			}
			if (count > 0 && count <= OCTAVE_SEMITONES)
			{
				note.degreesPerOctave = count;
				for (const auto &token : juce::StringArray::fromTokens(n->getStringAttribute("degrees"), " ", ""))
					note.degrees.push_back(std::clamp(token.getIntValue(), 0, MIDI_KEY_COUNT - 1));
				if (note.degrees.size() != note.contour.size() + 1)
					note.forgetDegrees();
			}
		}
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

	static juce::String laneId(int lane) { return lane == NOTE_LANE ? juce::String("notes") : lane == AIR_LANE ? juce::String("breaths") : juce::String(PhraseLane::id(lane)); }

	static void writeCurve(juce::XmlElement &xml, int target, const Phrase::Curve &curve)
	{
		auto *child = xml.createNewChildElement("CURVE");
		child->setAttribute("knob", laneId(target));
		child->addTextElement(pointsText(curve));
	}

	static void writeBreaths(juce::XmlElement &xml, const std::vector<BreathMark> &breaths)
	{
		juce::StringArray marks;
		for (const auto &one : breaths)
			marks.add(juce::String(one.start, 6) + " " + juce::String(one.length, 6));
		if (!marks.isEmpty())
			xml.createNewChildElement("BREATHS")->addTextElement(marks.joinIntoString("; "));
	}

	static std::vector<BreathMark> readBreaths(const juce::XmlElement &xml)
	{
		std::vector<BreathMark> breaths;
		if (const auto *child = xml.getChildByName("BREATHS"))
			for (const auto &mark : juce::StringArray::fromTokens(child->getAllSubText(), ";", ""))
				if (const auto values = juce::StringArray::fromTokens(mark.trim(), " ", ""); values.size() == 2)
					breaths.push_back({values[0].getDoubleValue(), values[1].getDoubleValue()});
		return breaths;
	}

	template <typename Lane>
	static void readCurves(const juce::XmlElement &xml, Lane lane)
	{
		for (auto *child : xml.getChildWithTagNameIterator("CURVE"))
			for (int target = LfoNone + 1; target < PHRASE_LANES; ++target)
				if (hasCurve(target) && child->getStringAttribute("knob") == laneId(target))
				{
					lane(target) = readPoints(child->getAllSubText());
					break;
				}
	}

	// Curves are named after their knob: the order of the LFO targets may change, the ids never do.
	void SequencerData::writePhraseXml(juce::XmlElement &parent, const Phrase &phrase)
	{
		auto *xml = parent.createNewChildElement("PHRASE");
		xml->setAttribute("on", phrase.enabled);
		xml->setAttribute("moves", phrase.automates);
		if (phrase.paint)
			xml->setAttribute("paint", true);
		if (phrase.flute)
			xml->setAttribute("flute", true);
		if (phrase.voice)
			xml->setAttribute("voice", true);
		if (!phrase.legacyLine && (phrase.drone || !phrase.asides[1].pitch.empty()))
			xml->setAttribute("strokePitch", true);
		if (phrase.detached)
			xml->setAttribute("detached", true);
		if (phrase.paintStep != SEQ_STEP_IN_QUARTERS)
			xml->setAttribute("paintStep", phrase.paintStep);
		if (phrase.drone)
			xml->setAttribute("drone", true);
		if (phrase.chords)
			xml->setAttribute("chords", true);
		if (phrase.lent)
			xml->setAttribute("lent", true);
		if (phrase.diced)
			xml->setAttribute("diced", true);
		xml->setAttribute("length", phrase.length);
		xml->setAttribute("loop", phrase.loop);
		xml->setAttribute("from", phrase.loopStart);
		xml->setAttribute("to", phrase.loopEnd);
		juce::StringArray locked;
		for (int lane = NOTE_LANE; lane <= AIR_LANE; ++lane)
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
		for (const auto &word : phrase.waiting)
			writeWord(*xml->createNewChildElement("WORD"), word);
		TongueStore::write(*xml, phrase.dice);
		if (phrase.spelling != Spelling::Letters)
			xml->setAttribute("spelling", static_cast<int>(phrase.spelling));
		writeBreaths(*xml, phrase.breaths);
		for (int target = LfoNone + 1; target < PHRASE_LANES; ++target)
			if (!phrase.curve(target).empty())
				writeCurve(*xml, target, phrase.curve(target));
		if (!phrase.hiddenNotes.empty() || !phrase.hiddenCurves.empty() || !phrase.hiddenBreaths.empty() || phrase.savedLoopEnd > 0.0)
		{
			auto &hidden = *xml->createNewChildElement("HIDDEN");
			if (phrase.savedLoopEnd > 0.0)
			{
				hidden.setAttribute("from", phrase.savedLoopStart);
				hidden.setAttribute("to", phrase.savedLoopEnd);
			}
			writeNotes(hidden, phrase.hiddenNotes);
			writeBreaths(hidden, phrase.hiddenBreaths);
			for (const auto &[target, points] : phrase.hiddenCurves)
				writeCurve(hidden, target, points);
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
		phrase.paint = !phrase.drone && xml.getBoolAttribute("paint");
		phrase.flute = !phrase.drone && !phrase.paint && xml.getBoolAttribute("flute");
		phrase.voice = !phrase.drone && !phrase.paint && !phrase.flute && xml.getBoolAttribute("voice");
		phrase.detached = xml.getBoolAttribute("detached");
		const double step = xml.getDoubleAttribute("paintStep", SEQ_STEP_IN_QUARTERS);
		if (step == -1.0 || (step >= 0.125 && step <= 2.0))
			phrase.paintStep = step;
		phrase.chords = xml.getBoolAttribute("chords"); // before chords, every overlap was a slide
		phrase.length = xml.getDoubleAttribute("length", PHRASE_DEFAULT_QUARTERS);
		phrase.loop = xml.getBoolAttribute("loop", true);
		phrase.loopStart = xml.getDoubleAttribute("from", 0.0);
		phrase.loopEnd = xml.getDoubleAttribute("to", phrase.length);
		const auto locked = juce::StringArray::fromTokens(xml.getStringAttribute("locked"), " ", "");
		for (int lane = NOTE_LANE; lane <= AIR_LANE; ++lane)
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
		for (const auto *word : xml.getChildWithTagNameIterator("WORD"))
			phrase.waiting.push_back(readWord(*word));
		phrase.dice = TongueStore::read(xml);
		phrase.spelling = static_cast<Spelling>(juce::jlimit(0, static_cast<int>(Spelling::Count) - 1, xml.getIntAttribute("spelling")));
		phrase.breaths = readBreaths(xml);
		readCurves(xml, [&](int target) -> auto & { return phrase.curve(target); });
		if (const auto *hidden = xml.getChildByName("HIDDEN"))
		{
			phrase.savedLoopStart = hidden->getDoubleAttribute("from");
			phrase.savedLoopEnd = hidden->getDoubleAttribute("to");
			phrase.hiddenNotes = readNotes(*hidden);
			phrase.hiddenBreaths = readBreaths(*hidden);
			readCurves(*hidden, [&](int target) -> auto & { return phrase.hiddenCurves[target]; });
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
		phrase.legacyLine = !xml.getBoolAttribute("strokePitch") &&
			((phrase.drone && !phrase.curve(LfoPitch).empty()) || !phrase.asides[1].pitch.empty());
		return phrase;
	}

	void SequencerData::writeSoundXml(juce::XmlElement &parent, const SceneSound &sound)
	{
		const auto &defs = ParameterRegistry::definitions();
		auto *soundXml = parent.createNewChildElement("SOUND");
		soundXml->setAttribute(PRESET_NAME_ATTRIBUTE, sound.preset);
		soundXml->setAttribute(PRESET_DIRTY_ATTRIBUTE, sound.dirty);
		// From the last to the first: JUCE walks through all the children to add one behind them.
		static const juce::Identifier TAG(APVTS_PARAM_TAG), ID(APVTS_PARAM_ID), VALUE(APVTS_PARAM_VALUE);
		for (size_t i = defs.size(); i-- > 0;)
		{
			auto param = std::make_unique<juce::XmlElement>(TAG);
			param->setAttribute(ID, juce::String(defs[i].id));
			param->setAttribute(VALUE, static_cast<double>(sound.values[i]));
			soundXml->prependChildElement(param.release());
		}
		InstrumentNames::write(*soundXml, sound.names);
		KnobRests::write(*soundXml, sound.rests);
	}

	// Use the same migration rules as presets and host sessions.
	SceneSound SequencerData::readSoundXml(const juce::XmlElement &soundXml)
	{
		const auto &defs = ParameterRegistry::definitions();
		juce::XmlElement current(soundXml);
		PresetState::upgrade(current);
		SceneSound sound;
		sound.preset = current.getStringAttribute(PRESET_NAME_ATTRIBUTE);
		sound.dirty = current.getBoolAttribute(PRESET_DIRTY_ATTRIBUTE);
		sound.names = InstrumentNames::take(current);
		sound.rests = KnobRests::take(current);
		const SavedParameters parameters(current);
		for (const auto &def : defs)
			sound.values.push_back(static_cast<float>(parameters.value(def.id, def.defaultValue)));
		return sound;
	}

	// Of the modules that play several instruments: which one each pattern has, and those that SOUND does not hold, by their knobs alone.
	void SequencerData::writeInstrumentsXml(juce::XmlElement &parent, const SceneSound &sound)
	{
		const auto &defs = ParameterRegistry::definitions();
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto &all = sound.instruments[static_cast<size_t>(m)];
			if (all.isPlain())
				continue;
			auto *xml = parent.createNewChildElement("INSTRUMENTS");
			juce::StringArray of;
			for (const auto number : all.of)
				of.add(juce::String(static_cast<int>(number)));
			xml->setAttribute("module", m);
			xml->setAttribute("of", of.joinIntoString(" "));
			xml->setAttribute("settled", static_cast<int>(all.settled));
			xml->setAttribute("shown", static_cast<int>(all.shown));
			for (const auto &[number, part] : all.others)
			{
				auto whole = sound;
				PatternInstruments::put(whole, m, part);
				auto *one = xml->createNewChildElement("INSTRUMENT");
				one->setAttribute("number", number);
				const auto &places = InstrumentKnobs::of(m);
				for (size_t i = places.size(); i-- > 0;)
				{
					auto param = std::make_unique<juce::XmlElement>(APVTS_PARAM_TAG);
					param->setAttribute(APVTS_PARAM_ID, juce::String(defs[places[i]].id));
					param->setAttribute(APVTS_PARAM_VALUE, static_cast<double>(part.values[i]));
					one->prependChildElement(param.release());
				}
				GivenNames names{};
				names[static_cast<size_t>(m)] = part.names;
				InstrumentNames::write(*one, names);
				KnobRests::write(*one, whole.rests);
			}
		}
	}

	// Each is read as the sound of the scene with its knobs in it: it is brought up to date the same way.
	void SequencerData::readInstrumentsXml(const juce::XmlElement &sceneXml, const juce::XmlElement &soundXml, SceneSound &sound)
	{
		for (const auto *xml : sceneXml.getChildWithTagNameIterator("INSTRUMENTS"))
		{
			const int m = xml->getIntAttribute("module", -1);
			if (m < 0 || m >= NUM_MODULES)
				continue;
			auto &all = sound.instruments[static_cast<size_t>(m)];
			const auto number = [](int read) { return static_cast<std::uint8_t>(juce::jlimit(0, SEQ_PATTERNS - 1, read)); };
			const auto of = juce::StringArray::fromTokens(xml->getStringAttribute("of"), " ", "");
			for (int p = 0; p < juce::jmin(SEQ_PATTERNS, of.size()); ++p)
				all.of[static_cast<size_t>(p)] = number(of[p].getIntValue());
			all.settled = static_cast<std::uint8_t>(xml->getIntAttribute("settled", 1) | 1);
			all.shown = number(xml->getIntAttribute("shown"));
			for (const auto *one : xml->getChildWithTagNameIterator("INSTRUMENT"))
			{
				const auto its = number(one->getIntAttribute("number"));
				if (its == all.shown)
					continue;
				juce::XmlElement whole(soundXml), own(*one);
				const auto names = InstrumentNames::take(own);
				const SavedParameters parameters(whole);
				for (const auto *param : one->getChildWithTagNameIterator(APVTS_PARAM_TAG))
					if (auto *into = parameters.find(param->getStringAttribute(APVTS_PARAM_ID)))
						*into = *param; // its rest too
				auto part = PatternInstruments::take(readSoundXml(whole), m);
				part.names = names[static_cast<size_t>(m)];
				all.others[its] = std::move(part);
			}
		}
	}

	void SequencerData::readDraw(const juce::XmlElement &xml, PatternId id)
	{
		auto &rules = drawOf(id);
		rules = DrawRules{};
		rules.what.store(juce::jlimit(0, DrawWhatCount - 1, xml.getIntAttribute("draws", DrawAll)));
		rules.beside.store(juce::jlimit(0, DrawBesideCount - 1, xml.getIntAttribute("beside", DrawAnswers)));
		rules.follow.store(xml.getBoolAttribute("follows"));
		rules.joins.store(xml.getBoolAttribute("joins", true));
		if (const int other = xml.getIntAttribute("listens", DrawRules::ALONE); isTrack(other) && other != id.track)
			rules.track.store(other);
	}

	void SequencerData::fromXml(const juce::XmlElement &seqXml)
	{
		bpm.store(juce::jlimit(SEQ_MIN_BPM, SEQ_MAX_BPM, static_cast<float>(seqXml.getDoubleAttribute("bpm", 120.0))));
		editedScene.store(juce::jlimit(0, SEQ_SCENES - 1, seqXml.getIntAttribute("edited", 0)));
		liveMode.store(seqXml.getIntAttribute("liveMode", 0) != 0);
		metronome.store(seqXml.getIntAttribute("metronome", 0) != 0);
		keyRoot.store(juce::jlimit(0, OCTAVE_SEMITONES - 1, seqXml.getIntAttribute("root", 0)));
		keyScale.store(MusicalScales::find(seqXml.getStringAttribute("scale").toStdString()));
		livePendingScene.store(-1);
		diceSession.fetch_add(1);
		for (auto &track : tracks)
		{
			track.running = track.requested = true;
			track.mute = track.solo = track.armed = false;
		}
		for (int p = 0; p < SEQ_SCENES; ++p)
			resetScene(p);

		for (auto *trackXml : seqXml.getChildWithTagNameIterator("TRACK"))
		{
			const int t = trackXml->getIntAttribute("index", -1);
			if (!isTrack(t))
				continue;
			tracks[t].mute.store(trackXml->getIntAttribute("mute", 0) != 0);
			tracks[t].running = tracks[t].requested = trackXml->getBoolAttribute("running", true);
			tracks[t].solo.store(trackXml->getIntAttribute("solo", 0) != 0);
			tracks[t].armed.store(trackXml->getIntAttribute("armed", 0) != 0);
		}
		// A session from before the scenes kept its steps in the tracks themselves: they become scene A1.
		readTracksXml(seqXml, 0);
		for (auto *sceneXml : seqXml.getChildWithTagNameIterator("PATTERN"))
		{
			const int p = sceneXml->getIntAttribute("index", -1);
			if (!isScene(p))
				continue;
			const int saved = sceneXml->getIntAttribute("meter");
			const auto tempo = static_cast<float>(sceneXml->getDoubleAttribute("tempo", bpm.load()));
			scenes[p].timing.store({juce::jlimit(SEQ_MIN_BPM, SEQ_MAX_BPM, std::isfinite(tempo) && tempo > 0.0f ? tempo : bpm.load()),
				static_cast<std::int16_t>(SequencerGrid::valid(saved) ? saved : 0),
				sceneXml->getBoolAttribute("triplets"), sceneXml->getBoolAttribute("timingEdited")});
			readTracksXml(*sceneXml, p);
			const auto played = juce::StringArray::fromTokens(sceneXml->getStringAttribute("chosen"), " ", "");
			for (int t = 0; t < juce::jmin(SEQ_TRACKS, played.size()); ++t)
				choose({p, t, played[t].getIntValue()});
			if (const auto *soundXml = sceneXml->getChildByName("SOUND"))
			{
				auto sound = readSoundXml(*soundXml);
				readInstrumentsXml(*sceneXml, *soundXml, sound);
				sounds.place(p, sound);
			}
		}
		// Migrate track-wide draws only onto existing patterns and the current selection.
		// Populating every empty slot would mark all scenes as written.
		for (const auto *trackXml : seqXml.getChildWithTagNameIterator("TRACK"))
		{
			const int t = trackXml->getIntAttribute("index", -1);
			if (!isTrack(t) || !(trackXml->hasAttribute("draws") || trackXml->hasAttribute("listens") || trackXml->hasAttribute("beside") ||
				trackXml->hasAttribute("joins") || trackXml->hasAttribute("follows")))
				continue;
			for (int scene = 0; scene < SEQ_SCENES; ++scene)
				for (int p = 0; p < SEQ_PATTERNS; ++p)
					if (const PatternId id{scene, t, p}; isEdited(id) || ((scene == editedScene.load() || sounds.has(scene)) && chosen(scene, t) == id))
						readDraw(*trackXml, id);
		}
	}

	void SequencerData::readTracksXml(const juce::XmlElement &parent, int scene)
	{
		for (auto *trackXml : parent.getChildWithTagNameIterator("TRACK"))
		{
			const int t = trackXml->getIntAttribute("index", -1);
			if (!isTrack(t))
				continue;
			const PatternId id{scene, t, trackXml->getIntAttribute("pattern", 0)};
			if (!id.valid())
				continue;
			if (parent.hasTagName("PATTERN"))
				readDraw(*trackXml, id);
			auto &pattern = patterns.write(id);
			pattern.bars.store(juce::jlimit(1, SEQ_MAX_BARS, trackXml->getIntAttribute("bars", 1)));
			for (int c = 0; c < SEQ_CURVES; ++c)
				pattern.curveTargets[static_cast<size_t>(c)].store(StepCurves::fromSuffix(trackXml->getStringAttribute("curve" + juce::String(c + 1)).toStdString()));
			pattern.configured.store(trackXml->getBoolAttribute("configured"));
			if (trackXml->getBoolAttribute("borrowed"))
				pattern.borrow(drawOf(id));
			if (const auto *phraseXml = trackXml->getChildByName("PHRASE"))
			{
				const auto keep = phraseXml->getBoolAttribute("lent") ? &PhraseBank::lend : phraseXml->getBoolAttribute("diced") ? &PhraseBank::draw : &PhraseBank::set;
				(phrases.*keep)(id, readPhraseXml(*phraseXml));
			}
			for (auto *stepXml : trackXml->getChildWithTagNameIterator("STEP"))
			{
				const int s = stepXml->getIntAttribute("index", -1);
				if (s < 0 || s >= SEQ_CAPACITY)
					continue;
				auto &step = pattern.steps[static_cast<size_t>(s)];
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
					const auto &all = pattern.steps;
					const bool flat = std::all_of(all.begin(), all.end(), [c](const auto &s) { return s.curves[c].load() == SEQ_CURVE_DEFAULT; });
					pattern.curveTargets[c].store(flat ? StepCurves::DEFAULTS[c] : LfoNone);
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

	void SequencerData::writeSteps(PatternId id, const std::vector<DrawnStep> &drawn)
	{
		if (id.valid())
			TrackPattern::write(steps(id), drawn);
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
			TrackPattern::straightenCurves(s);
			s.velocity.store(SEQ_DEFAULT_VELOCITY);
			s.strikeZone.store(SEQ_ARTICULATION_INHERIT);
			s.hardness.store(SEQ_ARTICULATION_INHERIT);
		}
	}

	// Those that are shown: a track nobody sees never changes behind the artist's back.
	void SequencerData::clearAll()
	{
		for (int t = 0; t < place::SEATED; ++t)
			clearTrack(t);
	}
}
