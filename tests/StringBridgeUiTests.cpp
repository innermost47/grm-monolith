// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/StringSetConstants.hpp"
#include "models/StringBridge.hpp"
#include "support/EditorHarness.hpp"
#include "widgets/StringCourseMenu.h"
#include "widgets/ParamPanel.hpp"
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
		bool ok = !level->isEnabled() && !follow->isEnabled() && raga->getNumItems() == tarab::RAGA_COUNT;
		ok &= tonic->getSelectedId() == 1 + tarab::DEFAULT_SA && pin->getDescription().contains("D3 (62)");
		ok &= panel->getLocalBounds().contains(last->getBounds()) && last->getHeight() >= ui::Dimensions{}.buttonHeight;
		juce::Label label;
		ok &= tonic->getLookAndFeel().getOptionsForComboBoxPopupMenu(*tonic, label).getParentComponent() == &editor;
		set(state, "m1_tarab_enabled", 1.0f);
		ok &= level->isEnabled() && level->getValue() == 0.0 && level->getTextFromValue(0.0) == "0.0 dB";
		level->setValue(tarab::PICKUP_LIMIT_DB, juce::sendNotificationSync);
		ok &= state.getRawParameterValue("m1_tarab_level")->load() == tarab::PICKUP_LIMIT_DB;
		level->setValue(0.0, juce::sendNotificationSync);
		pin->setSelectedId(1 + tarab::FIRST_PIN + 60, juce::sendNotificationSync);
		mute->setSelectedId(1 + tarab::MUTED, juce::sendNotificationSync);
		last->setSelectedId(1 + tarab::FIRST_PIN + 127, juce::sendNotificationSync);
		tonic->setSelectedId(1 + 61, juce::sendNotificationSync);
		raga->setSelectedId(2, juce::sendNotificationSync);
		ok &= state.getRawParameterValue("m1_tarab_raga")->load() == 1.0f &&
			state.getRawParameterValue("m1_tarab_tonic")->load() == 61.0f &&
			state.getRawParameterValue("m1_tarab_wire_13")->load() == tarab::FIRST_PIN + 127 &&
			state.getRawParameterValue("m2_tarab_enabled")->load() == 0.0f;
		ok &= follow->isEnabled() && pin->getDescription().contains("C3 (60)") && mute->getDescription() == "Silent";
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
		ok &= library.write("PreTarab", *legacy) && presets.saveUser("Pinned") && presets.loadUser("PreTarab");
		ok &= state.getRawParameterValue("m1_sequencer")->load() == 1.0f &&
			state.getRawParameterValue("m1_tarab_enabled")->load() == 0.0f &&
			state.getRawParameterValue("m1_tarab_tonic")->load() == tarab::DEFAULT_SA;
		ok &= presets.loadUser("Pinned") && state.getRawParameterValue("m1_tarab_enabled")->load() == 1.0f &&
			state.getRawParameterValue("m1_tarab_wire_1")->load() == tarab::FIRST_PIN + 60 &&
			state.getRawParameterValue("m1_tarab_wire_2")->load() == tarab::MUTED;
		ok &= state.getRawParameterValue("m1_sequencer")->load() == 0.0f;
		library.remove("PreTarab");
		library.remove("Pinned");
		follow->onClick();
		ok &= !follow->isEnabled() && pin->getDescription().contains("C#3 (61)") &&
			mute->getDescription().contains("Komal Ni") && last->getDescription() == "Silent";
		set(state, "m1_tarab_tonic", tarab::DEFAULT_SA);
		set(state, "m1_tarab_raga", 0.0f);
		auto *play = findVisible<juce::ToggleButton>(*panel, [](const auto &toggle)
			{ return toggle.getButtonText() == "Play tarab"; });
		if (!play || play->getToggleState() || !play->isEnabled())
			return false;
		play->setToggleState(true, juce::sendNotificationSync);
		ok &= state.getRawParameterValue("m1_tarab_play")->load() == 1
			&& state.getRawParameterValue("m2_tarab_play")->load() == 0;
		auto *gap = named<juce::Slider>(*panel, "Tarab gap");
		if (!gap || gap->isEnabled() || state.getRawParameterValue("m1_tarab_sweep")->load() != 0)
			return false;
		set(state, "m1_tarab_sweep", 1.0f);
		ok &= !gap->isEnabled();
		set(state, "m1_tarab_auto", 0.0f);
		gap->setValue(32.0, juce::sendNotificationSync);
		ok &= gap->isEnabled() && state.getRawParameterValue("m1_tarab_gap_ms")->load() == 32
			&& state.getRawParameterValue("m2_tarab_sweep")->load() == 0;
		if (snapshot)
			ok &= preview(editor, "tarab-preview.png");
		auto *playTab = button(*panel->getParentComponent(), "Play");
		if (!playTab || !playTab->onClick)
			return false;
		playTab->onClick();
		auto *forward = named<juce::ComboBox>(editor, "Key Tarab forward");
		auto *first = named<juce::ComboBox>(editor, "Key Tarab row 1");
		auto *resetKeys = button(editor, "Reset MIDI keys");
		if (!forward || !first || !resetKeys || !resetKeys->onClick)
			return false;
		ok &= first->getHeight() >= ui::Dimensions{}.buttonHeight && first->getSelectedId() == 1 + tarab::FIRST_KEY;
		forward->setSelectedId(1 + tarab::FIRST_KEY, juce::sendNotificationSync);
		ok &= first->getSelectedId() == 1 + tarab::FORWARD_KEY;
		first->setSelectedId(1 + 96, juce::sendNotificationSync);
		ok &= state.getRawParameterValue("m1_sitar_key_8")->load() == 96
			&& state.getRawParameterValue("m2_sitar_key_8")->load() == tarab::FIRST_KEY;
		ok &= presets.saveUser("Keys");
		resetKeys->onClick();
		ok &= first->getSelectedId() == 1 + tarab::FIRST_KEY && forward->getSelectedId() == 1 + tarab::FORWARD_KEY;
		ok &= presets.loadUser("Keys") && first->getSelectedId() == 97;
		library.remove("Keys");
		resetKeys->onClick();
		if (snapshot)
			ok &= preview(editor, "sitar-play.png");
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
	// The LFO target selector also has a Body tab.
	auto *open = findVisible<juce::TextButton>(editor, [](const auto &item)
	{
		return item.getButtonText() == "Body" && dynamic_cast<ParamPanel *>(item.getParentComponent()) != nullptr;
	});
	if (!open || !open->onClick)
	{
		std::printf("Body action missing, geom %.0f keytrack %.0f\n",
			state.getRawParameterValue("m1_geom")->load(), state.getRawParameterValue("m1_keytrack")->load());
		return 1;
	}
	auto *seq = named<AnalogSwitch>(editor, "m1_sequencer");
	auto *kb = named<AnalogSwitch>(editor, "m1_keyboard");
	if (!seq || !kb || !seq->getToggleState() || !kb->getToggleState() || seq->getBounds().intersects(kb->getBounds()))
		return 1;
	seq->setToggleState(false, juce::sendNotificationSync);
	bool ok = !state.getRawParameterValue("m1_sequencer")->load() && state.getRawParameterValue("m2_sequencer")->load();
	kb->setToggleState(false, juce::sendNotificationSync);
	seq->setToggleState(true, juce::sendNotificationSync);
	flushChanges();
	{
		auto &data = processor->getSequencerData();
		auto *signature = named<juce::ComboBox>(editor, "Bar signature");
		if (!signature)
			return 1;
		signature->setSelectedId(608, juce::sendNotificationSync);
		ok &= data.grid().count() == 12;
		data.steps(0)[0].gate = data.steps(0)[0].hold = true;
		set(state, "m1_lfo_sync", 1.0f);
		set(state, "m1_lfo_triplet", 1.0f);
		flushChanges();
		if (argc == 2 && juce::String(argv[1]) == "--preview")
			ok &= preview(editor, "routing.png");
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
			return 1;
		}
		auto *layout = named<juce::ComboBox>(*modal, "String Set");
		auto *course = named<StringCourseMenu>(*modal, "String number");
		auto *bridgeMenu = named<juce::ComboBox>(*modal, "String Bridge");
		auto *thread = named<juce::ComboBox>(*modal, "Jiva");
		auto *voicing = named<juce::ComboBox>(*modal, "Voicing");
		auto *automatic = named<juce::ToggleButton>(*modal, "Auto Meend");
		auto *duration = named<juce::Slider>(*modal, "Meend Time");
		if (!automatic || !duration || automatic->isEnabled() || duration->isEnabled())
			return 1;
		if (!voicing || !thread || voicing->getY() < thread->getBottom())
			return 1;
		if (thread->getNumItems() != static_cast<int>(std::size(bridge::THREAD_MM)))
			return 1;
		auto *done = button(*modal, "Done");
		if (!layout || !course || !bridgeMenu || !done)
		{
			std::printf("Found layout %d, course %d, bridge %d, Done %d\n",
				layout != nullptr, course != nullptr, bridgeMenu != nullptr, done != nullptr);
			for (auto *child : modal->getChildren())
				std::printf("  %s visible %d\n", child->getName().toRawUTF8(), child->isVisible());
			return 1;
		}
		ok &= layout->getSelectedId() == ClassicalGuitar + 1 && course->getNumItems() == courses::GUITAR_COUNT + 1;
		ok &= bridgeMenu->getNumItems() == StringBridgeCount;
		ok &= layout->getBottom() <= course->getY() && course->getBottom() <= bridgeMenu->getY()
			&& bridgeMenu->getBottom() <= thread->getY() && thread->getBottom() <= done->getY() && done->getBottom() <= editor.getHeight();
		auto *message = findVisible<juce::Label>(*modal, [](const auto &label)
			{ return label.getText().startsWith("Strings count"); });
		if (!message)
			return 1;
		const auto inner = message->getLookAndFeel().getLabelBorderSize(*message).subtractedFrom(message->getBounds());
		ok &= inner.getHeight() >= 2.0f * message->getFont().getHeight() && message->getBottom() <= layout->getY();
		int switches = 0;
		for (auto *child : modal->getChildren())
			if (dynamic_cast<juce::ToggleButton *>(child))
			{
				++switches;
				ok &= child->getY() >= voicing->getBottom() && child->getBottom() <= done->getY();
			}
		ok &= switches == (type == ExciterStrike ? 4 : 1);
		if (!ok) std::printf("Layout %d: %d switches, message %d, font %.2f\n", type, switches, inner.getHeight(), message->getFont().getHeight());
		layout->setSelectedId(WireHarp + 1, juce::sendNotificationSync);
		course->setSelectedId(courses::HARP_COUNT + 1, juce::sendNotificationSync);
		ok &= state.getRawParameterValue("m1_string_course")->load() == courses::HARP_COUNT;
		set(state, "m1_string_set", Sitar);
		ok &= course->getNumItems() == courses::SITAR_COUNT + 1 && course->getSelectedId() == 1;
		set(state, "m1_string_set", WireHarp);
		ok &= course->getSelectedId() == courses::HARP_COUNT + 1;
		set(state, "m1_string_set", Sitar);
		course->setSelectedId(courses::SITAR_COUNT + 1, juce::sendNotificationSync);
		bridgeMenu->setSelectedId(GuitarWithJawari + 1, juce::sendNotificationSync);
		ok &= state.getRawParameterValue("m1_string_bridge")->load() == GuitarWithJawari;
		ok &= state.getRawParameterValue("m2_string_bridge")->load() == FollowStringSet;
		thread->setSelectedId(3, juce::sendNotificationSync);
		ok &= state.getRawParameterValue("m1_jawari_thread")->load() == 2;
		ok &= state.getRawParameterValue("m2_jawari_thread")->load() == 0;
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
				return 1;
			drone->setToggleState(true, juce::sendNotificationSync);
			ok &= state.getRawParameterValue("m1_tanpura_auto")->load() == 1;
			if (!ok) std::puts("Toggle failed");
			if (argc == 2 && juce::String(argv[1]) == "--preview")
				ok &= preview(editor, "auto-tanpura.png");
			drone->setToggleState(false, juce::sendNotificationSync);
			ok &= state.getRawParameterValue("m1_string_set")->load() == Tanpura &&
				course->getNumItems() == courses::TANPURA_COUNT + 1 && course->getSelectedId() == 1;
			layout->setSelectedId(Sitar + 1, juce::sendNotificationSync);
			voicing->setSelectedId(static_cast<int>(Voicing::WireLegato) + 1, juce::sendNotificationSync);
			flushChanges();
			ok &= state.getRawParameterValue("m1_voicing")->load() == static_cast<int>(Voicing::WireLegato)
				&& state.getRawParameterValue("m2_voicing")->load() == 0;
			ok &= automatic->isEnabled() && automatic->getToggleState() && !duration->isEnabled();
			automatic->setToggleState(false, juce::sendNotificationSync);
			duration->setValue(320.0, juce::sendNotificationSync);
			flushChanges();
			ok &= duration->isEnabled() && state.getRawParameterValue("m1_meend_auto")->load() == 0
				&& std::abs(state.getRawParameterValue("m1_meend_ms")->load() - 320.0f) < 0.01f
				&& state.getRawParameterValue("m2_meend_auto")->load() == 1;
		}
		if (argc == 2 && juce::String(argv[1]) == "--preview")
			ok &= preview(editor, type == ExciterStrike ? "string-bridge-preview.png" : "voicing-preview.png");
		done->onClick();
		ok &= !modal->isVisible();
		if (!ok) std::puts("Dialog failed");
	}
	open->onClick();
	auto *chikariAction = button(editor, "Chikari...");
	if (!chikariAction || !chikariAction->isEnabled())
		return 1;
	chikariAction->onClick();
	auto *enableChikari = findVisible<juce::ToggleButton>(editor, [](const auto &toggle)
		{ return toggle.getButtonText().startsWith("Enable Chikari"); });
	auto *closeChikari = button(editor, "Done");
	if (!enableChikari || !closeChikari || enableChikari->getToggleState())
		return 1;
	enableChikari->setToggleState(true, juce::sendNotificationSync);
	flushChanges();
	ok &= state.getRawParameterValue("m1_chikari_enabled")->load() == 1
		&& state.getRawParameterValue("m2_chikari_enabled")->load() == 0;
	if (!ok)
		std::puts("Chikari routing failed");
	if (argc == 2 && juce::String(argv[1]) == "--preview")
		ok &= preview(editor, "chikari-preview.png");
	closeChikari->onClick();
	open->onClick();
	ok &= checkTarab(*processor, editor, folder, argc == 2 && juce::String(argv[1]) == "--preview");
	set(state, "m1_exciter", ExciterPluck);
	set(state, "m1_string_set", Sitar);
	set(state, "m1_string_bridge", FollowStringSet);
	flushChanges();
	auto *curve = findVisible<juce::Label>(*open->getParentComponent(), [](const auto &label)
		{ return label.getText() == "Jawari"; });
	if (!curve || !curve->isEnabled() || curve->getBottom() > open->getParentComponent()->getHeight())
		return 1;
	if (argc == 2 && juce::String(argv[1]) == "--preview")
		ok &= preview(editor, "jawari-preview.png");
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
	ok &= waitForControl([&] { return !curve->isEnabled(); }, "disabled jawari");
	set(state, "m1_keytrack", 0.0f);
	ok &= waitForControl([&] { return !open->isVisible(); }, "hidden string options");
	std::printf("[%s] String set, wire selection, bridge, piano switches and keytrack\n", ok ? "PASS" : "FAIL");
	return ok && folder.deleteFile() ? 0 : 1;
}
