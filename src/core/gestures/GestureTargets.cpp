// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/gestures/GestureTargets.h"
#include "core/player/Mouth.h"
#include <array>
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		const ParamDef &knob(int target)
		{
			static const auto table = []
			{
				std::array<const ParamDef *, LfoRateBase> knobs{};
				for (int t = LfoNone + 1; t < LfoRateBase; ++t)
					for (const auto &def : ParameterRegistry::definitions())
						if (def.id == ParameterRegistry::modulePrefix(0) + ParameterRegistry::lfoTargetSuffix(t))
							knobs[static_cast<std::size_t>(t)] = &def;
				return knobs;
			}();
			return *table[static_cast<std::size_t>(target)];
		}

		double *field(BodyModuleParams &p, int target)
		{
			switch (target)
			{
			case LfoPitch: return &p.pitchOffset;
			case LfoTension: return &p.tension;
			case LfoSize: return &p.size;
			case LfoThickness: return &p.thickness;
			case LfoShape: return &p.shape;
			case LfoPosition: return &p.pos;
			case LfoPickup: return &p.pickup;
			case LfoLoss: return &p.loss;
			case LfoTilt: return &p.tilt;
			case LfoPan: return &p.pan;
			case LfoForce: return &p.force;
			case LfoHardness: return &p.hardness;
			case LfoCall: return &p.lips.call;
			case LfoCallPitch: return &p.lips.interval;
			case LfoHarmonic: return &p.harmonic;
			default: return p.mouth.organ(target);
			}
		}
	}

	bool GestureTargets::shapesBody(int target) { return (target >= LfoPitch && target <= LfoTilt) || target == LfoHarmonic; }

	bool GestureTargets::isKnob(int target)
	{
		return (target >= LfoPitch && target <= LfoHardness) || target == LfoCall || target == LfoCallPitch || target == LfoHarmonic;
	}

	float GestureTargets::read(int target, const BodyModuleParams &params)
	{
		return travel(target, static_cast<float>(*field(const_cast<BodyModuleParams &>(params), target)));
	}

	void GestureTargets::write(int target, float travel, BodyModuleParams &params) { *field(params, target) = value(target, travel); }

	bool GestureTargets::apply(const GestureFrame &frame, BodyModuleParams &params)
	{
		bool body = false;
		if (frame.moved.none())
			return body;
		if (frame.moved[LIPS_LANE])
			params.blow.lips = frame.travel[LIPS_LANE];
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
		{
			const auto i = static_cast<std::size_t>(t);
			if (!frame.moved[i])
				continue;
			if (t == LfoToot)
				params.lips.toot = frame.travel[i] >= 0.5f;
			else if (t == LfoNose)
				params.lips.nose = frame.travel[i] >= 0.5f;
			else if (t == LfoShut)
				params.lips.shut = frame.travel[i] >= 0.5f;
			else if (t == LfoVowel) // of a phrase drawn before the mouth had organs
				params.mouth = Mouth::vowel(frame.travel[i]);
			else if (auto *target = field(params, t))
				*target = value(t, frame.travel[i]);
			body |= shapesBody(t);
		}
		return body;
	}

	void GestureTargets::scale(int target, float share, BodyModuleParams &params)
	{
		if (target == LfoToot)
			params.lips.toot = params.lips.toot && share >= 0.5f;
		else if (target == LfoNose)
			params.lips.nose = params.lips.nose && share >= 0.5f;
		else if (target == LfoShut)
			params.lips.shut = params.lips.shut && share >= 0.5f;
		else if (auto *setting = field(params, target))
		{
			const auto &law = knob(target);
			*setting = law.min < 0.0f && law.max > 0.0f ? *setting * share
				: static_cast<double>(law.valueAt(law.travelOf(static_cast<float>(*setting)) * share));
		}
	}

	// A mouth counts from 0 to 1.
	float GestureTargets::value(int target, float travel) { return ofMouth(target) ? travel : knob(target).valueAt(travel); }
	float GestureTargets::travel(int target, float value) { return ofMouth(target) ? value : knob(target).travelOf(value); }
}
