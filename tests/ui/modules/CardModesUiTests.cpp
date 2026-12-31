// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/mix/MixerConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/player/BreathConstants.hpp"
#include "models/winds/Breathing.hpp"
#include "models/drums/DrumId.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/strings/StringSet.hpp"
#include "support/stage/EditorHarness.hpp"
#include "widgets/bodies/BodyView.h"
#include "widgets/bodies/BreathColumn.h"
#include "widgets/modules/ModuleCard.h"
#include "widgets/knobs/ParamKnob.h"
#include "widgets/knobs/ParamMenu.h"
#include "widgets/keys/KeysColumn.h"
#include "widgets/keys/VoicingColumn.h"
#include "widgets/bodies/DrumKeys.h"
#include "widgets/knobs/ParamSwitch.h"
#include "widgets/knobs/Segments.h"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include <cstdio>
#include <memory>

using namespace grmtest::editor;
using namespace instrument;

// What an artist reaches for on the card of a module without opening it: its level and its place first, how many notes it plays
// at once, what its player does of their breath and what its keys are, on its drawing.
namespace
{
	struct Bench
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("card-modes"));
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();
		GrmMonolithPluginEditor editor{*processor};

		Bench()
		{
			openAside(editor);
			for (int m = 2; m <= NUM_MODULES; ++m)
				set(state, "m" + juce::String(m) + "_power", 0.0f);
			showView(*processor, editor, MainView::Overview);
		}
		ModuleCard *card(int module = 1) { return named<ModuleCard>(editor, "m" + juce::String(module) + "_card"); }
		int value(const char *suffix) const { return juce::roundToInt(state.getRawParameterValue(juce::String("m1_") + suffix)->load()); }
		void play(std::initializer_list<std::pair<const char *, int>> choices)
		{
			for (const auto &[suffix, to] : choices)
				set(state, juce::String("m1_") + suffix, static_cast<float>(to));
			frames(editor);
		}
		template <class Column>
		Column *column(int module = 1)
		{
			auto *where = card(module);
			return where != nullptr ? findVisible<Column>(*where, [](const auto &) { return true; }) : nullptr;
		}
		// The values that can be chosen, and the one that is lit.
		template <class Column>
		std::pair<std::vector<int>, int> says()
		{
			auto *shown = column<Column>();
			if (shown == nullptr)
				return {{}, -1};
			std::vector<int> all;
			int lit = -1, lights = 0;
			for (int value = 0; value < 8; ++value)
				if (const auto *one = shown->button(value))
				{
					all.push_back(value);
					if (one->getToggleState())
					{
						lit = value;
						++lights;
					}
				}
			return {all, lights == 1 && lit == shown->getChoice() ? lit : -2};
		}
		template <class Column>
		bool click(int value)
		{
			auto *shown = column<Column>();
			auto *one = shown != nullptr ? shown->button(value) : nullptr;
			const bool sent = one != nullptr && clickWindow(*one, one->getLocalBounds().getCentre().toFloat(), 1);
			frames(editor, 40); // long enough for the history to keep it as one gesture
			return sent;
		}
	};
	using Values = std::vector<int>;
	constexpr int ONE = static_cast<int>(Voicing::Mono), LEGATO = static_cast<int>(Voicing::MonoLegato), CHORD = static_cast<int>(Voicing::Poly),
				  STRINGS = static_cast<int>(Voicing::PerWire), STRING_LEGATO = static_cast<int>(Voicing::WireLegato);
	constexpr int NOTES = static_cast<int>(KeyMeaning::Notes), PADS = static_cast<int>(KeyMeaning::Pads), HOLES = static_cast<int>(KeyMeaning::Holes), PIPES = static_cast<int>(KeyMeaning::Pipes),
				  HARMONICS = static_cast<int>(KeyMeaning::Harmonics);
	const Values PLAIN{CHORD, ONE, LEGATO}, STRUNG{CHORD, ONE, LEGATO, STRINGS, STRING_LEGATO}, SITAR{ONE, LEGATO, STRINGS, STRING_LEGATO};

	// Its first three knobs, on one line, in this order.
	bool levelFirst(ModuleCard &card)
	{
		std::vector<ParamKnob *> shown;
		for (auto *child : card.getChildren())
			if (auto *knob = dynamic_cast<ParamKnob *>(child); knob != nullptr && knob->isVisible())
				shown.push_back(knob);
		std::sort(shown.begin(), shown.end(), [](const auto *a, const auto *b) { return std::pair(a->getY(), a->getX()) < std::pair(b->getY(), b->getX()); });
		if (shown.size() < 3)
			return shown.empty(); // no room for any of them
		const char *wanted[] = {mixer::GAIN_ID, "pan", "distance"};
		bool all = true;
		for (std::size_t i = 0; i < 3; ++i)
			all &= shown[i]->getParameterId().endsWith(juce::String("_") + wanted[i]) && shown[i]->getY() == shown[0]->getY();
		return all;
	}

	// Nothing on the drawing covers anything else there, or leaves it.
	bool tidy(ModuleCard &card)
	{
		auto *drawing = findVisible<BodyView>(card, [](const auto &) { return true; });
		if (drawing == nullptr)
			return false;
		std::vector<std::pair<juce::String, juce::Rectangle<int>>> on;
		for (auto *child : card.getChildren())
			if (child->isVisible() && child != drawing && !child->getBounds().isEmpty() && drawing->getBounds().intersects(child->getBounds()))
				on.push_back({child->getName().isEmpty() ? juce::String(typeid(*child).name()) : child->getName(), child->getBounds()});
		bool clear = true;
		for (std::size_t i = 0; i < on.size(); ++i)
		{
			if (!drawing->getBounds().contains(on[i].second))
			{
				clear = false;
				std::printf("    %s leaves the drawing\n", on[i].first.toRawUTF8());
			}
			for (std::size_t j = i + 1; j < on.size(); ++j)
				if (on[i].second.intersects(on[j].second))
				{
					clear = false;
					std::printf("    %s %s covers %s %s\n", on[i].first.toRawUTF8(), on[i].second.toString().toRawUTF8(), on[j].first.toRawUTF8(), on[j].second.toString().toRawUTF8());
				}
		}
		return clear;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	Bench b;
	bool passed = true;
	const auto check = [&passed](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};

	// A flute: three ways to share its notes, three ways to breathe.
	b.play({{"power", 1}, {"geom", GEOM_OPEN_TUBE}, {"exciter", ExciterBlow}, {"keytrack", 1}, {"voicing", CHORD}, {"breathing", CircularBreath}});
	check(b.card() != nullptr && levelFirst(*b.card()), "gain, pan and distance come first");
	check(b.says<VoicingColumn>() == std::pair(PLAIN, CHORD) && b.says<BreathColumn>() == std::pair(Values{EndlessBreath, RunsOut, CircularBreath}, static_cast<int>(CircularBreath)), "a flute says how it is played and how it breathes");
	for (const int voicing : {ONE, LEGATO, CHORD})
		check(b.click<VoicingColumn>(voicing) && b.value("voicing") == voicing && b.says<VoicingColumn>().second == voicing, "a click chooses how many notes it plays at once");
	for (const int breath : {RunsOut, EndlessBreath, CircularBreath})
		check(b.click<BreathColumn>(breath) && b.value("breathing") == breath && b.says<BreathColumn>().second == breath && b.value("voicing") == CHORD, "a click chooses how it breathes, and nothing else");
	b.click<VoicingColumn>(CHORD);
	check(b.value("voicing") == CHORD && b.says<VoicingColumn>().second == CHORD, "the one that is lit stays lit when it is clicked");

	// A right click asks for a controller: it chooses nothing.
	bool asks = true;
	for (const char *id : {"m1_voicing_1", "m1_breathing_1", "m1_keyboard"})
	{
		auto *one = named<IconButton>(b.editor, id);
		const auto before = std::tuple(b.value("voicing"), b.value("breathing"), b.value("keyboard"));
		bool open = false; // at once: it goes when the window of another program comes in front
		const auto look = [&open] { open = juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0; };
		asks &= held(one != nullptr && clickWindow(*one, one->getLocalBounds().getCentre().toFloat(), 1, juce::ModifierKeys::rightButtonModifier, look) && open, __LINE__);
		juce::PopupMenu::dismissAllActiveMenus();
		frames(b.editor);
		asks &= held(before == std::tuple(b.value("voicing"), b.value("breathing"), b.value("keyboard")), __LINE__);
	}
	check(asks, "a right click opens the menu of the controllers, and chooses nothing");

	// Undone and done again, like any other gesture.
	b.click<VoicingColumn>(LEGATO);
	press(b.editor, "Undo");
	frames(b.editor);
	const bool undone = b.value("voicing") == CHORD && b.says<VoicingColumn>().second == CHORD;
	press(b.editor, "Redo");
	frames(b.editor);
	check(undone && b.value("voicing") == LEGATO && b.says<VoicingColumn>().second == LEGATO, "undone, and done again");

	// What the keys are: on a flute, holes, pipes or harmonics, as on its page.
	b.play({{"voicing", CHORD}, {flutes::PARAMETER, 1}, {flutes::PIPES_ID, 0}, {flutes::NATURAL_ID, 0}});
	bool fingered = held(b.says<KeysColumn>() == std::pair(Values{HOLES, PIPES, HARMONICS}, HOLES), __LINE__);
	for (const auto &[choice, pipes, natural] : {std::tuple{PIPES, 1, 0}, {HARMONICS, 1, 1}, {HOLES, 0, 0}, {HARMONICS, 0, 1}, {PIPES, 1, 0}})
		fingered &= held(b.click<KeysColumn>(choice) && b.says<KeysColumn>().second == choice && b.value(flutes::PIPES_ID) == pipes && b.value(flutes::NATURAL_ID) == natural, __LINE__);
	preview(b.editor, "build/claude/cap/keys-flute.png");
	b.processor->viewState().focusOf(0).topic.store(static_cast<int>(FocusTopic::Source));
	showView(*b.processor, b.editor, MainView::Focus);
	const auto *single = control<ParamSwitch>(b.editor, juce::String("m1_") + flutes::NATURAL_ID);
	fingered &= held(single != nullptr, __LINE__);
	b.play({{flutes::NATURAL_ID, 1}});
	showView(*b.processor, b.editor, MainView::Overview);
	fingered &= held(b.says<KeysColumn>().second == HARMONICS, __LINE__);
	b.play({{flutes::NATURAL_ID, 0}, {"keytrack", 0}});
	fingered &= held(b.column<KeysColumn>() == nullptr, __LINE__); // no key moves a finger there
	b.play({{"keytrack", 1}, {flutes::PARAMETER, 0}});
	fingered &= held(b.column<KeysColumn>() == nullptr, __LINE__); // an organ pipe
	check(fingered, "the keys of a flute are holes, pipes or harmonics, on its card and on its page");

	// On a head: notes or pads. A plain head is given its zones, in one step.
	b.play({{"geom", GEOM_MEMBRANE}, {"exciter", ExciterStrike}, {"drum", DrumFree}});
	set(b.state, "m1_pos", 0.15f);
	frames(b.editor, 40);
	const auto place = [&b] { return b.state.getRawParameterValue("m1_pos")->load(); };
	bool struck = held(b.says<KeysColumn>() == std::pair(Values{NOTES, PADS}, NOTES), __LINE__);
	struck &= held(b.click<KeysColumn>(PADS) && b.says<KeysColumn>().second == PADS && b.value("keytrack") == 0 && b.value("drum") == DrumZones && b.column<VoicingColumn>() == nullptr, __LINE__);
	preview(b.editor, "build/claude/cap/keys-head.png");
	b.processor->viewState().focusOf(0).topic.store(static_cast<int>(FocusTopic::Drum));
	showView(*b.processor, b.editor, MainView::Focus);
	auto *page = named<DrumKeys>(b.editor, "m1_drum_keys");
	auto *said = page != nullptr ? named<Segments>(*page, "Keys") : nullptr;
	struck &= held(said != nullptr && said->button(1).getToggleState(), __LINE__);
	struck &= held(said != nullptr && clickWindow(said->button(0), said->button(0).getLocalBounds().toFloat().getCentre(), 1), __LINE__);
	frames(b.editor, 40);
	showView(*b.processor, b.editor, MainView::Overview);
	struck &= held(b.says<KeysColumn>().second == NOTES && b.value("keytrack") == 1, __LINE__);
	press(b.editor, "Undo"); // the page
	press(b.editor, "Undo"); // the card
	frames(b.editor);
	struck &= held(b.says<KeysColumn>().second == NOTES && b.value("drum") == DrumFree && std::abs(place() - 0.15f) < 1e-4f, __LINE__);
	press(b.editor, "Redo");
	frames(b.editor);
	struck &= held(b.says<KeysColumn>().second == PADS && b.value("drum") == DrumZones, __LINE__);
	check(struck, "the keys of a head are notes or pads, on its card and on its page, undone in one step");

	// A right click there asks for a controller too.
	{
		auto *one = named<IconButton>(b.editor, "m1_keys_" + juce::String(NOTES));
		bool open = false;
		const auto look = [&open] { open = juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0; };
		const bool hit = one != nullptr && clickWindow(*one, one->getLocalBounds().getCentre().toFloat(), 1, juce::ModifierKeys::rightButtonModifier, look);
		juce::PopupMenu::dismissAllActiveMenus();
		frames(b.editor);
		check(hit && open && b.says<KeysColumn>().second == PADS, "a controller can choose what the keys are");
	}
	b.play({{"geom", GEOM_OPEN_TUBE}, {"exciter", ExciterBlow}, {"keytrack", 1}, {"drum", DrumFree}, {"voicing", LEGATO}});

	// Whoever blows has lungs, nobody else.
	bool lungs = true;
	for (int exciter = 0; exciter < EXCITER_TYPE_COUNT; ++exciter)
	{
		b.play({{"exciter", exciter}});
		const bool blows = exciter == ExciterVoice || exciter == ExciterLips || exciter == ExciterReed || exciter == ExciterBlow;
		lungs &= held((b.column<BreathColumn>() != nullptr) == blows, __LINE__) && held(b.column<VoicingColumn>() != nullptr, __LINE__) && tidy(*b.card());
	}
	b.play({{"exciter", ExciterVoice}});
	const auto *sung = b.column<BreathColumn>() != nullptr ? b.column<BreathColumn>()->button(CircularBreath) : nullptr;
	check(lungs && sung != nullptr && const_cast<IconButton *>(sung)->getTooltip().startsWith("Breathes in time"), "the breath is there where somebody blows, and says how a singer breathes");

	// Strings: a note on each of them too; a sitar has no chords on one string.
	b.play({{"geom", GEOM_STRING}, {"exciter", ExciterPluck}, {"string_set", ClassicalGuitar}, {"voicing", CHORD}});
	check(b.column<KeysColumn>() == nullptr, "the keys of a string are its notes: nothing to choose");
	const bool guitar = b.says<VoicingColumn>() == std::pair(STRUNG, CHORD) && b.click<VoicingColumn>(STRING_LEGATO) && b.value("voicing") == STRING_LEGATO;
	b.play({{"string_set", Sitar}, {"voicing", CHORD}});
	const bool sitar = b.says<VoicingColumn>() == std::pair(SITAR, STRINGS); // what is heard
	b.processor->viewState().focusOf(0).topic.store(static_cast<int>(FocusTopic::Keys));
	showView(*b.processor, b.editor, MainView::Focus);
	const auto *list = control<ParamMenu>(b.editor, "m1_voicing");
	check(list != nullptr && list->getChoice() == STRINGS, "the list of Focus says the same as the icons");
	showView(*b.processor, b.editor, MainView::Overview);
	b.play({{"voicing", STRING_LEGATO}, {"geom", GEOM_OPEN_TUBE}, {"exciter", ExciterStrike}});
	check(guitar && sitar && b.says<VoicingColumn>() == std::pair(PLAIN, CHORD) && b.value("voicing") == STRING_LEGATO, "strings have two more, and what is lit is what is heard");

	// Nothing to choose: a drum struck by its keys, a tanpura alone, a module that is off.
	b.play({{"geom", GEOM_MEMBRANE}, {"exciter", ExciterStrike}, {"keytrack", 0}, {"drum", DrumFree + 1}});
	const bool drum = b.column<VoicingColumn>() == nullptr;
	b.play({{"geom", GEOM_STRING}, {"exciter", ExciterPluck}, {"keytrack", 1}, {"string_set", Tanpura}, {AUTO_TANPURA_ID, 1}});
	const bool tanpura = b.column<VoicingColumn>() == nullptr;
	b.play({{AUTO_TANPURA_ID, 0}});
	const bool played = b.column<VoicingColumn>() != nullptr;
	b.play({{"power", 0}, {"exciter", ExciterBlow}, {"voicing", ONE}});
	const bool off = b.column<VoicingColumn>() == nullptr && b.column<BreathColumn>() == nullptr;
	b.play({{"power", 1}, {"geom", GEOM_OPEN_TUBE}});
	check(drum && tanpura && played && off && b.says<VoicingColumn>().second == ONE && b.column<BreathColumn>() != nullptr, "nothing is offered where it would change nothing, and the choice comes back");

	// One card or four, a small window or a large one, with and without what is docked under it.
	bool all = true;
	int lowest = 1000, tallest = 0;
	for (const int docked : {0, 1, 2, 3}) // nothing, the sequencer, all of it, a sequencer pulled up as far as it goes
		for (const int open : {1, 4})
			for (const auto &[wide, high] : {std::pair{600, 320}, {1400, 860}, {1900, 800}, {1000, 1300}})
				for (const auto &[geom, exciter, set_] : {std::tuple{GEOM_OPEN_TUBE, ExciterBlow, GenericStrings}, {GEOM_STRING, ExciterPluck, Sitar}, {GEOM_STRING, ExciterBlow, ClassicalGuitar}, {GEOM_VOCAL_TRACT, ExciterVoice, GenericStrings}})
				{
					b.editor.setSize(wide, high); // the least it can be, first
					auto &view = b.processor->viewState();
					view.sequencer.store(docked > 0);
					view.keyboard.store(docked == 2);
					view.mixer.store(docked == 2);
					view.stepsHeight.store(docked == 3 ? 3000 : 0);
					for (int m = 1; m <= NUM_MODULES; ++m)
					{
						const juce::String prefix = "m" + juce::String(m) + "_";
						set(b.state, prefix + "power", m <= open ? 1.0f : 0.0f);
						for (const auto &[suffix, to] : {std::pair<const char *, int>{"geom", geom}, {"exciter", exciter}, {"string_set", set_}, {"keytrack", 1}, {flutes::PARAMETER, 1}, {"drum", 2}})
							set(b.state, prefix + suffix, static_cast<float>(to));
					}
					showView(*b.processor, b.editor, MainView::Focus);
					showView(*b.processor, b.editor, MainView::Overview);
					if (auto *card = b.card())
					{
						const int height = findVisible<BodyView>(*card, [](const auto &) { return true; })->getHeight();
						lowest = juce::jmin(lowest, height);
						tallest = juce::jmax(tallest, height);
					}
					for (int m = 1; m <= open; ++m)
						if (auto *card = b.card(m); card == nullptr || !tidy(*card) || !levelFirst(*card))
						{
							all = false;
							std::printf("    module %d of %d, body %d, window %dx%d, docked %d, card %s\n", m, open, static_cast<int>(geom), b.editor.getWidth(), b.editor.getHeight(), docked, card != nullptr ? card->getBounds().toString().toRawUTF8() : "none");
						}
					all &= held(b.column<VoicingColumn>() != nullptr, __LINE__);
				}
	std::printf("    drawings of %d to %d px\n", lowest, tallest);
	check(all && tallest > lowest, "nothing covers anything on the drawing, whatever the size of the card");

	std::printf("[%s] the card of a module says how it is played\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
