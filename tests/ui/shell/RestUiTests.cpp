// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/drums/DrumConstants.hpp"
#include "core/modules/ModuleSounds.h"
#include "models/bodies/ModuleGeom.hpp"
#include "support/stage/EditorHarness.hpp"
#include "widgets/modules/InstrumentMenu.h"

// A double-click brings a knob back where the sound that was loaded has it, whatever the way it was loaded.
namespace
{
	using namespace grmtest::editor;
	using namespace instrument;

	struct Window
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor;
		std::unique_ptr<GrmMonolithPluginEditor> editor;

		explicit Window(const juce::File &folder) : processor(std::make_unique<GrmMonolithAudioProcessor>(folder)), editor(std::make_unique<GrmMonolithPluginEditor>(*processor))
		{
			openAside(*editor);
			showView(*processor, *editor, MainView::Overview);
		}
		float value(const char *id) const { return processor->getAPVTS().getRawParameterValue(id)->load(); }
		bool load(const juce::String &name)
		{
			for (int i = 0; i < processor->getNumPrograms(); ++i)
				if (processor->getProgramName(i) == name)
				{
					processor->edits().choosePreset(i);
					frames(*editor);
					return true;
				}
			return false;
		}
		// Turned away, then clicked twice.
		bool comesBack(const char *id, float away, float wanted)
		{
			set(processor->getAPVTS(), id, away);
			frames(*editor);
			auto *knob = control<ParamKnob>(*editor, id);
			if (knob == nullptr || std::abs(value(id) - wanted) < 1e-4f || !clickWindow(knob->getSlider(), knob->getSlider().getLocalBounds().toFloat().getCentre(), 2))
				return false;
			frames(*editor);
			if (std::abs(value(id) - wanted) > 1e-3f * juce::jmax(1.0f, std::abs(wanted)))
				std::printf("    %s is %.5g, not %.5g\n", id, value(id), wanted);
			return std::abs(value(id) - wanted) <= 1e-3f * juce::jmax(1.0f, std::abs(wanted));
		}
	};
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-rests");
	auto window = std::make_unique<Window>(folder);
	auto &w = *window;
	auto &state = w.processor->getAPVTS();
	bool passed = true;
	const auto check = [&passed](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};

	check(w.comesBack("m1_size", 0.2f, DEFAULT_BODY_SIZE), "with no preset, the usual value");
	if (!w.load("Factory / Djembe"))
		return missing(__LINE__);
	const float force = w.value("m1_force"), size = w.value("m1_size");
	check(w.comesBack("m1_force", force * 0.5f, force) && w.comesBack("m1_size", size * 2.0f, size), "the value of a factory preset");

	set(state, "m1_size", 0.4f);
	check(w.processor->getPresetManager().saveUser("Mine") && w.comesBack("m1_size", 0.2f, 0.4f), "the value just saved");
	if (!w.load("Factory / Djembe") || !w.load("Mine"))
		return missing(__LINE__);
	check(w.comesBack("m1_size", 0.2f, 0.4f), "the value of a user preset");

	// An instrument picked in a menu, over the preset.
	auto *drum = control<InstrumentMenu>(*w.editor, "m1_drum");
	if (drum == nullptr)
		return missing(__LINE__);
	w.processor->edits().changeSound([&] { InstrumentBuilder::choose(KnobWriter(state, "m1_", &w.processor->knobRests()), drums::PARAMETER, DrumDaf); });
	frames(*w.editor);
	check(w.comesBack("m1_size", 0.2f, static_cast<float>(drums::HEADS[DrumDaf].diameter)), "the instrument picked last");

	// The session keeps them, whatever the knobs are at.
	set(state, "m1_size", 0.2f);
	const auto session = w.processor->sessionXml();
	check(w.load("Init") && w.comesBack("m1_size", 0.2f, DEFAULT_BODY_SIZE), "Init has its own");
	check(w.processor->restore(*session) && w.value("m1_size") == 0.2f && w.comesBack("m1_size", 0.25f, static_cast<float>(drums::HEADS[DrumDaf].diameter)), "a session keeps them");
	check(w.load("Mine") && w.processor->edits().move(false) && w.comesBack("m1_size", 0.25f, static_cast<float>(drums::HEADS[DrumDaf].diameter)), "undo gives them back with the sound");

	// A session of an older version: those of the preset it names.
	auto older = juce::parseXML(session->toString().replace(" rests=\"1\"", ""));
	check(older != nullptr && w.processor->restore(*older) && w.comesBack("m1_size", 0.2f, 0.4f), "an older session has those of its preset");

	// The two modules that start switched off are heard as soon as they have a body.
	w.load("Init");
	check(w.value("m3_out_mix") > 0.5f && w.value("m4_out_mix") == w.value("m1_out_mix"), "every module starts at the same level");

	window.reset();
	folder.deleteRecursively();
	return passed ? 0 : 1;
}
