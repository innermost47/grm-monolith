// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "support/EditorHarness.hpp"
#include "widgets/Fader.h"
#include "widgets/MixerDock.h"
#include "widgets/ParamButton.h"
#include <cmath>
#include <cstdio>
#include <memory>

using namespace grmtest::editor;
using namespace instrument;

// The mixer: tall strips with a fader along its decibels, folded when the three panels are open; mute and solo.
int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-mixer");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	auto &view = processor->viewState();
	GrmMonolithPluginEditor editor(*processor);
	bool passed = true;
	const auto check = [&passed](bool ok, const char *what) {
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	const auto dock = [&](bool steps, bool keys) {
		view.sequencer.store(steps);
		view.keyboard.store(keys);
		view.mixer.store(true);
		showView(*processor, editor, MainView::Overview);
		showView(*processor, editor, MainView::Focus);
		return named<MixerDock>(editor, "Mixer dock");
	};
	const auto value = [&state](const char *id) { return state.getRawParameterValue(id)->load(); };

	for (const auto &[steps, keys, tall] : {std::tuple{false, false, true}, {true, false, true}, {true, true, false}})
	{
		auto *mixer = dock(steps, keys);
		bool tidy = mixer != nullptr;
		for (const auto *id : {"m1_out_mix", "m2_mute", "m3_solo", "m4_out_mix", "coup_level", "m1_pan"})
		{
			auto *part = mixer ? control(*mixer, id) : nullptr;
			const bool placed = part != nullptr && part->getParentComponent()->getLocalBounds().contains(part->getBounds()) && !part->getBounds().isEmpty();
			const bool wanted = tall || !(juce::String(id).endsWith("pan"));
			tidy &= placed == wanted;
		}
		// Eight strips and the master, side by side; those that carry nothing yet have nothing to turn.
		int strips = 0, right = 0;
		for (auto *child : mixer ? mixer->getChildren() : juce::Array<juce::Component *>{})
		{
			const auto *strip = dynamic_cast<const MixerStrip *>(child);
			if (strip == nullptr)
				continue;
			tidy &= strip->getX() >= right && strip->getWidth() >= 60 && (strip->getNumChildComponents() == 0) == strip->getName().startsWith("Free");
			right = strip->getRight();
			++strips;
		}
		tidy &= strips == mixer::CHANNELS + 1;
		if (auto *fader = mixer ? control<Fader>(*mixer, "m1_out_mix") : nullptr)
			tidy &= tall ? fader->getHeight() >= 90 && fader->getSlider().getSliderStyle() == juce::Slider::LinearVertical : fader->getHeight() <= 26;
		check(tidy, tall ? "tall strips: place, fader, mute, solo" : "the three panels open: folded strips");
		if (argc > 1)
			preview(editor, juce::String(argv[1]) + (tall ? (steps ? "/mixer-two.png" : "/mixer-tall.png") : "/mixer-folded.png"));
	}

	auto *mixer = dock(false, false);
	auto *fader = control<Fader>(*mixer, "m1_out_mix");
	auto &slider = fader->getSlider();
	slider.setValue(0.5, juce::sendNotificationSync);
	flushChanges();
	check(std::abs(value("m1_out_mix") - 0.5f) < 1e-4f && slider.getTextFromValue(0.5) == "-6.0 dB" && slider.valueToProportionOfLength(0.5) > 0.75, "half the amplitude is 6 dB lower, high on the travel");
	const float low = static_cast<float>(slider.getPositionOfValue(0.5));
	dragMouse(slider, {12.0f, low}, {12.0f, low - 30.0f});
	flushChanges();
	check(value("m1_out_mix") > 0.6f, "a fader pulled up is louder");
	auto *master = control<Fader>(*mixer, "coup_level");
	master->getSlider().setValue(master->getSlider().proportionOfLengthToValue(0.0), juce::sendNotificationSync);
	flushChanges();
	check(std::abs(value("coup_level") + 30.0f) < 1e-3f, "the master stops at its lowest");
	master->getSlider().setValue(0.0, juce::sendNotificationSync);

	control<ParamButton>(*mixer, "m2_mute")->getButton().setToggleState(true, juce::sendNotificationSync);
	control<ParamButton>(*mixer, "m1_solo")->getButton().setToggleState(true, juce::sendNotificationSync);
	flushChanges();
	auto &presets = processor->getPresetManager();
	const bool set = value("m2_mute") == 1.0f && value("m1_solo") == 1.0f;
	presets.loadProgram(1);
	flushChanges();
	check(set && value("m2_mute") == 1.0f && value("m1_solo") == 1.0f, "mute and solo belong to the session: a preset leaves them");

	auto *second = named<juce::Component>(*mixer, "m2_strip");
	const juce::Point<float> at(second->getWidth() * 0.5f, second->getHeight() - 14.0f);
	dragMouse(*second, at, at);
	frames(editor);
	check(view.module.load() == 1, "a click on a strip chooses its module");
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
