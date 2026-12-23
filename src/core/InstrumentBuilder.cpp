// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "InstrumentBuilder.h"
#include "../models/ExciterType.hpp"
#include "../models/ModuleGeom.hpp"
#include "../models/StringSet.hpp"
#include "BodyConstants.hpp"
#include "BodyDesigns.h"
#include "DrumConstants.hpp"
#include "ParameterRegistry.h"
#include "FluteConstants.hpp"
#include "Flutes.h"
#include "JingleConstants.hpp"
#include "ShakeConstants.hpp"
#include "StringBridgeConstants.hpp"
#include "StringSetConstants.hpp"
#include "VocalConstants.hpp"

namespace instrument
{
	void InstrumentBuilder::choose(const KnobWriter &knobs, const std::string &suffix, int choice)
	{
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
	}

	// Its strings as they were measured, on what they stand on, under the hand that plays them.
	void InstrumentBuilder::strings(const KnobWriter &knobs, int set)
	{
		const auto &built = courses::INSTRUMENTS[set];
		body(knobs, built.body);
		knobs.set("voicing", static_cast<int>(built.voicing));
		if (set == GenericStrings)
			return;
		knobs.set("material", built.material);
		knobs.set("size", DEFAULT_BODY_SIZE);
		knobs.set("thickness", DEFAULT_BODY_THICKNESS);
		knobs.set("tension", DEFAULT_BODY_TENSION);
		knobs.set("loss", DEFAULT_BODY_LOSS); // of a metal wire in the air (docs/STRING-BODIES.md)
		knobs.set("tilt", 0.0);
		knobs.set("pitch", 0.0);
		for (const char *own : {"string_bridge", bridge::THREAD_ID}) // the ones it is built with
			knobs.set(own, 0.0);
		knobs.set(bridge::CURVE_ID, 1.0);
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
	}
}
