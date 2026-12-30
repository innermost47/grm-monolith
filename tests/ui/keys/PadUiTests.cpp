// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/drums/Drums.h"
#include "core/modules/ParameterRegistry.h"
#include "models/drums/DrumPad.hpp"
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/drums/DrumKit.h"
#include "widgets/bodies/DrumKeys.h"
#include "widgets/bodies/HeadMap.h"
#include "widgets/pads/PadBoard.h"
#include "widgets/pads/PadGrid.h"
#include "widgets/pads/PadSettings.h"
#include "widgets/sequencer/steps/StepEditor.h"
#include "widgets/sequencer/steps/StepPads.h"
#include "widgets/sequencer/tracks/TrackLane.h"
#include <cstdio>
#include <memory>

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

// Each pad of a drum with its own blow: how strong, how firm, and how loud in the mix. With the mouse of an artist, sent to the
// window, and the keys of a controller to hear what it does.
namespace
{
	constexpr int BASS = 0, SLAP = 4;
	constexpr const char *KNOBS[] = {PAD_PLACE_ID, PAD_FORCE_ID, PAD_HARDNESS_ID, PAD_GAIN_ID};

	struct Bench
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("pad-ui"));
		VirtualKeyboard hands{*processor};
		std::unique_ptr<GrmMonolithPluginEditor> editor;
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();
		ViewState &view = processor->viewState();

		Bench() { sound("Djembe"); }

		void sound(const juce::String &title)
		{
			auto &presets = processor->getPresetManager();
			for (int i = 0; i < presets.programCount(); ++i)
				if (PresetManager::titleOf(presets.programName(i)) == title)
					processor->edits().choosePreset(i);
			flushChanges();
			hands.settle();
		}
		void open()
		{
			editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
			openAside(*editor);
			showView(*processor, *editor, MainView::Focus);
			turnTo(*editor, "Drum");
			frames(*editor);
		}
		static juce::String id(int pad, const char *what) { return "m1_" + juce::String(ParameterRegistry::padId(pad, what)); }
		float value(int pad, const char *what) const { return state.getRawParameterValue(id(pad, what))->load(); }
		bool rests(int pad) const { return value(pad, PAD_PLACE_ID) == 0.0f && value(pad, PAD_FORCE_ID) == 1.0f && value(pad, PAD_HARDNESS_ID) == 0.0f && value(pad, PAD_GAIN_ID) == 0.0f; }
		PadGrid &pads() const { return *named<PadGrid>(*editor, "Pads"); }
		PadSettings &settings() const { return *named<PadSettings>(*editor, "Pad settings"); }
		ParamKnob *knob(int pad, const char *what) const { return control<ParamKnob>(settings(), id(pad, what)); }

		void take(int pad)
		{
			clickWindow(pads(), pads().padBounds(pad).getCentre(), 1);
			frames(*editor);
		}
		bool pull(int pad, const char *what, float up)
		{
			auto *one = knob(pad, what);
			if (one == nullptr)
				return false;
			auto &dial = one->getSlider();
			const bool sent = dragWindow(dial, dial.getLocalBounds().toFloat().getCentre(), {0.0f, -up});
			frames(*editor);
			return sent;
		}
		bool push(const char *button)
		{
			auto *one = findVisible<juce::TextButton>(settings(), [&](const auto &item) { return item.getButtonText() == button; });
			const bool sent = one != nullptr && dragWindow(*one, one->getLocalBounds().toFloat().getCentre(), {});
			frames(*editor);
			return sent;
		}
		// The pad by its key, on a head that is still.
		std::vector<float> strike(int key)
		{
			flushChanges();
			hands.settle();
			processor->releaseResources();
			processor->prepareToPlay(VirtualKeyboard::RATE, VirtualKeyboard::BLOCK);
			hands.settle(300);
			hands.listen();
			hands.tap(key, 0.7f, 0.1, 0.4);
			return hands.heard();
		}
		// Whether the pad is struck by the editor itself in the moments that follow.
		bool strikes(int pad)
		{
			bool lit = false;
			for (int i = 0; i < 30; ++i)
			{
				frames(*editor, 1);
				hands.wait(0.01);
				lit |= pads().glowOf(pad) > 0.0f;
			}
			return lit;
		}
		void fade()
		{
			hands.wait(0.05);
			frames(*editor, 2);
			pads().refresh(5.0);
		}
		// Every setting of the pad can be read and taken, and hides none of the others.
		bool tidy(int pad) const
		{
			const auto &panel = settings();
			auto *map = named<HeadMap>(*editor, "Drum head");
			juce::RectangleList<int> taken;
			for (const char *what : KNOBS)
			{
				const auto *one = knob(pad, what);
				if (one == nullptr || one->getHeight() < ParamKnob::WITH_VALUE || one->getWidth() < 50 || taken.intersectsRectangle(one->getBounds()))
					return false;
				taken.add(one->getBounds());
			}
			for (const auto *child : panel.getChildren())
				if (child->isVisible() && !panel.getLocalBounds().contains(child->getBounds()))
					return false;
			return map == nullptr || !map->isVisible() || map->getBottom() <= panel.getY();
		}
	};

	double level(const std::vector<float> &x)
	{
		double sum = 0.0;
		for (const float one : x)
			sum += static_cast<double>(one) * one;
		return 10.0 * std::log10(sum + 1e-20);
	}
	// How bright: what changes from one sample to the next, against the whole, dB.
	double edge(const std::vector<float> &x)
	{
		std::vector<float> steps;
		for (std::size_t i = 1; i < x.size(); ++i)
			steps.push_back(x[i] - x[i - 1]);
		return level(steps) - level(x);
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	Bench b;
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	const auto bass = b.strike(FIRST_PAD_KEY + BASS), slap = b.strike(FIRST_PAD_KEY + SLAP);
	b.open();

	b.take(SLAP);
	check(b.pads().getChosen() == SLAP && b.rests(SLAP) && b.tidy(SLAP), "a click on a pad shows its four settings, as built");
	b.view.sequencer.store(!b.view.sequencer.load());
	frames(*b.editor);
	check(b.tidy(SLAP), "with the sequencer opened or closed");
	b.editor->setSize(b.editor->getWidth() * 2 / 3, b.editor->getHeight() * 2 / 3);
	frames(*b.editor);
	check(b.tidy(SLAP), "and in a small window");

	// Loudness for the mix.
	b.fade();
	check(b.pull(SLAP, PAD_GAIN_ID, -40.0f) && b.value(SLAP, PAD_GAIN_ID) < -3.0f, "Mix Gain is pulled down");
	check(b.strikes(SLAP), "and the pad plays again by itself");
	const auto quiet = b.strike(FIRST_PAD_KEY + SLAP);
	std::printf("    %.1f dB asked, %.1f dB heard, brightness %+.2f dB\n", b.value(SLAP, PAD_GAIN_ID), level(quiet) - level(slap), edge(quiet) - edge(slap));
	check(std::abs(level(quiet) - level(slap) - b.value(SLAP, PAD_GAIN_ID)) < 0.5 && std::abs(edge(quiet) - edge(slap)) < 0.5, "the same stroke, by that much quieter");
	const double octave = level(b.strike(FIRST_PAD_KEY + 24 + SLAP)) - level(quiet), other = level(b.strike(FIRST_PAD_KEY + BASS)) - level(bass);
	std::printf("    two octaves higher %+.2f dB, the bass %+.2f dB\n", octave, other);
	check(std::abs(octave) < 0.5, "from every octave");
	check(std::abs(other) < 0.5 && b.rests(BASS), "and the other pads keep their level");

	// A double click brings a knob back, one step back undoes.
	auto &dial = b.knob(SLAP, PAD_GAIN_ID)->getSlider();
	const float pulled = b.value(SLAP, PAD_GAIN_ID);
	clickWindow(dial, dial.getLocalBounds().toFloat().getCentre(), 2);
	frames(*b.editor);
	check(b.value(SLAP, PAD_GAIN_ID) == 0.0f, "a double click brings it back");
	b.processor->edits().move(false);
	frames(*b.editor);
	check(std::abs(b.value(SLAP, PAD_GAIN_ID) - pulled) < 0.01f, "and undo takes it there again");
	check(b.push("As built") && b.rests(SLAP), "As built forgets it");

	auto &wheel = b.knob(SLAP, PAD_GAIN_ID)->getSlider();
	const auto middle = wheel.getLocalBounds().toFloat().getCentre();
	wheel.mouseWheelMove(mouse(wheel, middle, middle, {}, 0, false), {0.0f, 0.2f, false, false, false});
	frames(*b.editor);
	check(b.value(SLAP, PAD_GAIN_ID) > 0.0f, "the wheel turns it as any knob");
	b.push("As built");

	// The hand itself.
	check(b.pull(SLAP, PAD_HARDNESS_ID, -90.0f) && b.value(SLAP, PAD_HARDNESS_ID) < -0.3f, "Hardness is pulled towards the softest");
	const auto soft = b.strike(FIRST_PAD_KEY + SLAP);
	b.push("As built");
	check(b.pull(SLAP, PAD_FORCE_ID, 60.0f) && b.value(SLAP, PAD_FORCE_ID) > 1.2f, "Force is pulled up");
	const auto strong = b.strike(FIRST_PAD_KEY + SLAP);
	std::printf("    a softer hand %+.1f dB brighter, a stronger one %+.1f dB louder\n", edge(soft) - edge(slap), level(strong) - level(slap));
	check(edge(soft) < edge(slap) - 0.5, "a softer hand is rounder");
	check(level(strong) > level(slap) + 1.0, "a stronger one is louder");

	// In silence.
	b.push("Hear");
	b.fade();
	b.pull(SLAP, PAD_HARDNESS_ID, 30.0f);
	check(!b.view.padsHeard.load() && !b.strikes(SLAP), "with Hear off, a pad is set in silence");
	b.push("Hear");

	// Two pads, one stroke, two blows.
	set(b.state, Bench::id(BASS, PAD_STROKE_ID), static_cast<float>(SLAP + 1));
	b.take(BASS);
	check(b.pull(BASS, PAD_GAIN_ID, -40.0f) && b.value(SLAP, PAD_GAIN_ID) == 0.0f, "another pad has its own settings");
	b.push("As built");
	set(b.state, Bench::id(BASS, PAD_STROKE_ID), static_cast<float>(DrumPad::SILENT));
	b.hands.settle();
	b.fade();
	check(b.pull(BASS, PAD_GAIN_ID, 40.0f) && b.tidy(BASS) && !b.strikes(BASS), "a silent pad can be set, and stays silent");

	// Closed and opened again.
	const float force = b.value(SLAP, PAD_FORCE_ID), hardness = b.value(SLAP, PAD_HARDNESS_ID), gain = b.value(BASS, PAD_GAIN_ID);
	juce::MemoryBlock kept;
	b.processor->getStateInformation(kept);
	{
		Bench again;
		again.processor->setStateInformation(kept.getData(), static_cast<int>(kept.getSize()));
		again.open();
		const auto same = [](float x, float y) { return std::abs(x - y) < 0.001f; };
		check(force > 1.2f && hardness > 0.0f && gain > 3.0f && same(again.value(SLAP, PAD_FORCE_ID), force) && same(again.value(SLAP, PAD_HARDNESS_ID), hardness) && same(again.value(BASS, PAD_GAIN_ID), gain),
			"a session finds every pad as it was set");
		again.take(SLAP);
		check(same(static_cast<float>(again.knob(SLAP, PAD_HARDNESS_ID)->getSlider().getValue()), hardness), "and shows it");
	}

	// The same knobs where a step is written: a click on its stroke opens them under the pads.
	{
		Bench s;
		s.view.sequencer.store(true);
		s.open();
		showView(*s.processor, *s.editor, MainView::Overview);
		auto &steps = s.processor->getSequencerData().steps(0);
		const auto window = [&s] { return findVisible<StepPads>(*s.editor, [](const auto &) { return true; }); };
		const auto open = [&](int step)
		{
			if (auto *lane = named<TrackLane>(*s.editor, "m1_track"))
				clickWindow(*lane, lane->noteBounds(step).getCentre(), 1);
			frames(*s.editor);
			return window();
		};
		auto *pads = open(2);
		check(pads != nullptr, "a click on the stroke of a step opens its pads");
		if (pads == nullptr)
			return 1;
		const auto grid = [&]() -> PadGrid & { return *findVisible<PadGrid>(*pads, [](const auto &) { return true; }); };
		// The pads that light in the third of a second that follows, one bit each; then all is dark again.
		const auto shine = [&]
		{
			unsigned lit = 0;
			for (int i = 0; i < 30; ++i)
			{
				frames(*s.editor, 1);
				s.hands.wait(0.01);
				for (int pad = 0; pad < DRUM_PADS; ++pad)
					lit |= grid().glowOf(pad) > 0.0f ? 1u << pad : 0u;
			}
			grid().refresh(5.0);
			grid().refresh(5.0);
			return lit;
		};
		const auto dial = [&](int pad, const char *what) -> juce::Slider *
		{
			auto *one = control<ParamKnob>(*pads, Bench::id(pad, what));
			return one != nullptr ? &one->getSlider() : nullptr;
		};
		const auto choose = [&](int pad)
		{
			clickWindow(grid(), grid().padBounds(pad).getCentre(), 1);
			frames(*s.editor);
		};
		const auto pull = [&](int pad, const char *what, float up)
		{
			auto *one = dial(pad, what);
			const bool sent = one != nullptr && dragWindow(*one, one->getLocalBounds().toFloat().getCentre(), {0.0f, -up});
			frames(*s.editor);
			return sent;
		};
		choose(SLAP);
		bool all = true;
		for (const char *what : KNOBS)
			all &= dial(SLAP, what) != nullptr && dial(BASS, what) == nullptr;
		check(steps[2].gate.load() && steps[2].note.load() == FIRST_PAD_KEY + SLAP && all, "the pad that is taken is written, and shows its own four knobs");
		s.hands.wait(0.5);
		shine();
		check(pull(SLAP, PAD_GAIN_ID, -40.0f) && s.value(SLAP, PAD_GAIN_ID) < -3.0f && s.rests(BASS), "a knob sets the pad");
		check(shine() == 1u << SLAP, "which plays again by itself");
		check(window() == pads && steps[2].note.load() == FIRST_PAD_KEY + SLAP && steps[2].velocity.load() == SEQ_DEFAULT_VELOCITY && steps[2].hardness.load() < 0.0f, "the window stays, and nothing else of the step has moved");
		const auto *editorOf = pads->findParentComponentOfClass<StepEditor>();
		const auto *lanes = named<StepCurveLanes>(*s.editor, "Step curves");
		const auto place = s.editor->getLocalArea(editorOf, editorOf->getLocalBounds());
		check(s.editor->getLocalBounds().contains(place) && lanes != nullptr && lanes->getY() >= pads->getBottom() && lanes->getHeight() > 100, "it fits in the application, the curves of the step under the pads");
		auto *rebuilt = findVisible<juce::TextButton>(*pads, [](const auto &item) { return item.getButtonText() == "As built"; });
		dragWindow(*rebuilt, rebuilt->getLocalBounds().toFloat().getCentre(), {});
		frames(*s.editor);
		check(s.rests(SLAP), "As built forgets it");
		s.processor->edits().move(false);
		frames(*s.editor);
		check(s.value(SLAP, PAD_GAIN_ID) < -3.0f, "and undo brings it back");
		s.view.notesHeard.store(false);
		s.hands.wait(0.5);
		shine();
		pull(SLAP, PAD_FORCE_ID, 30.0f);
		check(s.value(SLAP, PAD_FORCE_ID) > 1.05f && shine() == 0u, "with the notes of the sequencer unheard, it is set in silence");

		// What a controller plays lights its pad, heard or not from here, and writes nothing.
		const auto force = s.value(SLAP, PAD_FORCE_ID);
		s.hands.down(FIRST_PAD_KEY + BASS);
		check(shine() == 1u << BASS, "a key of a controller lights its pad, alone");
		s.hands.up(FIRST_PAD_KEY + BASS);
		check(shine() == 0u && grid().glowOf(BASS) == 0.0f, "which fades, and stays dark when the key is let go");
		s.hands.down(FIRST_PAD_KEY + BASS);
		check(shine() == 1u << BASS, "the same again lights it again");
		s.hands.up(FIRST_PAD_KEY + BASS);
		s.hands.down(FIRST_PAD_KEY + 2);
		s.hands.down(FIRST_PAD_KEY + SLAP);
		check(shine() == (1u << 2 | 1u << SLAP), "two pads together light both");
		s.hands.up(FIRST_PAD_KEY + 2);
		s.hands.up(FIRST_PAD_KEY + SLAP);
		constexpr int BEYOND = FIRST_PAD_KEY + DRUM_PADS + 9;
		s.hands.down(BEYOND);
		check(shine() == 1u << Drums::padOf(BEYOND), "a key beyond the pads lights the one it plays");
		s.hands.up(BEYOND);
		check(steps[2].note.load() == FIRST_PAD_KEY + SLAP && grid().getChosen() == SLAP && s.value(SLAP, PAD_FORCE_ID) == force, "the step, its pad and its knobs stay as they were");

		// With the page of the drum behind it, each shows every stroke; what was played before it opened is over.
		window()->findParentComponentOfClass<juce::CallOutBox>()->dismiss();
		flushChanges();
		showView(*s.processor, *s.editor, MainView::Focus);
		turnTo(*s.editor, "Drum");
		frames(*s.editor);
		s.hands.tap(FIRST_PAD_KEY + BASS);
		pads = open(2);
		auto *board = findVisible<PadBoard>(*s.editor, [](const auto &) { return true; });
		auto *behind = board != nullptr ? findVisible<PadGrid>(*board, [](const auto &) { return true; }) : nullptr;
		check(pads != nullptr && behind != nullptr && grid().glowOf(BASS) == 0.0f, "what was played before it opened lights nothing");
		if (pads == nullptr || behind == nullptr)
			return 1;
		behind->refresh(5.0);
		s.hands.down(FIRST_PAD_KEY + SLAP);
		s.hands.wait(0.01);
		frames(*s.editor, 1);
		check(grid().glowOf(SLAP) > 0.5f && behind->glowOf(SLAP) > 0.5f, "the page of the drum and the window of the step light together");
		s.hands.up(FIRST_PAD_KEY + SLAP);
		showView(*s.processor, *s.editor, MainView::Overview);
		frames(*s.editor);

		// In the smallest window, from a note that is on no pad; then the application is closed over it.
		window()->findParentComponentOfClass<juce::CallOutBox>()->dismiss();
		flushChanges();
		steps[2].note.store(BEYOND);
		s.editor->setSize(s.editor->getConstrainer()->getMinimumWidth(), s.editor->getConstrainer()->getMinimumHeight());
		frames(*s.editor);
		pads = open(2);
		const auto *whole = pads != nullptr ? pads->findParentComponentOfClass<StepEditor>() : nullptr;
		check(whole != nullptr && s.editor->getLocalBounds().contains(s.editor->getLocalArea(whole, whole->getLocalBounds())), "it shrinks to fit the smallest window");
		check(pads != nullptr && dial(Drums::padOf(BEYOND), PAD_GAIN_ID) != nullptr, "a note beyond the pads shows the pad it plays");
		juce::Component::SafePointer<StepPads> last(pads);
		s.editor.reset();
		check(last == nullptr, "closed with its window open, the application takes it along");
		flushChanges();
	}

	// Every pad at once, after its question; a sound that was made before pads had a blow has them as built.
	check(b.push("All as built") && question(*b.editor) != nullptr && !b.rests(SLAP), "All as built asks first");
	answer(*b.editor, "Forget");
	frames(*b.editor);
	check(b.rests(SLAP) && b.rests(BASS), "then forgets the sixteen");
	b.take(SLAP);
	b.pull(SLAP, PAD_GAIN_ID, 40.0f);
	b.sound("Daf");
	frames(*b.editor);
	check(b.rests(SLAP), "another sound brings its own pads");

	set(b.state, "m1_keytrack", 1.0f);
	frames(*b.editor);
	check(named<PadSettings>(*b.editor, "Pad settings") == nullptr, "a drum whose keys are notes has no pad to set");

	// A plain head, by the switch: its keys are notes, then pads from its centre to its rim, and back without losing what a pad was given.
	{
		Bench head;
		head.state.getParameter("m1_drum")->setValueNotifyingHost(0.0f);
		set(head.state, "m1_keytrack", 1.0f);
		set(head.state, "m1_pos", 0.15f);
		flushChanges();
		head.open();
		const auto keys = [&](const char *meaning)
		{
			auto *owner = named<DrumKeys>(*head.editor, "m1_drum_keys");
			auto *choice = owner != nullptr ? named<Segments>(*owner, "Keys") : nullptr;
			if (choice == nullptr)
				return false;
			auto &one = choice->button(juce::String(meaning) == "Pads" ? 1 : 0);
			const bool hit = clickWindow(one, one.getLocalBounds().toFloat().getCentre(), 1);
			flushChanges();
			frames(*head.editor);
			return hit && one.getToggleState();
		};
		const auto knob = [&](const char *id) { return head.state.getRawParameterValue(id)->load(); };
		check(named<PadBoard>(*head.editor, "") == nullptr || named<PadSettings>(*head.editor, "Pad settings") == nullptr, "a head whose keys are notes shows no pads");
		check(keys("Pads") && knob("m1_keytrack") < 0.5f && DrumKit(*head.processor, 0).plays() && head.pads().isShowing(), "Pads lays its zones under sixteen pads");
		const DrumKit kit(*head.processor, 0);
		check(kit.landing(0) < 0.1 && kit.landing(11) > 0.9, "from its centre to its rim");
		head.take(SLAP);
		head.pull(SLAP, PAD_GAIN_ID, 40.0f);
		const float given = head.value(SLAP, PAD_GAIN_ID);
		check(given > 0.0f && keys("Notes") && knob("m1_keytrack") > 0.5f && !kit.plays() && head.value(SLAP, PAD_GAIN_ID) == given, "Notes tunes it again, and forgets nothing of the pads");
		check(keys("Pads") && kit.plays() && head.value(SLAP, PAD_GAIN_ID) == given, "Pads again: each as it was given");
		head.hands.settle();
		head.hands.down(DrumKit::keyOf(3));
		bool lit = false;
		for (int i = 0; i < 30; ++i)
		{
			frames(*head.editor, 1);
			head.hands.wait(0.01);
			lit |= head.pads().glowOf(3) > 0.0f;
		}
		check(lit, "a pad of the controller lights its own");
		head.hands.up(DrumKit::keyOf(3));
		check(head.processor->edits().move(false) && !kit.plays(), "one undo gives the notes back");
	}

	std::printf("[%s] each pad has its blow\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
