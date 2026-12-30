// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The strings of a piano on any body and in any matter (PIANO-WIRES): what the artist picks in the menus, plays on a keyboard and
// sees in the drawing.
#include "support/stage/EditorHarness.hpp"
#include "support/render/OfflineRenderer.h"
#include "support/stage/SoundBrowsing.hpp"
#include "support/reference/TestPart.h"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/dice/AssemblyDraw.h"
#include "core/modules/InstrumentBuilder.h"
#include "core/modules/ModuleSounds.h"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/tuning/Tuning.h"
#include "models/bodies/BodyKind.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/MaterialId.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/RenderScenario.hpp"
#include "widgets/bodies/BodyView.h"
#include "widgets/modules/InstrumentMenu.h"
#include "widgets/knobs/ParamSwitch.h"
#include "widgets/sequencer/PatternKeys.h"
#include <cmath>
#include <map>

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;
	void check(bool condition, const juce::String &what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
		failures += !condition;
	}

	struct Bench
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-piano-ui"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();

		explicit Bench(const juce::String &sound = "Piano")
		{
			openAside(*editor);
			showView(*processor, *editor, MainView::Overview);
			frames(*editor);
			check(takeSound(*editor, named<juce::Button>(*editor, "m1_sounds"), sound), "\"" + sound + "\" is taken in the first module");
			showView(*processor, *editor, MainView::Focus);
			look();
		}
		void look() // for a while: what follows a pattern does it at its own pace
		{
			for (const auto end = juce::Time::getMillisecondCounterHiRes() + 60; juce::Time::getMillisecondCounterHiRes() < end; juce::Thread::sleep(5))
				frames(*editor, 1);
			frames(*editor);
		}
		float read(const juce::String &suffix) const { return state.getRawParameterValue("m1_" + suffix)->load(); }
		int choice(const char *suffix) const { return juce::roundToInt(read(suffix)); }
		std::map<std::string, float> knobs() const
		{
			std::map<std::string, float> all;
			for (const auto &def : ParameterRegistry::definitions())
				if (const auto *value = state.getRawParameterValue(def.id))
					all[def.id] = value->load();
			return all;
		}
		InstrumentMenu *menu(const char *suffix) const { return control<InstrumentMenu>(*editor, juce::String("m1_") + suffix); }
		bool pick(const char *suffix, int line)
		{
			auto *list = menu(suffix);
			if (list == nullptr)
				return false;
			list->choose(line);
			look();
			return true;
		}
		bool lid() const { return control<ParamSwitch>(*editor, "m1_lid_closed") != nullptr; }
		int shows(const char *suffix) const { return menu(suffix) != nullptr ? menu(suffix)->getChoice() : -1; }
		void exciter(int which)
		{
			control<ParamMenu>(*editor, "m1_exciter")->choose(which);
			look();
		}
		juce::String called() const
		{
			const auto &suffix = [this](const std::string &knob) { return read(knob); };
			return ModuleInstrument::name(suffix);
		}
		// The same three notes, on this module alone.
		std::vector<float> chord() const
		{
			RenderScenario played;
			played.durationSeconds = 0.8;
			for (const auto &[id, value] : knobs())
				played.parameterOverrides.emplace_back(id, value);
			for (const char *other : {"m2_geom", "m3_geom", "m4_geom"})
				played.parameterOverrides.emplace_back(other, 0.0f);
			for (int i = 0; i < 3; ++i)
				played.events.push_back(ScenarioEvent::noteOn(0.1 * i, 43 + 9 * i, 0.7f));
			return OfflineRenderer().render(played);
		}
	};

	double loudness(const std::vector<float> &sound)
	{
		double energy = 0.0;
		for (const float x : sound)
			energy += static_cast<double>(x) * x;
		return 10.0 * std::log10(energy / static_cast<double>(sound.size()) + 1e-20);
	}
	double differs(const std::vector<float> &one, const std::vector<float> &other) // dB, beside the first
	{
		double apart = 0.0, energy = 0.0;
		for (std::size_t i = 0; i < one.size(); ++i)
		{
			apart += std::pow(static_cast<double>(one[i]) - other[i], 2.0);
			energy += static_cast<double>(one[i]) * one[i];
		}
		return 10.0 * std::log10(apart / energy + 1e-20);
	}

	void onABody()
	{
		Bench b;
		const auto before = b.knobs();
		const auto own = b.chord();
		check(b.called() == "Piano" && b.shows("string_set") == PianoStrings && b.shows(body::KIND_ID) == BodyNone && b.shows(courses::MATTER_ID) == 0, "a piano is called a piano, on its own table, strung as built");
		check(turnTo(*b.editor, "Strings") && b.lid(), "the lid is the one of its table");
		check(turnTo(*b.editor, "Body"), "it has a page for its body");
		check(b.pick(body::KIND_ID, BodyGuitar) && b.called() == "Piano / Guitar", "a guitar is picked: both are in its name");
		auto same = b.knobs();
		int others = 0;
		for (const auto &[id, value] : before)
			others += same.at(id) != value && id != "m1_string_set" && id.find("m1_body_") == std::string::npos && id != "m1_string_bridge";
		check(others == 0, "nothing else has moved: neither its hammers, nor its knobs");
		check(turnTo(*b.editor, "Strings") && !b.lid(), "its lid stays with its table");
		const auto carried = b.chord();
		std::printf("    its table %.1f dB, a guitar %.1f dB\n", loudness(own), loudness(carried));
		check(differs(own, carried) > -10.0 && std::abs(loudness(own) - loudness(carried)) < 12.0, "it is another instrument, about as loud");
		b.processor->edits().move(false);
		b.look();
		check(b.knobs() == before && b.called() == "Piano", "undone in one step");
		b.processor->edits().move(true);
		b.look();
		check(b.knobs() == same && b.called() == "Piano / Guitar", "and done again");
		check(b.pick(body::KIND_ID, BodySitar) && b.called() == "Piano / Sitar" && differs(carried, b.chord()) > -10.0, "a sitar instead");
		check(b.pick(body::KIND_ID, BodyNone) && b.called() == "Piano" && b.chord() == own, "without a body, it is the piano of before, to the bit");
	}

	void restrung()
	{
		Bench b;
		const auto own = b.chord();
		check(b.pick(courses::MATTER_ID, 1 + MATERIAL_GUT) && b.shows(courses::MATTER_ID) == 1 + MATERIAL_GUT && b.called() == "Piano", "strung with gut, on its own table");
		const auto gut = b.chord();
		std::printf("    steel %.1f dB, gut %.1f dB\n", loudness(own), loudness(gut));
		check(differs(own, gut) > -20.0 && loudness(gut) > loudness(own) - 10.0, "it does not sound the same");
		check(b.pick(courses::MATTER_ID, 0) && b.chord() == own, "as built, it is the piano of before, to the bit");

		// A piano that had been a guitar: it kept a body and a matter nobody heard.
		for (const auto &[knob, value] : {std::pair<const char *, float>{"string_set", ClassicalGuitar}, {body::KIND_ID, BodyGuitar}, {courses::MATTER_ID, 1.0f + MATERIAL_SILK}})
			set(b.state, juce::String("m1_") + knob, value);
		b.look();
		check(b.called() == "Piano" && b.shows(body::KIND_ID) == BodyNone && b.shows(courses::MATTER_ID) == 0 && b.shows("string_set") == PianoStrings, "what it kept of a guitar is not shown");
		check(b.chord() == own, "nor heard");
		check(b.pick(courses::MATTER_ID, 1 + MATERIAL_BRASS) && b.choice(body::KIND_ID) == BodyNone && b.called() == "Piano", "strung with brass, it stays on its table");
		check(b.pick(body::KIND_ID, BodySarod) && b.shows(courses::MATTER_ID) == 1 + MATERIAL_BRASS && b.called() == "Piano / Sarod", "and keeps its brass on a sarod");
	}

	// Picked in the list of strings, over an instrument that had open ones.
	void fromTheList()
	{
		Bench b("Sitar");
		check(b.pick("string_set", PianoStrings) && b.called() == "Piano" && b.read("shape") == 1.0f && b.choice("exciter") == ExciterStrike && b.choice(body::KIND_ID) == BodyNone
				  && b.choice("tarab_enabled") == 0 && b.choice("chikari_enabled") == 0, "a sitar becomes a whole piano, without its open strings");
		const auto struck = b.chord();
		b.exciter(ExciterBow);
		check(b.called() == "Piano" && differs(struck, b.chord()) > -10.0, "bowed, it still has the strings of a piano");
		b.exciter(ExciterPluck);
		check(b.called() == "Piano" && loudness(b.chord()) > -60.0, "plucked too");
		check(b.pick("string_set", Sitar) && b.read("shape") == 0.0f && b.called() == "Sitar" && b.choice(body::KIND_ID) == BodySitar, "a sitar again, with nothing left of the piano");
		check(b.pick("string_set", PianoStrings) && b.pick("string_set", GenericStrings) && b.read("shape") == 0.0f && b.shows("string_set") == GenericStrings, "standard strings are not those of a piano");
	}

	void underTheHands()
	{
		Bench b;
		VirtualKeyboard hands(*b.processor);
		for (const char *other : {"m2_geom", "m3_geom", "m4_geom"})
			set(b.state, other, 0.0f);
		b.pick(body::KIND_ID, BodyGuitar);
		hands.settle();
		hands.listen();
		hands.down(48);
		hands.wait(0.4);
		b.look();
		const auto &played = named<BodyView>(*b.editor, "m1_body")->pose().strings.played;
		const auto most = std::max_element(played.begin(), played.end(), [](const auto &x, const auto &y) { return x.energy < y.energy; });
		check(played.size() == 88 && most->energy > 0.0f && most - played.begin() == 48 - 21, "the string of the key is the one that moves in the drawing");

		// Its handles turn its knobs.
		auto *drawing = named<BodyView>(*b.editor, "m1_body");
		drawing->createComponentSnapshot(drawing->getLocalBounds());
		const float struck = b.read("pos");
		if (const auto at = drawing->handleOf("pos"))
			dragMouse(*drawing, *at, *at + juce::Point<float>(30.0f, 30.0f));
		std::printf("    struck at %.3f, then at %.3f\n", struck, b.read("pos"));
		check(b.read("pos") != struck, "where the hammer falls is moved on the drawing");

		hands.up(48);
		hands.wait(1.2);
		std::printf("    held %.1f dB, let go %.1f dB\n", hands.level(0.0, 0.4), hands.level(1.2, 1.6));
		check(hands.level(1.2, 1.6) < hands.level(0.0, 0.4) - 25.0, "let go, its damper falls on it");

		const auto rung = [&hands](int key, float force, double held) // what is left of it, a tenth of a second later
		{
			hands.wait(1.5);
			hands.listen();
			hands.down(key, force);
			hands.wait(held);
			hands.up(key);
			hands.wait(0.4 - held);
			return hands.level(0.1, 0.4);
		};
		const double soft = rung(55, 0.2f, 0.4), hard = rung(55, 1.0f, 0.4);
		const double brief = rung(100, 0.8f, 0.02), whole = rung(100, 0.8f, 0.4);
		std::printf("    soft %.1f dB, hard %.1f dB; the top let go %.1f dB, held %.1f dB\n", soft, hard, brief, whole);
		check(hard > soft + 6.0, "struck harder, it is louder");
		check(std::abs(brief - whole) < 2.0, "the highest strings have no damper");

		hands.pedal(true);
		for (int key : {36, 48, 55, 64})
			hands.tap(key, 0.8f);
		hands.listen();
		hands.wait(0.3);
		const double ringing = hands.level(0.0, 0.3), rough = hands.jump(0.0, 0.3);
		check(ringing > -60.0, "the pedal keeps a chord");
		b.pick(body::KIND_ID, BodySarod);
		hands.listen();
		hands.settle();
		hands.wait(0.2);
		std::printf("    under the pedal %.1f dB, on another body %.1f dB; steps %.4f then %.4f\n", ringing, hands.level(0.0, 0.3), rough, hands.jump(0.0, hands.heardFor()));
		check(hands.level(0.0, hands.heardFor()) < 0.0 && hands.jump(0.0, hands.heardFor()) < 0.3, "its body changes while it rings, without a crack");
		hands.pedal(false);
		hands.wait(2.5);
		hands.listen();
		hands.wait(0.3);
		check(hands.level(0.0, 0.3) < -60.0, "and the pedal up, silence");
		hands.listen();
		hands.tap(48, 0.8f, 0.3);
		check(hands.level(0.0, 0.3) > -50.0, "the next note is on the new body");
	}

	void twoPatterns()
	{
		Bench b;
		auto &keys = *named<PatternKeys>(*b.editor, "m1_patterns");
		const auto click = [&](int slot)
		{
			const auto at = keys.getRow().slotBounds(slot).getCentre();
			dragMouse(keys.getRow(), at, at);
			b.look();
		};
		click(1);
		b.pick(body::KIND_ID, BodyGuitar);
		check(b.called() == "Piano / Guitar", "the second pattern has its piano on a guitar");
		click(0);
		check(b.called() == "Piano", "the first one keeps it on its table");
		click(1);
		check(b.called() == "Piano / Guitar", "and each finds its own again");
	}

	void kept()
	{
		Bench b;
		b.pick(body::KIND_ID, BodyTanpura);
		b.pick(courses::MATTER_ID, 1 + MATERIAL_BELL_BRONZE);
		const auto sound = b.chord();
		juce::MemoryBlock session;
		b.processor->getStateInformation(session);
		Bench other("Sitar");
		other.processor->setStateInformation(session.getData(), static_cast<int>(session.getSize()));
		other.look();
		check(b.processor->getModuleSounds().save("Bronze piano", ModuleSounds::capture(b.state, 0)), "it is saved as the sound of a module");
		showView(*b.processor, *b.editor, MainView::Overview);
		frames(*b.editor);
		check(takeSound(*b.editor, named<juce::Button>(*b.editor, "m2_sounds"), "Bronze piano"), "and taken by another");
		b.look();
		const auto taken = [&b](const std::string &suffix) { return b.state.getRawParameterValue("m2_" + suffix)->load(); };
		check(ModuleInstrument::name(taken) == "Piano / Tanpura" && taken(courses::MATTER_ID) == 1.0f + MATERIAL_BELL_BRONZE && taken("shape") == b.read("shape"), "whole");
		check(other.called() == "Piano / Tanpura" && other.shows(courses::MATTER_ID) == 1 + MATERIAL_BELL_BRONZE && other.chord() == sound, "saved and opened again, it is the same instrument");
	}

	// The switches of its table, heard at once and on the next note.
	void boardOnly()
	{
		Bench b;
		VirtualKeyboard hands(*b.processor);
		for (const char *other : {"m2_geom", "m3_geom", "m4_geom"})
			set(b.state, other, 0.0f);
		check(turnTo(*b.editor, "Strings"), "its strings have a page");
		const auto level = [&hands]
		{
			hands.settle();
			hands.listen();
			for (const int key : {48, 60, 72})
				hands.down(key, 0.8f);
			hands.wait(0.6);
			for (const int key : {48, 60, 72})
				hands.up(key);
			const double heard = hands.level(0.0, 0.6);
			hands.wait(1.5);
			return heard;
		};
		const double whole = level();
		auto *solo = control<ParamSwitch>(*b.editor, "m1_board_solo");
		check(solo != nullptr, "Board only is there");
		solo->getButton().triggerClick();
		b.look();
		const double board = level();
		std::printf("    whole %.1f dB, board only %.1f dB, knob %.0f\n", whole, board, b.read("board_solo"));
		check(board < whole - 6.0 && board > -70.0, "pressed, the strings are not heard any more, the board is");

		// Struck strings that are not those of a piano have no such table: the switch is there only when it does something.
		const auto there = [&b]
		{
			b.look();
			const auto *one = control<ParamSwitch>(*b.editor, "m1_board_solo");
			return one != nullptr && one->isShowing();
		};
		check(there(), "it is in sight for a piano");
		set(b.state, "m1_shape", 0.0f);
		check(!there(), "the Piano knob at zero, a plain struck string: it is gone");
		set(b.state, "m1_shape", 0.5f);
		check(there(), "half a piano: it is back");
	}

	void thrown()
	{
		Bench b;
		std::map<int, int> hands;
		AssemblyDraw::Dice dice(7);
		int heard = 0, pianos = 0;
		for (int i = 0; i < 400 && pianos < 12; ++i)
		{
			const auto parts = AssemblyDraw::draw(dice);
			if (parts.strings != PianoStrings)
				continue;
			++pianos;
			b.processor->edits().changeSound([&] { InstrumentBuilder::assemble(KnobWriter(b.state, "m1_"), parts); });
			++hands[parts.exciter];
			const auto out = b.chord();
			std::printf("    %s, exciter %d, matter %d, table %d, bridge %d: %.1f dB\n", b.called().toRawUTF8(), parts.exciter, parts.matter, parts.table, parts.bridge, loudness(out));
			heard += loudness(out) > -55.0 && b.read("shape") == 1.0f && b.called().startsWith("Piano / ");
		}
		check(pianos == 12 && heard == pianos && hands.size() > 1, "the dice draw them too, on every body and under every hand, and all are heard");
	}
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	if (argc > 2 && juce::String(argv[1]) == "--part")
		TestPart::current().read(argv[2]);
	int place = 0;
	for (auto *one : {&onABody, &restrung, &fromTheList, &underTheHands, &twoPatterns, &kept, &thrown, &boardOnly})
	{
		if (!TestPart::current().holds(place++))
			continue;
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
		one();
	}
	std::printf(failures == 0 ? "ALL PASSED\n" : "FAILED\n");
	return failures == 0 ? 0 : 1;
}
