// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/winds/MouthConstants.hpp"
#include "core/strings/PluckConstants.hpp"
#include "core/winds/VocalConstants.hpp"
#include "core/winds/Vowels.h"
#include "widgets/bodies/VowelMenu.h"
#include "core/player/BreathConstants.hpp"
#include "models/winds/Breathing.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/stage/EditorHarness.hpp"
#include <cmath>
#include <cstdio>
#include <memory>

// The page of what excites a module: the singer and their voice, the finger or the pick.
int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-voice");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	GrmMonolithPluginEditor editor(*processor);
	const bool snapshots = argc == 2 && juce::String(argv[1]) == "--preview";
	showView(*processor, editor, MainView::Focus);
	bool ok = held(button(editor, "Voice") == nullptr, __LINE__);
	set(state, "m1_exciter", ExciterVoice);
	set(state, "m1_geom", GEOM_VOCAL_TRACT);
	set(state, "m1_size", 0.17f);
	flushChanges();
	const auto hears = [&](const juce::String &id) { const auto *found = control(editor, id); return found != nullptr && found->isEnabled(); };
	const juce::String harmonic = juce::String("m1_") + vocal::HARMONIC_ID, air = juce::String("m1_") + vocal::AIR_ID, breathes = juce::String("m1_") + breath::PARAMETER;

	// The harmonic is a knob of the body, next to the length of the tract; the organs of the mouth have their own section.
	ok &= held(hears("m1_size") && !hears(harmonic), __LINE__); // not heard in a choir, not shown
	for (const auto &organ : mouth::ORGANS)
		ok &= held(hears(juce::String("m1_") + organ.id), __LINE__);
	auto *style = control<ParamMenu>(editor, juce::String("m1_") + vocal::STYLE_ID); // under the picture, whatever the page
	if (!style)
		return missing(__LINE__);
	style->choose(vocal::Overtone);
	flushChanges();
	ok &= held(hears(harmonic) && control(editor, harmonic)->getScreenY() == control(editor, "m1_size")->getScreenY(), __LINE__);
	ok &= held(state.getRawParameterValue("m2_voice_style")->load() == vocal::Choir, __LINE__);

	if (!turnTo(editor, "Voice"))
		return missing(__LINE__);
	ok &= held(hears(air) && hears(juce::String("m1_") + vocal::THROAT_ID) && hears(harmonic), __LINE__);
	auto *singer = control<ParamMenu>(editor, juce::String("m1_") + vocal::SINGER_ID);
	if (!singer)
		return missing(__LINE__);
	for (int who : {SingerWoman, SingerMan})
	{
		singer->choose(who);
		flushChanges();
		ok &= held(std::abs(state.getRawParameterValue("m1_size")->load() - vocal::TRACT_LENGTHS[who]) < 1e-3, __LINE__);
	}
	// A vowel turns the organs in a single step, keeps its name until one of them is turned by hand, and an overtone singer has none.
	auto *vowel = named<VowelMenu>(editor, "m1_vowel");
	if (!vowel)
		return missing(__LINE__);
	ok &= held(!vowel->isEnabled(), __LINE__);
	set(state, "m1_voice_style", vocal::Solo);
	flushChanges();
	ok &= held(vowel->isEnabled() && vowel->getChoice() == 0, __LINE__);
	constexpr int SEE = 3;
	vowel->choose(SEE);
	flushChanges();
	const auto &see = Vowels::all()[SEE];
	ok &= held(vowel->getChoice() == SEE && vowel->getPill().getChoice() == see.name && std::abs(state.getRawParameterValue("m1_mouth_height")->load() - see.gesture.height) < 1e-3, __LINE__);
	set(state, "m1_mouth_jaw", 0.9f);
	flushChanges();
	ok &= held(vowel->getChoice() == Vowels::NONE && vowel->getPill().getChoice() == "As the organs stand", __LINE__);
	for (const char *knob : {vocal::RING_ID, vocal::FOLDS_ID, vocal::FADE_ID, vocal::BELLY_ID, vocal::WHEEL_ID})
		ok &= held(hears(juce::String("m1_") + knob), __LINE__);
	if (snapshots)
		ok &= held(preview(editor, "voice-body.png"), __LINE__);
	// Whoever sings words has a line of their own to draw; the others say why they have none.
	set(state, "m1_voice_style", vocal::Words);
	flushChanges();
	for (const char *knob : {vocal::SLIDE_ID, vocal::SCOOP_ID, vocal::VIBRATO_ID})
		ok &= held(hears(juce::String("m1_") + knob), __LINE__);
	ok &= held(preview(editor, "voice-line.png"), __LINE__);
	set(state, "m1_voice_style", vocal::Overtone);
	flushChanges();
	// A voice can run out of breath, or breathe in time: with the lungs, on the right.
	ok &= held(turnTo(editor, "Breath"), __LINE__);
	auto *breathing = control<ParamMenu>(editor, breathes);
	ok &= held(breathing != nullptr && breathing->getChoice() == CircularBreath && breathing->getText() == breath::SUNG_IN_TIME, __LINE__);
	if (snapshots)
		ok &= held(preview(editor, "voice-preview.png"), __LINE__);

	set(state, "m1_geom", GEOM_STRING);
	flushChanges();
	ok &= held(!hears(harmonic) && hears(air), __LINE__);
	set(state, "m1_geom", GEOM_VOCAL_TRACT);
	set(state, "m1_voice_style", vocal::Legacy);
	flushChanges();
	ok &= held(!hears(harmonic) && control(editor, air) && !hears(air), __LINE__);

	// The page stays when the exciter changes: it is now that of the pick.
	set(state, "m1_exciter", ExciterPluck);
	set(state, "m1_geom", GEOM_STRING);
	flushChanges();
	const juce::String tool = juce::String("m1_") + pluck::TOOL, span = juce::String("m1_") + pluck::SPAN, width = juce::String("m1_") + pluck::WIDTH;
	ok &= held(button(editor, "Pluck") != nullptr && button(editor, "Voice") == nullptr, __LINE__);
	auto *pick = control<ParamMenu>(editor, tool);
	if (!pick || !control(editor, span) || !control(editor, width))
		return missing(__LINE__);
	ok &= held(!hears(span) && !hears(width), __LINE__);
	pick->choose(pluck::Mizrab);
	flushChanges();
	ok &= held(hears(span) && hears(width) && state.getRawParameterValue(tool)->load() == pluck::Mizrab, __LINE__);
	if (snapshots)
		ok &= held(preview(editor, "pluck-preview.png"), __LINE__);
	set(state, "m1_geom", GEOM_BAR);
	flushChanges();
	ok &= held(hears(span) && !hears(width), __LINE__);
	set(state, tool, pluck::Nail);
	flushChanges();
	ok &= held(!hears(span), __LINE__);
	set(state, "m1_exciter", ExciterStrike);
	flushChanges();
	ok &= held(button(editor, "Pluck") == nullptr && control(editor, tool) == nullptr && control(editor, "m1_size") != nullptr, __LINE__); // back to the knobs
	std::printf("[%s] Voice and pluck pages, harmonic knob, mouth, singer, breath and module isolation\n", ok ? "PASS" : "FAIL");
	return ok && folder.deleteFile() ? 0 : 1;
}
