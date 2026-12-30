// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/BodyConstants.hpp"
#include "core/bodies/BodyDesigns.h"
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/sympathetic/TarabConstants.hpp"
#include "light/WellLight.h"
#include "style/BodySketch.h"
#include "support/stage/EditorHarness.hpp"
#include "widgets/bodies/BodyView.h"
#include "widgets/knobs/ParamIcon.h"
#include "widgets/modules/InstrumentMenu.h"
#include "widgets/bodies/ResponseView.h"
#include <cmath>
#include <cstdio>
#include <map>
#include <set>

using namespace grmtest::editor;
using namespace instrument;

// The body of a string: a menu builds the instrument, its drawing is pulled by the mouse and moves as it sounds, string by
// string, and its page shows what it sends.
namespace
{
	constexpr float STEP = 0.12f;		 // of the knob's whole travel
	constexpr float FOLLOWS = 0.6f;		 // of the way the mouse went, at least: a handle that is pulled goes along
	constexpr float FOLLOWS_FINE = 0.05f; // the same where the drawing moves too little for a hand: it pulls a longer lever
	constexpr float SEEN = 0.7f;		 // px a handle moves for that step, at least: the drawing shows what the knob does
	constexpr double SOLVED_WITHIN = 8.0; // s
	constexpr double RATE = 48000.0;
	constexpr int MOMENTS = 10;
	constexpr float SHEET_WIDTH = 270.0f, SHEET_HEIGHT = 400.0f, ZOOM = 2.0f; // of a tall drawing
	constexpr int UNSEEN = 8;												  // of 255
	constexpr float MARGIN = 5.0f;											  // px: the edges of a stroke, and the small bridge that stands ahead of the other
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
			openAside(editor);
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
		// As silent as when it was opened, and seen so.
		void hush()
		{
			processor->releaseResources();
			processor->prepareToPlay(RATE, audio.getNumSamples());
			juce::MidiBuffer none;
			for (int block = 0; block < 60; ++block)
				processor->processBlock(audio, none);
			frames(editor, 120);
		}
		// A key that has just been struck, and is held.
		void strike(int note)
		{
			juce::MidiBuffer midi;
			midi.addEvent(juce::MidiMessage::noteOn(1, note, 0.9f), 0);
			for (int block = 0; block < 12; ++block, midi.clear())
				processor->processBlock(audio, midi);
			frames(editor);
		}
		const BodyView *drawing() { return named<BodyView>(editor, "m1_body"); }
	};

	bool differ(const juce::Image &one, const juce::Image &other)
	{
		for (int y = 0; y < one.getHeight(); ++y)
			for (int x = 0; x < one.getWidth(); ++x)
				if (one.getPixelAt(x, y) != other.getPixelAt(x, y))
					return true;
		return false;
	}

	// One instrument upright on its sheet, magnified.
	struct Sheet
	{
		explicit Sheet(const ui::BodyPose &pose) : sketch(pose, {0.0f, 0.0f, SHEET_WIDTH * ZOOM, SHEET_HEIGHT * ZOOM})
		{
			juce::Graphics g(image);
			sketch.paint(g);
		}
		juce::Point<float> handle(const std::string &knob) const // px of the sheet
		{
			for (const auto &h : sketch.getHandles())
				if (h.across == knob || h.along == knob)
					return h.at;
			return {};
		}
		// Where two of them differ, in px of the sheet, the section left out.
		juce::Rectangle<float> against(const Sheet &other) const
		{
			const int last = juce::roundToInt((handle("body_width").y + (handle("body_width").x - 0.5f * SHEET_WIDTH) * 0.9f) * ZOOM);
			juce::Rectangle<int> all;
			for (int y = 0; y < last; ++y)
				for (int x = 0; x < image.getWidth(); ++x)
					if (apart(image.getPixelAt(x, y), other.image.getPixelAt(x, y)))
						all = all.isEmpty() ? juce::Rectangle<int>(x, y, 1, 1) : all.getUnion({x, y, 1, 1});
			return all.toFloat() / ZOOM;
		}

		static bool apart(juce::Colour a, juce::Colour b) // for an eye
		{
			const auto far = [](juce::uint8 one, juce::uint8 other) { return std::abs(one - other) > UNSEEN; };
			return far(a.getRed(), b.getRed()) || far(a.getGreen(), b.getGreen()) || far(a.getBlue(), b.getBlue()) || far(a.getAlpha(), b.getAlpha());
		}

		const BodySketch sketch;
		juce::Image image{juce::Image::ARGB, juce::roundToInt(SHEET_WIDTH * ZOOM), juce::roundToInt(SHEET_HEIGHT * ZOOM), true};
	};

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
			for (const auto &suffix : TableWoods::get(body::SHAPES[courses::INSTRUMENTS[set].body].wood).skin() ? skinned : WOODEN)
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

	// The string that a key is played on is the one that is seen to move, over the length that sounds.
	bool playsItsString(Bench &bench)
	{
		struct Played
		{
			int key;
			std::size_t string;
			float speaking;
		};
		bench.pick("m1_string_set", Sitar);
		bench.turn("m1_" + juce::String(chikari::ENABLE_ID), 0.0f);
		bench.turn("m1_" + juce::String(tarab::ENABLE_ID), 0.0f);
		bench.play(57); // once its body is solved
		bool ok = true;
		for (const auto &[key, string, speaking] : {Played{38, 0, 1.0f}, Played{47, 1, 0.891f}, Played{52, 2, 0.891f}, Played{67, 3, 0.5f}})
		{
			bench.hush();
			const auto *drawing = bench.drawing();
			if (!held(drawing != nullptr && drawing->pose().strings.played.size() == static_cast<std::size_t>(courses::SITAR_COUNT), __LINE__))
				return false;
			const auto moving = [&] { return std::count_if(drawing->pose().strings.played.begin(), drawing->pose().strings.played.end(), [](const auto &s) { return s.energy > 0.0f; }); };
			const bool still = moving() == 0;
			bench.strike(key);
			const auto &played = drawing->pose().strings.played[string];
			const bool right = still && moving() == 1 && played.energy > 0.3f && std::abs(played.speaking - speaking) < 0.01f;
			std::printf("  [%s] key %d moves string %d alone, by %.2f, over %.3f of its length\n", right ? "ok" : "FAIL", key, static_cast<int>(string) + 1, played.energy, played.speaking);
			ok &= right;
		}
		return ok;
	}

	// Whatever string sounds, it moves from its bridge to the finger; beyond, and beside, nothing does.
	bool movesAlone(Bench &bench)
	{
		bench.turn("m1_" + juce::String(chikari::ENABLE_ID), 1.0f);
		bench.turn("m1_" + juce::String(tarab::ENABLE_ID), 1.0f);
		bench.hush();
		if (!held(bench.drawing() != nullptr, __LINE__))
			return false;
		const auto pose = bench.drawing()->pose();
		const Sheet still(pose);
		const float nut = still.handle("size").y, seat = still.handle("body_seat").y;
		bool ok = true;
		int moved = 0;
		for (const auto strings : {&ui::StringsPose::played, &ui::StringsPose::drones, &ui::StringsPose::sympathetic})
			for (std::size_t i = 0; i < (pose.strings.*strings).size(); ++i)
				for (const float speaking : {1.0f, 0.5f})
				{
					auto sounding = pose;
					auto &string = (sounding.strings.*strings)[i];
					if (!string.there())
						continue;
					string.energy = 1.0f;
					string.speaking = speaking;
					sounding.time = 0.0;
					const Sheet first(sounding);
					juce::Rectangle<float> where;
					for (const double later : {0.2, 0.45})
					{
						sounding.time = later;
						const auto moves = Sheet(sounding).against(first);
						where = where.isEmpty() ? moves : where.getUnion(moves);
					}
					const float finger = seat + (nut - seat) * string.reach * speaking, length = seat - finger;
					const bool right = !where.isEmpty() && where.getY() > finger - MARGIN && where.getY() < finger + 0.35f * length && where.getBottom() < seat + MARGIN;
					if (!right)
						std::printf("  [FAIL] string %d sounds from %.0f to %.0f px, moves from %.0f to %.0f\n", static_cast<int>(i) + 1, finger, seat, where.getY(), where.getBottom());
					ok &= right;
					++moved;
				}
		std::printf("  %d strings, open and stopped, move between their bridge and the finger\n", moved);
		return held(moved >= 2 * (courses::SITAR_COUNT + chikari::COUNT + 9), __LINE__) && ok;
	}

	// The wood is pushed aside inside its rim: nothing is laid over the table, nothing moves around it.
	bool woodMoves(Bench &bench)
	{
		bool ok = true;
		for (const int set : {static_cast<int>(Sitar), static_cast<int>(Sarod), static_cast<int>(ClassicalGuitar), static_cast<int>(Guzheng)})
		{
			bench.pick("m1_string_set", set);
			bench.hush();
			auto pose = bench.drawing()->pose();
			const Sheet still(pose);
			constexpr int SIDE = TableRelief::SIDE;
			for (int row = 0; row < SIDE; ++row)
				for (int column = 0; column < SIDE; ++column)
				{
					const float y = 2.0f * row / (SIDE - 1.0f) - 1.0f, x = 2.0f * column / (SIDE - 1.0f) - 1.0f;
					pose.table.relief.height.push_back(juce::jmax(0.0f, 1.0f - x * x - y * y)); // as in the lowest mode
				}
			const auto where = Sheet(pose).against(still);
			const float half = still.handle("body_width").x - 0.5f * SHEET_WIDTH;
			const bool right = where.getWidth() > half && where.getX() > 0.5f * SHEET_WIDTH - half && where.getRight() < 0.5f * SHEET_WIDTH + half;
			std::printf("  [%s] %-18s moves over %.0f px of a table of %.0f\n", right ? "ok" : "FAIL", courses::NAMES[set], where.getWidth(), 2.0f * half);
			ok &= right;
		}
		return ok;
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

	// The ground lives with the sound, and stays a ground: what it holds is read over it, however loud.
	bool groundLives()
	{
		using namespace instrument::light;
		const auto dark = juce::Colour(ui::palette().obsidian), colour = ui::moduleColour(0);
		auto heard = std::make_unique<LightBoard::Module>();
		const WellLight ground(*heard, dark, colour);
		for (int p = 0; p < PITCHES; ++p)
			heard->hz[static_cast<std::size_t>(p)] = static_cast<float>(20.0 * std::exp2(static_cast<double>(p) / PER_OCTAVE));
		if (ground.at(0.0f) != dark || WellLight::moves(*heard))
			return false;
		const auto changed = [&](float height) { return ground.at(height).getPerceivedBrightness() - dark.getPerceivedBrightness(); };
		heard->level[PER_OCTAVE] = 0.9f; // a low note
		heard->loudness = 0.5f;
		const float foot = changed(0.0f), top = changed(1.0f);
		heard->level.fill(1.0f);
		return WellLight::moves(*heard) && foot > 0.02f && top < 0.3f * foot && changed(0.5f) > foot && ground.at(0.5f).getPerceivedBrightness() < 0.45f;
	}

	// Those who play a module are drawn at the foot of its card: what it says of the breath leaves them their room.
	bool breathesAside(Bench &bench)
	{
		bench.processor->viewState().view.store(static_cast<int>(MainView::Overview));
		set(bench.state, "m2_geom", static_cast<float>(GEOM_CLOSED_TUBE));
		set(bench.state, "m2_exciter", static_cast<float>(ExciterLips));
		flushChanges();
		frames(bench.editor);
		auto *drawing = named<BodyView>(bench.editor, "m2_body");
		auto *card = drawing != nullptr ? drawing->getParentComponent() : nullptr;
		if (card == nullptr)
			return false;
		const auto said = card->getLocalArea(drawing, drawing->airBounds());
		for (const char *route : {"m2_keyboard", "m2_sequencer", "m2_keytrack"})
			if (auto *shown = control<ParamIcon>(*card, route); shown == nullptr || shown->getBounds().intersects(said))
				return false;
		return !said.isEmpty();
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
	check(playsItsString(bench), "the string that a key is played on is the one that moves");
	check(movesAlone(bench), "a string moves from its bridge to the finger, and nothing else");
	check(woodMoves(bench), "the wood moves inside its rim");
	check(answers(bench), "the page of the body draws what it sends");
	check(breathesAside(bench), "the breath is told beside those who play the module");
	check(groundLives(), "its ground lives with the sound, softly");
	return passed ? 0 : 1;
}
