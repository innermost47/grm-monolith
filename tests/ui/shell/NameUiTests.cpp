// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/BodyConstants.hpp"
#include "core/modules/ModulePower.hpp"
#include "models/strings/StringSet.hpp"
#include "support/stage/SoundBrowsing.hpp"
#include "widgets/modules/InstrumentName.h"
#include "widgets/mix/MixerStrip.h"
#include "widgets/modules/ModuleCard.h"
#include "widgets/modules/ModuleSoundButton.h"
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/sequencer/tracks/TrackLane.h"

using namespace grmtest::editor;
using namespace instrument;

namespace
{
	struct Window
	{
		explicit Window(const juce::File &folder) : processor(std::make_unique<GrmMonolithAudioProcessor>(folder))
		{
			processor->viewState().mixer.store(true);
			processor->viewState().trackDetail.store(false); // every track, in Focus too
			editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
			openAside(*editor);
			frames(*editor);
		}
		bool load(const juce::String &preset)
		{
			for (int i = 0; i < processor->getNumPrograms(); ++i)
				if (processor->getProgramName(i) == preset)
				{
					processor->edits().choosePreset(i);
					frames(*editor);
					return true;
				}
			return false;
		}
		// What the lane of a module in the sequencer calls its instrument.
		InstrumentName *inLane(int module)
		{
			processor->viewState().module.store(module); // its track opens
			frames(*editor);
			auto *lane = named<TrackLane>(*editor, "m" + juce::String(module + 1) + "_track");
			return lane ? named<InstrumentName>(*lane, "m" + juce::String(module + 1) + "_instrument") : nullptr;
		}
		juce::String called(int module)
		{
			frames(*editor);
			auto *name = inLane(module);
			return name ? name->getText() : juce::String("?");
		}
		bool write(InstrumentName *name, const juce::String &text)
		{
			auto *field = name ? name->getCurrentTextEditor() : nullptr;
			if (field == nullptr)
				return false;
			field->setText(text, juce::dontSendNotification);
			field->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
			frames(*editor);
			return !name->isBeingEdited();
		}
		bool rename(int module, const juce::String &text)
		{
			auto *name = inLane(module);
			if (name == nullptr)
				return false;
			dragMouse(*name, {4.0f, 4.0f}, {4.0f, 4.0f});
			const bool once = name->isBeingEdited();
			static_cast<juce::Component *>(name)->mouseDoubleClick(mouse(*name, {4.0f, 4.0f}, {4.0f, 4.0f}, juce::ModifierKeys::leftButtonModifier, 2, false));
			return !once && write(name, text);
		}

		std::unique_ptr<GrmMonolithAudioProcessor> processor;
		std::unique_ptr<GrmMonolithPluginEditor> editor;
	};
}

// The instrument of a module is named wherever the module is, and its name can be changed: it goes with the sound, through
// the presets, the sessions, the library of module sounds and undo, and only as long as the module is that instrument.
int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-names");
	auto window = std::make_unique<Window>(folder);
	auto &w = *window;
	auto &state = w.processor->getAPVTS();
	bool passed = true;
	const auto check = [&passed](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	showView(*w.processor, *w.editor, MainView::Focus);
	if (!w.load("Factory / Sitar and Tabla"))
		return missing(__LINE__);
	check(w.called(0) == "Sitar" && w.called(1) == "Tanpura" && w.called(2) == "Tabla (dayan)" && w.called(3) == "Bayan", "the sequencer names the instruments");

	check(w.rename(0, "Grand sitar") && w.called(0) == "Grand sitar" && w.called(1) == "Tanpura", "a double-click names one");
	check(w.processor->getPresetManager().isDirty(), "it is a change of the sound");
	bool everywhere = true;
	int places = 0;
	const std::function<void(juce::Component &)> read = [&](juce::Component &parent)
	{
		for (auto *child : parent.getChildren())
		{
			if (auto *name = dynamic_cast<InstrumentName *>(child); name && name->isShowing() && name->getName() == "m1_instrument")
			{
				++places;
				everywhere &= name->getText() == "Grand sitar";
			}
			read(*child);
		}
	};
	w.called(0); // its track is the one that is open
	read(*w.editor);
	check(everywhere && places == 4, "in Focus, in the sequencer, in the mixer and in the detail of its strip");
	check(w.processor->edits().move(false) && w.called(0) == "Sitar", "undo gives it back its own");
	check(w.processor->edits().move(true) && w.called(0) == "Grand sitar", "redo, the name again");
	showView(*w.processor, *w.editor, MainView::Overview);
	auto *card = named<ModuleCard>(*w.editor, "m1_card");
	auto *onCard = card ? named<InstrumentName>(*card, "m1_instrument") : nullptr;
	check(onCard && onCard->getText() == "Grand sitar", "in Overview");
	auto *lane = named<TrackLane>(*w.editor, "m1_track");
	if (!lane || !enterRoll(*w.editor, 0))
		return missing(__LINE__);
	frames(*w.editor);
	auto *phrase = named<PhraseEditor>(*w.editor, "Phrase editor");
	auto *overRoll = phrase ? named<InstrumentName>(*phrase, "m1_instrument") : nullptr;
	check(overRoll && overRoll->getText() == "Grand sitar", "over the piano roll");
	if (!phrase || !button(*phrase, "Close"))
		return missing(__LINE__);
	button(*phrase, "Close")->onClick();
	frames(*w.editor);

	set(state, "m1_string_set", static_cast<float>(Tanpura));
	check(w.called(0) == "Tanpura / Sitar", "other strings on its body have their own name");
	set(state, "m1_body_kind", static_cast<float>(BodyTanpura));
	check(w.called(0) == "Tanpura", "another instrument too");
	set(state, "m1_body_kind", static_cast<float>(BodySitar));
	set(state, "m1_string_set", static_cast<float>(Sitar));
	check(w.called(0) == "Grand sitar", "the first one, the name it was given");
	set(state, "m1_power", 0.0f);
	const bool silent = w.called(0) == "Off";
	w.inLane(0)->edit();
	check(silent && !w.inLane(0)->isBeingEdited(), "a silent module has nothing to name");
	set(state, "m1_power", 1.0f);
	check(w.called(0) == "Grand sitar", "heard again, it has its name");

	// A real double-click on the tab of Focus: the first click is the tab's.
	showView(*w.processor, *w.editor, MainView::Focus, 1);
	auto *tab = named<juce::Button>(*w.editor, "Alpha");
	auto *onTab = tab ? named<InstrumentName>(*tab, "m1_instrument") : nullptr;
	if (!onTab || !clickWindow(*tab, onTab->getBounds().getCentre().toFloat(), 2))
		return missing(__LINE__);
	// At once: the keyboard goes elsewhere as soon as another program asks for it, and the name is then written.
	check(w.processor->viewState().module.load() == 0 && onTab->isBeingEdited() && w.write(onTab, "Lead") && w.called(0) == "Lead", "from its tab in Focus too");
	check(w.rename(0, "Grand sitar"), "and named again");

	// With the preset.
	check(w.processor->getPresetManager().saveUser("Mine") && w.load("Init") && w.called(0) == "String", "another preset brings its own names");
	check(w.load("Mine") && w.called(0) == "Grand sitar" && !w.processor->getPresetManager().isDirty(), "a preset keeps the names");
	check(w.load("Factory / Sitar and Tabla") && w.called(0) == "Sitar" && w.processor->edits().move(false) && w.called(0) == "Grand sitar", "undone, they are back");

	// With the session, into another window; an older one has none.
	const auto session = w.processor->sessionXml();
	{
		Window other(folder);
		check(other.processor->restore(*session) && other.called(0) == "Grand sitar", "the session keeps the names");
		auto older = std::make_unique<juce::XmlElement>(*session);
		for (auto *sound : {older->getChildByName("PARAMS"), older->getChildByName("SEQUENCER")})
			if (sound != nullptr)
				InstrumentNames::take(*sound);
		older->deleteAllChildElementsWithTagName("SEQUENCER");
		check(other.processor->restore(*older) && other.called(0) == "Sitar", "a session without names gives none");
	}

	// With the sound of one module: saved, it is proposed its name; taken, the instrument is called by the name of the file.
	const auto opener = [&](int module)
	{
		showView(*w.processor, *w.editor, MainView::Focus, module);
		return named<ModuleSoundButton>(*w.editor, "m" + juce::String(module + 1) + "_sounds");
	};
	auto *browser = openBrowser(*w.editor, opener(0));
	if (!browser)
		return missing(__LINE__);
	browser->saveNew();
	auto *dialog = findVisible<Modal>(*w.editor, [](const Modal &) { return true; });
	auto *field = dialog ? findVisible<juce::TextEditor>(*dialog, [](const auto &) { return true; }) : nullptr;
	auto *accept = dialog ? button(*dialog, "Save") : nullptr;
	if (!field || !accept)
		return missing(__LINE__);
	check(field->getText() == "Grand sitar", "its sound is saved under that name");
	field->setText("Warm sitar");
	accept->onClick();
	frames(*w.editor);
	check(takeSound(*w.editor, opener(2), "Warm sitar") && w.called(2) == "Warm sitar" && w.called(0) == "Grand sitar", "taken by another module, it brings the name it was saved under");
	check(w.processor->edits().move(false) && w.called(2) == "Tabla (dayan)", "one undo for the sound and its name");
	check(takeSound(*w.editor, opener(0), "Sitar and Tabla: Sitar") && w.called(0) == "Sitar", "a sound of the factory is called what it is");
	check(w.processor->edits().move(false) && w.called(0) == "Grand sitar" && w.rename(0, "") && w.called(0) == "Sitar", "left empty, it takes its own name back");

	std::printf("%s\n", passed ? "PASS" : "FAIL");
	window.reset();
	folder.deleteRecursively();
	return passed ? 0 : 1;
}
