// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/drums/DrumConstants.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/drums/JingleConstants.hpp"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ModuleGeom.hpp"
#include "models/bodies/ExciterType.hpp"
#include "support/stage/EditorHarness.hpp"
#include "widgets/bodies/HeadMap.h"
#include "widgets/pads/PadGrid.h"
#include "widgets/modules/ModuleCard.h"
#include "widgets/modules/ModulePowerSwitch.h"
#include <cmath>
#include <cstdio>

// The instruments a body can be: a membrane offers its drums, a bell its sets of small bells, a tube its flutes, and choosing
// one builds it. Their settings are pages of Focus.
int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("drum-test"));
	GrmMonolithPluginEditor editor(*processor);
	auto &state = processor->getAPVTS();
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};

	set(state, "m1_geom", 3.0f);
	set(state, "m1_keytrack", 1.0f);
	flushChanges();
	auto *open = awaitSettings(editor, "m1_");
	check(open != nullptr, "a membrane offers its drums");
	if (!open)
		return 1;
	open->onClick();
	flushChanges();
	auto *menu = control<ParamMenu>(editor, "m1_drum");
	check(processor->viewState().shown() == instrument::MainView::Focus && menu && menu->getCount() == instrument::DrumCount, "every drum is listed, in Focus");
	if (!menu)
		return 1;
	for (int drum = instrument::DrumCount - 1; drum >= instrument::DrumTabla; --drum)
	{
		menu->choose(drum);
		flushChanges();
		const auto &head = instrument::drums::HEADS[drum];
		const auto read = [&](const char *id) { return state.getRawParameterValue(juce::String("m1_") + id)->load(); };
		const bool built = std::lround(read(instrument::drums::PARAMETER)) == drum && read("keytrack") == 0.0f &&
			std::abs(read("size") / head.diameter - 1.0) < 0.01 && std::abs(read("tension") / head.tension - 1.0) < 0.01 &&
			std::lround(read("material")) == head.material;
		check(built, head.name);
		if (argc > 1)
			preview(editor, juce::String(argv[1]) + "/drum-" + head.name + ".png");
	}
	// A played key lights up, and only that one.
	set(state, "m1_drum", static_cast<float>(instrument::DrumDjembe));
	flushChanges();
	frames(editor);
	auto *keys = named<PadGrid>(editor, "Pads");
	check(keys != nullptr, "the drum shows its pads");
	if (!keys)
		return 1;
	constexpr int SLAP = 4, BLOCK = 512;
	constexpr double RATE = 48000.0;
	processor->prepareToPlay(RATE, BLOCK);
	juce::AudioBuffer<float> audio(processor->getTotalNumOutputChannels(), BLOCK);
	const auto play = [&](juce::MidiBuffer messages) { processor->processBlock(audio, messages); };
	// The solver thread must have delivered the drum before a key is one of its strokes.
	for (int attempt = 0; attempt < 100 && keys->glowOf(SLAP) == 0.0f; ++attempt)
	{
		juce::MidiBuffer strike;
		strike.addEvent(juce::MidiMessage::noteOff(1, 60 + SLAP), 0);
		strike.addEvent(juce::MidiMessage::noteOn(1, 60 + SLAP, 0.8f), 1);
		play(strike);
		keys->refresh(1.0);
		flushChanges();
	}
	int lit = 0;
	for (int key = 0; key < instrument::DRUM_PADS; ++key)
		lit += keys->glowOf(key) > 0.0f;
	check(keys->glowOf(SLAP) > 0.9f && lit == 1, "a played key lights its pad, alone");
	if (argc > 1)
		preview(editor, juce::String(argv[1]) + "/drum-lit.png");
	keys->refresh(3.0);
	check(keys->glowOf(SLAP) == 0.0f, "and fades");
	const auto pad = keys->padBounds(SLAP).getCentre();
	dragMouse(*keys, pad, pad);
	play({});
	keys->refresh(0.0);
	check(keys->glowOf(SLAP) == 1.0f && keys->getChosen() == SLAP, "a click plays a pad and chooses it");

	// A stroke is called as its player calls it: a double-click on its name.
	const auto &kit = keys->getKit();
	const auto call = [&](const char *name)
	{
		const auto written = keys->padBounds(SLAP).getTopLeft().translated(14.0f, 12.0f);
		dragMouse(*keys, written, written, 0, 2);
		keys->mouseDoubleClick(mouse(*keys, written, written, juce::ModifierKeys(), 2, false));
		if (auto *text = keys->getNaming(); text != nullptr && text->isVisible())
		{
			text->setText(name, false);
			text->onReturnKey();
		}
		frames(editor);
	};
	check(kit.labelOf(SLAP) == "Slap" && kit.labelOf(SLAP + 3) == "Clo", "on a step, four letters tell them apart");
	call("Pa!");
	check(kit.labelOf(SLAP) == "Pa!" && kit.nameOf(SLAP) == "Pa!" && kit.nameOf(SLAP + 1) != "Pa!", "a stroke takes the name it is given");
	processor->edits().move(false);
	frames(editor);
	check(kit.nameOf(SLAP) == "Slap", "which one step back takes away");
	call("Pa!");
	call("");
	check(kit.nameOf(SLAP) == "Slap", "left empty, it has its own again");

	// Its own map: another stroke, another place.
	const auto knob = [&](const char *what) { return state.getRawParameterValue(juce::String("m1_") + instrument::ParameterRegistry::padId(SLAP, what))->load(); };
	auto *stroke = control<ParamMenu>(editor, juce::String("m1_") + instrument::ParameterRegistry::padId(SLAP, instrument::PAD_STROKE_ID));
	check(stroke && stroke->getText() == "As built: Slap", "its stroke is named");
	auto *head = named<HeadMap>(editor, "Drum head");
	if (!head || !stroke)
		return 1;
	const auto mark = head->markOf(SLAP), centre = head->getLocalBounds().toFloat().getCentre();
	dragMouse(*head, mark, centre + (mark - centre) * 0.5f);
	frames(editor);
	check(std::abs(knob("place") + 0.45f) < 0.02f, "its mark on the head is pulled towards the centre");
	// What changes is heard, and silence is a choice.
	const auto sounds = [&](float force)
	{
		play({});
		keys->refresh(3.0);
		set(state, juce::String("m1_") + instrument::ParameterRegistry::padId(SLAP, instrument::PAD_FORCE_ID), force);
		bool heard = false;
		for (int i = 0; i < 30; ++i)
		{
			frames(editor, 1);
			play({});
			heard |= keys->glowOf(SLAP) > 0.0f;
		}
		return heard;
	};
	set(state, "m1_keyboard", 0.0f);
	check(sounds(0.4f), "a pad that is changed is heard, even on a drum no key is given to");
	processor->viewState().padsHeard.store(false);
	check(!sounds(0.6f), "or not, when it is set in silence");
	processor->viewState().padsHeard.store(true);
	set(state, "m1_keyboard", 1.0f);
	stroke->choose(1);
	frames(editor);
	check(stroke->getText() == "Bass", "it can play another stroke");
	check(press(editor, "As built") && knob("place") == 0.0f && knob("stroke") == 0.0f, "one button gives it back its own");
	check(processor->edits().move(false) && knob("stroke") == 1.0f, "and undo the other");
	set(state, juce::String("m1_") + instrument::ParameterRegistry::padId(SLAP, instrument::PAD_STROKE_ID), 0.0f);
	frames(editor);

	// From a card of Overview, the same.
	showView(*processor, editor, instrument::MainView::Overview);
	auto *onCard = control<ParamMenu>(editor, "m1_drum");
	if (onCard)
		onCard->choose(instrument::DrumTabla);
	flushChanges();
	check(onCard && std::abs(state.getRawParameterValue("m1_size")->load() / instrument::drums::HEADS[instrument::DrumTabla].diameter - 1.0) < 0.01, "a drum picked on a card is built too");

	set(state, "m2_geom", 4.0f);
	flushChanges();
	auto *bells = awaitSettings(editor, "m2_");
	check(bells != nullptr, "a bell offers its sets of small bells");
	if (!bells)
		return 1;
	bells->onClick();
	flushChanges();
	auto *sets = control<ParamMenu>(editor, juce::String("m2_") + instrument::jingles::PARAMETER);
	check(sets && sets->getCount() == instrument::JingleCount, "every set is listed");
	if (!sets)
		return 1;
	sets->choose(instrument::JingleSleighBells);
	flushChanges();
	const auto &sleigh = instrument::jingles::SETS[instrument::JingleSleighBells];
	check(std::lround(state.getRawParameterValue("m2_exciter")->load()) == instrument::ExciterShake &&
		std::abs(state.getRawParameterValue("m2_size")->load() / sleigh.diameter - 1.0) < 0.02, "choosing one builds its bells and shakes them");
	if (argc > 1)
		preview(editor, juce::String(argv[1]) + "/bells.png");
	auto *delay = control<ParamKnob>(editor, "m2_note_delay");
	auto *softer = control<ParamSwitch>(editor, "m2_note_delay_soft");
	check(delay && softer, "its keys can answer later");
	if (delay && softer)
	{
		delay->getSlider().setValue(40.0, juce::sendNotificationSync);
		softer->getButton().setToggleState(true, juce::sendNotificationSync);
		flushChanges();
		check(std::abs(state.getRawParameterValue("m2_note_delay")->load() - 40.0f) < 0.5f && state.getRawParameterValue("m2_note_delay_soft")->load() == 1.0f,
			"by a fixed time, or the later the softer");
	}
	auto *body = state.getParameter("m2_geom");
	body->setValueNotifyingHost(body->convertTo0to1(static_cast<float>(instrument::GEOM_OPEN_TUBE)));
	flushChanges();
	set(state, "m2_exciter", static_cast<float>(instrument::ExciterBlow));
	flushChanges();
	auto *choices = control<ParamMenu>(editor, juce::String("m2_") + instrument::flutes::PARAMETER);
	check(choices && choices->getCount() == instrument::FluteCount, "a blown tube lists the flutes of the world");
	if (!choices)
		return 1;
	choices->choose(instrument::FlutePan);
	flushChanges();
	const auto &pan = instrument::flutes::SPECS[instrument::FlutePan];
	check(std::lround(state.getRawParameterValue("m2_exciter")->load()) == instrument::ExciterBlow &&
		std::lround(state.getRawParameterValue("m2_geom")->load()) == instrument::GEOM_CLOSED_TUBE &&
		std::abs(state.getRawParameterValue("m2_thickness")->load() / pan.bore - 1.0) < 0.02, "choosing one builds its bore and blows it");
	if (argc > 1)
		preview(editor, juce::String(argv[1]) + "/flutes.png");
	set(state, "m2_exciter", static_cast<float>(instrument::ExciterLips));
	flushChanges();
	check(control(editor, juce::String("m2_") + instrument::flutes::PARAMETER) == nullptr && control(editor, "m2_note_delay") != nullptr,
		"a tube played with the lips offers no flute, and keeps its settings");
	showView(*processor, editor, instrument::MainView::Overview);

	// The switch of the header: off, the module keeps its body; on, one that never had a body takes one.
	const auto bodyOf = [&](const char *prefix) { return std::lround(state.getRawParameterValue(juce::String(prefix) + "geom")->load()); };
	const auto on = [&](const char *prefix) { return state.getRawParameterValue(juce::String(prefix) + instrument::power::ID)->load() >= 0.5f; };
	auto *first = named<ModulePowerSwitch>(editor, "m1_power"), *third = named<ModulePowerSwitch>(editor, "m3_power");
	check(first && third && first->getToggleState() && !third->getToggleState(), "a module without a body shows as off");
	if (!first || !third)
		return 1;
	if (argc > 1)
		preview(editor, juce::String(argv[1]) + "/power-on.png");
	const auto kept = bodyOf("m1_");
	first->triggerClick();
	third->triggerClick();
	flushChanges();
	check(!first->getToggleState() && !on("m1_") && bodyOf("m1_") == kept, "switched off, a module keeps its body");
	check(third->getToggleState() && bodyOf("m3_") == instrument::power::FIRST_BODIES[2], "switched on, an empty module takes a body");
	if (argc > 1)
		preview(editor, juce::String(argv[1]) + "/power-off.png");
	auto *bodies = findVisible<ParamMenu>(*first->getParentComponent(), [](const auto &item) { return item.getParameterId() == "m1_geom"; });
	check(bodies != nullptr, "the bodies can be picked while the module is off");
	if (!bodies)
		return 1;
	bodies->choose(instrument::GEOM_STRING);
	flushChanges();
	check(first->getToggleState() && bodyOf("m1_") == instrument::GEOM_STRING, "picking a body switches the module on");
	std::printf("%s\n", passed ? "PASSED" : "FAILED");
	return passed ? 0 : 1;
}
