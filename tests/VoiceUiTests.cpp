// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "models/ExciterType.hpp"
#include "support/EditorHarness.hpp"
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
	bool ok = !button(editor, "Voice");
	set(state, "m1_exciter", ExciterVoice);
	set(state, "m1_geom", GEOM_VOCAL_TRACT);
	set(state, "m1_size", 0.17f);
	flushChanges();
	auto *open = button(editor, "Voice");
	if (!open || !open->onClick)
		return 1;
	open->onClick();
	auto *style = named<juce::ComboBox>(editor, "Voice Style");
	auto *air = named<juce::ComboBox>(editor, "Voice Air");
	auto *done = button(editor, "Done");
	const auto label = [&editor](const juce::String &text)
	{
		return grmtest::editor::findVisible<juce::Label>(editor, [&](const juce::Label &item) { return item.getText() == text; });
	};
	// The harmonic is a BODY knob, next to Shape, no longer a menu of the dialog.
	// The organs of the mouth have their own row under the module.
	auto *shape = label("Shape");
	if (!style || !air || !done || !shape)
		return 1;
	auto *harmonic = grmtest::editor::findVisible<juce::Label>(*shape->getParentComponent(),
		[](const juce::Label &item) { return item.getText() == vocal::HARMONIC_NAME; });
	if (!harmonic)
		return 1;
	const auto besideShape = [&]
	{
		return harmonic->getScreenY() == shape->getScreenY() && harmonic->getScreenX() > shape->getScreenBounds().getRight();
	};
	for (const auto &organ : instrument::mouth::ORGANS)
		ok &= label(organ.name) != nullptr;
	ok &= named<juce::ComboBox>(editor, "Voice Harmonic") == nullptr && besideShape();
	ok &= style->getSelectedId() == 1 && air->getSelectedId() == 1 && !harmonic->isEnabled();
	auto trace = [&](const char *where)
	{
		std::printf("%s ok=%d style %d %.3f air %d harmonic %d beside %d visible %d\n", where, ok, style->getSelectedId(),
			state.getRawParameterValue("m1_voice_style")->load(), air->isEnabled(), harmonic->isEnabled(), besideShape(),
			open->isVisible());
	};
	trace("init");
	style->setSelectedId(1 + vocal::Overtone, juce::sendNotificationSync);
	flushChanges();
	trace("focus");
	ok &= air->isEnabled() && harmonic->isEnabled() && air->getBottom() < done->getY();
	ok &= state.getRawParameterValue("m2_voice_style")->load() == vocal::Choir;
	// A voice can run out of breath; or breathe in time.
	auto *breathing = named<juce::ComboBox>(editor, "Breathing");
	ok &= breathing != nullptr && breathing->getSelectedId() == 1 + CircularBreath && breathing->isItemEnabled(1 + RunsOut)
		&& breathing->getItemText(CircularBreath) == breath::SUNG_IN_TIME && breathing->getBottom() < done->getY();
	auto *singer = named<juce::ComboBox>(editor, "Singer");
	ok &= singer != nullptr && singer->getBottom() < done->getY();
	const auto length = [&state] { return state.getRawParameterValue("m1_size")->load(); };
	for (int who : {SingerWoman, SingerMan})
	{
		if (!singer)
			break;
		singer->setSelectedId(1 + who, juce::sendNotificationSync);
		flushChanges();
		ok &= std::abs(length() - vocal::TRACT_LENGTHS[who]) < 1e-3;
	}
	trace("singer");
	if (argc == 2 && juce::String(argv[1]) == "--preview")
	{
		style->setSelectedId(1 + vocal::Solo, juce::sendNotificationSync); // every organ of the mouth is heard
		flushChanges();
		ok &= preview(editor, "voice-preview.png") && preview(*shape->getParentComponent(), "voice-panel.png");
	}
	set(state, "m1_geom", GEOM_STRING);
	flushChanges();
	ok &= !harmonic->isEnabled() && air->isEnabled();
	set(state, "m1_geom", GEOM_VOCAL_TRACT);
	set(state, "m1_voice_style", vocal::Legacy);
	flushChanges();
	ok &= !harmonic->isEnabled() && !air->isEnabled();
	trace("legacy");
	done->onClick();
	set(state, "m1_exciter", ExciterPluck);
	flushChanges();
	ok &= open->isVisible() && open->getButtonText() == "Pluck";
	set(state, "m1_geom", GEOM_STRING);
	open->onClick();
	auto *tool = named<juce::ComboBox>(editor, "Pluck Tool");
	auto *span = named<juce::ComboBox>(editor, "Pluck Span");
	auto *width = named<juce::ComboBox>(editor, "Pluck Width");
	if (!tool || !span || !width)
		return 1;
	ok &= !span->isEnabled() && !width->isEnabled();
	tool->setSelectedId(1 + pluck::Mizrab, juce::sendNotificationSync);
	flushChanges();
	ok &= span->isEnabled() && width->isEnabled() && state.getRawParameterValue("m1_pluck_tool")->load() == pluck::Mizrab;
	if (argc == 2 && juce::String(argv[1]) == "--preview")
		ok &= preview(editor, "pluck-preview.png");
	set(state, "m1_geom", GEOM_BAR);
	flushChanges();
	ok &= span->isEnabled() && !width->isEnabled();
	set(state, "m1_pluck_tool", pluck::Nail);
	flushChanges();
	ok &= !span->isEnabled();
	button(editor, "Done")->onClick();
	set(state, "m1_exciter", ExciterStrike);
	flushChanges();
	ok &= !open->isVisible();
	std::printf("[%s] Voice action, Harmonic knob in BODY, mouth row, air, legacy mode and module isolation\n", ok ? "PASS" : "FAIL");
	return ok && folder.deleteFile() ? 0 : 1;
}
