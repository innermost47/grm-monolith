// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/gestures/GestureConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/room/keys/RoomKeyConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/bridge/TableWoods.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "models/bodies/BodyKind.hpp"
#include "models/drums/DrumId.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/stage/EditorHarness.hpp"
#include "widgets/feel/FeelBoard.h"
#include "widgets/gestures/GesturePicker.h"
#include "widgets/pads/PadSettings.h"
#include "widgets/room/RoomKeyView.h"
#include "widgets/rolls/StringsRoll.h"
#include <cstdio>
#include <memory>
#include <set>

using namespace grmtest::editor;
using namespace instrument;

// Every parameter has its place in a view: nothing is left that a window over the desk would have to show.
namespace
{
	struct Instrument
	{
		const char *name;
		std::vector<std::pair<const char *, float>> values; // of the module Alpha
	};

	const std::vector<Instrument> INSTRUMENTS{
		{"sitar", {{"geom", GEOM_STRING}, {"exciter", ExciterPluck}, {"keytrack", 1.0f}, {"string_set", Sitar}, {"tarab_enabled", 1.0f}, {"chikari_enabled", 1.0f}, {"voicing", 2.0f}}},
		{"tanpura", {{"string_set", Tanpura}, {"body_kind", BodyTanpura}}},
		{"sarod", {{"string_set", Sarod}, {"body_kind", BodySarod}, {"body_wood", TableWoods::Goatskin}}},
		{"piano", {{"exciter", ExciterStrike}, {"string_set", 0.0f}, {"body_kind", BodyNone}}},
		{"piano with its own table", {{"string_set", PianoStrings}, {"shape", 1.0f}}},
		{"bowed string", {{"exciter", ExciterBow}, {"string_set", 0.0f}}},
		{"drum", {{"exciter", ExciterStrike}, {"geom", GEOM_MEMBRANE}, {"drum", DrumDarbouka}}},
		{"drum by its strokes", {{"keytrack", 0.0f}}},
		{"snare", {{"keytrack", 1.0f}, {"drum", 0.0f}, {"snares", 0.5f}}},
		{"bells", {{"geom", GEOM_BELL}, {"exciter", ExciterShake}, {"keytrack", 0.0f}}},
		{"flute", {{"geom", GEOM_OPEN_TUBE}, {"exciter", ExciterBlow}, {"keytrack", 1.0f}}},
		{"flute with a mouth", {{"flute", FluteDizi}, {"blow_vibrato", 10.0f}}},
		{"reed", {{"geom", GEOM_CLOSED_TUBE}, {"exciter", ExciterReed}, {"reed", ReedDuduk}, {"blow_vibrato", 10.0f}}},
		{"horn", {{"geom", GEOM_CONE}, {"exciter", ExciterLips}}},
		{"singer", {{"geom", GEOM_VOCAL_TRACT}, {"exciter", ExciterVoice}, {"voice_style", 2.0f}}},
		{"singer with words", {{"voice_style", 4.0f}}},
	};

	bool allGoBack = true; // a double-click on any slider gives its usual value
	bool gathered = true;  // the switches stand together under the knobs, beside them in Feel, each with its name in full

	void checkSwitch(const juce::Component &parent, const ParamSwitch &lever)
	{
		const auto complain = [&](const char *how)
		{
			std::printf("  %s %s: %s of %d in %s\n", lever.getParameterId().toRawUTF8(), how, lever.getBounds().toString().toRawUTF8(), lever.preferredWidth(), parent.getLocalBounds().toString().toRawUTF8());
			gathered = false;
		};
		if (lever.getWidth() < lever.preferredWidth() || !parent.getLocalBounds().contains(lever.getBounds()))
			complain("is cut");
		for (const auto *other : parent.getChildren())
			if (dynamic_cast<const FeelModuleBlock *>(&parent) == nullptr && dynamic_cast<const FeelBoard *>(&parent) == nullptr && dynamic_cast<const ParamKnob *>(other) != nullptr && other->isVisible() && other->getY() < lever.getBottom() && lever.getY() < other->getBottom())
				return complain("stands among the knobs");
	}

	void gather(juce::Component &parent, std::set<juce::String> &seen)
	{
		for (auto *child : parent.getChildren())
			if (child->isVisible())
			{
				if (const auto *lever = dynamic_cast<ParamSwitch *>(child))
					checkSwitch(parent, *lever);
				if (auto *slider = dynamic_cast<juce::Slider *>(child); slider != nullptr && !slider->isDoubleClickReturnEnabled() && slider->getName() != "Tempo") // which is typed
				{
					std::printf("  no way back on %s\n", slider->getName().toRawUTF8());
					allGoBack = false;
				}
				if (dynamic_cast<RoomKeyView *>(child) != nullptr && child->isEnabled()) // its points are drawn by hand (KeysUi)
					for (int k = 0; k < RoomKeyShape::POINTS; ++k)
						seen.insert("m1_" + juce::String(roomkeys::pointId(k)));
				if (dynamic_cast<StringsRoll *>(child) != nullptr) // its drops are pulled by hand (SequencerUi)
					for (int k = 1; k <= courses::TANPURA_COUNT; ++k)
						for (const char *part : {courses::TANPURA_GAP_ID, courses::TANPURA_TOUCH_ID})
							seen.insert("m1_" + juce::String(part) + juce::String(k));
				if (auto *pads = dynamic_cast<PadSettings *>(child)) // one pad at a time
					for (int pad = 0; pad < DRUM_PADS; ++pad)
					{
						pads->show(pad);
						gather(*pads, seen);
					}
				if (const auto *found = dynamic_cast<ParamControl *>(child))
					seen.insert(found->getParameterId());
				if (const auto *picker = dynamic_cast<GesturePicker *>(child)) // it writes what the gesture moves, and where
					for (int route = 0; route < gestures::ROUTES; ++route)
						for (const char *part : {gestures::TARGET_ID, gestures::MODULE_ID})
							seen.insert(juce::String(ParameterRegistry::lfoPrefix("m1_", picker->getSlot())) + juce::String(gestures::routeId(part, route)));
				seen.insert(child->getName()); // the sliders that are not of the family carry their id as a name
				gather(*child, seen);
			}
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-reach");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	GrmMonolithPluginEditor editor(*processor);
	auto &view = processor->viewState();
	std::set<juce::String> seen;
	frames(editor);
	view.sequencer.store(false); // room for whole panels
	bool alone = true;
	const auto look = [&](MainView which) {
		showView(*processor, editor, which);
		gather(editor, seen);
		alone &= findVisible<Modal>(editor, [](const auto &) { return true; }) == nullptr;
	};
	for (const auto &instrument : INSTRUMENTS)
	{
		for (const auto &[id, value] : instrument.values)
			set(state, (juce::String("m1_") + id).toRawUTF8(), value);
		flushChanges();
		look(MainView::Overview);
		if (juce::String(instrument.name) == "tanpura") // left to itself, on its own roll
		{
			view.sequencer.store(true);
			set(state, "m1_tanpura_auto", 1.0f);
			showView(*processor, editor, MainView::Room); // what is docked shows with the next view
			look(MainView::Overview);
			alone &= press(editor, "m1_phrase");
			look(MainView::Overview);
			alone &= press(editor, "Close");
			set(state, "m1_tanpura_auto", 0.0f);
			view.sequencer.store(false);
		}
		for (int topic = 0; topic < static_cast<int>(FocusTopic::Count); ++topic)
		{
			view.focusOf(0).topic.store(topic);
			look(MainView::Focus);
			for (const bool squeezed : {true, false}) // the same page with less room
			{
				view.sequencer.store(squeezed);
				view.keyboard.store(squeezed);
				frames(editor);
				gather(editor, seen);
			}
			showView(*processor, editor, MainView::Overview);
		}
		view.focusOf(0).topic.store(0);
		showView(*processor, editor, MainView::Focus);
		if (&instrument == &INSTRUMENTS.front())
			for (int slot = 0; slot < LFOS_PER_MODULE; ++slot) // each gesture, free then in time
				for (const float synced : {0.0f, 1.0f})
				{
					set(state, (juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_sync").toRawUTF8(), synced);
					view.gesture[0].store(slot);
					for (int route = 0; route < gestures::ROUTES; ++route)
						set(state, juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + juce::String(gestures::routeId(gestures::TARGET_ID, route)), static_cast<float>(LfoSize + route + 1));
					showView(*processor, editor, MainView::Overview);
					look(MainView::Focus);
					alone &= press(editor, juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_target");
					gather(editor, seen);
				}
		for (const char *side : {"Gestures", "Breath", "Listens"})
			if (turnTo(editor, side))
				gather(editor, seen);
	}
	view.mixer.store(true);
	look(MainView::Overview);
	view.keyboard.store(true);
	view.sequencer.store(true);
	look(MainView::Overview);
	view.keyboard.store(false);
	view.mixer.store(false);
	view.sequencer.store(false);
	showView(*processor, editor, MainView::Overview);
	set(state, ROOM_KEY_ID, 1.0f); // the keys move the modules
	for (int m = 0; m < NUM_MODULES; ++m)
	{
		showView(*processor, editor, MainView::Room, m);
		gather(editor, seen);
		showView(*processor, editor, MainView::Overview); // a view reads the chosen module when it is made
	}
	for (auto which : {MainView::Gestures, MainView::Look, MainView::Feel})
		look(which);
	// Its switch turned over, a module shows the knob of the other side: Influence for whoever leads, Sensitivity for whoever follows.
	const float follows = state.getRawParameterValue("m1_feel")->load();
	set(state, "m1_feel", 1.0f - follows);
	look(MainView::Feel);
	set(state, "m1_feel", follows);

	// The four inputs are alike too: the last one, in the mixer and in Feel.
	view.module.store(0);
	view.choosePlace(place::COUNT - 1);
	view.mixer.store(true);
	{
		GrmMonolithPluginEditor another(*processor); // a mixer opens on the chosen strip
		frames(another);
		gather(another, seen);
	}
	view.mixer.store(false);

	// Kept for the sessions of older versions only: the organs of the mouth and the scale of each module took their place.
	// The source of an input is picked in a menu (MixerUi).
	std::set<juce::String> gone{"m10_source", "m1_lip_mouth", "m1_lip_amount", "m1_lip_vowel", "m1_lip_didj", "m1_lip_phonation"};
	for (int d = 0; d < OCTAVE_SEMITONES; ++d)
		gone.insert(juce::String(temperament::degreeId(d))); // one scale for all, now one for each
	int lost = 0;
	for (const auto &def : ParameterRegistry::definitions())
	{
		const juce::String id(def.id);
		const bool other = id.length() > 2 && id[0] == 'm' && id[2] == '_' && id[1] != '1'; // the four modules are alike
		if (id == SEQ_MIDI_MODE_ID && named<juce::Component>(editor, "Keys play")) // the two words of the top bar
			continue;
		if (def.retired || other || seen.count(id) != 0 || gone.count(id) != 0)
			continue;
		std::printf("  no place for %s\n", id.toRawUTF8());
		++lost;
	}
	const bool ok = held(alone, __LINE__) && held(allGoBack, __LINE__) && held(gathered, __LINE__) && lost == 0;
	std::printf("[%s] every parameter has its place in a view\n", ok ? "PASS" : "FAIL");
	return ok ? 0 : 1;
}
