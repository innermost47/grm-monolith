// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// One musician for several modules, as the artist meets them: tablas that find each other, one rhythm from the dice, ties that are made
// and undone in every view, kept by the session, and forgotten by nobody but a hand.
#include "support/stage/SongStage.hpp"
#include "support/stage/SoundBrowsing.hpp"
#include "core/drums/DrumKit.h"
#include "core/drums/Drums.h"
#include "core/modules/InstrumentBuilder.h"
#include "core/modules/ModuleSounds.h"
#include "core/rolls/PhraseEdit.h"
#include "core/modules/PlayerHands.h"
#include "core/modules/PlayerLinks.h"
#include "core/modules/PlayerSounds.h"
#include "widgets/modules/ModuleSoundButton.h"
#include "widgets/modules/PlayerButton.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	constexpr int DAYAN = 2, BAYAN = 3;
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	struct Band : SongStage
	{
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();

		Band() { sound("Sitar and Tabla"); }
		void sound(const juce::String &title)
		{
			auto &presets = processor->getPresetManager();
			for (int i = 0; i < presets.programCount(); ++i)
				if (PresetManager::titleOf(presets.programName(i)) == title)
					processor->edits().choosePreset(i);
			hands.settle(300);
			wait(0.05);
		}
		static PatternId of(int track) { return {0, track, 0}; }
		Players players() { return PlayerLinks(state).read(); }
		bool tied() { return players().together(DAYAN, BAYAN); }
		std::vector<StepValues> steps(int track) const { return stepsOf(data, of(track)); }
		PlayerButton *button(int module) { return findVisible<PlayerButton>(*editor, [&](const PlayerButton &one) { return one.getName() == "m" + juce::String(module + 1) + "_player"; }); }
		bool lit(int module)
		{
			auto *one = button(module);
			return one != nullptr && one->getButton().getToggleState();
		}
		// The line of its menu that starts so.
		bool pick(int module, const juce::String &line)
		{
			auto *one = button(module);
			if (one == nullptr)
				return false;
			const auto lines = one->menu();
			for (juce::PopupMenu::MenuItemIterator it(lines); it.next();)
				if (const auto &item = it.getItem(); item.isEnabled && item.text.startsWith(line) && item.action)
				{
					const auto act = item.action;
					act();
					wait(0.05);
					return true;
				}
			return false;
		}
		void click(const char *name) { press(*editor, name); wait(0.03); }
		void dice(int track) // its own die, on its row
		{
			processor->viewState().module.store(track);
			wait(0.03);
			click(("m" + juce::String(track + 1) + "_pattern_dice").toRawUTF8());
		}
		// How many strokes fall together, and how many of those are the two halves of one stroke.
		std::pair<int, int> together()
		{
			const DrumKit right(*processor, DAYAN), left(*processor, BAYAN);
			const auto &all = std::as_const(data);
			const auto &a = all.steps(of(DAYAN)), &b = all.steps(of(BAYAN));
			int both = 0, matched = 0;
			for (int i = 0; i < data.trackGrid(of(DAYAN)).count(); ++i)
			{
				const auto &one = a[static_cast<std::size_t>(i)], &other = b[static_cast<std::size_t>(i)];
				if (!one.gate || !other.gate)
					continue;
				++both;
				const auto bol = PlayerHands::bolOf(right.stroke(instrument::Drums::padOf(one.note)).name);
				matched += !bol.empty() && bol == PlayerHands::bolOf(left.stroke(instrument::Drums::padOf(other.note)).name) ? 1 : 0;
			}
			return {both, matched};
		}
	};
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Band s;
	auto &data = s.data;
	auto &edits = s.processor->edits();

	// They come together.
	check(s.tied() && !s.players().shares(0), "a template with tablas: one musician plays the two heads, the sitar has its own");
	check(s.lit(DAYAN) && s.lit(BAYAN) && !s.lit(0), "the overview shows it on their cards");
	for (const auto view : {MainView::Feel, MainView::Focus})
	{
		showView(*s.processor, *s.editor, view, DAYAN);
		s.wait(0.05);
		check(s.lit(DAYAN), view == MainView::Feel ? "Feel shows it" : "and Focus");
		if (argc > 1 && view == MainView::Feel)
			preview(*s.editor, argv[1]);
	}

	// One rhythm.
	showView(*s.processor, *s.editor, MainView::Overview);
	s.wait(0.05);
	int both = 0, matched = 0;
	bool moved = true;
	for (int i = 0; i < 40; ++i)
	{
		const auto right = s.steps(DAYAN), left = s.steps(BAYAN);
		i % 2 == 0 ? s.dice(DAYAN) : s.click("random_all");
		moved &= s.steps(DAYAN) != right && s.steps(BAYAN) != left;
		const auto [now, those] = s.together();
		both += now;
		matched += those;
	}
	std::printf("    %.1f strokes of both hands a throw\n", both / 40.0);
	check(moved, "the die of one, or that of the sequencer, draws both");
	check(both > 20 && matched == both, "and when both hands strike, it is one stroke: Na with Ge");
	const auto right = s.steps(DAYAN), left = s.steps(BAYAN);
	s.dice(BAYAN);
	edits.move(false);
	s.wait(0.05);
	check(s.steps(DAYAN) == right && s.steps(BAYAN) == left, "one undo takes the two back");

	// A part that a hand wrote stays, the other is drawn round it.
	Phrase mine;
	mine.enabled = true;
	mine.length = mine.loopEnd = 4.0;
	mine.notes.push_back({0.0, 0.5, DrumKit::keyOf(0), 0.8f});
	data.phrases.set(Band::of(BAYAN), mine);
	const auto written = notesOf(data, Band::of(BAYAN));
	const auto alone = s.steps(DAYAN);
	s.dice(DAYAN);
	check(notesOf(data, Band::of(BAYAN)) == written && s.steps(DAYAN) != alone, "a roll written by hand keeps its notes, the other head is still drawn");
	data.phrases.set(Band::of(BAYAN), Phrase{});
	s.wait(0.05);

	// Untied by hand.
	check(s.pick(DAYAN, "Its own musician") && !s.tied() && !s.lit(BAYAN), "its menu unties them");
	const auto rest = s.steps(BAYAN);
	s.dice(DAYAN);
	check(s.steps(BAYAN) == rest, "each die for its own then");
	edits.changeSound([&] { ModuleSounds::apply(s.state, s.processor->knobRests(), 0, ModuleSounds::initial()); }, 1u);
	check(!s.tied(), "another module changes: they stay apart");
	const auto drum = [&](int id) { edits.changeSound([&] { InstrumentBuilder::choose(KnobWriter(s.state, "m4_", &s.processor->knobRests()), "drum", id); }, 1u << BAYAN); s.wait(0.05); };
	drum(DrumDjembe);
	check(!s.tied(), "a djembe is no bayan");
	drum(DrumBayan);
	check(s.tied(), "the bayan comes back: they find each other");
	drum(DrumDjembe);
	check(!s.tied(), "one of the pair that is replaced goes its own way");
	edits.move(false);
	s.wait(0.05);
	check(s.tied(), "an undo gives the drum and the tie back");

	// By hand, others: two percussions, no more.
	const auto shape = [&](int m, int body, int exciter, int id)
	{
		edits.changeSound([&]
		{
			const KnobWriter knobs(s.state, ParameterRegistry::modulePrefix(m), &s.processor->knobRests());
			knobs.set("geom", body);
			knobs.set("exciter", exciter);
			knobs.set("drum", id);
		}, 1u << m);
		s.wait(0.1);
	};
	check(s.button(0) != nullptr && !s.button(0)->getButton().isVisible(), "a sitar has no such button");
	check(!s.pick(DAYAN, "Alpha"), "and is not in the list of the dayan");
	shape(1, GEOM_MEMBRANE, ExciterStrike, DrumDaf);
	check(s.button(1)->getButton().isVisible() && s.pick(1, "Gamma"), "a daf has one, with the dayan in its list");
	check(s.players().handsOf(1) == 0b0110u && !s.players().shares(BAYAN) && s.lit(1) && !s.lit(BAYAN), "it takes the place of the bayan, that is on its own again");
	shape(1, GEOM_STRING, ExciterPluck, DrumFree);
	check(!s.players().shares(DAYAN) && !s.lit(DAYAN), "it becomes a string: the tie is gone");
	edits.move(false);
	s.wait(0.05);
	check(s.players().together(1, DAYAN) && s.lit(DAYAN), "an undo gives the daf and the tie back");
	for (const int m : {0, 1, BAYAN})
		KnobWriter(s.state, ParameterRegistry::modulePrefix(m)).set(player::ID, 1);
	KnobWriter(s.state, "m3_").set(player::ID, 1);
	s.wait(0.05);
	check(s.tied() && !s.players().shares(0) && !s.players().shares(1), "four tied by an older project: the tablas alone hold");
	s.click("random_all");
	check(s.tied() && !s.steps(0).empty(), "the die of the sequencer still draws them all");

	// The session keeps them; one of before had nobody tied.
	juce::MemoryBlock saved;
	s.processor->getStateInformation(saved);
	auto other = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-players"));
	other->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
	check(PlayerLinks(other->getAPVTS()).read() == s.players(), "a session keeps who plays what");
	auto text = juce::AudioProcessor::getXmlFromBinary(saved.getData(), static_cast<int>(saved.getSize()));
	int dropped = 0;
	if (text != nullptr)
	{
		const std::function<void(juce::XmlElement &)> forget = [&](juce::XmlElement &parent)
		{
			for (auto *child = parent.getFirstChildElement(); child != nullptr;)
			{
				auto *next = child->getNextElement();
				if (child->getStringAttribute("id").endsWith("_player"))
				{
					parent.removeChildElement(child, true);
					++dropped;
				}
				else
					forget(*child);
				child = next;
			}
		};
		forget(*text);
		juce::MemoryBlock old;
		juce::AudioProcessor::copyXmlToBinary(*text, old);
		other->setStateInformation(old.getData(), static_cast<int>(old.getSize()));
	}
	check(dropped >= 4 && PlayerLinks(other->getAPVTS()).read() == Players{}, "one from before opens with nobody tied");

	// Several modules as one sound, in the list of one module.
	const auto body = [&](int m) { return juce::roundToInt(s.state.getRawParameterValue(juce::String(ParameterRegistry::modulePrefix(m)) + "geom")->load()); };
	const auto clear = [&](unsigned modules)
	{
		edits.changeSound([&]
		{
			for (int m = 0; m < NUM_MODULES; ++m)
				if ((modules >> m & 1u) != 0)
					KnobWriter(s.state, ParameterRegistry::modulePrefix(m), &s.processor->knobRests()).set("geom", GEOM_OFF);
		}, modules);
		s.wait(0.1);
	};
	const auto browse = [&](int m) { showView(*s.processor, *s.editor, MainView::Focus, m); return openBrowser(*s.editor, named<ModuleSoundButton>(*s.editor, "m" + juce::String(m + 1) + "_sounds")); };
	const auto list = [&](SoundBrowser &browser, const juce::String &name) { return pickLine(*s.editor, named<RowList>(browser, "Categories"), SoundBrowser::ALL) && pickLine(*s.editor, named<RowList>(browser, "Sounds"), name); };
	const auto whole = [&](int m) { return ModuleSounds::capture(s.state, m); };
	const auto same = [](const ModuleSound &a, const ModuleSound &b) { return a.matches(b); };
	s.sound("Sitar and Tabla");
	check(PlayerSounds::factory().size() == 2, "the pairs of the templates are in the list of one module");
	const juce::String pair(PlayerSounds::factory().front().name), notMine(PlayerSounds::factory().back().name);
	std::printf("    %s, %s\n", pair.toRawUTF8(), notMine.toRawUTF8());
	clear(0b1110u);
	const auto sitar = whole(0);
	auto *browser = browse(1);
	check(browser != nullptr && list(*browser, pair) && question(*s.editor) == nullptr, "taken where there is room, it asks nothing");
	if (browser != nullptr)
		browser->onDone();
	s.wait(0.1);
	check(s.players().handsOf(1) == 0b0110u && body(1) == GEOM_MEMBRANE && body(2) == GEOM_MEMBRANE && body(3) == GEOM_OFF && same(whole(0), sitar), "both heads come, tied, and nothing else moves");
	edits.move(false);
	s.wait(0.05);
	check(body(1) == GEOM_OFF && body(2) == GEOM_OFF && !s.players().shares(1), "one undo takes both back");

	// No room: it says so first.
	s.sound("Sitar and Tabla");
	edits.changeSound([&] { ModuleSounds::apply(s.state, s.processor->knobRests(), 1, whole(0)); }, 2u);
	const auto old = whole(1), first = whole(0);
	browser = browse(0);
	check(browser != nullptr && list(*browser, pair) && question(*s.editor) != nullptr && same(whole(0), first) && same(whole(1), old), "without room, it asks before anything moves");
	check(answer(*s.editor, "Cancel") && same(whole(0), first) && same(whole(1), old), "refused, nothing has moved");
	check(browser != nullptr && list(*browser, notMine) && answer(*s.editor, "Replace") && body(0) == GEOM_MEMBRANE && body(1) == GEOM_MEMBRANE && s.players().together(0, 1) && s.tied(), "accepted, it takes the module it named, and leaves the pair that plays already");
	if (browser != nullptr)
		browser->onDone();

	// The artist's own.
	s.sound("Sitar and Tabla");
	KnobWriter(s.state, "m4_").set("feel_max", 0.4);
	s.wait(0.05);
	const std::array<ModuleSound, 2> duo{whole(2), whole(3)};
	browser = browse(DAYAN);
	if (browser != nullptr)
	{
		browser->saveNew(true);
		if (auto *asked = question(*s.editor))
			if (auto *field = findVisible<juce::TextEditor>(*asked, [](const auto &) { return true; }))
				field->setText("My pair");
		check(answer(*s.editor, "Save"), "what one musician plays is kept under one name");
		browser->onDone();
	}
	s.sound("Piano");
	clear(0b1110u);
	const auto piano = whole(0);
	browser = browse(1);
	check(browser != nullptr && list(*browser, "My pair") && question(*s.editor) == nullptr, "taken elsewhere, on two modules that are free");
	if (browser != nullptr)
		browser->onDone();
	s.wait(0.1);
	check(s.players().handsOf(1) == 0b0110u && same(whole(1), duo[0]) && same(whole(2), duo[1]) && same(whole(0), piano), "the two as they were, tied, the piano untouched");
	check(std::abs(KnobWriter(s.state, "m3_").get("feel_max") - 0.4) < 0.01, "with what Feel makes of them");

	std::printf("%d failure(s)\n", failures);
	return failures;
}
