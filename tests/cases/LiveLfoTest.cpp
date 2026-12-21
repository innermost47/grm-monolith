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

		bool smoothHold(bool sync)
		{
			LfoGenerator stepped, curved;
			stepped.seed(LFO_CHAOS_SEED);
			curved.seed(LFO_CHAOS_SEED);
			stepped.reset();
			curved.reset();
			LfoParams p;
			p.rate = 2.0;
			p.depth = 0.75;
			p.syncToBpm = sync;
			p.syncDivision = 6;
			constexpr int steps = 128;
			bool ok = true;
			double start = 0.0, previous = 0.0;
			for (int i = 0; i <= 8 * steps; ++i)
			{
				const double ppq = i * lfoSyncQuarterNotes(p.syncDivision) / steps;
				const double elapsed = i == 0 ? 0.0 : 1.0 / (steps * p.rate);
				p.wave = WaveChaos;
				const double held = stepped.advance(p, elapsed, ppq);
				p.wave = WaveSmoothHold;
				const double value = curved.advance(p, elapsed, ppq);
				ok &= std::isfinite(value) && std::abs(value) <= p.depth;
				if (i % steps == 0)
				{
					ok &= value == held && (i == 0 || held != start);
					start = held;
				}
				else
					ok &= held == start;
				if (i > 0 && (i % steps == 0 || i % steps == 1))
					ok &= std::abs(value - previous) <= 6.0 * p.depth / (steps * steps);
				if (i % steps == steps / 2)
				{
					auto ahead = stepped;
					p.wave = WaveChaos;
					const double end = ahead.advance(p, 0.5 / p.rate, ppq + 0.5 * lfoSyncQuarterNotes(p.syncDivision));
					ok &= std::abs(value - 0.5 * (start + end)) < 1e-12;
				}
				previous = value;
			}
			std::printf("    [%s] stepped and smooth hold, %s knots and slopes\n", ok ? "ok" : "FAIL", sync ? "synced" : "free");
			return ok;
		}

		bool cascade()
		{
			LfoRouting::Settings slots;
			LfoRouting::Oscillators generators;
			for (int s = 0; s < LFOS_PER_MODULE; ++s)
			{
				slots[s].wave = LFO_SQUARE_WAVE;
				slots[s].depth = 1.0;
				generators[s].reset();
			}
			// Slot 8 raises 3 from 1 to 8 Hz, 3 lowers 2 to quarter depth, 2 moves pan.
			slots[7].target = LfoRateBase + 2;
			slots[7].rate = 1.0;
			slots[2].rate = 1.0;
			slots[2].target = LfoDepthBase + 1;
			slots[1].depth = 0.75;
			slots[1].target = LfoPan;
			LfoRouting routing(slots);
			routing.advance(slots, generators, 0.08, 0.0, 120.0);
			bool ok = routing.amount(LfoPan) == 0.25 && !routing.available(0, LfoPan)
				&& !routing.available(0, LfoRateBase + 2) && !routing.available(1, LfoDepthBase + 7)
				&& !routing.available(5, LfoRateBase + 5) && routing.available(0, LfoDepthBase + 2);
			slots[2].syncToBpm = true;
			slots[2].syncDivision = 4;
			routing.advance(slots, generators, 0.0, 0.08, 120.0);
			ok &= routing.amount(LfoPan) == 0.25;
			slots[1].target = LfoDepthBase + 7;
			LfoRouting cycle(slots);
			ok &= !cycle.assigned(LfoRateBase + 2);
			slots[1].target = LfoNone;
			ok &= LfoRouting(slots).available(0, LfoPan);
			std::printf("    [%s] eight LFOs, cascades, sync, ownership and feedback rejection\n", ok ? "ok" : "FAIL");
			return ok;
		}

		bool amountControl()
		{
			ExcitationContext c;
			c.frequency = 110.0;
			c.lips.vowelAmount = 0.0;
			auto b = c;
			b.lips.vowel = 1.0;
			auto mod = b;
			mod.lips.modulate(LfoVowelAmount, 1.0);
			LipsExciter dry, other, wet;
			dry.noteOn(c);
			other.noteOn(b);
			wet.noteOn(mod);
			double delta = 0.0;
			for (int i = 0; i < 4096; ++i)
			{
				const double x = dry.next({});
				if (x != other.next({}))
					return false;
				delta += std::abs(wet.next({}) - x);
			}
			return std::isfinite(delta) && delta > 0.0;
		}

		bool simultaneous(bool shared)
		{
			auto model = std::make_unique<Model>();
			auto &p = model->modules[0];
			p.geom = GEOM_CLOSED_TUBE;
			p.exciter = ExciterLips;
			p.outMix = 1.0;
			solveMap(*model);
			auto reference = std::make_unique<Model>(*model);
			auto &q = reference->modules[0];
			const int targets[] = {LfoPickup, LfoCall, LfoPan, LfoVowel};
			for (int slot = 0; slot < 4; ++slot)
			{
				auto &lfo = p.lfoAt(slot);
				lfo.target = shared ? LfoCall : targets[slot];
				lfo.wave = LFO_SQUARE_WAVE;
				lfo.depth = 0.25;
			}
			if (shared)
				q.lips.call = LFO_UNIT_DEPTH * 0.25;
			else
			{
				q.lips.call = LFO_UNIT_DEPTH * 0.25;
				q.pan = LFO_PAN_DEPTH * 0.25;
				q.lips.vowel += LFO_UNIT_DEPTH * 0.25;
			}
			auto a = std::make_unique<ModularVoice>();
			auto b = std::make_unique<ModularVoice>();
			a->start(*model, A4_MIDI_NOTE, 1.0, DEFAULT_SAMPLE_RATE);
			b->start(*reference, A4_MIDI_NOTE, 1.0, DEFAULT_SAMPLE_RATE);
			// Start at the same pickup position. Both changes then follow the bank's pickup slew.
			if (!shared)
			{
				q.pickup += LFO_POSITION_DEPTH * 0.25;
				b->updateLiveParams(*reference, DEFAULT_SAMPLE_RATE);
			}
			double energy = 0.0, error = 0.0;
			for (int i = 0; i < 2048; ++i)
			{
				const auto x = a->tick(*model), y = b->tick(*reference);
				energy += y.left * y.left;
				error += std::pow(x.left - y.left, 2) + std::pow(x.right - y.right, 2);
			}
			const bool ok = energy > 0.0 && std::sqrt(error / energy) < GOLDEN_TOLERANCE;
			std::printf("    [%s] exclusive routing on %s targets, error %.6g\n", ok ? "ok" : "FAIL", shared ? "shared" : "different", error);
			return ok;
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
		ok &= cascade();
		ok &= amountControl();
		ok &= smoothHold(false);
		ok &= smoothHold(true);
		ok &= simultaneous(true);
		ok &= simultaneous(false);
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
		ok &= lfoSyncQuarterNotes(3, false, 3.0) == 3.0 && lfoSyncQuarterNotes(3, true, 3.0) == 2.0;
		LfoParams triplet;
		triplet.depth = 1.0;
		triplet.syncToBpm = triplet.triplet = true;
		LfoGenerator generator;
		for (int i = 0; i < LFO_SYNC_DIVISION_COUNT; ++i)
		{
			triplet.syncDivision = i;
			const double period = lfoSyncQuarterNotes(i) * 2.0 / 3.0;
			ok &= std::abs(generator.advance(triplet, 0.0, period * 3.25, 120.0) - 1.0) < 1.e-6;
		}
		return ok;
	}
}
