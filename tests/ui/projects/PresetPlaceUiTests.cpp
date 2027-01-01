// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// Another preset comes: the gain, the pan and the distance that the artist has turned stay where they are, and the others go where it wants them.
#include <cmath>
#include "support/stage/EditorHarness.hpp"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	int failures = 0;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", what);
		failures += !ok;
	};
	const auto folder = juce::File::createTempFile("grm-preset-place");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
	auto &state = processor->getAPVTS();
	auto &presets = processor->getPresetManager();
	const auto read = [&](const char *id) { return state.getRawParameterValue(id)->load(); };
	const auto is = [&](const char *id, float value) { return std::abs(read(id) - value) < 1e-3f * juce::jmax(1.0f, std::abs(value)); };
	const auto choose = [&](const juce::String &title)
	{
		for (int i = 0; i < presets.factoryNames().size(); ++i)
			if (PresetManager::titleOf(presets.factoryNames()[i]) == title)
				processor->edits().choosePreset(1 + presets.userPresetNames().size() + i);
		flushChanges();
	};

	choose("Man Singer");
	check(is("m1_distance", 1.5f), "nothing was turned: a singer stands where his preset puts him");
	choose("Woman Singer");
	check(is("m1_distance", 0.8f), "and the next one where hers does");
	set(state, "m1_gain", -6.0f);
	set(state, "m1_pan", 0.4f);
	set(state, "m2_pan", -0.7f); // of a module that is off
	choose("Man Singer");
	check(is("m1_gain", -6.0f) && is("m1_pan", 0.4f), "the gain and the pan that were turned stay");
	check(is("m1_distance", 1.5f), "the distance that was not is that of the preset");
	check(std::abs(processor->knobRests().of("m1_pan")) < 1e-4f, "a double click goes back to the preset");
	set(state, "m1_distance", 3.0f);
	choose("Children Choir");
	check(is("m1_gain", -6.0f) && is("m1_pan", 0.4f) && is("m1_distance", 3.0f), "through as many of them as there are");
	check(is("m2_pan", 0.3f) && is("m2_distance", 0.8f), "a module that was off takes its place in the choir");
	processor->edits().move(false);
	check(is("m1_distance", 3.0f) && is("m2_pan", 0.0f) && is("m1_gain", -6.0f), "undone in one step");
	processor->edits().move(true);
	check(is("m2_pan", 0.3f) && is("m1_pan", 0.4f), "and done again");

	check(presets.saveUser("Mine", "Voices"), "saved by the artist");
	flushChanges();
	choose("Man Singer");
	set(state, "m1_gain", 5.0f);
	processor->edits().choosePreset(1 + presets.userPresetNames().indexOf("Mine"));
	flushChanges();
	check(is("m1_gain", -6.0f) && is("m1_pan", 0.4f) && is("m1_distance", 3.0f) && is("m2_pan", 0.3f), "a preset of the artist comes back as it was saved");
	processor->edits().choosePreset(0);
	flushChanges();
	check(is("m1_gain", 0.0f) && is("m1_pan", 0.0f), "Init begins anew");
	editor.reset();
	folder.deleteRecursively();
	std::printf("%d failures\n", failures);
	return failures != 0;
}
