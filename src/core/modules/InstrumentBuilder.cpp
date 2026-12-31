// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/InstrumentBuilder.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/strings/StringSet.hpp"
#include <cmath>
#include "core/bodies/BodyConstants.hpp"
#include "core/bodies/BodyDesigns.h"
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "core/drums/DrumConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/ReedConstants.hpp"
#include "core/winds/ReedKnobs.hpp"
#include "core/winds/Reeds.h"
#include "core/bodies/topologies/ConeTopology.h"
#include "core/piano/HammerConstants.hpp"
#include "core/winds/Flutes.h"
#include "core/drums/JingleConstants.hpp"
#include "core/modules/ModulePower.hpp"
#include "core/drums/ShakeConstants.hpp"
#include "core/strings/bridge/StringBridgeConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/bridge/TableWoods.h"
#include "core/strings/sympathetic/TarabConstants.hpp"
#include "core/winds/VocalConstants.hpp"

namespace instrument
{
	namespace
	{
		// The strings meet the top that comes with their bridge.
		void ownTop(const KnobWriter &knobs)
		{
			for (const char *own : {"string_bridge", instrument::bridge::THREAD_ID})
				knobs.set(own, 0.0);
			knobs.set(instrument::bridge::CURVE_ID, 1.0);
		}

		int choiceOf(const KnobWriter &knobs, const char *knob) { return static_cast<int>(std::lround(knobs.get(knob))); }
	}

	void InstrumentBuilder::choose(const KnobWriter &knobs, const std::string &suffix, int choice)
	{
		if (suffix == courses::MATTER_ID || (suffix.rfind(body::PREFIX, 0) == 0))
			name(knobs);
		if (suffix == body::WOOD_ID)
			return table(knobs, choice);
		if (suffix == body::CARRIER_ID)
			return bridge(knobs, choice);
		if (suffix == courses::MATTER_ID)
			return restring(knobs, choice);
		knobs.set(suffix, choice);
		if (suffix == vocal::SINGER_ID) // every singer has a tract, the first one too
			knobs.set("size", vocal::TRACT_LENGTHS[choice]);
		if (suffix == "string_set")
			strings(knobs, choice);
		if (choice == 0) // the body as it is
			return;
		if (suffix == body::KIND_ID)
			body(knobs, choice);
		if (suffix == drums::PARAMETER)
			drum(knobs, choice);
		else if (suffix == jingles::PARAMETER)
			bells(knobs, choice);
		else if (suffix == flutes::PARAMETER)
			flute(knobs, choice);
		else if (suffix == reeds::PARAMETER)
			reed(knobs, choice);
	}

	// The piano of a sound saved before its strings had a name, once it is given another body or matter: the same strings, which can
	// now have them. What it kept of an earlier instrument, unheard, stays out.
	void InstrumentBuilder::name(const KnobWriter &knobs)
	{
		const int set = choiceOf(knobs, "string_set");
		if (set == PianoStrings || !courses::isPiano(set, choiceOf(knobs, "exciter"), knobs.get("shape")))
			return;
		knobs.set("string_set", PianoStrings);
		knobs.set(body::KIND_ID, BodyNone);
		knobs.set(courses::MATTER_ID, 0);
	}

	// Its strings as they were measured, on what they stand on, under the hand that plays them.
	void InstrumentBuilder::strings(const KnobWriter &knobs, int set)
	{
		const auto &built = courses::INSTRUMENTS[set];
		knobs.set("shape", set == PianoStrings ? 1.0 : 0.0); // those of a piano would take the place of all others
		body(knobs, built.body);
		knobs.set("voicing", static_cast<int>(built.voicing));
		if (set == GenericStrings)
			return;
		restring(knobs, 0);
		knobs.set("material", built.material);
		knobs.set("size", DEFAULT_BODY_SIZE);
		knobs.set("thickness", DEFAULT_BODY_THICKNESS);
		knobs.set("tension", DEFAULT_BODY_TENSION);
		knobs.set("loss", DEFAULT_BODY_LOSS); // of a metal wire in the air (docs/STRING-BODIES.md)
		knobs.set("tilt", 0.0);
		knobs.set("pitch", 0.0);
		ownTop(knobs);
		for (const char *open : {tarab::ENABLE_ID, chikari::ENABLE_ID}) // its open strings with it
			knobs.set(open, courses::hasChikari(static_cast<StringSet>(set)));
		if (built.sa > 0)
			knobs.set(tarab::TONIC_ID, built.sa);
		knobs.set("exciter", built.exciter);
		if (built.exciter == ExciterPluck)
			knobs.set(pluck::TOOL, built.tool);
		knobs.set("pos", built.place);
	}

	void InstrumentBuilder::body(const KnobWriter &knobs, int kind)
	{
		if (kind == BodyNone)
			return knobs.set(body::KIND_ID, kind);
		for (const auto &[knob, value] : BodyDesigns::knobsOf(BodyDesigns::usual(kind)))
			knobs.set(knob, value);
		knobs.set("string_bridge", FollowStringSet);
	}

	// Another table on the same body. A skin is stretched where a wood is carved: from one to the other its thickness changes.
	void InstrumentBuilder::table(const KnobWriter &knobs, int wood)
	{
		const auto &before = TableWoods::get(choiceOf(knobs, body::WOOD_ID)), &now = TableWoods::get(wood);
		knobs.set(body::WOOD_ID, wood);
		if (before.stretched == now.stretched)
			return;
		const auto usual = BodyDesigns::usual(choiceOf(knobs, body::KIND_ID));
		const double carved = TableWoods::get(usual.wood).skin() ? body::WOOD_SHARE * usual.width : usual.thickness;
		knobs.set(body::THICKNESS_ID, 1e3 * (now.skin() ? now.stretched : carved));
		knobs.set(body::TENSION_ID, usual.tension);
	}

	// Another bridge under the same strings: as high as it usually is, with its own top.
	void InstrumentBuilder::bridge(const KnobWriter &knobs, int carrier)
	{
		knobs.set(body::CARRIER_ID, carrier);
		knobs.set(body::BRIDGE_ID, 1e3 * body::bridgeOf(choiceOf(knobs, body::KIND_ID), carrier).thickness);
		ownTop(knobs);
	}

	// Every string in another matter. The one of the module says how the instrument is built, except for a piano, whose plain
	// string, when its knob is not at the end, is made of it.
	void InstrumentBuilder::restring(const KnobWriter &knobs, int matter)
	{
		knobs.set(courses::MATTER_ID, matter);
		const int set = choiceOf(knobs, "string_set");
		if (set != PianoStrings)
			knobs.set("material", courses::INSTRUMENTS[set].material);
	}

	// Its strings as they are built first, then each part in place of theirs.
	void InstrumentBuilder::assemble(const KnobWriter &knobs, const Assembly &parts)
	{
		knobs.set("geom", GEOM_STRING);
		knobs.set(power::ID, 1.0);
		knobs.set("keytrack", 1.0);
		choose(knobs, "string_set", parts.strings);
		body(knobs, parts.body);
		table(knobs, parts.table);
		bridge(knobs, parts.bridge);
		restring(knobs, parts.matter);
		knobs.set("exciter", parts.exciter);
		if (parts.exciter == ExciterPluck)
			knobs.set(pluck::TOOL, parts.tool);
		if (parts.exciter == ExciterStrike)
			knobs.set(hammer::TOOL_ID, parts.tool);
		knobs.set("pos", parts.place);
		knobs.set("force", DEFAULT_STRIKE_FORCE);
		knobs.set("hardness", DEFAULT_HARDNESS);
		knobs.set(tarab::ENABLE_ID, parts.sympathy);
	}

	void InstrumentBuilder::strike(const KnobWriter &knobs, bool strokes)
	{
		knobs.set("keytrack", strokes ? 0.0 : 1.0);
		if (!strokes || choiceOf(knobs, drums::PARAMETER) != DrumFree)
			return;
		// A plain head: from its centre to its rim, the zones as they are written.
		knobs.set(drums::PARAMETER, DrumZones);
		knobs.set("pos", drums::NEUTRAL);
		knobs.set("hardness", drums::NEUTRAL);
	}

	void InstrumentBuilder::keys(const KnobWriter &knobs, KeyMeaning meaning)
	{
		if (choiceOf(knobs, "exciter") == ExciterVoice)
		{
			knobs.set(vocal::MOUTH_KEYS_ID, meaning == KeyMeaning::Mouth);
			knobs.set(vocal::WORD_KEYS_ID, meaning == KeyMeaning::Words);
			if (meaning == KeyMeaning::Mouth || meaning == KeyMeaning::Words) // only that style has consonants
				knobs.set(vocal::STYLE_ID, vocal::Words);
			return;
		}
		if (meaning == KeyMeaning::Notes || meaning == KeyMeaning::Pads)
			return strike(knobs, meaning == KeyMeaning::Pads);
		knobs.set(flutes::NATURAL_ID, meaning == KeyMeaning::Harmonics);
		if (meaning != KeyMeaning::Harmonics) // which leaves the pipes as they were
			knobs.set(flutes::PIPES_ID, meaning == KeyMeaning::Pipes);
	}

	void InstrumentBuilder::pads(const KnobWriter &knobs)
	{
		for (int pad = 0; pad < DRUM_PADS; ++pad)
			InstrumentBuilder::pad(knobs, pad, {});
	}

	void InstrumentBuilder::pad(const KnobWriter &knobs, int index, const DrumPad &pad)
	{
		knobs.place(ParameterRegistry::padId(index, PAD_STROKE_ID), pad.stroke);
		knobs.place(ParameterRegistry::padId(index, PAD_PLACE_ID), pad.place);
		knobs.place(ParameterRegistry::padId(index, PAD_FORCE_ID), pad.force);
		knobs.place(ParameterRegistry::padId(index, PAD_HARDNESS_ID), pad.hardness);
		knobs.place(ParameterRegistry::padId(index, PAD_GAIN_ID), pad.gain);
	}

	void InstrumentBuilder::drum(const KnobWriter &knobs, int id)
	{
		knobs.set("keytrack", 0.0);
		knobs.set("exciter", ExciterStrike);
		pads(knobs);
		knobs.set("pos", drums::NEUTRAL);
		knobs.set("hardness", drums::NEUTRAL);
		knobs.set("release", 0.0);
		if (id == DrumZones)
			return;
		const auto &head = drums::HEADS[id];
		knobs.set("material", head.material);
		knobs.set("size", head.diameter);
		knobs.set("thickness", head.thickness);
		knobs.set("tension", head.tension);
		knobs.set("loss", head.loss);
		knobs.set("tilt", head.tilt);
		knobs.set("force", head.force);
		knobs.set("pickup", drums::PICKUP);
		knobs.set("pitch", 0.0);
	}

	void InstrumentBuilder::bells(const KnobWriter &knobs, int id)
	{
		const auto &set = jingles::SETS[id];
		knobs.set("keytrack", 0.0);
		knobs.set("exciter", ExciterShake);
		knobs.set("material", set.material);
		knobs.set("size", set.diameter);
		knobs.set("thickness", set.thickness);
		knobs.set("loss", set.loss);
		knobs.set("tilt", 0.0);
		knobs.set("force", set.force);
		knobs.set("hardness", set.grains);
		knobs.set("release", 0.0);
		knobs.set(shaking::CADENCE_ID, set.struck ? shaking::ONCE : 0);
		knobs.set("pitch", 0.0);
	}

	void InstrumentBuilder::flute(const KnobWriter &knobs, int id)
	{
		const auto &spec = flutes::SPECS[id];
		knobs.set("geom", spec.geom);
		knobs.set("exciter", ExciterBlow);
		knobs.set("keytrack", 1.0);
		knobs.set("size", Flutes::length(spec));
		knobs.set("thickness", spec.bore);
		knobs.set("shape", flutes::NEUTRAL_BREATH);
		knobs.set("pos", 0.0);
		knobs.set("pickup", spec.geom == GEOM_CLOSED_TUBE ? 1.0 : 0.0);
		knobs.set("force", flutes::FORCE);
		knobs.set("hardness", 0.5);
		knobs.set("pitch", 0.0);
		for (const auto &knob : flutes::JET)
			knobs.set(knob.id, spec.jet.*knob.value * knob.shown);
		knobs.set(flutes::PIPES_ID, spec.jet.pipes);
		knobs.set(flutes::NATURAL_ID, 0.0);
		breath(knobs);
	}

	void InstrumentBuilder::reed(const KnobWriter &knobs, int id)
	{
		const auto &spec = reeds::SPECS[id];
		knobs.set("geom", spec.geom);
		knobs.set("exciter", ExciterReed);
		knobs.set("keytrack", 1.0);
		knobs.set("size", Reeds::length(spec));
		knobs.set("thickness", spec.bore);
		knobs.set("shape", spec.geom == GEOM_CONE ? ConeTopology::shapeOf(Reeds::taper(spec)) : 0.0);
		knobs.set("pos", 0.0);
		knobs.set("pickup", 1.0);
		knobs.set("force", reeds::FORCE);
		knobs.set("hardness", 0.5);
		knobs.set("pitch", 0.0);
		for (const auto &knob : reeds::REED)
			knobs.set(knob.id, spec.reed.*knob.value * knob.shown);
		knobs.set(reeds::WHEEL_ID, reeds::Breath);
		breath(knobs);
	}

	void InstrumentBuilder::breath(const KnobWriter &knobs)
	{
		for (const auto &knob : flutes::PLAY)
			knobs.set(knob.id, BreathPlay{}.*knob.value * knob.shown);
		knobs.set(flutes::SLIDE.id, BreathPlay{}.slide * flutes::SLIDE.shown);
		knobs.set(flutes::WHEEL_ID, 1.0);
		knobs.set(flutes::PITCH_WHEEL_ID, 0.0);
	}
}
