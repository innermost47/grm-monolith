// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/rolls/BreathCurveTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include "core/modules/ParameterRegistry.h"
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/PhraseRecorder.h"
#include "core/rolls/PhraseTake.h"
#include "core/rolls/RollSwitch.h"
#include "core/tuning/Tuning.h"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/HeldBreath.h"
#include "support/stage/PhraseStage.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Sound = std::vector<float>;
		constexpr double QUARTER = PhraseStage::QUARTER_SAMPLES;
		constexpr int NOTE = 67;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		double tone(const Sound &x, double hz, double from, double to) // dB, between two quarters
		{
			double re = 0.0, im = 0.0, weight = 0.0;
			const auto first = static_cast<std::size_t>(from * QUARTER), last = std::min(x.size(), static_cast<std::size_t>(to * QUARTER));
			for (auto i = first; i < last; ++i)
			{
				const double w = 0.5 - 0.5 * std::cos(2.0 * PI * static_cast<double>(i - first) / static_cast<double>(last - first)), turn = 2.0 * PI * hz * static_cast<double>(i) / DEFAULT_SAMPLE_RATE;
				re += w * x[i] * std::cos(turn);
				im += w * x[i] * std::sin(turn);
				weight += w;
			}
			return 20.0 * std::log10(2.0 * std::hypot(re, im) / weight + 1e-12);
		}
		double level(const Sound &x, double from, double to)
		{
			double energy = 0.0;
			const auto first = static_cast<std::size_t>(from * QUARTER), last = std::min(x.size(), static_cast<std::size_t>(to * QUARTER));
			for (auto i = first; i < last; ++i)
				energy += static_cast<double>(x[i]) * x[i];
			return 10.0 * std::log10(energy / static_cast<double>(last - first) + 1e-20);
		}
		// The sharpest corner of a wave, which a breath that jumps would leave on it.
		double corner(const Sound &x, double from, double to)
		{
			double most = 0.0;
			for (auto i = static_cast<std::size_t>(from * QUARTER) + 2; i < std::min(x.size(), static_cast<std::size_t>(to * QUARTER)); ++i)
				most = std::max(most, std::abs(static_cast<double>(x[i]) - 2.0 * x[i - 1] + x[i - 2]));
			return most;
		}
		void still(Settings &settings) // one player, who neither trembles nor runs out of air
		{
			const std::string first = ParameterRegistry::modulePrefix(0);
			settings.values[first + "breathing"] = static_cast<float>(EndlessBreath);
			settings.values[first + flutes::VIBRATO_ID] = 0.0f;
			settings.values[first + flutes::LEAP_ID] = 0.0f;
		}
		Phrase held(double quarters)
		{
			Phrase phrase;
			phrase.enabled = phrase.flute = true;
			phrase.length = phrase.loopEnd = quarters;
			phrase.notes = {{0.0, quarters, NOTE, 0.6f}};
			return phrase;
		}
		Sound play(const Phrase &phrase, double quarters, int block = RENDER_BLOCK_SIZE, const char *preset = "Bansuri")
		{
			PhraseStage stage(preset, true, still);
			stage.data->phrases.set({0, 0}, phrase);
			stage.play(0.0, quarters, block);
			return stage.stem; // before the room, which goes on ringing
		}

		bool climbs()
		{
			const double hz = Tuning::noteFrequency(NOTE);
			auto phrase = held(8.0);
			phrase.curve(BREATH_LANE) = {{0.0, 0.5f}, {2.0, 0.5f}, {2.2, 0.85f}, {4.0, 0.85f}, {4.2, 0.5f}, {6.0, 0.5f}, {6.2, 0.0f}};
			const auto x = play(phrase, 8.0), plain = play(held(8.0), 8.0);
			const double own = tone(x, hz, 1.0, 2.0) - tone(x, 2.0 * hz, 1.0, 2.0), up = tone(x, hz, 3.0, 4.0) - tone(x, 2.0 * hz, 3.0, 4.0), back = tone(x, hz, 5.0, 6.0) - tone(x, 2.0 * hz, 5.0, 6.0);
			std::printf("  the note over its octave: %.1f dB, %.1f pushed, %.1f back; %.1f dB without breath, against %.1f\n", own, up, back, level(x, 7.0, 8.0), level(x, 5.0, 6.0));
			bool ok = check(own > 3.0 && up < -3.0 && back > 3.0, "a breath that is written climbs an octave and comes back, on one fingering");
			ok &= check(level(x, 7.0, 8.0) < level(x, 5.0, 6.0) - 40.0, "written down to nothing, it is silent");
			ok &= check(std::abs(level(x, 1.0, 2.0) - level(plain, 1.0, 2.0)) < 0.5, "at its middle, it is the breath the note asks for");
			return ok;
		}

		bool opens()
		{
			auto phrase = held(4.0);
			phrase.curve(LIPS_LANE) = {{0.0, 0.2f}, {2.0, 0.2f}, {2.2, 0.8f}};
			const auto x = play(phrase, 4.0);
			std::printf("  lips: %.1f dB nearly shut, %.1f open\n", level(x, 1.0, 2.0), level(x, 3.0, 4.0));
			return check(level(x, 3.0, 4.0) > level(x, 1.0, 2.0) + 6.0, "the lips that are written make it louder");
		}

		// It starts with what is written there, ends without a corner, and says the same whatever the blocks and wherever one starts.
		bool flows()
		{
			auto loud = held(4.0), soft = loud, step = held(4.0);
			loud.curve(BREATH_LANE) = {{0.0, 0.62f}};
			soft.curve(BREATH_LANE) = {{0.0, 0.3f}};
			step.curve(BREATH_LANE) = {{0.0, 0.3f}, {2.0, 0.3f}, {2.0, 0.62f}};
			const auto steep = play(step, 4.0), over = play(loud, 4.0), under = play(soft, 4.0);
			const double usual = std::max(corner(over, 2.5, 4.0), corner(under, 1.0, 2.0)), at = corner(steep, 1.9, 2.4);
			std::printf("  a breath that leaps: a corner of %.5f, against %.5f in a held note\n", at, usual);
			bool ok = check(at < 1.6 * usual, "a breath that is written upright does not crackle");
			ok &= check(level(over, 0.0, 0.25) > level(under, 0.0, 0.25) + 3.0, "a note starts with the breath written there");
			const auto small = play(step, 3.0, 64), large = play(step, 3.0, 480);
			double apart = 0.0;
			for (std::size_t i = 0; i < std::min(small.size(), large.size()); ++i)
				apart = std::max(apart, std::abs(static_cast<double>(small[i]) - large[i]));
			std::printf("  blocks of 64 and 480: %.2e apart\n", apart);
			return ok & check(apart < 1e-4, "the size of the blocks changes nothing");
		}

		// The same lane on whatever is blown; nothing on a string.
		bool everyWind()
		{
			bool ok = true;
			for (const char *preset : {"Clarinet", "Duduk", "Didgeridoo", "Shakuhachi", "Fujara", "Pan Flute"})
			{
				auto phrase = held(4.0);
				phrase.notes[0].note = 50;
				phrase.curve(BREATH_LANE) = {{0.0, 0.5f}, {2.0, 0.5f}, {2.2, 0.0f}};
				const auto x = play(phrase, 4.0, RENDER_BLOCK_SIZE, preset);
				std::printf("  %-12s %.1f dB, then %.1f\n", preset, level(x, 1.0, 2.0), level(x, 3.0, 4.0));
				ok &= level(x, 1.0, 2.0) > -60.0 && level(x, 3.0, 4.0) < level(x, 1.0, 2.0) - 15.0;
			}
			ok = check(ok, "whatever is blown follows a written breath");
			auto bare = held(2.0), blown = bare;
			bare.notes[0].note = blown.notes[0].note = 50;
			blown.curve(BREATH_LANE) = {{0.0, 0.1f}};
			blown.curve(LIPS_LANE) = {{0.0, 0.1f}};
			return ok & check(play(bare, 2.0, RENDER_BLOCK_SIZE, "Sarod") == play(blown, 2.0, RENDER_BLOCK_SIZE, "Sarod"), "a string does not hear it");
		}

		bool keeps()
		{
			auto data = std::make_unique<SequencerData>(), back = std::make_unique<SequencerData>();
			auto phrase = held(8.0);
			phrase.curve(BREATH_LANE) = {{0.0, 0.5f}, {2.0, 0.8f, 0.4f}};
			phrase.curve(LIPS_LANE) = {{1.0, 0.25f}, {6.0, 0.7f}};
			phrase.locked[LIPS_LANE] = true;
			data->phrases.set({0, 1}, phrase);
			back->fromXml(*data->toXml());
			const auto read = back->phrases.edit({0, 1});
			bool ok = check(read == data->phrases.edit({0, 1}) && back->rollOf({0, 0, 1}) != RollKind::Count, "saved and opened again, both are there");
			// Shorter, then as long again.
			auto cut = phrase;
			PhraseEdit::resize(cut, 4.0);
			const bool shorter = cut.curve(LIPS_LANE).size() == 1;
			PhraseEdit::resize(cut, 8.0);
			ok &= check(shorter && cut.curve(LIPS_LANE) == phrase.curve(LIPS_LANE), "a shorter roll gives them back when it is lengthened");
			const auto clip = PhraseEdit::copy(phrase, PhraseEdit::lane(BREATH_LANE), 0.0, 4.0);
			auto pasted = phrase;
			PhraseEdit::paste(pasted, clip, 4.0);
			ok &= check(pasted.curve(BREATH_LANE).size() > phrase.curve(BREATH_LANE).size() && pasted.curve(LIPS_LANE) == phrase.curve(LIPS_LANE), "copied and pasted alone");

			// From one roll to another and back.
			const SequencerGrid grid{SequencerGrid::signature(4, 4), false};
			auto &steps = data->steps({0, 0, 2});
			const auto piano = RollSwitch::to(RollKind::Piano, &phrase, steps, grid);
			const auto flute = RollSwitch::to(RollKind::Flute, &piano, steps, grid);
			ok &= check(RollSwitch::of(&piano) == RollKind::Piano && RollSwitch::of(&flute) == RollKind::Flute && flute.notes == phrase.notes && flute.curves == phrase.curves, "from one roll to another, nothing is lost");
			return ok;
		}

		// A controller that is blown while a take is on.
		bool records()
		{
			HeldBreath breath;
			PhraseRecorder::Knobs knobs{};
			knobs[0][BREATH_LANE] = &breath.of(0);
			PhraseRecorder recorder(knobs);
			PhraseTake take;
			auto phrase = held(8.0);
			recorder.arm(true);
			recorder.listenTo(1u);
			bool inHand = false;
			for (double song = 0.0; song < 6.0; song += 0.01)
			{
				if (song > 1.0 && song < 3.0)
					breath.blow(0.5 + 0.2 * (song - 1.0), 1u);
				recorder.watch(0, song, song);
				inHand |= recorder.touched(0, BREATH_LANE);
			}
			const bool left = !recorder.touched(0, BREATH_LANE);
			PhraseTouch touch;
			while (recorder.pull(touch))
				take.add(touch, phrase);
			take.finish(phrase);
			const auto &curve = phrase.curve(BREATH_LANE);
			return check(inHand && left && !curve.empty() && std::abs(Phrase::valueAt(curve, 2.0, false) - 0.7f) < 0.02f, "what is blown while recording is written there, and the hand is heard meanwhile");
		}
	}

	bool BreathCurveTest::run()
	{
		bool ok = climbs();
		ok &= opens();
		ok &= flows();
		ok &= everyWind();
		ok &= keeps();
		return ok & records();
	}
}
