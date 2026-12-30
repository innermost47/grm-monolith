// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The artist stops dead on the sitar: the tablas answer, leave the floor, and go along again. What is seen of it, its knob, and all that may
// happen in the middle.
#include <algorithm>
#include <cmath>
#include "core/feel/AttackField.h"
#include "core/feel/answer/ExchangeConstants.hpp"
#include "core/feel/MirrorConstants.hpp"
#include "support/stage/TablaDuo.hpp"
#include "widgets/feel/FeelModuleBlock.h"
#include "widgets/knobs/ParamKnob.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	using Floor = FeelMirror::Floor;
	constexpr double QUARTER = BAR / 4.0;
	const std::vector<std::pair<double, float>> FIGURE{{0.0, 0.95f}, {0.5, 0.6f}, {1.0, 0.85f}, {1.5, 0.6f}, {1.75, 0.7f}, {2.5, 0.95f}, {3.0, 0.7f}, {3.25, 0.85f}};

	struct Soloing : TablaDuo
	{
		explicit Soloing(float open = exchange::SHARE)
		{
			sparse();
			for (const char *prefix : {"m3_", "m4_"})
			{
				set(state, juce::String(prefix) + exchange::ID, open);
				set(state, juce::String(prefix) + "feel_loose", 0.0f);
			}
			hands.settle(400);
		}
		// Bars of a figure by hand, the last one cut there.
		void figure(int bars, double cut)
		{
			for (int bar = 0; bar < bars; ++bar)
			{
				double at = 0.0;
				for (const auto &[beat, force] : FIGURE)
				{
					if (bar + 1 == bars && beat >= cut)
						return;
					wait(beat * QUARTER - at);
					hands.down(60 + static_cast<int>(4.0 * beat) % 7, force);
					wait(0.1);
					hands.up(60 + static_cast<int>(4.0 * beat) % 7);
					at = beat * QUARTER + 0.1;
				}
				wait(BAR - at);
			}
		}
		Floor floor() const { return data.feel.floor(DAYAN); }
		bool answers(double within = 1.5 * BAR) { return reaches(Floor::Answers, within) && strikes(2, BAR + within); }
		bool reaches(Floor wanted, double within)
		{
			for (double t = 0.0; t < within; t += 0.02)
			{
				if (floor() == wanted)
					return true;
				wait(0.02);
			}
			return false;
		}
		bool strikes(int count, double within)
		{
			const int from = struck();
			for (double t = 0.0; t < within && struck() < from + count; t += 0.02)
				wait(0.02);
			return struck() >= from + count;
		}
		int shown()
		{
			auto &keeper = processor->getLiveKeeper();
			return keeper.shown(DAYAN).answered + keeper.shown(BAYAN).answered;
		}
		juce::String said()
		{
			const auto *block = named<FeelModuleBlock>(*editor, "m3_feel block");
			return block != nullptr ? block->said().joinIntoString(" ") : juce::String();
		}
	};

	// Question, answer, and he takes the floor again.
	void converse(const char *picture)
	{
		Soloing s;
		showView(*s.processor, *s.editor, MainView::Feel);
		s.playing(true);
		s.figure(4, 2.9);
		check(s.reaches(Floor::Answers, BAR), "he stops dead in the middle of a phrase: the tablas take the floor");
		const int from = s.struck();
		s.wait(0.06);
		check(s.said().contains("answers Sitar"), "the view says so");
		const auto a = s.steps(DAYAN), b = s.steps(BAYAN);
		int seen = 0;
		for (double t = 0.0; t < 2.0 * BAR && s.floor() == Floor::Answers; t += 0.02)
		{
			s.wait(0.02);
			seen = std::max(seen, s.shown());
			if (picture != nullptr && seen >= 4 && s.floor() == Floor::Answers)
			{
				preview(*s.editor, picture);
				picture = nullptr;
			}
		}
		const int answered = s.struck() - from;
		std::printf("    %d strokes in the answer, %d of them seen on the tracks\n", answered, seen);
		check(answered >= 4 && answered <= 13 && seen >= 4 && std::abs(seen - answered) <= 1, "one stroke for each of his, and each is seen on its track");
		s.wait(0.06);
		const auto waits = s.said();
		const int before = s.struck();
		s.wait(0.5);
		check(s.floor() == Floor::Leaves && waits.contains("waits for Sitar") && s.struck() == before && s.shown() == 0, "then they leave him the floor, in silence, and the view says so");
		s.keep(DAYAN);
		s.keep(BAYAN);
		const auto same = [&](int track, const std::vector<StepValues> &was)
		{
			const auto now = s.steps(track);
			int more = 0;
			for (std::size_t i = 0; i < now.size(); ++i)
				more += now[i].gate && !was[i].gate ? 1 : 0;
			return more <= 8;
		};
		check(same(DAYAN, a) && same(BAYAN, b) && s.shown() == 0, "Keep does not take the answer into the score");
		showView(*s.processor, *s.editor, MainView::Feel);
		s.figure(1, 9.0);
		s.wait(0.05);
		check(s.floor() == Floor::Shared && s.struck() > before && !s.said().contains("Sitar "), "he plays again: so do they, with him");
	}

	// Whatever happens in the middle: nothing stays silent, nothing sticks.
	void isCut()
	{
		const std::vector<std::pair<const char *, std::function<void(Soloing &)>>> cuts{
			{"its knobs turned right down", [](Soloing &s) { set(s.state, juce::String("m3_") + exchange::ID, 0.0f); set(s.state, juce::String("m4_") + exchange::ID, 0.0f); }},
			{"Feel switched off", [](Soloing &s) { set(s.state, "m3_feel", 0.0f); set(s.state, "m4_feel", 0.0f); }},
			{"Mirror turned right down", [](Soloing &s) { set(s.state, juce::String("m3_") + mirror::ID, 0.0f); set(s.state, juce::String("m4_") + mirror::ID, 0.0f); }},
			{"Stop, then Play", [](Soloing &s) { s.playing(false); s.wait(0.3); s.playing(true); }},
			{"another tempo", [](Soloing &s) { auto timing = s.data.timing(); timing.tempo = 150.0f; s.data.setTiming(timing); s.wait(3.0 * BAR); }},
			{"other bars", [](Soloing &s) { auto timing = s.data.timing(); timing.meter = 304; s.data.setTiming(timing); }}};
		for (const auto &[what, cut] : cuts)
		{
			Soloing s(1.0f);
			s.playing(true);
			s.figure(3, 2.9);
			const bool began = s.answers();
			cut(s);
			s.wait(0.1);
			const bool free = s.floor() == Floor::Shared;
			const int from = s.struck();
			s.wait(2.0 * BAR);
			std::printf("    %s: began %d, free %d, %d strokes in two bars\n", what, began ? 1 : 0, free ? 1 : 0, s.struck() - from);
			check(began && free && s.struck() - from >= 4, what);
		}
		{
			Soloing s(1.0f);
			s.playing(true);
			s.figure(3, 2.9);
			const bool began = s.answers();
			for (const int t : {DAYAN, BAYAN})
				s.data.tracks[static_cast<std::size_t>(t)].mute.store(true);
			s.wait(0.1);
			const int from = s.struck();
			s.wait(BAR);
			const bool silent = s.struck() == from;
			for (const int t : {DAYAN, BAYAN})
				s.data.tracks[static_cast<std::size_t>(t)].mute.store(false);
			s.wait(2.0 * BAR);
			check(began && silent && s.struck() > from, "their tracks muted: silent at once, and back when they are let play");
		}
	}

	// The knob, in the view: seen, grey where it does nothing, turned, taken back, saved.
	void knob()
	{
		Soloing s;
		showView(*s.processor, *s.editor, MainView::Feel);
		s.wait(0.1);
		const auto find = [&](int module) { return control<ParamKnob>(*s.editor, "m" + juce::String(module + 1) + "_" + exchange::ID); };
		auto *mine = find(DAYAN), *most = control<ParamKnob>(*s.editor, "m3_feel_max");
		check(mine != nullptr && mine->isShowing() && mine->isEnabled() && mine->getWidth() == most->getWidth() && mine->getSlider().getHeight() == most->getSlider().getHeight(), "its knob is there, as large as the others");
		if (mine == nullptr)
			return;
		check(find(SITAR)->isShowing() && !find(SITAR)->isEnabled(), "a sitar has none: grey");
		set(s.state, "m1_feel", 1.0f);
		set(s.state, juce::String("m3_") + mirror::ID, 0.0f);
		s.wait(0.1);
		check(!find(SITAR)->isEnabled() && !mine->isEnabled(), "nor has it when it follows, nor a tabla that lets no rhythm in");
		set(s.state, "m1_feel", 0.0f);
		set(s.state, juce::String("m3_") + mirror::ID, mirror::SHARE);
		s.wait(0.1);
		const auto value = [](juce::AudioProcessorValueTreeState &state) { return state.getRawParameterValue(juce::String("m3_") + exchange::ID)->load(); };
		check(mine->isEnabled(), "it is given back with the rhythm");
		pullMouse(mine->getSlider(), {0.0f, 400.0f});
		check(value(s.state) == 0.0f, "pulled right down");
		s.processor->edits().move(false);
		s.wait(0.05);
		check(std::abs(value(s.state) - exchange::SHARE) < 1.0e-6f, "one undo gives it back");
		set(s.state, juce::String("m3_") + exchange::ID, 0.8f);
		juce::MemoryBlock saved;
		s.processor->getStateInformation(saved);
		auto again = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("solo-again"));
		again->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		check(std::abs(value(again->getAPVTS()) - 0.8f) < 1.0e-6f, "a session keeps it");
	}
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	converse(argc > 1 ? argv[1] : nullptr);
	isCut();
	knob();
	std::printf("%d failure(s)\n", failures);
	return failures == 0 ? 0 : 1;
}
