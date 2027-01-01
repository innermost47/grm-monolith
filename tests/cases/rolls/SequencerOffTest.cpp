// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "SequencerOffTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include "support/stage/PhraseStage.h"

namespace grmtest
{
	using namespace instrument;

	namespace
	{
		constexpr double QUARTERS = 4.0;
		constexpr int KEY = 62;

		bool check(bool condition, const std::string &what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what.c_str());
			return condition;
		}

		// Notes, curves and a breath, whatever the roll.
		Phrase written(bool sung)
		{
			Phrase phrase;
			phrase.enabled = phrase.automates = true;
			phrase.voice = sung;
			phrase.notes = {{0.5, 0.5, 50, 0.9f}, {1.5, 1.0, 74, 0.9f}, {3.0, 0.5, 55, 0.4f}};
			phrase.curve(LfoTongue) = {{0.0, 0.1f}, {2.0, 0.9f}, {4.0, 0.2f}};
			phrase.curve(LfoJaw) = {{0.0, 0.9f}, {4.0, 0.1f}};
			phrase.curve(BREATH_LANE) = {{0.0, 0.2f}, {2.0, 1.0f}, {4.0, 0.3f}};
			return phrase;
		}

		// One key held under a track that runs.
		std::vector<float> held(const char *preset, const Phrase *phrase, bool sequencer, bool running)
		{
			PhraseStage stage(preset, true, [&](Settings &settings) { settings.values.at("m1_sequencer") = sequencer ? 1.0f : 0.0f; });
			if (phrase != nullptr)
				stage.data->phrases.set({0, 0}, *phrase);
			stage.data->tracks[0].running.store(running);
			stage.engine->noteOn(KEY, 0.7f);
			return stage.play(0.0, QUARTERS, RENDER_BLOCK_SIZE);
		}

		double apart(const std::vector<float> &a, const std::vector<float> &b)
		{
			double most = 0.0;
			for (std::size_t i = 0; i < std::min(a.size(), b.size()); ++i)
				most = std::max(most, static_cast<double>(std::abs(a[i] - b[i])));
			return most;
		}

		double loudest(const std::vector<float> &sound)
		{
			double most = 0.0;
			for (const float one : sound)
				most = std::max(most, static_cast<double>(std::abs(one)));
			return most;
		}

		bool leavesTheKeysAlone(const char *preset, bool sung)
		{
			const auto phrase = written(sung);
			const auto alone = held(preset, nullptr, false, true);
			const double level = loudest(alone), heard = 1e-4 * level;
			const auto said = [&](const char *what, double most) { return std::string(preset) + ": " + what + " (" + std::to_string(most / level) + " of its peak)"; };
			const double off = apart(alone, held(preset, &phrase, false, true)), stopped = apart(alone, held(preset, &phrase, true, false)),
						 on = apart(alone, held(preset, &phrase, true, true));
			bool ok = check(level > 1e-3 && off < heard, said("with its Sequencer switch off, nothing of the roll reaches the keys", off));
			ok &= check(stopped < heard, said("nor once its track is stopped", stopped));
			return ok & check(on > 0.05 * level, said("and with both on, the roll is heard", on));
		}

		// What a hand hears when it turns the switch off in the middle of a curve.
		bool letsGo()
		{
			PhraseStage stage("Woman Singer", true);
			Phrase curves;
			curves.automates = true;
			curves.curve(LfoTongue) = {{0.0, 0.1f}, {4.0, 0.9f}};
			curves.curve(LfoJaw) = {{0.0, 0.9f}, {4.0, 0.2f}};
			stage.data->phrases.set({0, 0}, curves);
			stage.engine->noteOn(KEY, 0.7f);
			const auto before = stage.play(0.0, 2.0, RENDER_BLOCK_SIZE);
			stage.model->modules[0].sequencerEnabled = false;
			stage.engine->updateModel(*stage.model);
			const auto after = stage.play(2.0, 2.0, RENDER_BLOCK_SIZE);
			GestureFrame frame;
			stage.player.gestures(0, 4.0, frame);
			const auto step = [](const std::vector<float> &sound, std::size_t from)
			{
				double most = 0.0;
				for (std::size_t i = std::max<std::size_t>(from, 2); i < sound.size(); ++i)
					most = std::max(most, std::abs(static_cast<double>(sound[i]) - 2.0 * sound[i - 1] + sound[i - 2]));
				return most;
			};
			const double sung = std::max(step(before, before.size() / 2), step(after, after.size() / 2)), moved = step(after, 0);
			return check(!frame.moved[LfoTongue] && moved < 2.0 * sung, "turned off under a key that is held, the mouth goes back to its knobs without a click (" + std::to_string(moved / sung) + " times the edges of the voice)");
		}
	}

	bool SequencerOffTest::run()
	{
		bool ok = leavesTheKeysAlone("Woman Singer", true);
		ok &= leavesTheKeysAlone("Concert Flute", false);
		ok &= leavesTheKeysAlone("Didgeridoo", false);
		return ok & letsGo();
	}
}
