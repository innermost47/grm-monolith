// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/BodyConstants.hpp"
#include "core/BodyDesigns.h"
#include "core/StringSetConstants.hpp"
#include "support/EditorHarness.hpp"
#include "widgets/BodyView.h"
#include "widgets/InstrumentMenu.h"
#include "widgets/ResponseView.h"
#include <cstdio>
#include <map>
#include <set>

using namespace grmtest::editor;
using namespace instrument;

// The body of a string: a menu builds the instrument, its drawing is pulled by the mouse, and its page shows what it sends.
namespace
{
	constexpr float STEP = 0.12f;		 // of the knob's whole travel
	constexpr float FOLLOWS = 0.6f;		 // of the way the mouse went, at least: a handle that is pulled goes along
	constexpr float FOLLOWS_FINE = 0.05f; // the same where the drawing moves too little for a hand: it pulls a longer lever
	constexpr float SEEN = 0.7f;		 // px a handle moves for that step, at least: the drawing shows what the knob does
	constexpr double SOLVED_WITHIN = 8.0; // s
	constexpr double RATE = 48000.0;
	constexpr int MOMENTS = 10;
	const std::vector<juce::String> WOODEN{"size", "tension", "pos", "pickup", "thickness", "body_width", "body_hole", "body_seat", "body_arch", "body_thickness", "body_depth", "body_bridge"};

	struct Bench
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("body-test"));
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();
		GrmMonolithPluginEditor editor{*processor};
		juce::AudioBuffer<float> audio{juce::jmax(2, processor->getTotalNumOutputChannels()), 512};

		Bench()
		{
			processor->setRateAndBufferSizeDetails(RATE, audio.getNumSamples());
			processor->prepareToPlay(RATE, audio.getNumSamples());
			editor.setTopLeftPosition(-20000, 0); // what is not on a screen does not move
			editor.setOpaque(true);
			editor.addToDesktop(0);
			editor.setVisible(true);
			processor->viewState().sequencer.store(false); // the whole drawing
			showView(*processor, editor, MainView::Focus);
		}
		float plain(const juce::String &id) const { return state.getRawParameterValue(id)->load(); }
		float share(const juce::String &id) const { return state.getParameter(id)->getValue(); }
		void turn(const juce::String &id, float share) { state.getParameter(id)->setValueNotifyingHost(share); }
		bool pick(const juce::String &id, int choice)
		{
			auto *menu = control<InstrumentMenu>(editor, id);
			if (menu == nullptr)
				return false;
			menu->choose(choice);
			frames(editor);
			return true;
		}
		// Where the drawing says its handle is, once painted again.
		std::optional<juce::Point<float>> handle(const juce::String &suffix)
		{
			auto *body = named<BodyView>(editor, "m1_body");
			if (body == nullptr)
				return std::nullopt;
			frames(editor);
			body->createComponentSnapshot(body->getLocalBounds());
			return body->handleOf(suffix);
		}
		// The loudest of a note, once its body is solved.
		float play(int note)
		{
			const auto start = juce::Time::getMillisecondCounterHiRes();
			juce::MidiBuffer none;
			do
			{
				processor->processBlock(audio, none);
				frames(editor, 1);
				juce::Thread::sleep(5);
			} while (juce::Time::getMillisecondCounterHiRes() - start < 700.0);
			float loudest = 0.0f;
			for (int block = 0; block < 60; ++block)
			{
				juce::MidiBuffer midi;
				if (block == 0)
					midi.addEvent(juce::MidiMessage::noteOn(1, note, 0.8f), 0);
				if (block == 50)
					midi.addEvent(juce::MidiMessage::noteOff(1, note), 0);
				processor->processBlock(audio, midi);
				loudest = juce::jmax(loudest, audio.getMagnitude(0, audio.getNumSamples()));
			}
			for (int block = 0; block < 200; ++block) // quiet again
				processor->processBlock(audio, none);
			return loudest;
		}
	};

	bool differ(const juce::Image &one, const juce::Image &other)
	{
		for (int y = 0; y < one.getHeight(); ++y)
			for (int x = 0; x < one.getWidth(); ++x)
				if (one.getPixelAt(x, y) != other.getPixelAt(x, y))
					return true;
		return false;
	}

	bool builds(Bench &bench)
	{
		bool ok = true;
		for (int set = ClassicalGuitar; set < StringSetCount; ++set)
		{
			set == ClassicalGuitar ? (void)bench.turn("m1_size", 0.9f) : (void)bench.turn("m1_loss", 0.9f); // whatever was there before
			const auto &built = courses::INSTRUMENTS[set];
			bool same = bench.pick("m1_string_set", set) && juce::roundToInt(bench.plain("m1_string_set")) == set && juce::roundToInt(bench.plain("m1_body_kind")) == built.body &&
						juce::roundToInt(bench.plain("m1_exciter")) == built.exciter && std::abs(bench.plain("m1_pos") - built.place) < 1e-3 &&
						std::abs(bench.plain("m1_size") - DEFAULT_BODY_SIZE) < 1e-3 && std::abs(bench.plain("m1_loss") / DEFAULT_BODY_LOSS - 1.0f) < 1e-3f;
			if (built.exciter == ExciterPluck)
				same &= juce::roundToInt(bench.plain("m1_pluck_tool")) == built.tool;
			if (built.body != BodyNone)
				for (const auto &[knob, value] : BodyDesigns::knobsOf(BodyDesigns::usual(built.body)))
					same &= std::abs(bench.plain("m1_" + juce::String(knob)) - value) <= 2e-3 * std::max(1.0, std::abs(value));
			const float loud = juce::Decibels::gainToDecibels(bench.play(57));
			const bool heard = loud > -45.0f && loud < -1.0f;
			std::printf("  [%s] %-18s built by its menu, A3 at %.1f dBFS\n", same && heard ? "ok" : "FAIL", courses::NAMES[set], loud);
			ok &= same && heard;
		}
		return ok;
	}

	// One step back gives the whole instrument that was there.
	bool undoes(Bench &bench)
	{
		bench.pick("m1_string_set", Sitar);
		std::vector<float> before;
		for (const auto &def : ParameterRegistry::definitions())
			before.push_back(bench.plain(def.id));
		bench.pick("m1_string_set", Guzheng);
		const bool changed = juce::roundToInt(bench.plain("m1_body_kind")) == BodyGuzheng;
		bench.processor->edits().move(false);
		frames(bench.editor);
		bool same = true;
		std::size_t i = 0;
		for (const auto &def : ParameterRegistry::definitions())
			same &= std::abs(bench.plain(def.id) - before[i++]) <= 1e-4f * std::max(1.0f, std::abs(before[i - 1]));
		return held(changed, __LINE__) && held(same, __LINE__);
	}

	// Each handle is where the knob puts it, and pulling it there turns the knob.
	bool pulls(Bench &bench)
	{
		const std::vector<juce::String> skinned{"size", "tension", "pos", "pickup", "thickness", "body_width", "body_hole", "body_seat", "body_tension", "body_depth", "body_bridge"};
		const std::set<juce::String> fine{"body_hole", "body_arch", "body_thickness", "body_bridge"};
		bool ok = true;
		for (const int set : {static_cast<int>(Sitar), static_cast<int>(Tanpura), static_cast<int>(Sarod), static_cast<int>(ClassicalGuitar), static_cast<int>(Guzheng)})
		{
			bench.pick("m1_string_set", set);
			bench.turn("m1_body_listen", 0.5f); // string and body: both ears are drawn
			for (const auto &suffix : body::SHAPES[courses::INSTRUMENTS[set].body].skin ? skinned : WOODEN)
			{
				const auto id = "m1_" + suffix;
				const float usual = bench.share(id), low = 0.4f;
				bench.turn(id, low);
				const auto from = bench.handle(suffix);
				bench.turn(id, low + STEP);
				const auto to = bench.handle(suffix);
				bench.turn(id, low);
				const auto at = bench.handle(suffix);
				float reached = low;
				if (from && to && at)
				{
					const auto way = *to - *from;
					const float wide = std::sqrt(way.x * way.x + way.y * way.y), by = std::max(1.0f, 6.0f / std::max(wide, 1e-3f)); // a hand moves by whole pixels
					auto *drawing = named<BodyView>(bench.editor, "m1_body");
					dragMouse(*drawing, *at, *at + way * by);
					reached = bench.share(id);
					const float followed = (reached - low) / (STEP * by), least = fine.count(suffix) != 0 ? FOLLOWS_FINE : FOLLOWS;
					const bool good = wide >= SEEN && followed > least && followed < 1.0f / FOLLOWS;
					if (!good)
						std::printf("  [FAIL] %s, %s: moves %.1f px for %.2f of the knob, turns %.2f of what is pulled\n", courses::NAMES[set], suffix.toRawUTF8(), wide, STEP, followed);
					ok &= good;
				}
				else
				{
					std::printf("  [FAIL] %s has no handle for %s\n", courses::NAMES[set], suffix.toRawUTF8());
					ok = false;
				}
				bench.turn(id, usual);
			}
		}
		return ok;
	}

	// What a hand would take holds still while the instrument sounds and its drawing moves.
	bool holdsStill(Bench &bench)
	{
		bench.pick("m1_string_set", Sitar);
		bench.turn("m1_body_listen", 0.5f);
		bench.play(57);
		auto *drawing = named<BodyView>(bench.editor, "m1_body");
		if (!held(drawing != nullptr, __LINE__))
			return false;
		std::map<juce::String, juce::Point<float>> places;
		juce::Image last;
		float farthest = 0.0f;
		int moved = 0;
		for (int moment = 0; moment < MOMENTS; ++moment)
		{
			juce::MidiBuffer midi;
			if (moment == 0)
				midi.addEvent(juce::MidiMessage::noteOn(1, 57, 0.9f), 0);
			for (int block = 0; block < 4; ++block, midi.clear())
				bench.processor->processBlock(bench.audio, midi);
			for (const auto &suffix : WOODEN)
				if (const auto at = bench.handle(suffix))
					farthest = juce::jmax(farthest, places.emplace(suffix, *at).first->second.getDistanceFrom(*at));
			const auto now = drawing->createComponentSnapshot(drawing->getLocalBounds());
			moved += last.isValid() && differ(last, now) ? 1 : 0;
			last = now;
		}
		std::printf("  %d handles, %.3f px of their place at most, over %d drawings that moved\n", static_cast<int>(places.size()), farthest, moved);
		return held(places.size() == WOODEN.size(), __LINE__) && held(moved > MOMENTS / 2, __LINE__) && held(farthest < 0.01f, __LINE__);
	}

	// The page of the body: the curve of what it sends is drawn once the solver has built it, and goes with it.
	bool answers(Bench &bench)
	{
		bench.pick("m1_string_set", Sitar);
		if (!turnTo(bench.editor, "Body"))
			return missing(__LINE__) == 0;
		const auto inked = [&]
		{
			auto *view = named<ResponseView>(bench.editor, "Body response");
			if (view == nullptr)
				return -1;
			const auto image = view->createComponentSnapshot(view->getLocalBounds());
			const auto ink = ui::moduleColour(0);
			int found = 0;
			for (int x = 0; x < image.getWidth(); ++x)
				for (int y = 0; y < image.getHeight(); ++y)
				{
					const auto c = image.getPixelAt(x, y);
					if (std::abs(c.getRed() - ink.getRed()) + std::abs(c.getGreen() - ink.getGreen()) + std::abs(c.getBlue() - ink.getBlue()) < 24)
					{
						++found; // one column of the curve
						break;
					}
				}
			return found;
		};
		int width = 0, drawn = -1;
		const auto start = juce::Time::getMillisecondCounterHiRes();
		juce::MidiBuffer none;
		while (drawn < 200 && juce::Time::getMillisecondCounterHiRes() - start < 1000.0 * SOLVED_WITHIN)
		{
			bench.processor->processBlock(bench.audio, none);
			frames(bench.editor);
			juce::Thread::sleep(10);
			drawn = inked();
		}
		if (auto *view = named<ResponseView>(bench.editor, "Body response"))
			width = view->getWidth();
		std::printf("  the curve of the body covers %d of the %d columns of its view\n", drawn, width);
		const bool curve = held(width > 200 && drawn > 0.7 * width, __LINE__);
		const bool knobs = held(control<ParamKnob>(bench.editor, "m1_body_arch") && control<ParamKnob>(bench.editor, "m1_body_listen"), __LINE__);
		bench.pick("m1_body_kind", BodyNone);
		auto *page = named<juce::Component>(bench.editor, "m1_page"); // the menu under the drawing stays, greyed
		const bool gone = held(page && named<ResponseView>(*page, "Body response") == nullptr && control<ParamMenu>(*page, "m1_body_wood") == nullptr, __LINE__);
		return curve && knobs && gone;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	Bench bench;
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", what);
		passed &= ok;
	};
	set(bench.state, "m1_geom", static_cast<float>(GEOM_STRING));
	set(bench.state, "m1_keytrack", 1.0f);
	flushChanges();
	frames(bench.editor);
	check(builds(bench), "a menu builds the whole instrument, and it sounds");
	check(undoes(bench), "one step back takes it down");
	check(pulls(bench), "the drawing is pulled, and shows what its knobs do");
	check(holdsStill(bench), "its handles hold still while it sounds");
	check(answers(bench), "the page of the body draws what it sends");
	return passed ? 0 : 1;
}
