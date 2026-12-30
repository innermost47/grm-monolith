// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/dice/AssemblyDraw.h"
#include "core/piano/HammerConstants.hpp"
#include "core/modules/InstrumentBuilder.h"
#include "core/modules/ModuleInstrument.h"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/bridge/TableWoods.h"
#include "core/tuning/Tuning.h"
#include "models/RenderScenario.hpp"
#include "support/stage/EditorHarness.hpp"
#include "support/render/OfflineRenderer.h"
#include "support/measure/PitchDetector.h"
#include "widgets/dice/AssemblyDice.h"
#include "widgets/modules/InstrumentMenu.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <future>
#include <map>
#include <set>

// Any strings on any bridge, table and body, under any gesture: chosen part by part from the menus, or drawn at random.
// Every one of them sounds, and those that are plucked are in tune, but for a piano's.
namespace
{
	using namespace grmtest;
	using namespace grmtest::editor;
	using namespace instrument;
	using Values = std::vector<std::pair<std::string, float>>;
	constexpr int NOTE = 62, DRAWS = 48, AT_ONCE = 6, THROWS = 6;
	constexpr double SECONDS = 0.9, FROM = 0.3, TO = 0.8; // of the note, where its pitch is read
	constexpr double QUIETEST_DB = -50.0, LOUDEST_DB = -9.0; // whatever it is made of
	constexpr double OUT_OF_TUNE = 35.0;					  // cents

	struct Bench
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("assembly-test"));
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();
		GrmMonolithPluginEditor editor{*processor};
		bool ok = true;

		Bench()
		{
			openAside(editor);
			showView(*processor, editor, MainView::Focus);
			frames(editor);
		}
		int value(const char *suffix) const { return juce::roundToInt(state.getRawParameterValue(juce::String("m1_") + suffix)->load()); }
		Values sound() const
		{
			Values all;
			for (const auto &def : ParameterRegistry::definitions())
				if (const auto *value = state.getRawParameterValue(def.id))
					all.emplace_back(def.id, value->load());
			for (const char *other : {"m2_geom", "m3_geom", "m4_geom"}) // one module alone, where it stands
				all.emplace_back(other, 0.0f);
			return all;
		}
		bool pick(const char *suffix, int choice)
		{
			auto *menu = control<InstrumentMenu>(editor, juce::String("m1_") + suffix);
			if (menu == nullptr)
				return false;
			menu->choose(choice);
			frames(editor);
			return true;
		}
		void check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		}
	};

	struct Heard
	{
		double level = 0.0, peak = 0.0, cents = 0.0; // dB, full scale, away from its key
	};

	Heard listen(const Values &sound)
	{
		RenderScenario played;
		played.durationSeconds = SECONDS;
		played.parameterOverrides = sound;
		played.events = {ScenarioEvent::noteOn(0.0, NOTE, 1.0f)};
		const auto out = OfflineRenderer().render(played);
		Heard heard;
		double energy = 0.0;
		for (const float x : out)
		{
			energy += static_cast<double>(x) * x;
			heard.peak = std::isfinite(x) ? std::max(heard.peak, static_cast<double>(std::abs(x))) : 1e9;
		}
		heard.level = 10.0 * std::log10(energy / static_cast<double>(out.size()) + 1e-24);
		std::vector<double> held;
		for (auto i = static_cast<std::size_t>(FROM * played.sampleRate); i < static_cast<std::size_t>(TO * played.sampleRate); ++i)
			held.push_back(out[2 * i] + out[2 * i + 1]);
		const double hz = Tuning::noteFrequency(NOTE);
		heard.cents = 1200.0 * std::log2(PitchDetector::detect(held, played.sampleRate, hz) / hz);
		return heard;
	}

	bool sounds(const Heard &heard) { return heard.level > QUIETEST_DB && heard.level < LOUDEST_DB && heard.peak < 1.0; }

	// A guitar's body, a sitar's strings, a piano's bridge and a bow, one menu after the other.
	void partByPart(Bench &b)
	{
		b.check(b.pick("string_set", Sitar) && b.value("tarab_enabled") == 1 && b.value("chikari_enabled") == 1 && b.value("body_kind") == BodySitar, "strings come on their own body, a sitar's with its open strings");
		b.check(b.pick("body_kind", BodyGuitar) && b.value("string_set") == Sitar && b.value(body::WOOD_ID) == TableWoods::Spruce, "another body keeps them, and brings its own table");
		b.check(b.pick(body::CARRIER_ID, BridgePiano) && b.value("body_kind") == BodyGuitar, "another bridge leaves the body as it is");
		b.check(b.pick(courses::MATTER_ID, MATERIAL_GUT + 1) && b.value("string_set") == Sitar, "the strings are all of another matter");
		b.check(ModuleInstrument::name([&b](const std::string &suffix) { return b.state.getRawParameterValue("m1_" + suffix)->load(); }) == "Sitar / Guitar", "both parts are in its name");
		InstrumentBuilder::choose(KnobWriter(b.state, "m1_"), "exciter", ExciterBow);
		const auto bowed = listen(b.sound());
		std::printf("    bowed: %.1f dB, peak %.3f\n", bowed.level, bowed.peak);
		b.check(sounds(bowed), "and the bow makes it sound");
		const float carved = b.state.getRawParameterValue(juce::String("m1_") + body::THICKNESS_ID)->load();
		b.pick(body::WOOD_ID, TableWoods::Snakeskin);
		const float stretched = b.state.getRawParameterValue(juce::String("m1_") + body::THICKNESS_ID)->load();
		b.pick(body::WOOD_ID, TableWoods::Spruce);
		b.check(stretched < 0.5f * carved && std::abs(b.state.getRawParameterValue(juce::String("m1_") + body::THICKNESS_ID)->load() - carved) < 0.01f, "a skin is stretched thin, and a wood carved again");
	}

	// A sound of before says the matter of its strings with the material of its module, and shows it.
	void older(Bench &b)
	{
		b.pick("string_set", ClassicalGuitar);
		b.check(b.value("tarab_enabled") == 0 && b.value("chikari_enabled") == 0, "a guitar has none");
		auto *menu = control<InstrumentMenu>(b.editor, "m1_string_matter");
		b.check(menu != nullptr && menu->getChoice() == 0 && b.value("material") == MATERIAL_NYLON, "a guitar is strung as it is built");
		set(b.state, "m1_material", MATERIAL_STEEL);
		frames(b.editor);
		b.check(menu != nullptr && menu->getText() == "Steel", "steel strings from an older sound are shown");
		b.check(b.pick("string_matter", 0) && b.value("material") == MATERIAL_NYLON && menu->getText() == courses::AS_BUILT_NAME, "and can be left for its own");
	}

	void thrown(Bench &b)
	{
		auto *dice = named<AssemblyDice>(b.editor, "m1_assembly_dice");
		if (dice == nullptr)
			return b.check(false, "the dice are in Focus");
		InstrumentBuilder::choose(KnobWriter(b.state, "m1_"), "geom", GEOM_MEMBRANE); // whatever it was
		b.processor->instrumentNames().give(0, {"Mine", "string_set:1"});
		const auto before = b.sound();
		std::vector<Values> each{before};
		for (int i = 0; i < THROWS; ++i)
		{
			dice->onClick();
			each.push_back(b.sound());
		}
		b.check(b.value("geom") == GEOM_STRING && b.processor->instrumentNames().all()[0].instrument.name.isEmpty(), "a drum becomes strings, and the name given to the one before goes with it");
		b.check(std::adjacent_find(each.begin(), each.end()) == each.end(), "no throw gives the same twice");
		for (int i = 0; i < THROWS; ++i)
			b.processor->edits().move(false);
		b.check(b.sound() == before, "each is one change to undo");
	}

	void atRandom(Bench &b)
	{
		AssemblyDraw::Dice dice(1);
		std::vector<Values> drawn;
		std::map<const char *, std::set<int>> seen;
		std::vector<std::string> names;
		for (int i = 0; i < DRAWS; ++i)
		{
			InstrumentBuilder::assemble(KnobWriter(b.state, "m1_"), AssemblyDraw::draw(dice));
			drawn.push_back(b.sound());
			names.push_back(b.state.getParameter("m1_string_set")->getCurrentValueAsText().toStdString() + ", " + b.state.getParameter("m1_string_matter")->getCurrentValueAsText().toStdString() + ", " +
							b.state.getParameter("m1_body_kind")->getCurrentValueAsText().toStdString() + ", " + b.state.getParameter("m1_body_wood")->getCurrentValueAsText().toStdString() + ", " +
							b.state.getParameter("m1_body_carrier")->getCurrentValueAsText().toStdString() + ", " + b.state.getParameter("m1_exciter")->getCurrentValueAsText().toStdString());
			for (const char *part : {"string_set", "string_matter", "body_kind", "body_wood", "body_carrier", "exciter"})
				seen[part].insert(b.value(part));
		}
		b.check(std::all_of(seen.begin(), seen.end(), [](const auto &part) { return part.second.size() >= 3; }), "every part of it changes from one throw to the next");
		bool heardAll = true, tuned = true;
		for (int first = 0; first < DRAWS; first += AT_ONCE)
		{
			std::vector<std::future<Heard>> under;
			for (int i = first; i < std::min(DRAWS, first + AT_ONCE); ++i)
				under.push_back(std::async(std::launch::async, [&sound = drawn[static_cast<std::size_t>(i)]] { return listen(sound); }));
			for (std::size_t i = 0; i < under.size(); ++i)
			{
				const auto heard = under[i].get();
				const auto &name = names[static_cast<std::size_t>(first) + i];
				const bool in = name.find("Pluck") == std::string::npos || std::abs(heard.cents) < OUT_OF_TUNE || name.find("Piano, ") != std::string::npos; // a light body may swallow a string of a piano (PianoWires); struck by a heavy hammer, a light string leaves the body to ring
				heardAll &= sounds(heard);
				tuned &= in;
				std::printf("    %s %6.1f dB, peak %.3f, %+6.1f cents: %s\n", sounds(heard) && in ? "  " : "!!", heard.level, heard.peak, heard.cents, name.c_str());
			}
		}
		b.check(heardAll, "every one of them sounds, and none drowns the others");
		b.check(tuned, "plucked, they are in tune");
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	Bench b;
	partByPart(b);
	older(b);
	thrown(b);
	atRandom(b);
	std::printf("[%s] Instruments assembled part by part, or at random\n", b.ok ? "PASS" : "FAIL");
	return b.ok ? 0 : 1;
}
