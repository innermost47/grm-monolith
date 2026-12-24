// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// One module is worked on, and the whole window says which (ONE-SELECTION): a click on its strip, its track, its part of the
// keyboard. Every click goes through the window, as the system sends it. And the gain is the first knob of a module.
#include "support/EditorHarness.hpp"
#include "core/MixerConstants.hpp"
#include "models/ExciterType.hpp"
#include "models/ModuleGeom.hpp"
#include "widgets/Fader.h"
#include "widgets/KeyRanges.h"
#include "widgets/KeyboardDock.h"
#include "widgets/KnobSheet.h"
#include "widgets/MixerDock.h"
#include "widgets/ModuleCard.h"
#include "widgets/PhraseEditor.h"
#include "widgets/StripDetail.h"
#include "widgets/TrackLane.h"
#include "widgets/TrackLine.h"

using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;
	void check(bool condition, const juce::String &what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
		failures += !condition;
	}

	// Hears that a component has to be drawn again.
	struct Redrawn final : juce::CachedComponentImage
	{
		explicit Redrawn(juce::Component &component) : owner(component) {}
		void paint(juce::Graphics &g) override { owner.paintEntireComponent(g, true); }
		bool invalidateAll() override { return ++times > 0; }
		bool invalidate(const juce::Rectangle<int> &) override { return ++times > 0; }
		void releaseResources() override {}
		juce::Component &owner;
		int times = 0;
	};

	struct Stage
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-selection-ui"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
		ViewState &view = processor->viewState();

		Stage() { openAside(*editor); }
		void panels(bool sequencer, bool mixer, bool keyboard, MainView shown = MainView::Overview)
		{
			view.sequencer.store(sequencer);
			view.mixer.store(mixer);
			view.keyboard.store(keyboard);
			view.view.store(static_cast<int>(MainView::Look)); // another one first: the window lays itself out
			frames(*editor);
			showView(*processor, *editor, shown);
		}
		template <class T> T *part(const char *suffix, int module) { return named<T>(*editor, "m" + juce::String(module + 1) + "_" + suffix); }
		void click(juce::Component &target, juce::Point<float> at, int button = juce::ModifierKeys::leftButtonModifier, juce::Point<float> by = {})
		{
			auto *peer = target.getPeer();
			const auto place = peer->globalToLocal(target.localPointToGlobal(at));
			static auto time = juce::Time::currentTimeMillis();
			const auto send = [&](juce::Point<float> where, int buttons)
			{
				peer->handleMouseEvent(juce::MouseInputSource::InputSourceType::mouse, where, juce::ModifierKeys(buttons), juce::MouseInputSource::defaultPressure, 0.0f, time += 30);
			};
			time += 2000; // never the second click of a double one
			send(place, 0);
			send(place, button);
			for (int k = 1; k <= 6 && !by.isOrigin(); ++k)
				send(place + by * (k / 6.0f), button);
			send(place + by, 0);
			frames(*editor);
		}
		// All that shows the module that is worked on says the same.
		bool agrees(int module, bool open = true) // its track is, or it is a line
		{
			bool same = view.module.load() == module;
			if (auto *detail = named<StripDetail>(*editor, "Strip detail"))
				same &= detail->getModule() == module;
			if (view.sequencer.load() && named<PhraseEditor>(*editor, "Phrase editor") == nullptr)
				same &= open ? part<TrackLane>("track", module) != nullptr : part<TrackLine>("line", module) != nullptr;
			for (int m = 0; m < NUM_MODULES; ++m)
				if (auto *strip = part<MixerStrip>("strip", m))
					same &= lit(*strip, m) == (m == module);
			return same;
		}
		static bool lit(MixerStrip &strip, int module)
		{
			const auto picture = strip.createComponentSnapshot(strip.getLocalBounds());
			const auto edge = picture.getPixelAt(1, picture.getHeight() / 2), colour = ui::moduleColour(module);
			return std::abs(edge.getFloatRed() - colour.getFloatRed()) + std::abs(edge.getFloatGreen() - colour.getFloatGreen()) + std::abs(edge.getFloatBlue() - colour.getFloatBlue()) < 0.15f;
		}
	};

	juce::Point<float> middle(const juce::Component &one) { return one.getLocalBounds().toFloat().getCentre(); }

	void strips(Stage &s, const juce::String &where)
	{
		auto &state = s.processor->getAPVTS();
		const auto value = [&state](const juce::String &id) { return state.getRawParameterValue(id)->load(); };
		for (const int module : {1, 3, 0, 2})
		{
			auto &strip = *s.part<MixerStrip>("strip", module);
			const bool tall = strip.getHeight() >= MixerStrip::STANDING_FROM;
			s.click(strip, {static_cast<float>(strip.getWidth()) * 0.5f, tall ? static_cast<float>(strip.getHeight()) - 12.0f : 12.0f});
			check(s.agrees(module), where + ": a click on the strip of " + MODULE_NAMES[module]);
		}
		const auto id = [](int module, const char *suffix) { return "m" + juce::String(module + 1) + "_" + suffix; };
		auto &fader = *control<Fader>(*s.editor, id(1, "out_mix"));
		const float before = value(id(1, "out_mix"));
		const bool tall = fader.getHeight() > 60;
		s.click(fader, middle(fader), juce::ModifierKeys::leftButtonModifier, tall ? juce::Point<float>(0.0f, 24.0f) : juce::Point<float>(-24.0f, 0.0f));
		check(s.agrees(1) && value(id(1, "out_mix")) < before, where + ": a fader that is pulled chooses its strip, and goes with the hand");
		if (auto *pan = control(*s.part<MixerStrip>("strip", 2), id(2, "pan")); tall && pan != nullptr)
		{
			const float centred = value(id(2, "pan"));
			s.click(*pan, middle(*pan).withX(17.0f), juce::ModifierKeys::leftButtonModifier, {0.0f, -40.0f});
			check(s.agrees(2) && value(id(2, "pan")) != centred, where + ": so does a pan");
		}
		const int chosen = s.view.module.load();
		for (const char *key : {"mute", "solo"})
		{
			const juce::String of = id(3, key);
			auto &button = *control(*s.editor, of);
			s.click(button, middle(button));
			const bool turned = value(of) > 0.5f;
			s.click(button, middle(button));
			check(turned && value(of) < 0.5f && s.agrees(chosen), where + ": the " + key + " of another track leaves the module that is worked on");
		}
		auto &master = *named<MixerStrip>(*s.editor, "Master strip"), &blank = *named<MixerStrip>(*s.editor, "Free strip 6");
		s.click(master, {static_cast<float>(master.getWidth()) * 0.5f, tall ? static_cast<float>(master.getHeight()) - 12.0f : 12.0f});
		s.click(blank, middle(blank));
		check(s.agrees(chosen), where + ": the master and a free strip choose nothing");
	}

	// The knob at the top, on the left, of all that are shown.
	juce::String firstKnob(juce::Component &parent)
	{
		juce::String found;
		juce::Point<int> best(1 << 20, 1 << 20);
		const std::function<void(juce::Component &)> look = [&](juce::Component &one)
		{
			for (auto *child : one.getChildren())
			{
				if (!child->isVisible())
					continue;
				if (auto *knob = dynamic_cast<ParamKnob *>(child); knob != nullptr && !knob->getBounds().isEmpty())
					if (const auto at = parent.getLocalPoint(knob, juce::Point<int>()); at.y < best.y - 8 || (at.y < best.y + 8 && at.x < best.x))
						best = at, found = knob->getParameterId();
				look(*child);
			}
		};
		look(parent);
		return found;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Stage s;
	auto &state = s.processor->getAPVTS();
	for (int m = 0; m < NUM_MODULES; ++m)
	{
		set(state, ParameterRegistry::modulePrefix(m) + "power", 1.0f);
		set(state, ParameterRegistry::modulePrefix(m) + "geom", static_cast<float>(GEOM_STRING));
	}

	s.panels(false, true, false);
	strips(s, "tall mixer");
	s.panels(true, true, false);
	strips(s, "mixer under the sequencer");
	s.panels(true, true, true);
	strips(s, "folded mixer");
	for (const auto shown : {MainView::Focus, MainView::Gestures, MainView::Room})
	{
		s.panels(true, true, false, shown);
		auto &strip = *s.part<MixerStrip>("strip", 1);
		s.click(strip, {static_cast<float>(strip.getWidth()) * 0.5f, static_cast<float>(strip.getHeight()) - 12.0f});
		check(s.agrees(1), "view " + juce::String(static_cast<int>(shown)) + ": the same");
	}

	// The other way round: the mixer follows, and is drawn again by itself.
	s.panels(true, true, true);
	auto &dock = *named<MixerDock>(*s.editor, "Mixer dock");
	auto *drawn = new Redrawn(dock);
	dock.setCachedComponentImage(drawn);
	const auto follows = [&](int module, const char *what, bool open = true)
	{
		check(drawn->times > 0 && s.agrees(module, open), what);
		drawn->times = 0;
	};
	drawn->times = 0;
	auto &line = *s.part<TrackLine>("line", 2);
	s.click(line, {static_cast<float>(line.getWidth()) - 5.0f, 5.0f});
	follows(2, "a click on a track of the sequencer lights its strip", false);
	auto &again = *s.part<TrackLine>("line", 1);
	s.click(again, middle(again.getGlance()) + again.getGlance().getPosition().toFloat());
	follows(1, "so does a click on its sequence in small", false);
	auto &keyboard = *named<KeyboardDock>(*s.editor, "Keyboard dock");
	auto *letter = named<juce::Button>(keyboard, "Delta");
	s.click(*letter, middle(*letter));
	follows(3, "the letter of a module at the keyboard opens its track and lights its strip");
	auto *ranges = findVisible<KeyRanges>(keyboard, [](const auto &) { return true; });
	s.click(*ranges, {static_cast<float>(ranges->getWidth()) * 0.5f, static_cast<float>(ranges->getHeight()) * 0.375f});
	follows(1, "so does its part of the keys");
	s.processor->getSequencerData().clearTrack(1); // the step that was written there
	for (int i = 0; i < 10; ++i)
		frames(*s.editor);
	check(drawn->times == 0, "nothing is drawn again while nothing changes");
	dock.setCachedComponentImage(nullptr);

	// The roll is that of the module, in every view.
	s.panels(true, true, false);
	const auto rollOf = [&] { auto *roll = findVisible<PhraseEditor>(*s.editor, [](const auto &) { return true; }); return roll != nullptr && roll->isOpen() ? roll->openedTrack() : -1; };
	enterRoll(*s.editor, 0);
	const auto choose = [&](int module)
	{
		auto &strip = *s.part<MixerStrip>("strip", module);
		s.click(strip, {static_cast<float>(strip.getWidth()) * 0.5f, static_cast<float>(strip.getHeight()) - 12.0f});
	};
	check(rollOf() == 0, "the roll of Alpha is open");
	choose(1);
	check(rollOf() == -1 && s.part<TrackLane>("track", 1) != nullptr, "Beta plays its steps: they are shown");
	choose(0);
	check(rollOf() == 0, "back on Alpha, its roll is there again");
	auto &mute = *control(*s.editor, "m2_mute");
	s.click(mute, middle(mute));
	check(rollOf() == 0 && s.view.module.load() == 0, "Beta is muted without leaving that roll");
	s.click(mute, middle(mute));

	// The gain comes first, whatever the instrument and the room there is.
	struct Body { const char *name; int geom, exciter, keytrack; };
	for (const auto &body : {Body{"string", GEOM_STRING, ExciterPluck, 1}, {"drum", GEOM_MEMBRANE, ExciterStrike, 1}, {"voice", GEOM_VOCAL_TRACT, ExciterVoice, 1}, {"didgeridoo", GEOM_CONE, ExciterLips, 1}, {"plate", GEOM_PLATE, ExciterStrike, 0}, {"bar", GEOM_BAR, ExciterBow, 1}})
	{
		set(state, "m1_geom", static_cast<float>(body.geom));
		set(state, "m1_exciter", static_cast<float>(body.exciter));
		set(state, "m1_keytrack", static_cast<float>(body.keytrack));
		bool first = true, bare = false;
		juce::String last;
		for (const auto &[width, height] : {std::pair{1920, 1200}, {1560, 960}, {1280, 800}, {1100, 720}})
			for (const bool docked : {false, true})
			{
				s.editor->setSize(width, height);
				s.panels(docked, false, docked);
				last = firstKnob(*s.part<ModuleCard>("card", 0));
				bare |= last.isEmpty(); // its drawing alone
				first &= last.isEmpty() || last == "m1_gain";
				s.panels(docked, false, docked, MainView::Focus);
				if (auto *sheet = findVisible<KnobSheet>(*s.editor, [](const auto &) { return true; }))
					first &= (last = firstKnob(*sheet)) == "m1_gain";
				if (!first)
					break;
			}
		check(first, juce::String("the gain is the first knob of a ") + body.name + (first ? juce::String() : ", not " + last));
		juce::ignoreUnused(bare);
	}

	std::printf("%s\n", failures == 0 ? "PASS" : "FAIL");
	return failures == 0 ? 0 : 1;
}
