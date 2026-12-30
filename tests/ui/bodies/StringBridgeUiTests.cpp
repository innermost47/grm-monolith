// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "core/strings/bridge/StringBridgeConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/sympathetic/TarabConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/strings/StringBridge.hpp"
#include "models/midi/Voicing.hpp"
#include "support/stage/EditorHarness.hpp"
#include "core/strings/sympathetic/TarabTuning.h"
#include "widgets/bodies/TarabBadge.h"
#include "widgets/pages/TarabStrip.h"
#include <cstdio>
#include <memory>

using namespace grmtest::editor;
using namespace instrument;

// The pages of a string in Focus: its strings and their bridge, its keys, its tarab and its chikari. Each setting acts on its
// own module, and nothing is shown that is not heard.
namespace
{
	struct Bench
	{
		GrmMonolithAudioProcessor &processor;
		GrmMonolithPluginEditor &editor;
		juce::AudioProcessorValueTreeState &state = processor.getAPVTS();
		const bool snapshots;

		float value(const juce::String &id) const { return state.getRawParameterValue(id)->load(); }
		bool shown(const juce::String &id) const { return control(editor, id) != nullptr; }
		bool acts(const juce::String &id) const { const auto *found = control(editor, id); return found && found->isEnabled(); }
		void turn(const juce::String &id, float to) const
		{
			set(state, id, to);
			flushChanges();
		}
		void press(const juce::String &id, bool on) const
		{
			if (auto *found = control<ParamSwitch>(editor, id))
				found->getButton().setToggleState(on, juce::sendNotificationSync);
			flushChanges();
		}
		void choose(const juce::String &id, int choice) const
		{
			if (auto *found = control<ParamMenu>(editor, id))
				found->choose(choice);
			flushChanges();
		}
		juce::String text(const juce::String &id) const { const auto *found = control<ParamMenu>(editor, id); return found ? found->getText() : juce::String("?"); }
		void picture(const char *file) const
		{
			if (snapshots)
				preview(editor, file);
		}
	};

	bool checkStrings(const Bench &b)
	{
		bool ok = true;
		for (auto type : {ExciterStrike, ExciterPluck})
		{
			b.choose("m1_string_set", ClassicalGuitar); // under the picture: it comes with the nail that plucks it
			ok &= held(b.value("m1_exciter") == ExciterPluck, __LINE__);
			b.turn("m1_exciter", type); // and is struck all the same if one wants to
			ok &= held(turnTo(b.editor, "Strings") && b.shown("m1_string_course") && b.shown("m1_string_bridge") && b.shown("m1_jawari_thread"), __LINE__);
			for (float piano : {0.0f, 1.0f}) // they are of the table of a piano: a guitar has its own body
			{
				b.turn("m1_shape", piano);
				for (const auto *id : {"m1_lid_closed", "m1_player_side", "m1_board_solo"})
					ok &= held(b.shown(id) == (type == ExciterStrike && piano > 0.0f), __LINE__);
			}
			b.turn("m1_shape", 0.0f);
			ok &= held(!b.shown(juce::String("m1_") + AUTO_TANPURA_ID), __LINE__);
			const auto strings = [&b] { const auto *course = control<ParamMenu>(b.editor, "m1_string_course"); return course ? course->getCount() - 1 : -1; };
			ok &= held(strings() == courses::GUITAR_COUNT, __LINE__);
			b.choose("m1_string_set", WireHarp);
			b.choose("m1_string_course", courses::HARP_COUNT);
			ok &= held(b.value("m1_string_course") == courses::HARP_COUNT && b.text("m1_string_course").contains("1245 Hz"), __LINE__);
			b.choose("m1_string_set", Sitar); // fewer strings: the first choice shows, the number is kept
			ok &= held(strings() == courses::SITAR_COUNT && b.text("m1_string_course") == "Shortest stop", __LINE__);
			b.choose("m1_string_set", WireHarp);
			ok &= held(b.text("m1_string_course").contains("String 35"), __LINE__);
			b.choose("m1_string_set", Sitar);
			b.choose("m1_string_course", courses::SITAR_COUNT);
			b.choose("m1_string_bridge", GuitarWithJawari);
			b.choose("m1_jawari_thread", 2);
			ok &= held(b.value("m1_string_bridge") == GuitarWithJawari && b.value("m2_string_bridge") == FollowStringSet, __LINE__);
			ok &= held(b.value("m1_jawari_thread") == 2 && b.value("m2_jawari_thread") == 0, __LINE__);
			b.picture(type == ExciterStrike ? "strings-struck.png" : "strings-plucked.png");
		}
		b.choose("m1_string_set", Tanpura);
		b.choose("m1_string_course", 0);
		b.choose("m1_string_bridge", FollowStringSet);
		b.choose("m1_jawari_thread", 0);
		b.press(juce::String("m1_") + AUTO_TANPURA_ID, true);
		ok &= held(b.value("m1_tanpura_auto") == 1, __LINE__);
		b.press(juce::String("m1_") + AUTO_TANPURA_ID, false);

		// The jawari has its curve, on the page of its strings and among the knobs.
		b.choose("m1_string_set", Sitar);
		const juce::String curve = juce::String("m1_") + bridge::CURVE_ID;
		ok &= held(b.acts(curve) && turnTo(b.editor, "Sound") && b.acts(curve), __LINE__);
		b.turn("m1_string_bridge", FixedBridge);
		ok &= held(!b.shown(curve), __LINE__);
		b.turn("m1_string_bridge", FollowStringSet);
		std::printf("[%s] strings, bridge, thread, tanpura and piano\n", ok ? "PASS" : "FAIL");
		return ok;
	}

	bool checkKeys(const Bench &b)
	{
		bool ok = held(turnTo(b.editor, "Keys"), __LINE__);
		b.press("m1_sequencer", false);
		ok &= held(b.value("m1_sequencer") == 0 && b.value("m2_sequencer") == 1, __LINE__);
		b.press("m1_sequencer", true);
		b.choose("m1_key_low", 40);
		ok &= held(b.value("m1_key_low") == 40 && b.shown("m1_key_high") && b.shown("m1_key_octave") && b.shown("m1_bend_range") && b.shown("m1_key_trigger"), __LINE__);
		b.choose("m1_key_low", 0);
		ok &= held(b.value("m1_voicing") == static_cast<int>(Voicing::MonoLegato), __LINE__); // a sitar comes with one hand on one string
		b.choose("m1_voicing", static_cast<int>(Voicing::PerWire));
		ok &= held(b.shown("m1_meend_auto") && !b.acts("m1_meend_auto") && !b.acts("m1_meend_ms"), __LINE__);
		b.choose("m1_voicing", static_cast<int>(Voicing::WireLegato));
		ok &= held(b.value("m1_voicing") == static_cast<int>(Voicing::WireLegato) && b.value("m2_voicing") == 0, __LINE__);
		ok &= held(b.acts("m1_meend_auto") && !b.acts("m1_meend_ms"), __LINE__);
		b.press("m1_meend_auto", false);
		ok &= held(b.acts("m1_meend_ms") && b.value("m2_meend_auto") == 1, __LINE__);
		b.picture("keys.png");
		b.press("m1_meend_auto", true);
		b.choose("m1_string_set", ClassicalGuitar);
		ok &= held(!b.shown("m1_meend_auto"), __LINE__); // a sitar only
		b.choose("m1_string_set", Sitar);
		std::printf("[%s] routes, range, voicing and meend\n", ok ? "PASS" : "FAIL");
		return ok;
	}

	bool checkChikari(const Bench &b)
	{
		bool ok = held(turnTo(b.editor, "Chikari"), __LINE__);
		b.press("m1_chikari_enabled", true);
		ok &= held(b.value("m1_chikari_enabled") == 1 && b.value("m2_chikari_enabled") == 0 && b.shown("m1_chikari_pa"), __LINE__);
		b.choose("m1_sitar_key_1", 60);
		ok &= held(b.value("m1_sitar_key_1") == 60 && button(b.editor, "Usual keys"), __LINE__);
		b.picture("chikari.png");
		if (auto *usual = button(b.editor, "Usual keys"))
			usual->onClick();
		ok &= held(b.value("m1_sitar_key_1") == chikari::SWEEP, __LINE__);
		b.choose("m1_string_set", ClassicalGuitar);
		ok &= held(button(b.editor, "Chikari") == nullptr && b.shown("m1_size"), __LINE__);
		b.choose("m1_string_set", Sitar);
		std::printf("[%s] chikari\n", ok ? "PASS" : "FAIL");
		return ok;
	}

	bool checkTarab(const Bench &b, const juce::File &folder)
	{
		if (!turnTo(b.editor, "Tarab"))
			return missing(__LINE__) == 0;
		auto *strip = named<TarabStrip>(b.editor, "The strings");
		if (!strip)
			return missing(__LINE__) == 0;
		const auto told = [strip](int wire) { return strip->wire(wire - 1).getDescription(); };
		bool ok = held(b.value("m1_tarab_enabled") == 1 && b.acts("m1_tarab_level"), __LINE__); // a sitar comes with them
		b.press("m1_tarab_enabled", false);
		ok &= held(!b.acts("m1_tarab_level") && !b.acts("m1_tarab_gap_ms"), __LINE__);
		ok &= held(told(1).contains("D3 (62)") && strip->wire(0).getHeight() >= 100 && strip->getLocalBounds().contains(strip->wire(12).getBounds()), __LINE__);
		b.press("m1_tarab_enabled", true);
		auto *level = control<ParamKnob>(b.editor, "m1_tarab_level");
		ok &= held(level && level->isEnabled() && level->getSlider().getTextFromValue(0.0) == "0.0 dB" && level->getSlider().getTextFromValue(-tarab::PICKUP_LIMIT_DB) == "Mute", __LINE__);

		// A string pulled up is tuned by itself; a double-click gives it back to the raga.
		auto &first = strip->wire(0);
		const juce::Point<float> at(first.getWidth() * 0.5f, first.getHeight() * 0.6f);
		dragMouse(first, at, at.translated(0.0f, -40.0f));
		flushChanges();
		ok &= held(first.isPinned() && first.pitch() > 62 && b.value("m2_tarab_wire_1") == tarab::AUTOMATIC, __LINE__);
		auto *follow = button(b.editor, "Every string to the raga");
		ok &= held(follow && follow->isEnabled(), __LINE__);
		first.mouseDoubleClick(mouse(first, at, at, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 2, false));
		flushChanges();
		ok &= held(!first.isPinned() && first.pitch() == 62 && follow && !follow->isEnabled(), __LINE__);

		b.turn("m1_tarab_wire_1", tarab::FIRST_PIN + 60);
		b.turn("m1_tarab_wire_2", tarab::MUTED);
		b.turn("m1_tarab_wire_13", tarab::FIRST_PIN + 127);
		b.choose("m1_tarab_tonic", 61);
		b.choose("m1_tarab_raga", 1);
		ok &= held(b.value("m1_tarab_raga") == 1 && b.value("m1_tarab_tonic") == 61 && b.value("m2_tarab_enabled") == 0, __LINE__);
		ok &= held(told(1).contains("C3 (60)") && told(2) == "Silent" && follow->isEnabled(), __LINE__);

		auto legacy = b.state.copyState().createXml();
		for (int i = legacy->getNumChildElements(); --i >= 0;)
		{
			auto *param = legacy->getChildElement(i);
			const auto id = param->getStringAttribute(APVTS_PARAM_ID);
			if (id.endsWith("_sequencer") || id.contains("_tarab_") || id.contains("_sitar_key_"))
				legacy->removeChildElement(param, true);
		}
		PresetLibrary library(folder, PresetLibrary::Removal::Permanently);
		auto &presets = b.processor.getPresetManager();
		b.turn("m1_sequencer", 0.0f);
		ok &= held(library.write("PreTarab", *legacy) && presets.saveUser("Pinned") && presets.loadUser("PreTarab"), __LINE__);
		ok &= held(b.value("m1_sequencer") == 1 && b.value("m1_tarab_enabled") == 0 && b.value("m1_tarab_tonic") == tarab::DEFAULT_SA, __LINE__);
		ok &= held(presets.loadUser("Pinned") && b.value("m1_tarab_enabled") == 1 && b.value("m1_tarab_wire_1") == tarab::FIRST_PIN + 60 && b.value("m1_tarab_wire_2") == tarab::MUTED && b.value("m1_sequencer") == 0, __LINE__);
		library.remove("PreTarab");
		library.remove("Pinned");
		flushChanges();
		follow = button(b.editor, "Every string to the raga");
		if (follow)
			follow->onClick();
		flushChanges();
		ok &= held(follow && !follow->isEnabled() && told(1).contains("C#3 (61)") && told(2).contains("Komal Ni") && told(13) == "Silent", __LINE__);
		b.turn("m1_tarab_tonic", tarab::DEFAULT_SA);
		b.turn("m1_tarab_raga", 0.0f);

		b.press("m1_tarab_play", true);
		ok &= held(b.value("m1_tarab_play") == 1 && b.value("m2_tarab_play") == 0, __LINE__);
		ok &= held(!b.acts("m1_tarab_gap_ms") && !b.acts("m1_tarab_auto"), __LINE__);
		b.press("m1_tarab_sweep", true);
		ok &= held(!b.acts("m1_tarab_gap_ms") && b.acts("m1_tarab_auto"), __LINE__);
		b.press("m1_tarab_auto", false);
		ok &= held(b.acts("m1_tarab_gap_ms") && b.value("m2_tarab_sweep") == 0, __LINE__);
		b.picture("tarab.png");

		// Each string has its key; a key that is taken is given in exchange.
		ok &= held(b.shown("m1_sitar_key_8") && b.shown("m1_sitar_key_6"), __LINE__);
		b.choose("m1_sitar_key_6", tarab::FIRST_KEY);
		ok &= held(b.value("m1_sitar_key_6") == tarab::FIRST_KEY && b.value("m1_sitar_key_8") == tarab::FORWARD_KEY, __LINE__);
		b.choose("m1_sitar_key_8", 96);
		ok &= held(b.value("m1_sitar_key_8") == 96 && b.value("m2_sitar_key_8") == tarab::FIRST_KEY, __LINE__);
		if (auto *usual = button(b.editor, "Usual keys"))
			usual->onClick();
		flushChanges();
		ok &= held(b.value("m1_sitar_key_8") == tarab::FIRST_KEY && b.value("m1_sitar_key_6") == tarab::FORWARD_KEY, __LINE__);
		std::printf("[%s] tarab: raga, pulled strings, triggers and older presets\n", ok ? "PASS" : "FAIL");
		return ok;
	}

	// Whatever is docked, every setting of every page is inside its page, large enough, and over no other.
	bool checkRoom(const Bench &b)
	{
		bool ok = true;
		auto &view = b.processor.viewState();
		for (const bool docked : {false, true})
		{
			view.sequencer.store(true);
			view.keyboard.store(docked);
			view.mixer.store(docked);
			showView(b.processor, b.editor, MainView::Overview);
			showView(b.processor, b.editor, MainView::Focus);
			for (const char *name : {"Sound", "Pluck", "Strings", "Tarab", "Chikari", "Keys"})
			{
				bool tidy = turnTo(b.editor, name);
				auto *page = named<juce::Component>(b.editor, "m1_page");
				std::vector<juce::Rectangle<int>> taken;
				if (page)
					for (auto *child : page->getChildren())
						if (child->isVisible() && child->getName() != "" && dynamic_cast<ParamControl *>(child))
						{
							tidy &= page->getLocalBounds().contains(child->getBounds()) && child->getHeight() >= 24 && child->getWidth() >= 40;
							for (const auto &other : taken)
								tidy &= !other.intersects(child->getBounds());
							taken.push_back(child->getBounds());
						}
				if (!held(page && tidy, __LINE__))
					std::printf("  %s%s\n", name, docked ? ", everything docked" : "");
				ok &= page && tidy;
				b.picture((juce::String(name).toLowerCase() + (docked ? "-short.png" : "-page.png")).toRawUTF8());
			}
		}
		std::printf("[%s] every page has room for its settings\n", ok ? "PASS" : "FAIL");
		return ok;
	}
}

namespace
{
	// Overview says what the sympathetic strings are tuned to, and leads to them.
	bool checkBadge(const Bench &b)
	{
		b.turn("m1_string_set", Sitar);
		b.turn("m1_tarab_enabled", 0.0f);
		showView(b.processor, b.editor, MainView::Overview);
		const auto says = [&b](const juce::String &words)
		{
			frames(b.editor);
			auto *badge = named<TarabBadge>(b.editor, "m1_tarab");
			return badge != nullptr && badge->getButtonText() == words;
		};
		bool ok = held(says("Tarab off") && named<TarabBadge>(b.editor, "m2_tarab") == nullptr, __LINE__);
		b.turn("m1_tarab_enabled", 1.0f);
		b.turn("m1_tarab_raga", 3.0f);
		b.turn("m1_tarab_tonic", 60.0f);
		for (int i = 0; i < tarab::CAPACITY; ++i)
			b.turn("m1_" + juce::String(TarabTuning::wireId(i)), 0.0f);
		ok &= held(says("Tarab: Bhairav in C"), __LINE__);
		b.turn("m1_" + juce::String(TarabTuning::wireId(4)), 70.0f);
		ok &= held(says("Tarab: Bhairav in C, retuned"), __LINE__);
		press(b.editor, "m1_tarab");
		frames(b.editor);
		ok &= held(b.processor.viewState().shown() == MainView::Focus && b.processor.viewState().focusOf(0).topic.load() == static_cast<int>(FocusTopic::Tarab), __LINE__);
		showView(b.processor, b.editor, MainView::Overview);
		b.turn("m1_string_set", ClassicalGuitar);
		b.turn("m1_tarab_enabled", 0.0f);
		frames(b.editor);
		ok &= held(named<TarabBadge>(b.editor, "m1_tarab") == nullptr, __LINE__);
		showView(b.processor, b.editor, MainView::Focus);
		std::printf("[%s] the raga on the card\n", ok ? "PASS" : "FAIL");
		return ok;
	}
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-strings");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	GrmMonolithPluginEditor editor(*processor);
	const Bench bench{*processor, editor, processor->getAPVTS(), argc == 2 && juce::String(argv[1]) == "--preview"};
	set(bench.state, "m1_geom", GEOM_STRING);
	set(bench.state, "m1_keytrack", 1.0f);
	flushChanges();
	auto *open = awaitSettings(editor, "m1_");
	if (!open || !open->onClick)
		return missing(__LINE__);
	open->onClick(); // a card leads to the strings
	flushChanges();
	bool ok = held(processor->viewState().shown() == MainView::Focus && bench.shown("m1_string_course"), __LINE__);
	ok &= checkStrings(bench);
	ok &= checkKeys(bench);
	ok &= checkChikari(bench);
	ok &= checkTarab(bench, folder);
	ok &= checkRoom(bench);
	ok &= checkBadge(bench);
	bench.turn("m1_keytrack", 0.0f);
	ok &= held(button(editor, "Strings") == nullptr && button(editor, "Tarab") == nullptr && button(editor, "Keys") != nullptr, __LINE__);
	std::printf("[%s] The pages of a string\n", ok ? "PASS" : "FAIL");
	return ok && folder.deleteFile() ? 0 : 1;
}
