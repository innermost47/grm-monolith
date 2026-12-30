// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The rhythm of the artist comes into the one of the tablas, as the artist meets it: a figure played by hand on the sitar is taken up, stays,
// gives way to another one, can be kept or refused; a pulse that floats, a dead stop.
#include <algorithm>
#include <cmath>
#include <functional>
#include "support/stage/TablaDuo.hpp"
#include "core/feel/AttackField.h"
#include "support/reference/TestPart.h"
#include "core/feel/FigureHold.h"
#include "core/feel/MirrorConstants.hpp"
#include "core/feel/answer/ExchangeConstants.hpp"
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

	using Beats = std::vector<std::pair<double, float>>; // quarters in the bar, force
	const Beats FIGURE{{0.0, 0.95f}, {0.75, 0.7f}, {1.5, 0.95f}, {2.5, 0.75f}, {3.25, 0.9f}}, OTHER{{0.0, 0.8f}, {0.5, 0.95f}, {1.75, 0.9f}, {2.25, 0.95f}, {3.5, 0.75f}};
	constexpr double QUARTER = BAR / 4.0, HELD = 0.1; // seconds

	struct Mirrored : TablaDuo
	{
		int stroke = 0;
		explicit Mirrored(float mirror = mirror::SHARE)
		{
			sparse();
			for (const char *prefix : {"m3_", "m4_"})
			{
				set(state, juce::String(prefix) + mirror::ID, mirror);
				set(state, juce::String(prefix) + exchange::ID, 0.0f); // only what its rhythm becomes: the answers are in SoloUiTests
			}
			hands.settle(400);
		}
		// Bars of a figure by hand, never twice the same: some milliseconds, some force.
		void figure(const Beats &beats, int bars, const std::function<void(int)> &eachBar = {})
		{
			for (int bar = 0; bar < bars; ++bar)
			{
				double at = 0.0;
				for (const auto &[beat, force] : beats)
				{
					const double due = beat * QUARTER + (beat > 0.0 ? 0.008 * std::sin(12.9898 * stroke) : 0.0);
					wait(due - at);
					hands.down(60 + 2 * (stroke % 4), std::min(1.0f, force * static_cast<float>(1.0 + 0.06 * std::sin(78.233 * stroke))));
					wait(HELD);
					hands.up(60 + 2 * (stroke % 4));
					at = due + HELD;
					++stroke;
				}
				wait(BAR - at);
				if (eachBar)
					eachBar(bar);
			}
		}
		bool mirrors() const { return data.feel.mirrors(DAYAN) == SITAR; }
		int accents()
		{
			return processor->getLiveKeeper().shown(DAYAN).accented + processor->getLiveKeeper().shown(BAYAN).accented;
		}
		Added all()
		{
			auto both = added(DAYAN);
			for (const auto &one : added(BAYAN))
				both.insert({one.first, one.second + 128});
			return both;
		}
		// Of the strokes added off the beats of the score, how many fall with his figure.
		double with(const Beats &beats)
		{
			const auto strokes = all();
			const auto joins = std::count_if(strokes.begin(), strokes.end(), [&](const auto &one) { return std::any_of(beats.begin(), beats.end(), [&](const auto &beat) { return std::abs(one.first - 960.0 * beat.first) < 1.0; }); });
			return strokes.empty() ? 0.0 : static_cast<double>(joins) / static_cast<double>(strokes.size());
		}
		int covered(const Beats &beats)
		{
			const auto strokes = all();
			return static_cast<int>(std::count_if(beats.begin(), beats.end(), [&](const auto &beat) { return std::any_of(strokes.begin(), strokes.end(), [&](const auto &one) { return std::abs(one.first - 960.0 * beat.first) < 1.0; }); }));
		}
	};

	// He plays one figure, again and again.
	void isTakenUp()
	{
		Mirrored s, deaf(0.0f);
		s.playing(true);
		deaf.playing(true);
		const auto a = s.steps(DAYAN), b = s.steps(BAYAN);
		int first = -1, least = 99;
		s.figure(FIGURE, 6, [&](int bar)
				 {
					 if (first < 0 && s.mirrors())
						 first = bar + 1;
					 if (first > 0 && bar > first) // a whole bar with it
						 least = std::min(least, s.covered(FIGURE));
				 });
		deaf.figure(FIGURE, 6);
		std::printf("    taken up after %d bars; %.0f %% of the added strokes fall with it, %d of its places; the other tablas, knob at zero: %.0f %%, %d. %d written strokes lean on it\n", first, 100.0 * s.with(FIGURE), s.covered(FIGURE), 100.0 * deaf.with(FIGURE),
					deaf.covered(FIGURE), s.accents());
		check(first >= 2 && first <= 3, "played two or three times, the figure is taken up, and not before");
		check(s.covered(FIGURE) >= 3 && s.with(FIGURE) > deaf.with(FIGURE) + 0.15, "the added strokes gather around it");
		std::printf("    from then on, %d of its places at least, bar after bar\n", least);
		check(least >= 3 && least < 99, "once taken up it is held: its places do not come and go");
		check(s.accents() > 0 && s.steps(DAYAN) == a && s.steps(BAYAN) == b, "the written ones change their force only, and the score does not move");
		check(!deaf.mirrors() && deaf.accents() == 0, "the knob at zero: none of it");
		// He plays elsewhere for a bar, then insists on another figure.
		s.figure(FIGURE, 1);
		auto close = FIGURE;
		close[3].first = 2.75;
		const auto name = s.data.feel.figureIdentity(DAYAN);
		s.figure(close, 1);
		s.figure(FIGURE, 1);
		check(s.mirrors() && s.data.feel.figureIdentity(DAYAN) == name, "one bar a little beside it: it stays");
		int changed = -1, holes = 0;
		s.figure(OTHER, 7, [&](int bar)
				 {
					 holes += s.mirrors() ? 0 : 1;
					 if (changed < 0 && s.data.feel.figureIdentity(DAYAN) != name)
						 changed = bar + 1;
				 });
		std::printf("    another figure: in its place after %d bars, %d bars without any; %.0f %% of the added strokes with it, %d of its places\n", changed, holes, 100.0 * s.with(OTHER), s.covered(OTHER));
		check(changed >= 2 && changed <= 5 && holes == 0 && s.covered(OTHER) >= 3, "another one that insists takes its place, without a hole");
		// He stops.
		int stays = 0;
		bool on = true;
		for (int bar = 0; bar < 14; ++bar)
		{
			s.play(1.0, 0.0f);
			on &= s.mirrors();
			stays += on ? 1 : 0;
		}
		std::printf("    he stops: it stays %d bars\n", stays);
		check(stays >= 3 && stays <= 11 && !s.mirrors() && s.accents() == 0, "he stops: it stays for some bars, then the rhythm goes back to itself");
	}

	// Once is nothing.
	void onceIsNothing()
	{
		Mirrored s;
		s.playing(true);
		bool any = false;
		const auto look = [&](int) { any |= s.mirrors(); };
		s.figure(FIGURE, 1, look);
		s.figure(OTHER, 1, look);
		s.figure({{0.5, 0.8f}, {1.0, 0.9f}, {2.0, 0.7f}, {3.75, 0.9f}}, 1, look);
		s.figure({{0.0, 0.9f}, {1.25, 0.8f}, {2.75, 0.9f}}, 1, look);
		check(!any && s.accents() == 0, "a figure played once changes nothing");
	}

	// What was found pleases: the button writes it, its accents too.
	void isKept(const char *picture)
	{
		Mirrored s;
		s.playing(true);
		s.figure(FIGURE, 6);
		if (picture != nullptr)
		{
			s.processor->viewState().openTracks.store(OpenTracks::BY_HAND | 1 << DAYAN | 1 << BAYAN);
			s.wait(0.1);
			preview(*s.editor, picture);
			showView(*s.processor, *s.editor, MainView::Feel);
			s.figure(FIGURE, 1);
			preview(*s.editor, juce::String(picture).replace(".png", "_feel.png"));
			showView(*s.processor, *s.editor, MainView::Overview);
		}
		s.playing(false);
		s.wait(0.1);
		const auto before = std::pair(s.steps(DAYAN), s.steps(BAYAN));
		std::vector<std::pair<int, LiveTurn::Note>> accents;
		for (const int track : {DAYAN, BAYAN})
		{
			const auto &turn = s.processor->getLiveKeeper().shown(track);
			for (int i = 0; i < turn.accented; ++i)
				accents.push_back({track, turn.accents[static_cast<std::size_t>(i)]});
		}
		const auto added = s.all().size();
		s.keep(DAYAN);
		bool found = true;
		std::size_t written = s.written();
		for (const auto &[track, one] : accents)
		{
			const auto id = TablaDuo::of(track);
			if (const auto phrase = s.data.phrases.get(id); phrase != nullptr && phrase->enabled)
				found &= std::any_of(phrase->notes.begin(), phrase->notes.end(), [&one = one](const auto &note) { return note.note == one.key && std::abs(note.start - one.at) < 1.0e-6 && std::abs(note.velocity - one.velocity) < 1.0e-4f; });
			else
				found &= std::abs(s.data.steps(id)[static_cast<std::size_t>(std::lround(4.0 * one.at))].velocity.load() - one.velocity) < 1.0e-4f;
		}
		std::printf("    kept: %zu added strokes, %zu accents\n", added, accents.size());
		check(!accents.empty() && found && (written > 4 || s.data.phrases.enabled(TablaDuo::of(DAYAN)) || s.data.phrases.enabled(TablaDuo::of(BAYAN))), "one press writes the rhythm that was found, with its accents");
		s.playing(true);
		s.figure(FIGURE, 4);
		const int twice = s.accents();
		std::printf("    played again over it: %d written strokes pushed further\n", twice);
		check(twice == 0, "once written, its accents are not laid on it a second time");
		s.playing(false);
		s.processor->edits().move(false);
		s.wait(0.05);
		check(std::pair(s.steps(DAYAN), s.steps(BAYAN)) == before && !s.data.phrases.enabled(TablaDuo::of(DAYAN)), "one undo gives the pattern back, stroke for stroke");
		set(s.state, "m3_feel", 0.0f);
		set(s.state, "m4_feel", 0.0f);
		s.playing(true);
		s.figure(FIGURE, 3);
		const int from = s.struck();
		s.figure(FIGURE, 2);
		check(std::abs(s.struck() - from - 8) <= 1 && s.accents() == 0 && s.all().empty(), "Feel off: the pattern, exactly");
	}

	// His pulse floats: what is not the rhythm itself goes away.
	void floats()
	{
		Mirrored s, deaf(0.0f);
		int counts[2][2]{};
		int which = 0;
		for (auto *one : {&s, &deaf})
		{
			one->playing(true);
			one->play(5.0, 0.95f);
			counts[which][0] = one->strokesIn(2.0, 0.95f);
			double left = 6.0 * BAR;
			int from = one->struck();
			for (int i = 0; left > 0.0; ++i)
			{
				if (left > 2.0 * BAR)
					from = one->struck();
				const double gap = std::min(left, 0.13 + 0.05 * std::sin(12.9898 * i) + 0.05 * std::sin(78.233 * i));
				one->hands.down(60 + i % 5, 0.95f);
				one->wait(0.6 * gap);
				one->hands.up(60 + i % 5);
				one->wait(0.4 * gap);
				left -= gap;
			}
			counts[which++][1] = one->struck() - from;
		}
		std::printf("    square, then floating, two bars: %d then %d strokes; knob at zero: %d then %d\n", counts[0][0], counts[0][1], counts[1][0], counts[1][1]);
		check(counts[0][0] >= 14, "he plays square: the ornaments are there");
		check(counts[0][1] < counts[1][1] && counts[0][1] >= 7, "he floats: they leave, and what is written stays to land on");
	}

	// Stopped dead, or left to die.
	void stops()
	{
		for (const bool dead : {true, false})
		{
			Mirrored s;
			s.playing(true);
			s.play(5.0, 0.95f);
			s.play(0.25, 0.95f); // the first beat of a bar
			if (!dead)
				s.hands.down(67, 0.95f); // it is held, and dies by itself
			s.wait(0.30);
			const int from = s.struck();
			s.wait(BAR * 0.75 - 0.30 - 0.06);
			const int silence = s.struck() - from;
			s.wait(BAR + 0.06);
			const int back = s.struck() - from - silence;
			s.hands.up(67);
			std::printf("    %s: %d strokes before the next first beat, %d in the bar after\n", dead ? "stopped dead" : "a note held", silence, back);
			check(dead ? silence == 0 : silence > 0, dead ? "he stops dead: the tablas stop with him, to the next first beat" : "he lets a note ring: they go on");
			check(back >= 3, "then the rhythm is there");
		}
	}

	// He plays twice as fast, then half as fast: the rhythm of the tablas goes along, from a first beat, and the tempo does not.
	void gait()
	{
		Mirrored s, deaf(0.0f);
		const auto of = [](Mirrored &one) { return one.data.feel.gait(DAYAN); };
		const auto until = [&](Mirrored &one, int wanted, double every, int most)
		{
			for (int bar = 1; bar <= most; ++bar)
			{
				one.play(1.0, 0.5f, every);
				if (of(one) == wanted)
					return bar;
			}
			return most + 1;
		};
		showView(*s.processor, *s.editor, MainView::Feel);
		s.playing(true);
		const auto score = std::pair(s.steps(DAYAN), s.steps(BAYAN));
		const float tempo = s.data.timing().tempo;
		s.play(4.0, 0.5f, 0.25);
		check(of(s) == 0, "eighths: the rhythm as it is written");
		const int twice = until(s, 1, 0.125, 4);
		s.play(1.0, 0.5f, 0.125);
		const auto strokes = s.all();
		int there = 0;
		for (const auto &[at, key] : {std::pair{480, 38}, {960, 164}, {1440, 38}, {2400, 38}, {3360, 38}})
			there += static_cast<int>(strokes.count({at, key}));
		const auto said = named<FeelModuleBlock>(*s.editor, "m3_feel block")->said().joinIntoString(" ");
		std::printf("    sixteenths: twice as fast after %d bars, %d strokes of the doubled rhythm of 5; the view says: %s\n", twice, there, said.toRawUTF8());
		check(twice <= 2 && there >= 4, "sixteenths: from the next first beats, the rhythm goes twice as fast");
		check(said.contains("x2") || said.contains("double time"), "and the view says so");
		s.play(0.25, 0.5f, 0.02);
		s.wait(0.75 * BAR);
		check(of(s) == 1, "a flourish and a breath change nothing");
		const int back = until(s, 0, 0.25, 4);
		const int half = until(s, -1, 0.5, 5);
		s.play(1.0, 0.5f, 0.5);
		const int receding = s.accents();
		s.play(3.0, 0.5f, 0.5); // the loop comes round again and again
		const int still = of(s) < 0 ? s.accents() : 0;
		std::printf("    back after %d bars, half as fast after %d, %d written strokes recede, %d three bars later\n", back, half, receding, still);
		check(back <= 2, "eighths again: so is the rhythm");
		check(half <= 3 && receding >= 1 && still >= 1, "quarters: it breathes half as fast, what is between is brushed");
		check(std::pair(s.steps(DAYAN), s.steps(BAYAN)) == score && s.data.timing().tempo == tempo, "the score and the tempo have not moved");
		int stays = 0;
		for (; stays < 8 && of(s) != 0; ++stays)
			s.wait(BAR);
		check(stays >= 1 && stays <= 5, "he stops: it goes back to itself");
		deaf.playing(true);
		deaf.play(4.0, 0.5f, 0.125);
		check(of(deaf) == 0, "the knob at zero: never");

		// What pleases is kept, once.
		until(s, 1, 0.125, 5);
		s.play(1.0, 0.5f, 0.125);
		s.playing(false);
		s.wait(0.1);
		s.keep(DAYAN);
		const bool kept = s.written() > 4 || s.data.phrases.enabled(TablaDuo::of(DAYAN)) || s.data.phrases.enabled(TablaDuo::of(BAYAN));
		s.processor->edits().move(false);
		s.wait(0.05);
		check(kept && std::pair(s.steps(DAYAN), s.steps(BAYAN)) == score, "one press writes it, one undo takes it back");
	}

	// The same phrase that grows, under a light hand, a common one and a heavy one: the tablas hear the sound, not the numbers of the keys.
	void isHeardByItsSound()
	{
		for (const float force : {0.25f, 0.45f, 0.65f})
		{
			Mirrored s;
			s.playing(true);
			s.play(6.0, force, 0.25);
			const double usual = s.data.feel.lift(DAYAN);
			s.play(3.0, std::min(1.0f, 1.5f * force), 0.125);
			const double grown = s.data.feel.lift(DAYAN), full = s.data.feel.fullness(DAYAN);
			std::printf("    force %.2f: carried %+.2f, then %+.2f when it grows (fullness %.2f)\n", force, usual, grown, full);
			check(s.data.feel.hearsSound(SITAR) && grown > usual + 0.4 && full > 0.2, "played harder and faster than usual, the tablas go along");
		}
		Mirrored s;
		set(s.state, "m1_out_mix", 0.0f);
		s.wait(0.2);
		s.playing(true);
		s.play(4.0, 0.9f);
		check(s.data.feel.source(SITAR).presence() < 0.05, "a sitar turned right down leads nobody");
	}

	// The knob, in the view: seen, turned, taken back, saved, learned.
	void knob()
	{
		Mirrored s;
		showView(*s.processor, *s.editor, MainView::Feel);
		s.wait(0.1);
		const auto find = [&](const char *id) { return control<ParamKnob>(*s.editor, juce::String("m3_") + id); };
		auto *mine = find(mirror::ID), *most = find("feel_max");
		check(mine != nullptr && mine->isShowing() && mine->isEnabled() && mine->getSlider().getBounds().getHeight() == most->getSlider().getBounds().getHeight() && mine->getWidth() == most->getWidth(), "its knob is there, as large as the others");
		if (mine == nullptr)
			return;
		const auto value = [&] { return s.state.getRawParameterValue(juce::String("m3_") + mirror::ID)->load(); };
		pullMouse(mine->getSlider(), {0.0f, 400.0f});
		check(value() == 0.0f, "pulled right down: nothing of it");
		s.processor->edits().move(false);
		s.wait(0.05);
		check(std::abs(value() - mirror::SHARE) < 1.0e-6f, "one undo gives it back");
		set(s.state, juce::String("m3_") + mirror::ID, 0.8f);
		juce::MemoryBlock saved;
		s.processor->getStateInformation(saved);
		auto again = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("mirror-again"));
		again->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		check(std::abs(again->getAPVTS().getRawParameterValue(juce::String("m3_") + mirror::ID)->load() - 0.8f) < 1.0e-6f, "a session keeps it");
		s.playing(true);
		s.figure(FIGURE, 5);
		const auto said = named<FeelModuleBlock>(*s.editor, "m3_feel block")->said().joinIntoString(" ");
		std::printf("    the view says: %s\n", said.toRawUTF8());
		check(said.contains("mirrors Sitar"), "and the view says whose rhythm it plays with");
	}
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	TestPart part;
	const bool shared = argc > 2 && juce::String(argv[1]) == "--part";
	if (shared && !part.read(argv[2]))
		return 1;
	const char *picture = argc > 1 && !shared ? argv[1] : nullptr;
	int scene = 0;
	const auto run = [&](const auto &play) { if (part.holds(scene++)) play(); };
	run(isTakenUp);
	run([&] { isKept(picture); });
	run(floats);
	run([] { stops(); onceIsNothing(); knob(); });
	run([] { gait(); isHeardByItsSound(); });
	std::printf("%d failure(s)\n", failures);
	return failures == 0 ? 0 : 1;
}
