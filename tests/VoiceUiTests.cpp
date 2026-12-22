// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "models/ExciterType.hpp"
#include "support/EditorHarness.hpp"
#include "core/MouthConstants.hpp"
#include "core/ParameterRegistry.h"
#include "widgets/ParamControl.h"
#include "widgets/VoiceDialog.hpp"
#include "core/PluckConstants.hpp"
#include <cmath>
#include <cstdio>
#include <memory>

int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-voice");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	GrmMonolithPluginEditor editor(*processor);
	showView(*processor, editor, MainView::Focus);
	bool ok = !button(editor, "Voice...");
	set(state, "m1_exciter", ExciterVoice);
	set(state, "m1_geom", GEOM_VOCAL_TRACT);
	set(state, "m1_size", 0.17f);
	flushChanges();
	auto *open = named<juce::TextButton>(editor, "m1_source");
	if (!open || !open->onClick)
		return missing(__LINE__);
	open->onClick();
	auto *style = named<juce::ComboBox>(editor, "Voice Style");
	auto *air = named<juce::ComboBox>(editor, "Voice Air");
	auto *done = button(editor, "Done");
	const auto label = [&editor](const juce::String &text)
	{
		return grmtest::editor::findVisible<ParamControl>(editor, [&](const ParamControl &item) { return item.getCaption() == text; });
	};
	// The harmonic is a BODY knob, next to the length of the tract, no longer a menu of the dialog.
	// The organs of the mouth have their own row under the module.
	auto *tract = label("Tract Length");
	if (!style || !air || !done || !tract)
		return missing(__LINE__);
	const auto *harmonic = label(vocal::HARMONIC_NAME);
	ok &= held(harmonic == nullptr, __LINE__); // not heard in a choir, not shown
	const auto hears = [&](const char *name) { const auto *found = label(name); return found != nullptr && found->isEnabled(); };
	for (const auto &organ : instrument::mouth::ORGANS)
		ok &= held(label(organ.name) != nullptr, __LINE__);
	ok &= held(named<juce::ComboBox>(editor, "Voice Harmonic") == nullptr, __LINE__);
	ok &= held(style->getSelectedId() == 1 && air->getSelectedId() == 1 && !hears(vocal::HARMONIC_NAME), __LINE__);
	auto trace = [&](const char *where)
	{
		std::printf("%s ok=%d style %d %.3f air %d harmonic %d visible %d\n", where, ok, style->getSelectedId(),
			state.getRawParameterValue("m1_voice_style")->load(), air->isEnabled(), hears(vocal::HARMONIC_NAME),
			open->isVisible());
	};
	trace("init");
	style->setSelectedId(1 + vocal::Overtone, juce::sendNotificationSync);
	flushChanges();
	trace("focus");
	ok &= held(air->isEnabled() && hears(vocal::HARMONIC_NAME) && label(vocal::HARMONIC_NAME)->getScreenY() == label("Tract Length")->getScreenY() && air->getBottom() < done->getY(), __LINE__);
	ok &= held(state.getRawParameterValue("m2_voice_style")->load() == vocal::Choir, __LINE__);
	// A voice can run out of breath; or breathe in time.
	auto *breathing = named<juce::ComboBox>(editor, "Breathing");
	ok &= held(breathing != nullptr && breathing->getSelectedId() == 1 + CircularBreath && breathing->isItemEnabled(1 + RunsOut)
		&& breathing->getItemText(CircularBreath) == breath::SUNG_IN_TIME && breathing->getBottom() < done->getY(), __LINE__);
	auto *singer = named<juce::ComboBox>(editor, "Singer");
	ok &= held(singer != nullptr && singer->getBottom() < done->getY(), __LINE__);
	const auto length = [&state] { return state.getRawParameterValue("m1_size")->load(); };
	for (int who : {SingerWoman, SingerMan})
	{
		if (!singer)
			break;
		singer->setSelectedId(1 + who, juce::sendNotificationSync);
		flushChanges();
		ok &= held(std::abs(length() - vocal::TRACT_LENGTHS[who]) < 1e-3, __LINE__);
	}
	trace("singer");
	if (argc == 2 && juce::String(argv[1]) == "--preview")
	{
		style->setSelectedId(1 + vocal::Solo, juce::sendNotificationSync); // every organ of the mouth is heard
		flushChanges();
		ok &= held(preview(editor, "voice-preview.png") && preview(*tract->getParentComponent(), "voice-panel.png"), __LINE__);
	}
	set(state, "m1_geom", GEOM_STRING);
	flushChanges();
	ok &= held(!hears(vocal::HARMONIC_NAME) && air->isEnabled(), __LINE__);
	set(state, "m1_geom", GEOM_VOCAL_TRACT);
	set(state, "m1_voice_style", vocal::Legacy);
	flushChanges();
	ok &= held(!hears(vocal::HARMONIC_NAME) && !air->isEnabled(), __LINE__);
	trace("legacy");
	done->onClick();
	set(state, "m1_exciter", ExciterPluck);
	flushChanges();
	ok &= held(open->isVisible() && open->getButtonText() == "Pluck...", __LINE__);
	set(state, "m1_geom", GEOM_STRING);
	open->onClick();
	auto *tool = named<juce::ComboBox>(editor, "Pluck Tool");
	auto *span = named<juce::ComboBox>(editor, "Pluck Span");
	auto *width = named<juce::ComboBox>(editor, "Pluck Width");
	if (!tool || !span || !width)
		return missing(__LINE__);
	ok &= held(!span->isEnabled() && !width->isEnabled(), __LINE__);
	tool->setSelectedId(1 + pluck::Mizrab, juce::sendNotificationSync);
	flushChanges();
	ok &= held(span->isEnabled() && width->isEnabled() && state.getRawParameterValue("m1_pluck_tool")->load() == pluck::Mizrab, __LINE__);
	if (argc == 2 && juce::String(argv[1]) == "--preview")
		ok &= held(preview(editor, "pluck-preview.png"), __LINE__);
	set(state, "m1_geom", GEOM_BAR);
	flushChanges();
	ok &= held(span->isEnabled() && !width->isEnabled(), __LINE__);
	set(state, "m1_pluck_tool", pluck::Nail);
	flushChanges();
	ok &= held(!span->isEnabled(), __LINE__);
	button(editor, "Done")->onClick();
	set(state, "m1_exciter", ExciterStrike);
	flushChanges();
	ok &= held(!open->isVisible(), __LINE__);
	std::printf("[%s] Voice action, Harmonic knob in BODY, mouth row, air, legacy mode and module isolation\n", ok ? "PASS" : "FAIL");
	return ok && folder.deleteFile() ? 0 : 1;
}
