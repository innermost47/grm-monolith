// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/EditorHarness.hpp"
#include "core/DemoSongs.h"
#include "core/ParameterRegistry.h"
#include "core/ProjectManager.h"
#include "core/ProjectStarts.h"
#include "widgets/home/HomePanel.h"
#include "widgets/visit/Visit.h"
#include "widgets/visit/VisitScenes.h"

// The first visit: shown once, it lights real places, leaves the project and the view as they were, and ends where it is asked to.
namespace
{
	using namespace grmtest::editor;
	using instrument::MainView;

	struct Alone
	{
		explicit Alone(const juce::File &folder)
		{
			juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
			processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
			processor->runAlone(devices, settings);
		}
		// As the application and the hosts open it.
		std::unique_ptr<GrmMonolithPluginEditor> open()
		{
			std::unique_ptr<GrmMonolithPluginEditor> editor(dynamic_cast<GrmMonolithPluginEditor *>(processor->createEditor()));
			frames(*editor);
			return editor;
		}
		instrument::ProjectManager &project() { return processor->standalone()->project; }

		juce::PropertySet settings;
		juce::AudioDeviceManager devices;
		std::unique_ptr<GrmMonolithAudioProcessor> processor;
	};

	Visit *visitOf(GrmMonolithPluginEditor &editor) { return named<Visit>(editor, "Visit"); }
	HomePanel *homeOf(GrmMonolithPluginEditor &editor) { return named<HomePanel>(editor, "Home"); }
	bool hit(GrmMonolithPluginEditor &editor, const char *key) { return editor.keyPressed(juce::KeyPress::createFromDescription(key)); }

	// What lies under a point of the visit is the visit, or what it lights.
	bool reaches(Visit &visit, juce::Point<int> at) { return !visit.hitTest(at.x, at.y); }

	// Every stop there and back, with its card in the window and beside what is lit wherever there is room for it.
	int everyStop(GrmMonolithPluginEditor &editor, bool sounds)
	{
		auto *visit = visitOf(editor);
		if (visit == nullptr)
			return missing(__LINE__);
		const auto &scenes = VisitScenes::all();
		const int last = static_cast<int>(scenes.size()) - 1;
		for (int i = 0; i <= last; ++i)
		{
			frames(editor, 60);
			auto *card = named<juce::Component>(*visit, "Visit card");
			const auto &scene = scenes[static_cast<std::size_t>(i)];
			const auto light = visit->lighted();
			if (!held(card != nullptr && card->getTitle() == scene.title && visit->getLocalBounds().contains(card->getBounds()) && light.isEmpty() == (scene.lit == nullptr) &&
						  visit->getLocalBounds().contains(light) && !card->getBounds().intersects(light), __LINE__) ||
				!held((button(*card, "Hear it") != nullptr) == (scene.heard && sounds) && (button(*card, "Back") != nullptr) == (i > 1), __LINE__) ||
				!held(light.isEmpty() || reaches(*visit, light.getCentre()) == scene.touch, __LINE__) || !held(!reaches(*visit, {2, 2}) && !reaches(*visit, card->getBounds().getCentre()), __LINE__))
			{
				std::printf("  at \"%s\": light %s, card %s\n", scene.title, light.toString().toRawUTF8(), card != nullptr ? card->getBounds().toString().toRawUTF8() : "none");
				return 1;
			}
			if (i < last && !held(press(*visit, "Next stop"), __LINE__))
				return 1;
		}
		for (int i = 0; i < 2 * last; ++i) // too many times: it stops at the first instrument
			hit(editor, "cursor left");
		return held(named<juce::Component>(*visit, "Visit card")->getTitle() == scenes[1].title, __LINE__) ? 0 : 1;
	}

	int firstLaunch(const juce::File &folder)
	{
		Alone app(folder);
		auto &view = app.processor->viewState();
		view.mixer.store(true);
		view.sequencer.store(false);
		view.view.store(static_cast<int>(MainView::Room));
		{
			auto editor = app.open();
			if (!held(visitOf(*editor) != nullptr && homeOf(*editor) == nullptr, __LINE__) || everyStop(*editor, true) != 0)
				return 1;
			// The window is built again behind it, and the light finds its place.
			auto look = view.look.read();
			look.skin = 1;
			view.look.write(look);
			frames(*editor, 60);
			if (!held(!visitOf(*editor)->lighted().isEmpty(), __LINE__))
				return 1;
			look.skin = 0;
			view.look.write(look);
			frames(*editor);
			// A button of the lit card opens Focus: the visit goes on there. Its sounds open over the visit.
			press(*visitOf(*editor), "Next stop");
			press(*visitOf(*editor), "Back");
			frames(*editor, 60);
			if (!held(press(*editor, "m1_settings"), __LINE__))
				return 1;
			frames(*editor);
			if (!held(view.shown() == MainView::Focus && juce::String(named<juce::Component>(*editor, "Visit card")->getTitle()) == "And behind each of them", __LINE__))
				return 1;
			while (named<juce::Component>(*editor, "Visit card")->getTitle() != VisitScenes::all()[1].title)
				hit(*editor, "cursor left");
			frames(*editor);
			// The space bar starts nothing behind, a dialog in front of it keeps the keys.
			hit(*editor, "spacebar");
			editor->presentDialog(Modal::choice("Something", "Else", "Yes", [] {}));
			hit(*editor, "cursor right");
			if (!held(!app.processor->getSequencerData().isPlaying.load() && named<juce::Component>(*editor, "Visit card")->getTitle() == VisitScenes::all()[1].title && answer(*editor, "Cancel"), __LINE__))
				return 1;
			hit(*editor, "escape");
			frames(*editor);
			if (!held(visitOf(*editor) == nullptr && homeOf(*editor) == nullptr && view.shown() == MainView::Room && view.mixer.load() && !view.sequencer.load() && !app.project().isModified(), __LINE__))
				return 1;
		}
		auto again = app.open();
		if (!held(visitOf(*again) == nullptr, __LINE__)) // once
			return 1;
		if (homeOf(*again) == nullptr)
			press(*again, "Home");
		return held(press(*homeOf(*again), "Behind the curtain") && visitOf(*again) != nullptr && homeOf(*again) == nullptr, __LINE__) ? 0 : 1; // and whenever it is asked for
	}

	// Left in a hurry, at each stop, over a phrase that has the whole view.
	int leftAnywhere(const juce::File &folder)
	{
		Alone app(folder);
		auto &view = app.processor->viewState();
		auto &phrases = app.processor->getSequencerData().phrases;
		auto phrase = phrases.edit(0, 0);
		phrase.enabled = true;
		phrases.set(0, 0, phrase);
		auto editor = app.open();
		press(*visitOf(*editor), "Leave the visit");
		view.view.store(static_cast<int>(MainView::Overview));
		frames(*editor);
		auto *dock = named<SequencerDock>(*editor, "Sequencer dock");
		if (!held(dock != nullptr && press(*editor, "m1_open_roll") && dock->holdsPhrase(), __LINE__))
			return 1;
		editor->showVisit();
		if (everyStop(*editor, true) != 0) // the roll stands in the place of the four tracks
			return 1;
		press(*visitOf(*editor), "Leave the visit");
		for (std::size_t stop = 0; stop < VisitScenes::all().size(); ++stop)
		{
			view.view.store(static_cast<int>(MainView::Focus));
			view.module.store(2);
			view.phraseWhole.store(true);
			editor->showVisit();
			for (std::size_t i = 0; i < stop; ++i)
				press(*visitOf(*editor), "Next stop");
			if (auto *hear = button(*visitOf(*editor), "Hear it"))
				hear->onClick();
			if (!held(press(*visitOf(*editor), "Leave the visit"), __LINE__))
				return 1;
			frames(*editor);
			if (!held(visitOf(*editor) == nullptr && view.shown() == MainView::Focus && view.module.load() == 2 && dock->takesAll(), __LINE__))
				return 1;
		}
		return 0;
	}

	// A key is played, and lifted by itself or when the visit is left.
	int heard(const juce::File &folder)
	{
		Alone app(folder);
		app.processor->setPlayConfigDetails(0, 2, 48000.0, 512);
		app.processor->prepareToPlay(48000.0, 512);
		auto editor = app.open();
		juce::AudioBuffer<float> sound(app.processor->getTotalNumOutputChannels(), 512);
		const auto loudest = [&]
		{
			float most = 0.0f;
			for (int i = 0; i < 60; ++i)
			{
				juce::MidiBuffer none;
				sound.clear();
				app.processor->processBlock(sound, none);
				most = std::max(most, sound.getMagnitude(0, 512));
			}
			return most;
		};
		const float before = loudest();
		press(*visitOf(*editor), "Next stop");
		auto *hear = button(*visitOf(*editor), "Hear it");
		if (hear == nullptr)
			return missing(__LINE__);
		hear->onClick();
		const float after = loudest();
		std::printf("  the first instrument: %.6f before, %.6f after\n", before, after);
		return held(before < 1e-5f && after > 1e-3f, __LINE__) ? 0 : 1;
	}

	// The curtain parts without holding the window back.
	int light(const juce::File &folder)
	{
		Alone app(folder);
		auto editor = app.open();
		press(*visitOf(*editor), "Next stop");
		frames(*editor, 20);
		auto *curtain = named<juce::Component>(*editor, "Curtain");
		if (!held(curtain != nullptr, __LINE__))
			return 1;
		juce::Image image(juce::Image::RGB, curtain->getWidth(), curtain->getHeight(), true, juce::SoftwareImageType()); // the slowest way to draw it
		const auto cost = [&image](juce::Component &drawn)
		{
			double least = 1e9;
			for (int i = 0; i < 8; ++i)
			{
				juce::Graphics g(image);
				const auto before = juce::Time::getMillisecondCounterHiRes();
				drawn.paint(g);
				least = std::min(least, juce::Time::getMillisecondCounterHiRes() - before);
			}
			return least;
		};
		struct Plain final : juce::Component // the least a window costs, on this computer and at this moment
		{
			void paint(juce::Graphics &g) override
			{
				g.setColour(juce::Colours::black.withAlpha(0.5f));
				g.fillAll();
			}
		} plain;
		const double least = cost(plain), cloth = cost(*curtain), night = cost(*visitOf(*editor));
		std::printf("  a plain veil takes %.1f ms, the curtain %.1f ms, the dark %.1f ms\n", least, cloth, night);
		frames(*editor, 120);
		return held(cloth < 8.0 * least && night < 4.0 * least && !curtain->isVisible(), __LINE__) ? 0 : 1;
	}

	// Nothing to hear: nothing is offered. An unsaved session: the home still tells it, after the visit.
	int emptyAndUnsaved(const juce::File &folder)
	{
		Alone app(folder);
		app.project().start(instrument::ProjectStarts::all().front()); // four silent bodies
		set(app.processor->getAPVTS(), "m1_hardness", 0.9f);
		flushChanges();
		auto editor = app.open();
		if (!held(visitOf(*editor) != nullptr, __LINE__) || everyStop(*editor, false) != 0)
			return 1;
		press(*visitOf(*editor), "Leave the visit");
		frames(*editor);
		return held(homeOf(*editor) != nullptr && named<juce::Button>(*homeOf(*editor), "Resume unsaved session") != nullptr, __LINE__) ? 0 : 1;
	}

	// The last word: a song. What is there is not lost without a question.
	int endsOnSong(const juce::File &folder)
	{
		const auto toTheEnd = [](GrmMonolithPluginEditor &editor)
		{
			for (std::size_t i = 0; i < VisitScenes::all().size(); ++i)
				hit(editor, "return"); // once too many: a song is only started by its button
			return visitOf(editor) != nullptr && question(editor) == nullptr;
		};
		const auto name = instrument::DemoSongs::all().front().name;
		{
			Alone app(folder);
			auto editor = app.open();
			if (!held(toTheEnd(*editor) && press(*visitOf(*editor), "Next stop"), __LINE__))
				return 1;
			frames(*editor);
			if (!held(visitOf(*editor) == nullptr && homeOf(*editor) == nullptr && app.processor->getSequencerData().phrases.enabled(0, 0), __LINE__))
				return 1;
		}
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
		auto hosted = std::make_unique<GrmMonolithAudioProcessor>(folder.getChildFile("host"));
		std::unique_ptr<GrmMonolithPluginEditor> editor(dynamic_cast<GrmMonolithPluginEditor *>(hosted->createEditor()));
		frames(*editor);
		if (!held(toTheEnd(*editor) && button(*editor, "Load " + name) != nullptr && press(*visitOf(*editor), "Next stop") && answer(*editor, "Cancel"), __LINE__))
			return 1;
		if (!held(visitOf(*editor) != nullptr && !hosted->getSequencerData().phrases.enabled(0, 0) && press(*visitOf(*editor), "Next stop") && answer(*editor, "Load"), __LINE__))
			return 1;
		return held(visitOf(*editor) == nullptr && hosted->getSequencerData().phrases.enabled(0, 0) && !hosted->getSequencerData().isPlaying.load(), __LINE__) ? 0 : 1;
	}
}

int main()
{
	const juce::ScopedJuceInitialiser_GUI gui;
	const juce::TemporaryFile place;
	int failures = 0, rank = 0;
	for (const auto test : {firstLaunch, leftAnywhere, heard, light, emptyAndUnsaved, endsOnSong}) // each with preferences of its own
	{
		const auto folder = place.getFile().getSiblingFile(place.getFile().getFileName() + "-" + juce::String(++rank));
		folder.createDirectory();
		failures += test(folder);
		folder.deleteRecursively();
	}
	std::printf(failures == 0 ? "The visit is as it should be\n" : "FAIL: %d of the visit checks\n", failures);
	return failures == 0 ? 0 : 1;
}
