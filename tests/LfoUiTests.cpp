// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ParameterRegistry.h"
#include "models/LfoParams.hpp"
#include "support/EditorHarness.hpp"
#include "widgets/ParamMenu.h"
#include <cstdio>

// The gestures of a module: eight of them, one shown at a time in a card, all of them in the Gestures view.
namespace
{
	bool modulationCycle(juce::Slider &knob, juce::Component &control)
	{
		using Theme = grm::CustomLookAndFeel;
		Theme::setModulation(knob, 0.25f);
		if (Theme::modulation(knob) != 0.25f)
			return false;

		control.setEnabled(false);
		if (Theme::modulation(knob))
			return false; // A paint can precede the next animation frame.
		for (float amount : {0.5f, 0.0f, -0.5f})
		{
			Theme::setModulation(knob, amount);
			if (Theme::modulation(knob))
				return false;
		}

		control.setEnabled(true);
		if (Theme::modulation(knob))
			return false; // No stale position before the first fresh frame.
		Theme::setModulation(knob, 0.0f);
		if (Theme::modulation(knob) != 0.0f)
			return false;
		Theme::setModulation(knob, -0.25f);
		if (Theme::modulation(knob) != -0.25f)
			return false;
		Theme::setModulation(knob, std::nullopt);
		return !Theme::modulation(knob);
	}
}

int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	{
		juce::Component panel;
		juce::Slider knob(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
		panel.addAndMakeVisible(knob);
		check(modulationCycle(knob, knob), "disable and restore the knob");
		check(modulationCycle(knob, panel), "disable and restore the parent panel");
	}
	const auto folder = juce::File::createTempFile("grm-tabs");
	const PresetLibrary library(folder, PresetLibrary::Removal::Permanently);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	auto legacy = state.copyState().createXml();
	auto *missing = legacy->getChildByAttribute("id", "m1_4_lfo_depth");
	if (!missing)
		return 1;
	legacy->removeChildElement(missing, true);

	GrmMonolithPluginEditor editor(*processor);
	frames(editor);
	auto *card = named<juce::Component>(editor, "m1_card");
	if (!card)
		return 1;
	bool one = true;
	for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
	{
		one &= press(*card, "m1_gesture_" + juce::String(slot + 1));
		const auto id = juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_depth";
		auto *depth = named<juce::Slider>(*card, id);
		one &= depth != nullptr;
		if (!depth)
			break;
		depth->setValue(0.125 * (slot + 1), juce::sendNotificationSync);
		one &= std::abs(state.getRawParameterValue(id)->load() - 0.125f * static_cast<float>(slot + 1)) < 1e-4f;
		for (int other = 0; other < LFOS_PER_MODULE; ++other)
			one &= (named<juce::Slider>(*card, juce::String(ParameterRegistry::lfoPrefix("m1_", other)) + "lfo_depth") != nullptr) == (other == slot);
	}
	check(one, "each number shows its own gesture, alone");

	const auto route = [&](int slot, int target) { set(state, juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_target", static_cast<float>(target)); };
	route(1, LfoPan);
	route(2, LfoDepthBase + 1);
	route(3, LfoRateBase + 2);
	showView(*processor, editor, MainView::Gestures);
	const auto offers = [&](int slot, int target)
	{
		auto *menu = findVisible<ParamMenu>(editor, [&](const ParamMenu &item) { return item.getParameterId() == juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_target"; });
		return menu != nullptr && menu->isHeard(target);
	};
	check(!offers(7, LfoPan) && !offers(7, LfoDepthBase + 1), "a knob that moves already is not offered twice");
	check(!offers(1, LfoDepthBase + 3) && !offers(7, LfoRateBase + 7), "gestures never move each other in a circle");
	route(1, LfoNone);
	frames(editor);
	check(offers(7, LfoPan), "a knob let go is offered again");
	int rows = 0;
	for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
		rows += named<juce::Slider>(editor, juce::String(ParameterRegistry::lfoPrefix("m1_", slot)) + "lfo_depth") != nullptr;
	check(rows == LFOS_PER_MODULE, "the Gestures view has them all");
	if (argc > 1)
		preview(editor, argv[1]);

	juce::MemoryBlock snapshot;
	processor->getStateInformation(snapshot);
	check(library.write("Legacy", *legacy) && processor->getPresetManager().loadUser("Legacy") && state.getParameter("m1_4_lfo_depth")->getValue() == 0.0f, "an old preset gives a missing gesture its default");
	processor->setStateInformation(snapshot.getData(), static_cast<int>(snapshot.getSize()));
	check(state.getParameter("m1_4_lfo_depth")->getValue() == 0.5f && state.getParameter("m1_lfo_depth")->getValue() == 0.125f && state.getParameter("m1_8_lfo_depth")->getValue() == 1.0f, "a session finds them again");
	library.remove("Legacy");
	passed &= folder.deleteFile();
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
