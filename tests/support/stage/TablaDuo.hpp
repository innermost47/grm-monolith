// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include <set>
#include "support/stage/SongStage.hpp"
#include "core/feel/FeelReading.h"
#include "core/feel/answer/LiveKeeper.h"

namespace grmtest::editor
{
	constexpr int SITAR = 0, DAYAN = 2, BAYAN = 3;
	constexpr double BAR = 2.0; // seconds, at 120

	// Tablas that follow a sitar played by hand.
	using Added = std::set<std::pair<int, int>>; // 960 to a quarter, key

	struct TablaDuo : SongStage
	{
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();
		TablaDuo()
		{
			auto &presets = processor->getPresetManager();
			for (int i = 0; i < presets.programCount(); ++i)
				if (PresetManager::titleOf(presets.programName(i)) == "Sitar and Tabla")
					processor->edits().choosePreset(i);
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const juce::String prefix("m" + juce::String(m + 1) + "_");
				set(state, prefix + "keyboard", m == SITAR ? 1.0f : 0.0f);
				set(state, prefix + "feel", m == DAYAN || m == BAYAN ? 1.0f : 0.0f);
			}
			auto timing = data.timing();
			timing.tempo = 120.0f;
			timing.meter = SequencerGrid::common;
			data.setTiming(timing);
			hands.settle(400);
			wait(0.1);
		}
		static PatternId of(int track) { return {0, track, 0}; }
		// What a hand wrote: a bar with the deep strokes on one, the answers on the other head.
		void sparse()
		{
			for (int t = 0; t < NUM_MODULES; ++t)
				data.resetPattern(of(t));
			const auto put = [&](int track, int step, int key)
			{
				auto &one = data.steps(of(track))[static_cast<std::size_t>(step)];
				one.note.store(key);
				one.velocity.store(0.7f);
				one.gate.store(true);
			};
			put(BAYAN, 0, 36);
			put(DAYAN, 4, 38);
			put(BAYAN, 8, 36);
			put(DAYAN, 12, 38);
			wait(0.05);
		}
		int struck(int module) const
		{
			int all = 0;
			for (const auto count : processor->padStrokes(module))
				all += static_cast<int>(count);
			return all;
		}
		int struck() const { return struck(DAYAN) + struck(BAYAN); }
		// Bars of music: the hand plays that hard and that fast, or rests.
		void play(double bars, float force, double every = 0.125)
		{
			for (double t = 0.0; t < bars * BAR - 1.0e-6; t += every)
			{
				if (force <= 0.0f)
				{
					wait(every);
					continue;
				}
				const int key = 60 + static_cast<int>(std::lround(t / every)) * 2 % 7;
				hands.down(key, force);
				wait(0.6 * every);
				hands.up(key);
				wait(0.4 * every);
			}
		}
		int strokesIn(double bars, float force, double every = 0.125)
		{
			const int before = struck();
			play(bars, force, every);
			return struck() - before;
		}
		Added added(int track)
		{
			Added all;
			for (const auto &one : processor->getLiveKeeper().shown(track))
				all.insert({static_cast<int>(std::lround(one.at * 960.0)), one.key});
			return all;
		}
		double fullness(int track) const { return FeelReading(state, data).effort(track).value_or(0.0); }
		std::vector<StepValues> steps(int track) const { return stepsOf(data, of(track)); }
		std::size_t written() const
		{
			std::size_t all = 0;
			for (const int track : {DAYAN, BAYAN})
				for (const auto &one : data.steps(of(track)))
					all += one.gate.load() ? 1u : 0u;
			return all;
		}
		void keep(int track)
		{
			processor->viewState().module.store(track);
			wait(0.05);
			press(*editor, ("m" + juce::String(track + 1) + "_pattern_keep").toRawUTF8());
			wait(0.05);
		}
	};
}
