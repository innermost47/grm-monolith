// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/LiveLfoTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/ModularVoice.h"
#include "core/NoteMapSolver.h"
#include "core/ParameterRegistry.h"
#include "core/topologies/TopologyRegistry.h"
#include "models/LfoTarget.hpp"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		void solveMap(Model &m)
		{
			auto &p = m.modules[0];
			const auto &topology = *TopologyRegistry::forGeometry(p.geom);
			if (topology.followsNote())
				NoteMapSolver::solve(topology, p, m.noteMaps[0]);
		}

		// Compare a square wave with the same knob change, including a fresh solve.
		bool matchesKnob(int target, double BodyModuleParams::*field, double depth, bool ratio,
						 int geom, int exciter, bool attack = false, bool sequenced = false, bool negative = false)
		{
			auto mod = std::make_unique<Model>();
			auto &p = mod->modules[0];
			p.geom = geom;
			p.exciter = exciter;
			p.outMix = 1.0;
			p.keySpread = 0.0;
			solveMap(*mod);
			auto manual = std::make_unique<Model>(*mod);
			auto a = std::make_unique<ModularVoice>();
			auto b = std::make_unique<ModularVoice>();
			const auto start = [sequenced](ModularVoice &voice, const Model &model) {
				if (sequenced)
				{
					voice.arm(model, DEFAULT_SAMPLE_RATE);
					voice.triggerModule(0, A4_MIDI_NOTE, 1.0, model, DEFAULT_SAMPLE_RATE);
				}
				else
					voice.start(model, A4_MIDI_NOTE, 1.0, DEFAULT_SAMPLE_RATE);
			};
			if (!attack)
			{
				start(*a, *mod);
				start(*b, *manual);
				for (int i = 0; i < 16 * RENDER_BLOCK_SIZE; ++i)
				{
					a->tick(*mod);
					b->tick(*manual);
				}
			}
			p.lfo.target = target;
			p.lfo.wave = LFO_SQUARE_WAVE;
			p.lfo.depth = 0.5;
			p.lfo.syncToBpm = negative;
			const double ppq = negative ? 0.75 * lfoSyncQuarterNotes(p.lfo.syncDivision) : 0.0;
			auto &value = manual->modules[0].*field;
			value += (ratio ? value : 1.0) * depth * p.lfo.depth * (negative ? -1.0 : 1.0);
			solveMap(*manual);
			if (attack)
			{
				start(*a, *mod);
				start(*b, *manual);
			}
			else
			{
				a->updateLiveParams(*mod, DEFAULT_SAMPLE_RATE);
				b->updateLiveParams(*manual, DEFAULT_SAMPLE_RATE);
			}
			double energy = 0.0, error = 0.0;
			for (int i = 0; i < 8 * RENDER_BLOCK_SIZE; ++i)
			{
				const double x = a->tick(*mod, ppq).left, y = b->tick(*manual, ppq).left;
				energy += y * y;
				error += (x - y) * (x - y);
			}
			const double relative = energy > 0.0 ? std::sqrt(error / energy) : 1.0;
			const bool ok = relative < GOLDEN_TOLERANCE && !a->takeDivergence() && !b->takeDivergence();
			std::printf("    [%s] %s %s %s relative error %.4g\n", ok ? "ok" : "FAIL",
				ParameterRegistry::lfoTargetSuffix(target).c_str(), sequenced ? "step" : "keyboard", attack ? "attack" : "held", relative);
			return ok;
		}
	}

	bool LiveLfoTest::run()
	{
		using P = BodyModuleParams;
		bool ok = matchesKnob(LfoPitch, &P::pitchOffset, LFO_PITCH_DEPTH_SEMITONES, false, GEOM_VOCAL_TRACT, ExciterVoice);
		ok &= matchesKnob(LfoSize, &P::size, LFO_RATIO_DEPTH, true, GEOM_STRING, ExciterStrike);
		ok &= matchesKnob(LfoTension, &P::tension, LFO_RATIO_DEPTH, true, GEOM_STRING, ExciterStrike);
		ok &= matchesKnob(LfoThickness, &P::thickness, LFO_RATIO_DEPTH, true, GEOM_STRING, ExciterStrike);
		ok &= matchesKnob(LfoShape, &P::shape, LFO_UNIT_DEPTH, false, GEOM_VOCAL_TRACT, ExciterVoice);
		ok &= matchesKnob(LfoPosition, &P::pos, LFO_POSITION_DEPTH, false, GEOM_STRING, ExciterBow);
		ok &= matchesKnob(LfoPickup, &P::pickup, LFO_POSITION_DEPTH, false, GEOM_STRING, ExciterStrike);
		ok &= matchesKnob(LfoLoss, &P::loss, LFO_RATIO_DEPTH, true, GEOM_STRING, ExciterStrike);
		ok &= matchesKnob(LfoTilt, &P::tilt, LFO_TILT_DEPTH, false, GEOM_STRING, ExciterStrike);
		ok &= matchesKnob(LfoPan, &P::pan, LFO_PAN_DEPTH, false, GEOM_STRING, ExciterStrike);
		ok &= matchesKnob(LfoForce, &P::force, LFO_RATIO_DEPTH, true, GEOM_VOCAL_TRACT, ExciterVoice);
		ok &= matchesKnob(LfoHardness, &P::hardness, LFO_UNIT_DEPTH, false, GEOM_VOCAL_TRACT, ExciterVoice);
		for (bool step : {false, true})
		{
			for (bool negative : {false, true})
			{
				ok &= matchesKnob(LfoForce, &P::force, LFO_RATIO_DEPTH, true, GEOM_BAR, ExciterStrike, true, step, negative);
				ok &= matchesKnob(LfoHardness, &P::hardness, LFO_UNIT_DEPTH, false, GEOM_STRING, ExciterPluck, true, step, negative);
			}
		}
		return ok;
	}
}
