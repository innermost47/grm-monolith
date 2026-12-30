// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/SlideTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Engine.h"
#include "core/engine/ModularVoice.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/sequencer/SequencerPlayer.h"
#include "core/tuning/Tuning.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/sequencer/SequencerData.h"
#include "support/stage/LegacySession.h"
#include "support/measure/PitchDetector.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr int FROM_NOTE = 48, TO_NOTE = 55;
		constexpr double SETTLE_SECONDS = 1.0; // the high partials have died down: they weigh on the pitch estimate
		constexpr double MAX_TAU_ERROR = 0.03;		// remaining share after one time constant, against exp(-1)
		constexpr double LANDED_SECONDS = 10.0 * SLIDE_TIME_CONSTANT_SECONDS;
		constexpr double PITCH_WINDOW_SECONDS = 0.2;
		constexpr double MAX_PITCH_ERROR_CENTS = 5.0; // the glided note against the same note played directly
		constexpr double STEP_SECONDS = 0.25;
		constexpr float STRUCK_LOSS = 0.03f; // the first strike has died down by the next step (tau ~ 0.08 s at C3)
		constexpr double ATTACK_WINDOW_SECONDS = 0.05;
		constexpr double MAX_SLID_RISE_DB = 1.0;	 // a slid note: no new attack
		constexpr double MIN_RETRIGGERED_RISE_DB = 6.0; // the same step played again: a new strike

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		// Module 1 a string played by `exciter`, the other modules silent.
		bool solveString(int exciter, Model &model, float loss = -1.0f)
		{
			auto settings = ParameterRegistry::defaults();
			if (loss > 0.0f)
				settings.values["m1_loss"] = loss;
			settings.values["m1_geom"] = static_cast<float>(GEOM_STRING);
			settings.values["m1_exciter"] = static_cast<float>(exciter);
			for (int m = 1; m < NUM_MODULES; ++m)
				settings.values[ParameterRegistry::modulePrefix(m) + "geom"] = static_cast<float>(GEOM_OFF);
			return NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model);
		}

		bool modelHoldsSlides()
		{
			bool ok = true;
			auto data = std::make_unique<SequencerData>();
			auto &step = data->steps(0)[3];
			step.gate.store(true);
			step.hold.store(true);
			SequencerData::setSlide(step, true);
			ok &= check(step.slide.load() && !step.hold.load(), "a step slides or holds, never both");
			SequencerData::silence(step);
			ok &= check(!step.gate.load() && !step.slide.load() && !step.hold.load(), "a step taken away leaves nothing behind");

			step.gate.store(true);
			SequencerData::setSlide(step, true);
			auto copy = std::make_unique<SequencerData>();
			copy->fromXml(*data->toXml());
			ok &= check(copy->steps(0)[3].slide.load() && copy->steps(0)[3].gate.load(), "a slide is saved with the project");

			copy->fromXml(*LegacySession::sequencerXml(*data, false));
			ok &= check(!copy->steps(0)[3].slide.load() && copy->steps(0)[3].gate.load(), "an older project is read without slides");

			data->clearTrack(0);
			ok &= check(!step.slide.load(), "clearing a track clears its slides");

			for (int s = 0; s < SEQ_STEPS; ++s)
				data->steps(1)[s].note.store(60 + s);
			const bool up = data->transposeTrack(1, 5);
			bool shifted = up;
			for (int s = 0; s < SEQ_STEPS; ++s)
				shifted &= data->steps(1)[s].note.load() == 65 + s;
			ok &= check(shifted, "+5 transposes the whole melody");
			const bool refused = !data->transposeTrack(1, SEQ_NOTE_MAX - 65 - SEQ_STEPS + 2);
			ok &= check(refused && data->steps(1)[0].note.load() == 65, "a transposition past the note range is refused, the melody kept");
			return ok;
		}

		void tick(ModularVoice &voice, const Model &model, double seconds, std::vector<double> *out = nullptr)
		{
			const int n = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE);
			for (int i = 0; i < n; ++i)
			{
				voice.tick(model);
				if (out != nullptr)
					out->push_back(voice.getModuleOutputLeft(0));
			}
		}

		// The pitch module 1 sounds over PITCH_WINDOW_SECONDS, from where the voice is now.
		double heardPitch(ModularVoice &voice, const Model &model, double expected)
		{
			std::vector<double> out;
			tick(voice, model, PITCH_WINDOW_SECONDS, &out);
			return PitchDetector::detect(out, DEFAULT_SAMPLE_RATE, expected);
		}

		bool heldNoteGlides()
		{
			auto model = std::make_unique<Model>();
			if (!check(solveString(ExciterPluck, *model), "plucked string solved"))
				return false;
			auto voice = std::make_unique<ModularVoice>();
			voice->arm(*model, DEFAULT_SAMPLE_RATE);
			voice->triggerModule(0, FROM_NOTE, 0.8, *model, DEFAULT_SAMPLE_RATE);
			tick(*voice, *model, SETTLE_SECONDS);

			const double from = Tuning::noteFrequency(FROM_NOTE), to = Tuning::noteFrequency(TO_NOTE);
			bool ok = check(voice->glideModule(*model, 0, TO_NOTE), "a held note accepts a slide");
			tick(*voice, *model, SLIDE_TIME_CONSTANT_SECONDS);
			const double remaining = std::log(to / voice->getModuleFrequency(0)) / std::log(to / from);
			std::printf("    after one time constant (%.0f ms): %.3f of the interval left (exp(-1) = %.3f)\n",
						SLIDE_TIME_CONSTANT_SECONDS * 1e3, remaining, std::exp(-1.0));
			ok &= check(std::abs(remaining - std::exp(-1.0)) < MAX_TAU_ERROR, "the pitch glides exponentially with the 303's time constant");

			tick(*voice, *model, LANDED_SECONDS);
			ok &= check(voice->getModuleFrequency(0) == to, "the glide lands exactly on its note");

			const double glided = heardPitch(*voice, *model, to);
			auto direct = std::make_unique<ModularVoice>();
			direct->arm(*model, DEFAULT_SAMPLE_RATE);
			direct->triggerModule(0, TO_NOTE, 0.8, *model, DEFAULT_SAMPLE_RATE);
			tick(*direct, *model, SETTLE_SECONDS);
			const double played = heardPitch(*direct, *model, to);
			const double cents = 1200.0 * std::log2(glided / played);
			std::printf("    plucked string after the glide: %.2f Hz, same note played directly: %.2f Hz (%+.1f cents)\n", glided, played, cents);
			ok &= check(std::abs(cents) < MAX_PITCH_ERROR_CENTS, "the body has changed to the new note (its free ring)");

			auto idle = std::make_unique<ModularVoice>();
			idle->arm(*model, DEFAULT_SAMPLE_RATE);
			ok &= check(!idle->glideModule(*model, 0, TO_NOTE), "a module holding no note refuses a slide (it is played afresh)");
			return ok;
		}

		// Peak rise (dB) at the second step of a struck string: tied to the first by a slide, or played again.
		double secondStepRiseDb(bool slide, const Model &model)
		{
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			engine->updateModel(model);
			auto data = std::make_unique<SequencerData>();
			for (int s = 0; s < 2; ++s)
			{
				data->steps(0)[s].gate.store(true);
				data->steps(0)[s].note.store(s == 0 ? FROM_NOTE : TO_NOTE);
			}
			data->steps(0)[0].slide.store(slide);
			PatternCue cue(*data);
			SequencerPlayer player(cue);

			const int stepSamples = static_cast<int>(STEP_SECONDS * DEFAULT_SAMPLE_RATE);
			const int window = static_cast<int>(ATTACK_WINDOW_SECONDS * DEFAULT_SAMPLE_RATE);
			juce::AudioBuffer<float> buffer(2, stepSamples);
			float before = 0.0f, after = 0.0f;
			for (int step = 0; step < 2; ++step)
			{
				player.playStep(*data, *engine, {0, step, step * SEQ_STEP_IN_QUARTERS}, false);
				buffer.clear();
				engine->render(buffer);
				const int from = step == 0 ? stepSamples - window : 0;
				(step == 0 ? before : after) = buffer.getMagnitude(0, from, window);
			}
			return 20.0 * std::log10(after / std::max(before, 1e-12f));
		}

		bool slidNoteHasNoAttack()
		{
			auto model = std::make_unique<Model>();
			if (!check(solveString(ExciterStrike, *model, STRUCK_LOSS), "struck string solved"))
				return false;
			const double slid = secondStepRiseDb(true, *model), retriggered = secondStepRiseDb(false, *model);
			std::printf("    second step's peak against the end of the first: slid %+.1f dB, played again %+.1f dB\n", slid, retriggered);
			bool ok = check(slid < MAX_SLID_RISE_DB, "through the sequencer, a slid note brings no new attack");
			ok &= check(retriggered > MIN_RETRIGGERED_RISE_DB, "the same step without a slide strikes again (the check discriminates)");
			return ok;
		}
	}

	bool SlideTest::run()
	{
		bool ok = modelHoldsSlides();
		auto engine = std::make_unique<Engine>();
		auto model = std::make_unique<Model>();
		if (!solveString(ExciterStrike, *model, STRUCK_LOSS))
			return false;
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
		engine->updateModel(*model);
		const auto kept = std::make_unique<SequencerData>(); // too large for the stack
		auto &data = *kept;
		data.setTiming({90.f, 608, true});
		data.selectScene(1);
		ok &= check(data.grid().count() == 18 && data.timing().tempo == 90.f, "Inherit rhythm for new scenes");
		data.setTiming({135.f, 304, false});
		data.selectScene(0);
		data.steps(0)[0].gate = data.steps(0)[0].hold = true;
		data.tracks[1].requested = false;
		auto saved = data.toXml();
		data.fromXml(*saved);
		ok &= check(data.grid().count() == 18 && data.timing(1).tempo == 135.f && data.timing(1).meter == 304 && data.steps(0)[0].hold && !data.tracks[1].running, "Session restores meter, hold and track state");
		PatternCue cue(data);
		SequencerPlayer player(cue);
		player.schedule({true, 0, 120, data.grid()}, DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE, false);
		juce::AudioBuffer<float> block(2, RENDER_BLOCK_SIZE);
		auto play = [&](int step)
		{
			player.playStep(data, *engine, {0, step, step * SEQ_STEP_IN_QUARTERS}, false);
			block.clear();
			engine->render(block);
			return block.getMagnitude(0, RENDER_BLOCK_SIZE);
		};
		const float attack = play(0);
		for (int i = 1; i < 18; ++i)
			play(i);
		ok &= check(attack > 0 && play(0) < attack, "Hold crosses empty steps and loop without another attack");
		data.tracks[0].requested = false;
		play(1);
		data.tracks[0].requested = true;
		play(0);
		ok &= check(data.tracks[0].running, "A second click cancels the queued stop");
		data.tracks[0].requested = false;
		play(1);
		ok &= check(data.tracks[0].running && !data.tracks[0].requested, "Stop is queued");
		play(0);
		ok &= check(!data.tracks[0].running, "Stop on bar boundary");
		data.tracks[0].requested = true;
		play(4);
		ok &= check(!data.tracks[0].running && play(0) > 0 && data.tracks[0].running, "Launch on next bar");
		ok &= heldNoteGlides();
		ok &= slidNoteHasNoAttack();
		return ok;
	}
}
