// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/sequencer/NoteLookTest.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/gestures/GestureTargets.h"
#include "core/engine/KeyboardVoices.h"
#include "core/bodies/NetworkSolver.h"
#include "core/rolls/NoteFades.h"
#include "core/rolls/NoteTraits.h"
#include "core/modules/ParameterRegistry.h"
#include "core/rolls/PhraseEdit.h"
#include "core/bodies/ResonatorBank.h"
#include "core/tuning/Tuning.h"
#include "support/render/PresetSound.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	using namespace instrument;

	namespace
	{
		// Hz of its lowest mode, and how fast it dies away before its bridge takes anything.
		std::pair<double, double> lowest(const Model &model, int key)
		{
			const auto bank = std::make_unique<ResonatorBank>();
			bank->setup(model.modules[0], Tuning::noteFrequency(model.temperaments[0].note(key)), DEFAULT_SAMPLE_RATE, false, &model.noteMaps[0]);
			return {bank->getLowestFrequency(), bank->getLowestFade(nullptr)};
		}

		// 1/s, how fast the fundamental of a held key of the first module really dies away, listened to at `hz`.
		double heardFade(const Model &model, int key, double hz)
		{
			const auto voices = std::make_unique<KeyboardVoices>();
			auto &voice = (*voices)[voices->attack(model, key, 0.8, DEFAULT_SAMPLE_RATE)];
			const auto part = [&](double seconds) // its amplitude at hz
			{
				double re = 0.0, im = 0.0;
				const int count = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE);
				for (int i = 0; i < count; ++i)
				{
					const auto out = voice.tick(model);
					const double window = 0.5 - 0.5 * std::cos(2.0 * PI * i / count), turn = 2.0 * PI * hz * i / DEFAULT_SAMPLE_RATE;
					re += window * out.left * std::cos(turn);
					im += window * out.left * std::sin(turn);
				}
				return std::hypot(re, im);
			};
			part(0.2);
			const double early = part(0.4);
			part(0.4);
			const double late = part(0.4);
			return std::log(early / late) / 0.8;
		}
	}

	bool NoteLookTest::run()
	{
		bool ok = true;
		const auto check = [&](bool passed, const char *what)
		{
			std::printf("    [%s] %s\n", passed ? "ok" : "FAIL", what);
			ok &= passed;
		};
		const auto model = std::make_unique<Model>();
		const auto bodies = std::make_unique<SolvedBodies>();
		const auto fades = std::make_unique<NoteFades>();
		const auto solve = [&](const char *preset, double loss = 0.0)
		{
			auto settings = ParameterRegistry::defaults();
			for (const auto &[id, value] : PresetSound::load(preset))
				settings.values[id] = value;
			if (loss > 0.0)
				settings.values["m1_loss"] = static_cast<float>(loss);
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			const auto start = std::chrono::steady_clock::now();
			fades->solve(*model, DEFAULT_SAMPLE_RATE, *bodies);
			std::printf("  %s, solved in %.0f ms\n", preset, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
			return true;
		};

		// What is told is what is heard: a string whose fundamental keeps to itself, and a drum.
		if (!solve("Sarod"))
			return false;
		for (const int key : {55, 60, 67})
		{
			const double told = bodies->fades[0][static_cast<std::size_t>(key)].rate, heard = heardFade(*model, key, lowest(*model, key).first), alone = lowest(*model, key).second;
			std::printf("  Sarod, key %d: %.2f 1/s told, %.2f of them its own, %.2f heard in the voice, whose bridge does not move\n", key, told, alone, heard);
			check(std::abs(alone / heard - 1.0) < 0.05 && told > alone, "a string dies away as it is told, its bridge taking more");
		}
		const auto usual = bodies->fades[0][60];
		if (!solve("Sarod", 2.0 * model->modules[0].loss))
			return false;
		const auto twice = bodies->fades[0][60];
		std::printf("  its loss doubled: %.2f then %.2f 1/s, %.2f told in advance\n", usual.rate, twice.rate, usual.rate + usual.byLoss);
		check(std::abs(twice.rate - usual.rate - usual.byLoss) < 0.02 * twice.rate && usual.byLoss > 0.0f && usual.byLoss < usual.rate, "and as its loss will make it");
		if (!solve("Tabla"))
			return false;
		check(bodies->fades[0][60] == bodies->fades[0][72] && bodies->fades[0][60].rate > usual.rate, "a drum dies away sooner, the same on every key");
		if (!solve("Bansuri"))
			return false;
		check(bodies->fades[0][60].rate == 0.0f, "a breath holds its note");

		// The look of a note, from its velocity, the knobs and the curves.
		Phrase phrase;
		phrase.enabled = true;
		phrase.length = 8.0;
		phrase.notes = {{0.0, 2.0, 60, 1.0f}, {4.0, 2.0, 60, 0.5f}};
		phrase.arrange();
		NoteVoice voice;
		voice.rest[LfoForce] = 0.5f;
		voice.rest[LfoHardness] = 0.25f;
		voice.rest[LfoLoss] = GestureTargets::travel(LfoLoss, 5e-4f);
		voice.rest[LfoPitch] = GestureTargets::travel(LfoPitch, 0.0f);
		voice.fades.fill({2.0f, 2.0f});
		voice.struck = true;
		voice.secondsPerQuarter = 0.5;
		const auto look = [&](std::size_t note, int count = 33) { return NoteTraits::along(phrase, phrase.notes[note], voice, phrase.notes[note].start, phrase.notes[note].end(), count); };
		auto loud = look(0), soft = look(1);
		check(!NoteTraits::moves(phrase, voice) && loud.front().drive > soft.front().drive && loud.front().level == 1.0f && soft.front().level < 1.0f, "a loud note is thicker and denser than a soft one");
		const double fallen = 1.0 - loud.back().level; // 1 s at 2 1/s: 17.4 dB of 40
		check(std::abs(fallen - 17.37 / 40.0) < 0.002 && std::abs(NoteTraits::fall(phrase, phrase.notes[0], voice) - 2.303) < 0.01, "it fades by what it loses");
		auto spread = phrase;
		PhraseEdit::raise(phrase, LfoLoss, 0.0, 2.0, 0.2f, *voice.rest[LfoLoss]);
		check(NoteTraits::moves(phrase, voice) && look(0).back().level < loud.back().level - 0.05f && std::abs(look(1).back().level - soft.back().level) < 1e-4f, "more loss under one note makes this one fade faster, and no other");
		phrase = spread;
		PhraseEdit::raise(phrase, LfoPitch, 1.0, 2.0, GestureTargets::travel(LfoPitch, 3.0f) - *voice.rest[LfoPitch], *voice.rest[LfoPitch]);
		const auto bent = look(0);
		check(std::abs(bent[8].semitones) < 1e-3f && std::abs(bent[24].semitones - 3.0f) < 1e-3f, "it goes where its pitch goes");
		phrase = spread;
		phrase.curve(LfoForce) = {{0.0, 1.0f}, {2.0, 0.0f}};
		const auto struck = look(0);
		voice.struck = false;
		const auto held = look(0);
		check(struck.front().drive == struck.back().drive && held.back().drive < 0.01f && held.front().drive == struck.front().drive, "a stroke keeps the force it had, a breath follows it");

		// Written from the notes: in their stretch, and nowhere else.
		phrase = spread;
		PhraseEdit::raise(phrase, LfoForce, 0.0, 2.0, 0.3f, 0.5f);
		const auto at = [&](double t) { return Phrase::valueAt(phrase.curve(LfoForce), t, false); };
		check(std::abs(at(0.0) - 0.8f) < 1e-5f && std::abs(at(1.999) - 0.8f) < 1e-5f && std::abs(at(2.0) - 0.5f) < 1e-5f && std::abs(at(7.0) - 0.5f) < 1e-5f, "a knob moves while the note lasts");
		PhraseEdit::raise(phrase, LfoForce, 2.0, 4.0, -0.2f, 0.5f);
		PhraseEdit::raise(phrase, LfoForce, 0.0, 2.0, 0.5f, 0.5f);
		check(std::abs(at(1.0) - 1.0f) < 1e-5f && std::abs(at(1.999) - 1.0f) < 1e-3f && std::abs(at(2.0) - 0.3f) < 1e-5f && std::abs(at(3.999) - 0.3f) < 1e-3f && std::abs(at(4.0) - 0.5f) < 1e-5f, "its neighbour keeps its own");
		return ok;
	}
}
