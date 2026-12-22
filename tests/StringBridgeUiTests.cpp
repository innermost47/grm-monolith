// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/StringSetConstants.hpp"
#include "models/StringBridge.hpp"
#include "support/EditorHarness.hpp"
#include "widgets/StringCourseMenu.h"
#include "widgets/ParamSwitch.h"
#include "widgets/SitarEditor.h"
#include <cstdio>
#include <memory>

namespace
{
	bool checkTarab(GrmMonolithAudioProcessor &processor, GrmMonolithPluginEditor &editor,
					const juce::File &folder, bool snapshot)
	{
		using namespace grmtest::editor;
		using namespace instrument;
		auto *action = button(editor, "Tarab...");
		if (!action || !action->onClick)
			return false;
		action->onClick();
		auto *panel = named<TarabEditor>(editor, "Tarab");
		if (!panel)
			return false;
		auto &state = processor.getAPVTS();
		auto *raga = named<juce::ComboBox>(*panel, "Tarab Raga");
		auto *tonic = named<juce::ComboBox>(*panel, "Tarab Sa");
		auto *pin = named<juce::ComboBox>(*panel, "Tarab 1");
		auto *mute = named<juce::ComboBox>(*panel, "Tarab 2");
		auto *last = named<juce::ComboBox>(*panel, "Tarab 13");
		auto *follow = button(*panel, "Reset all to raga");
		auto *level = named<juce::Slider>(*panel, "Tarab pickup");
		if (!raga || !tonic || !pin || !mute || !last || !follow || !level)
			return false;
		bool ok = held(!level->isEnabled(), __LINE__);
		ok &= held(!follow->isEnabled(), __LINE__);
		ok &= held(raga->getNumItems() == tarab::RAGA_COUNT, __LINE__);
		ok &= held(tonic->getSelectedId() == 1 + tarab::DEFAULT_SA && pin->getDescription().contains("D3 (62)"), __LINE__);
		ok &= held(panel->getLocalBounds().contains(last->getBounds()) && last->getHeight() >= ui::Dimensions{}.buttonHeight, __LINE__);
		if (!ok)
			std::printf("last wire %s in %s\n", last->getBounds().toString().toRawUTF8(), panel->getLocalBounds().toString().toRawUTF8());
		juce::Label label;
		ok &= held(tonic->getLookAndFeel().getOptionsForComboBoxPopupMenu(*tonic, label).getParentComponent() == named<juce::Component>(editor, ui::CONTENT_NAME), __LINE__);
		set(state, "m1_tarab_enabled", 1.0f);
		ok &= held(level->isEnabled() && level->getValue() == 0.0 && level->getTextFromValue(0.0) == "0.0 dB", __LINE__);
		level->setValue(tarab::PICKUP_LIMIT_DB, juce::sendNotificationSync);
		ok &= held(state.getRawParameterValue("m1_tarab_level")->load() == tarab::PICKUP_LIMIT_DB, __LINE__);
		level->setValue(0.0, juce::sendNotificationSync);
		pin->setSelectedId(1 + tarab::FIRST_PIN + 60, juce::sendNotificationSync);
		mute->setSelectedId(1 + tarab::MUTED, juce::sendNotificationSync);
		last->setSelectedId(1 + tarab::FIRST_PIN + 127, juce::sendNotificationSync);
		tonic->setSelectedId(1 + 61, juce::sendNotificationSync);
		raga->setSelectedId(2, juce::sendNotificationSync);
		ok &= held(state.getRawParameterValue("m1_tarab_raga")->load() == 1.0f &&
			state.getRawParameterValue("m1_tarab_tonic")->load() == 61.0f &&
			state.getRawParameterValue("m1_tarab_wire_13")->load() == tarab::FIRST_PIN + 127 &&
			state.getRawParameterValue("m2_tarab_enabled")->load() == 0.0f, __LINE__);
		ok &= held(follow->isEnabled() && pin->getDescription().contains("C3 (60)") && mute->getDescription() == "Silent", __LINE__);
		auto legacy = state.copyState().createXml();
		for (int i = legacy->getNumChildElements(); --i >= 0;)
		{
			auto *param = legacy->getChildElement(i);
			if (param->getStringAttribute(APVTS_PARAM_ID).endsWith("_sequencer") ||
				param->getStringAttribute(APVTS_PARAM_ID).contains("_tarab_") ||
				param->getStringAttribute(APVTS_PARAM_ID).contains("_sitar_key_"))
				legacy->removeChildElement(param, true);
		}
		PresetLibrary library(folder, PresetLibrary::Removal::Permanently);
		auto &presets = processor.getPresetManager();
		set(state, "m1_sequencer", 0.0f);
		ok &= held(library.write("PreTarab", *legacy) && presets.saveUser("Pinned") && presets.loadUser("PreTarab"), __LINE__);
		ok &= held(state.getRawParameterValue("m1_sequencer")->load() == 1.0f &&
			state.getRawParameterValue("m1_tarab_enabled")->load() == 0.0f &&
			state.getRawParameterValue("m1_tarab_tonic")->load() == tarab::DEFAULT_SA, __LINE__);
		ok &= held(presets.loadUser("Pinned") && state.getRawParameterValue("m1_tarab_enabled")->load() == 1.0f &&
			state.getRawParameterValue("m1_tarab_wire_1")->load() == tarab::FIRST_PIN + 60 &&
			state.getRawParameterValue("m1_tarab_wire_2")->load() == tarab::MUTED, __LINE__);
		ok &= held(state.getRawParameterValue("m1_sequencer")->load() == 0.0f, __LINE__);
		library.remove("PreTarab");
		library.remove("Pinned");
		follow->onClick();
		ok &= held(!follow->isEnabled() && pin->getDescription().contains("C#3 (61)") &&
			mute->getDescription().contains("Komal Ni") && last->getDescription() == "Silent", __LINE__);
		set(state, "m1_tarab_tonic", tarab::DEFAULT_SA);
		set(state, "m1_tarab_raga", 0.0f);
		auto *play = findVisible<juce::ToggleButton>(*panel, [](const auto &toggle)
			{ return toggle.getButtonText() == "Play tarab"; });
		if (!play || play->getToggleState() || !play->isEnabled())
			return false;
		play->setToggleState(true, juce::sendNotificationSync);
		ok &= held(state.getRawParameterValue("m1_tarab_play")->load() == 1
			&& state.getRawParameterValue("m2_tarab_play")->load() == 0, __LINE__);
		auto *gap = named<juce::Slider>(*panel, "Tarab gap");
		if (!gap || gap->isEnabled() || state.getRawParameterValue("m1_tarab_sweep")->load() != 0)
			return false;
		set(state, "m1_tarab_sweep", 1.0f);
		ok &= held(!gap->isEnabled(), __LINE__);
		set(state, "m1_tarab_auto", 0.0f);
		gap->setValue(32.0, juce::sendNotificationSync);
		ok &= held(gap->isEnabled() && state.getRawParameterValue("m1_tarab_gap_ms")->load() == 32
			&& state.getRawParameterValue("m2_tarab_sweep")->load() == 0, __LINE__);
		if (snapshot)
			ok &= held(preview(editor, "tarab-preview.png"), __LINE__);
		auto *playTab = button(*panel->getParentComponent(), "Play");
		if (!playTab || !playTab->onClick)
			return false;
		playTab->onClick();
		auto *forward = named<juce::ComboBox>(editor, "Key Tarab forward");
		auto *first = named<juce::ComboBox>(editor, "Key Tarab row 1");
		auto *resetKeys = button(editor, "Reset MIDI keys");
		if (!forward || !first || !resetKeys || !resetKeys->onClick)
			return false;
		ok &= held(first->getHeight() >= ui::Dimensions{}.buttonHeight && first->getSelectedId() == 1 + tarab::FIRST_KEY, __LINE__);
		forward->setSelectedId(1 + tarab::FIRST_KEY, juce::sendNotificationSync);
		ok &= held(first->getSelectedId() == 1 + tarab::FORWARD_KEY, __LINE__);
		first->setSelectedId(1 + 96, juce::sendNotificationSync);
		ok &= held(state.getRawParameterValue("m1_sitar_key_8")->load() == 96
			&& state.getRawParameterValue("m2_sitar_key_8")->load() == tarab::FIRST_KEY, __LINE__);
		ok &= held(presets.saveUser("Keys"), __LINE__);
		resetKeys->onClick();
		ok &= held(first->getSelectedId() == 1 + tarab::FIRST_KEY && forward->getSelectedId() == 1 + tarab::FORWARD_KEY, __LINE__);
		ok &= held(presets.loadUser("Keys") && first->getSelectedId() == 97, __LINE__);
		library.remove("Keys");
		resetKeys->onClick();
		if (snapshot)
			ok &= held(preview(editor, "sitar-play.png"), __LINE__);
		if (auto *close = button(editor, "Done"))
			close->onClick();
		else
			ok = false;
		std::printf("[%s] Tarab menus, editor scaling, pins, mutes and legacy preset round trip\n", ok ? "PASS" : "FAIL");
		return ok;
	}
}

int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-strings");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	GrmMonolithPluginEditor editor(*processor);
	showView(*processor, editor, MainView::Focus);
	auto *open = awaitSettings(editor, "m1_");
	if (!open || !open->onClick)
	{
		std::printf("Settings button missing, geom %.0f keytrack %.0f\n",
			state.getRawParameterValue("m1_geom")->load(), state.getRawParameterValue("m1_keytrack")->load());
		return missing(__LINE__);
	}
	auto *seq = named<AnalogSwitch>(editor, "m1_sequencer");
	auto *kb = named<AnalogSwitch>(editor, "m1_keyboard");
	if (!seq || !kb || !seq->getToggleState() || !kb->getToggleState() || seq->getScreenBounds().intersects(kb->getScreenBounds()))
		return missing(__LINE__);
	seq->setToggleState(false, juce::sendNotificationSync);
	bool ok = !state.getRawParameterValue("m1_sequencer")->load() && state.getRawParameterValue("m2_sequencer")->load();
	kb->setToggleState(false, juce::sendNotificationSync);
	seq->setToggleState(true, juce::sendNotificationSync);
	flushChanges();
	{
		auto &data = processor->getSequencerData();
		auto *signature = named<juce::ComboBox>(editor, "Bar signature");
		if (!signature)
			return missing(__LINE__);
		signature->setSelectedId(608, juce::sendNotificationSync);
		ok &= held(data.grid().count() == 12, __LINE__);
		data.steps(0)[0].gate = data.steps(0)[0].hold = true;
		set(state, "m1_lfo_sync", 1.0f);
		set(state, "m1_lfo_triplet", 1.0f);
		flushChanges();
		if (argc == 2 && juce::String(argv[1]) == "--preview")
			ok &= held(preview(editor, "routing.png"), __LINE__);
	}
	if (!ok) std::puts("Routing or signature failed");
	kb->setToggleState(true, juce::sendNotificationSync);
	for (auto type : {ExciterStrike, ExciterPluck})
	{
		set(state, "m1_exciter", type);
		set(state, "m1_string_set", ClassicalGuitar);
		open->onClick();
		auto *modal = findVisible<Modal>(editor, [](const Modal &) { return true; });
		if (!modal)
		{
			std::puts("Body did not present a visible modal");
			return missing(__LINE__);
		}
		auto *layout = named<juce::ComboBox>(*modal, "String Set");
		auto *course = named<StringCourseMenu>(*modal, "String number");
		auto *bridgeMenu = named<juce::ComboBox>(*modal, "String Bridge");
		auto *thread = named<juce::ComboBox>(*modal, "Jiva");
		auto *voicing = named<juce::ComboBox>(*modal, "Voicing");
		auto *automatic = named<juce::ToggleButton>(*modal, "Auto Meend");
		auto *duration = named<juce::Slider>(*modal, "Meend Time");
		if (!automatic || !duration || automatic->isEnabled() || duration->isEnabled())
			return missing(__LINE__);
		if (!voicing || !thread || voicing->getY() < thread->getBottom())
			return missing(__LINE__);
		if (thread->getNumItems() != static_cast<int>(std::size(bridge::THREAD_MM)))
			return missing(__LINE__);
		auto *done = button(*modal, "Done");
		if (!layout || !course || !bridgeMenu || !done)
		{
			std::printf("Found layout %d, course %d, bridge %d, Done %d\n",
				layout != nullptr, course != nullptr, bridgeMenu != nullptr, done != nullptr);
			for (auto *child : modal->getChildren())
				std::printf("  %s visible %d\n", child->getName().toRawUTF8(), child->isVisible());
			return missing(__LINE__);
		}
		ok &= held(layout->getSelectedId() == ClassicalGuitar + 1 && course->getNumItems() == courses::GUITAR_COUNT + 1, __LINE__);
		ok &= held(bridgeMenu->getNumItems() == StringBridgeCount, __LINE__);
		ok &= held(layout->getBottom() <= course->getY() && course->getBottom() <= bridgeMenu->getY()
			&& bridgeMenu->getBottom() <= thread->getY() && thread->getBottom() <= done->getY() && done->getBottom() <= editor.getHeight(), __LINE__);
		auto *message = findVisible<juce::Label>(*modal, [](const auto &label)
			{ return label.getText().startsWith("Strings count"); });
		if (!message)
			return missing(__LINE__);
		const auto inner = message->getLookAndFeel().getLabelBorderSize(*message).subtractedFrom(message->getBounds());
		ok &= held(inner.getHeight() >= 2.0f * message->getFont().getHeight() && message->getBottom() <= layout->getY(), __LINE__);
		int switches = 0;
		for (auto *child : modal->getChildren())
			if (dynamic_cast<juce::ToggleButton *>(child))
			{
				++switches;
				ok &= held(child->getY() >= voicing->getBottom() && child->getBottom() <= done->getY(), __LINE__);
			}
		ok &= held(switches == (type == ExciterStrike ? 4 : 1), __LINE__);
		if (!ok) std::printf("Layout %d: %d switches, message %d, font %.2f\n", type, switches, inner.getHeight(), message->getFont().getHeight());
		layout->setSelectedId(WireHarp + 1, juce::sendNotificationSync);
		course->setSelectedId(courses::HARP_COUNT + 1, juce::sendNotificationSync);
		ok &= held(state.getRawParameterValue("m1_string_course")->load() == courses::HARP_COUNT, __LINE__);
		set(state, "m1_string_set", Sitar);
		ok &= held(course->getNumItems() == courses::SITAR_COUNT + 1 && course->getSelectedId() == 1, __LINE__);
		set(state, "m1_string_set", WireHarp);
		ok &= held(course->getSelectedId() == courses::HARP_COUNT + 1, __LINE__);
		set(state, "m1_string_set", Sitar);
		course->setSelectedId(courses::SITAR_COUNT + 1, juce::sendNotificationSync);
		bridgeMenu->setSelectedId(GuitarWithJawari + 1, juce::sendNotificationSync);
		ok &= held(state.getRawParameterValue("m1_string_bridge")->load() == GuitarWithJawari, __LINE__);
		ok &= held(state.getRawParameterValue("m2_string_bridge")->load() == FollowStringSet, __LINE__);
		thread->setSelectedId(3, juce::sendNotificationSync);
		ok &= held(state.getRawParameterValue("m1_jawari_thread")->load() == 2, __LINE__);
		ok &= held(state.getRawParameterValue("m2_jawari_thread")->load() == 0, __LINE__);
		if (!ok) std::puts("Bridge parameters failed");
		if (type == ExciterPluck)
		{
			layout->setSelectedId(Tanpura + 1, juce::sendNotificationSync);
			bridgeMenu->setSelectedId(FollowStringSet + 1, juce::sendNotificationSync);
			course->setSelectedId(1, juce::sendNotificationSync);
			thread->setSelectedId(1, juce::sendNotificationSync);
			flushChanges();
			auto *drone = findVisible<juce::ToggleButton>(*modal, [](const auto &toggle)
				{ return toggle.getButtonText().startsWith("Auto tanpura"); });
			if (!drone || !drone->isEnabled())
				return missing(__LINE__);
			drone->setToggleState(true, juce::sendNotificationSync);
			ok &= held(state.getRawParameterValue("m1_tanpura_auto")->load() == 1, __LINE__);
			if (!ok) std::puts("Toggle failed");
			if (argc == 2 && juce::String(argv[1]) == "--preview")
				ok &= held(preview(editor, "auto-tanpura.png"), __LINE__);
			drone->setToggleState(false, juce::sendNotificationSync);
			ok &= held(state.getRawParameterValue("m1_string_set")->load() == Tanpura &&
				course->getNumItems() == courses::TANPURA_COUNT + 1 && course->getSelectedId() == 1, __LINE__);
			layout->setSelectedId(Sitar + 1, juce::sendNotificationSync);
			voicing->setSelectedId(static_cast<int>(Voicing::WireLegato) + 1, juce::sendNotificationSync);
			flushChanges();
			ok &= held(state.getRawParameterValue("m1_voicing")->load() == static_cast<int>(Voicing::WireLegato)
				&& state.getRawParameterValue("m2_voicing")->load() == 0, __LINE__);
			ok &= held(automatic->isEnabled() && automatic->getToggleState() && !duration->isEnabled(), __LINE__);
			automatic->setToggleState(false, juce::sendNotificationSync);
			duration->setValue(320.0, juce::sendNotificationSync);
			flushChanges();
			ok &= held(duration->isEnabled() && state.getRawParameterValue("m1_meend_auto")->load() == 0
				&& std::abs(state.getRawParameterValue("m1_meend_ms")->load() - 320.0f) < 0.01f
				&& state.getRawParameterValue("m2_meend_auto")->load() == 1, __LINE__);
		}
		if (argc == 2 && juce::String(argv[1]) == "--preview")
			ok &= held(preview(editor, type == ExciterStrike ? "string-bridge-preview.png" : "voicing-preview.png"), __LINE__);
		done->onClick();
		ok &= held(!modal->isVisible(), __LINE__);
		if (!ok) std::puts("Dialog failed");
	}
	open->onClick();
	auto *chikariAction = button(editor, "Chikari...");
	if (!chikariAction || !chikariAction->isEnabled())
		return missing(__LINE__);
	chikariAction->onClick();
	auto *enableChikari = findVisible<juce::ToggleButton>(editor, [](const auto &toggle)
		{ return toggle.getButtonText().startsWith("Enable Chikari"); });
	auto *closeChikari = button(editor, "Done");
	if (!enableChikari || !closeChikari || enableChikari->getToggleState())
		return missing(__LINE__);
	enableChikari->setToggleState(true, juce::sendNotificationSync);
	flushChanges();
	ok &= held(state.getRawParameterValue("m1_chikari_enabled")->load() == 1
		&& state.getRawParameterValue("m2_chikari_enabled")->load() == 0, __LINE__);
	if (!ok)
		std::puts("Chikari routing failed");
	if (argc == 2 && juce::String(argv[1]) == "--preview")
		ok &= held(preview(editor, "chikari-preview.png"), __LINE__);
	closeChikari->onClick();
	open->onClick();
	ok &= held(checkTarab(*processor, editor, folder, argc == 2 && juce::String(argv[1]) == "--preview"), __LINE__);
	set(state, "m1_exciter", ExciterPluck);
	set(state, "m1_string_set", Sitar);
	set(state, "m1_string_bridge", FollowStringSet);
	flushChanges();
	auto *curve = findVisible<ParamControl>(*open->getParentComponent(), [](const auto &control)
		{ return control.getCaption() == "Jawari"; });
	if (!curve || !curve->isEnabled() || curve->getBottom() > open->getParentComponent()->getHeight())
		return missing(__LINE__);
	if (argc == 2 && juce::String(argv[1]) == "--preview")
		ok &= held(preview(editor, "jawari-preview.png"), __LINE__);
	// ModuleControlWatcher posts changes asynchronously. Wait for the actual
	// component state, including messages posted by other pending callbacks.
	auto waitForControl = [](auto ready, const char *description)
	{
		const auto deadline = juce::Time::getMillisecondCounterHiRes() + 500;
		do
		{
			flushChanges();
			if (ready())
				return true;
			juce::Thread::sleep(1);
		} while (juce::Time::getMillisecondCounterHiRes() < deadline);
		std::printf("Timed out waiting for %s\n", description);
		return false;
	};
	set(state, "m1_string_bridge", FixedBridge);
	ok &= held(waitForControl([&] { return !curve->isVisible() || !curve->isEnabled(); }, "disabled jawari"), __LINE__);
	set(state, "m1_keytrack", 0.0f);
	ok &= held(waitForControl([&] { return !open->isVisible(); }, "hidden string options"), __LINE__);
	std::printf("[%s] String set, wire selection, bridge, piano switches and keytrack\n", ok ? "PASS" : "FAIL");
	return ok && folder.deleteFile() ? 0 : 1;
}
