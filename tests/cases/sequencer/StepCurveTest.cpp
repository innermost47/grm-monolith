// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/sequencer/StepCurveTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/bodies/NetworkSolver.h"
#include "core/engine/Engine.h"
#include "core/modules/ParameterRegistry.h"
#include "core/scenes/SceneBank.h"
#include "core/sequencer/SequencerPlayer.h"
#include "core/gestures/StepCurves.h"
#include "core/tuning/Tuning.h"
#include "support/measure/AllocationTracker.h"
#include "support/measure/PitchDetector.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		struct Take
		{
			std::vector<float> samples;
			std::size_t allocations = 0;
		};

		// One step of the first module, held for `held` seconds then released.
		Take play(const Settings &settings, SequencerData &data, double seconds, double held)
		{
			auto model = std::make_unique<Model>();
			NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			engine->updateModel(*model);
			PatternCue cue(data);
			SequencerPlayer player(cue);
			Take take;
			const int total = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE) / RENDER_BLOCK_SIZE * RENDER_BLOCK_SIZE;
			const int lift = static_cast<int>(held * DEFAULT_SAMPLE_RATE) / RENDER_BLOCK_SIZE * RENDER_BLOCK_SIZE;
			take.samples.assign(static_cast<size_t>(total), 0.0f);
			std::vector<float> right(static_cast<size_t>(total));
			AllocationTracker::begin();
			for (int at = 0; at < total; at += RENDER_BLOCK_SIZE)
			{
				if (at == 0)
					player.playStep(data, *engine, {}, false);
				else if (at == lift)
					player.releaseAll(*engine);
				OutputBuses buses;
				buses.mainLeft = take.samples.data() + at;
				buses.mainRight = right.data() + at;
				engine->beginBlock({});
				engine->renderRange(buses, 0, RENDER_BLOCK_SIZE);
				engine->endBlock();
			}
			take.allocations = AllocationTracker::end();
			return take;
		}

		double level(const Take &take, double from, double to)
		{
			double sum = 0.0;
			const auto a = static_cast<size_t>(from * DEFAULT_SAMPLE_RATE), b = std::min(take.samples.size(), static_cast<size_t>(to * DEFAULT_SAMPLE_RATE));
			for (size_t i = a; i < b; ++i)
				sum += static_cast<double>(take.samples[i]) * take.samples[i];
			return 10.0 * std::log10(sum / static_cast<double>(b - a) + 1e-20);
		}

		double apart(const Take &a, const Take &b)
		{
			double worst = 0.0;
			for (size_t i = 0; i < a.samples.size(); ++i)
				worst = std::max(worst, std::abs(static_cast<double>(a.samples[i]) - b.samples[i]));
			return worst;
		}
	}

	bool StepCurveTest::run()
	{
		bool passed = true;
		auto settings = ParameterRegistry::defaults();
		for (int m = 1; m < NUM_MODULES; ++m)
			settings.values[ParameterRegistry::modulePrefix(m) + "geom"] = static_cast<float>(GEOM_OFF);
		settings.values["m1_release"] = 1.0f;

		auto data = std::make_unique<SequencerData>();
		auto &step = data->steps(0)[0];
		step.gate.store(true);
		step.note.store(57);
		auto &targets = data->curveTargets(0);
		const auto with = [&](int target, float share)
		{
			targets[1].store(target);
			step.curves[1].store(share);
			return play(settings, *data, 1.2, 0.4);
		};
		const auto turned = [&](const char *id, float value)
		{
			auto moved = settings;
			moved.values[id] = value;
			targets[1].store(LfoNone);
			return play(moved, *data, 1.2, 0.4);
		};

		const auto plain = with(LfoNone, 0.2f);
		passed &= check(apart(plain, with(LfoForce, SEQ_CURVE_DEFAULT)) == 0.0, "a full bar leaves the sound of the knob, to the sample");
		const auto quiet = with(LfoForce, 0.3f);
		std::printf("    strike force at 0.3 of the knob: %.1f dB\n", level(quiet, 0.0, 0.3) - level(plain, 0.0, 0.3));
		passed &= check(level(quiet, 0.0, 0.3) < level(plain, 0.0, 0.3) - 3.0, "a lower bar plays a softer force");
		const auto detuned = with(LfoPitch, 0.0f);
		passed &= check(apart(plain, detuned) == 0.0, "a bar of a centred knob goes back to its centre");

		settings.values["m1_pitch"] = 12.0f;
		const auto high = with(LfoPitch, 0.5f);
		settings.values["m1_pitch"] = 0.0f;
		const auto noteOf = [](const Take &take)
		{
			const std::vector<double> sung(take.samples.begin() + RENDER_BLOCK_SIZE * 8, take.samples.begin() + static_cast<std::ptrdiff_t>(0.4 * DEFAULT_SAMPLE_RATE));
			return Tuning::noteOf(PitchDetector::detect(sung, DEFAULT_SAMPLE_RATE, Tuning::noteFrequency(63.0)));
		};
		const double heard = noteOf(high), wanted = noteOf(turned("m1_pitch", 6.0f));
		std::printf("    A3, tuning at +12 st and half a bar: note %.2f; tuning at +6 st: %.2f\n", heard, wanted);
		passed &= check(std::abs(heard - wanted) < 0.05, "half a bar of an octave is a tritone");
		const auto &loss = [] () -> const ParamDef & {
			for (const auto &def : ParameterRegistry::definitions())
				if (def.id == "m1_loss")
					return def;
			std::abort();
		}();
		const float half = loss.valueAt(loss.travelOf(settings.values["m1_loss"]) * 0.5f);
		passed &= check(apart(with(LfoLoss, 0.5f), turned("m1_loss", half)) < 1e-6, "half a bar is half the travel of the knob, body included");

		const auto open = with(StepCurves::DAMPER, 0.0f), damped = with(StepCurves::DAMPER, 1.0f);
		std::printf("    after the step: damper full %.1f dB, damper curve at 0 %.1f dB\n", level(damped, 0.7, 1.2), level(open, 0.7, 1.2));
		passed &= check(level(open, 0.7, 1.2) > level(damped, 0.7, 1.2) + 10.0, "the damper has its curve: a step may ring on");
		passed &= check(open.allocations == 0, "the audio thread never allocates");

		// Kept by the clipboard, the session and the eraser.
		targets[0].store(LfoForce);
		targets[2].store(StepCurves::DAMPER);
		step.curves[0].store(0.25f);
		const auto copied = std::make_unique<SceneSnapshot>(SceneBank::copy(*data, 0));
		SceneBank::paste(*data, 5, *copied);
		passed &= check(data->curveTargets({5, 0})[2].load() == StepCurves::DAMPER && data->steps({5, 0})[0].curves[0].load() == 0.25f, "copied with the scene");
		auto restored = std::make_unique<SequencerData>();
		restored->fromXml(*data->toXml());
		passed &= check(restored->curveTargets({5, 0})[0].load() == LfoForce && restored->curveTargets({5, 0})[2].load() == StepCurves::DAMPER &&
			std::abs(restored->steps({5, 0})[0].curves[0].load() - 0.25f) < 1e-6f, "saved with the session");
		passed &= check(copied->sameMusic(SceneBank::copy(*restored, 5)), "the session gives back the same scene");
		data->clearTrack(0);
		passed &= check(step.curves[0].load() == SEQ_CURVE_DEFAULT && targets[0].load() == LfoForce, "the eraser straightens the curves and keeps their knobs");
		data->resetScene(0);
		passed &= check(!data->isEdited(0), "a reset scene has none");
		return passed;
	}
}
