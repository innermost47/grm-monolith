// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// Pads that press the buttons of the window (LIVE-PADS), as the composer does it: a right click on the button, a hit on the pad, then
// hits alone. Real messages, by the entrance of the controllers.
#include "support/EditorHarness.hpp"
#include "support/VirtualKeyboard.hpp"
#include "core/ParameterRegistry.h"
#include "core/PatternBank.h"
#include "core/SceneBank.h"
#include "widgets/LearnMark.h"
#include "widgets/MidiButtonMenu.h"
#include "widgets/SceneSelector.h"
#include <set>

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;
namespace mb = instrument::midibutton;

namespace
{
	constexpr double BAR = 2.0; // s, at 120 to the minute
	constexpr int KNOB_CC = 21, PAD_CC = 40;
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	std::vector<PhraseNote> notesOf(const SequencerData &data, PatternId id)
	{
		const auto phrase = data.phrases.get(id);
		return phrase != nullptr ? std::vector<PhraseNote>(phrase->notes.begin(), phrase->notes.end()) : std::vector<PhraseNote>{};
	}

	struct Stage
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-pads-ui"));
		std::unique_ptr<GrmMonolithPluginEditor> editor;
		SequencerData &data = processor->getSequencerData();
		MidiButtons &buttons = processor->getMidiLearnManager().buttons();
		VirtualKeyboard hands{*processor}, others{*processor, 5};

		Stage()
		{
			open();
			hands.settle(300);
		}
		void open()
		{
			editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
			openAside(*editor);
			showView(*processor, *editor, MainView::Overview);
		}
		// Time goes by for the song, for the window, and for the timer of the processor, which may have no window.
		void wait(double seconds)
		{
			for (double left = seconds; left > 1e-6; left -= 0.02)
			{
				hands.wait(juce::jmin(left, 0.02));
				refresh();
			}
		}
		void refresh()
		{
			if (editor != nullptr)
				frames(*editor, 1);
			else
				flushChanges();
			processor->followTake();
			processor->dicePads().advance();
		}
		void hit(int pad, double held = 0.06)
		{
			hands.down(pad);
			wait(held);
			hands.up(pad);
			wait(0.03);
		}
		void turn(int cc, int value)
		{
			hands.control(cc, value);
			wait(0.02);
		}
		// What the menu does when its first line is chosen, then the pad.
		void learn(int button, int pad)
		{
			auto &target = *editor;
			MidiButtonMenu::extra(context(), target, target.getLocalBounds(), button).act(LEARN);
			wait(0.02);
			hit(pad);
		}
		void trigger(int button, bool on) { buttons.setTriggers(button, on); }
		UiContext &context() { return editor->shared(); }
		void playing(bool on)
		{
			if (data.isPlaying.load() != on)
				press(*editor, "Play");
			wait(0.02);
		}
		static constexpr int LEARN = 100;
	};

	std::vector<StepValues> stepsOf(const SequencerData &data, PatternId id)
	{
		std::vector<StepValues> all;
		for (const auto &one : data.steps(id))
			all.push_back(PatternBank::read(one));
		return all;
	}
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Stage s;
	auto &data = s.data;
	auto &learn = s.processor->getMidiLearnManager();
	auto &edits = s.processor->edits();
	constexpr int PLAY = 36, REC = 38, DICE = 39, TRACK = 40, ARM = 41, PAGE = 42, SCENE = 43;
	const auto sounding = [&](int key) { s.hands.listen(); s.hands.down(key); s.wait(0.3); s.hands.up(key); const double level = s.hands.level(0.0, 0.3); s.wait(0.8); return level; };

	// Learning, by the real menu of a button: a right click opens it and presses nothing.
	auto *play = named<IconButton>(*s.editor, "Play");
	bool asked = false;
	const auto menu = std::exchange(play->onMenu, [&asked] { asked = true; });
	clickWindow(*play, play->getLocalBounds().toFloat().getCentre(), 1, juce::ModifierKeys::rightButtonModifier);
	s.wait(0.02);
	check(asked && !data.isPlaying.load(), "a right click on Play opens its menu, and does not start");
	play->onMenu = menu;
	check(play->getTooltip().endsWith("Right-click: MIDI Learn."), "its tip says so");
	const double loud = sounding(PLAY);
	MidiButtonMenu::extra(s.context(), *play, play->getLocalBounds(), mb::Play).act(Stage::LEARN);
	s.wait(0.02);
	auto *mark = findVisible<LearnMark>(*s.editor, [](const auto &) { return true; });
	check(s.buttons.learned() == mb::Play && mark != nullptr && mark->getScreenBounds().intersects(play->getScreenBounds()), "the button waits for its pad, and a mark shows it");
	if (argc > 1)
		preview(*s.editor, argv[1]);
	s.hands.listen();
	s.hit(PLAY);
	check(s.buttons.isLinked(mb::Play) && !data.isPlaying.load() && s.hands.level(0.0, 0.09) < loud - 30.0, "the hit that links plays no note, and presses nothing");
	s.wait(0.05);
	check(findVisible<LearnMark>(*s.editor, [](const auto &) { return true; }) == nullptr && play->getTooltip().contains("Pressed by"), "the mark goes, the tip names the pad");

	s.hands.listen();
	s.hit(PLAY);
	check(data.isPlaying.load() && s.hands.level(0.0, 0.09) < loud - 30.0, "a hit plays, without a note");
	s.hit(PLAY);
	check(!data.isPlaying.load(), "the next one stops");
	s.trigger(mb::Play, true);
	s.hands.down(PLAY);
	s.wait(0.1);
	const bool on = data.isPlaying.load();
	s.hands.up(PLAY);
	s.wait(0.05);
	check(on && !data.isPlaying.load(), "as a trigger it plays while the pad is held");
	s.trigger(mb::Play, false);

	// One pad does one thing; another channel, or the window, does nothing.
	s.others.down(PLAY);
	s.others.wait(0.03);
	s.others.up(PLAY);
	s.others.wait(0.03);
	check(!data.isPlaying.load(), "the same note on another channel is another pad");
	s.learn(mb::Record, PLAY);
	check(s.buttons.isLinked(mb::Record) && !s.buttons.isLinked(mb::Play), "a pad that learns another button leaves the first");
	s.learn(mb::Play, PLAY);
	s.learn(mb::Record, REC);
	s.processor->screenKeys().play(PLAY, 0.7f);
	s.wait(0.05);
	s.processor->screenKeys().play(PLAY, 0.0f);
	s.wait(0.05);
	check(!data.isPlaying.load(), "the keys of the window press nothing");

	// Controllers, beside the knobs.
	const int knob = [] { const auto &defs = ParameterRegistry::definitions(); for (std::size_t i = 0; i < defs.size(); ++i) if (juce::String(defs[i].id) == "m1_pos") return static_cast<int>(i); return -1; }();
	learn.startLearn(knob);
	s.turn(KNOB_CC, 60);
	check(learn.getMappedCC(knob) == KNOB_CC, "a knob learns its controller");
	MidiButtonMenu::extra(s.context(), *play, play->getLocalBounds(), mb::Launch + 1).act(Stage::LEARN);
	s.turn(KNOB_CC, 127);
	check(learn.getMappedCC(knob) < 0 && s.buttons.isLinked(mb::Launch + 1), "a button that learns it takes it from the knob");
	learn.startLearn(knob);
	s.turn(KNOB_CC, 60);
	check(learn.getMappedCC(knob) == KNOB_CC && !s.buttons.isLinked(mb::Launch + 1), "and the other way round");
	learn.learnButton(mb::Launch + 1);
	s.turn(PAD_CC, 127);
	const auto &second = data.tracks[1];
	const bool was = second.requested.load();
	s.turn(PAD_CC, 127);
	const bool once = second.requested.load();
	s.turn(PAD_CC, 127);
	check(once != was && second.requested.load() == was, "a control that only sends 127 presses each time");
	s.turn(PAD_CC, 0);
	for (int v = 10; v < 127; v += 9)
		s.turn(PAD_CC, v);
	check(second.requested.load() != was, "a knob that goes through presses once");
	for (int v = 120; v >= 0; v -= 20)
		s.turn(PAD_CC, v);
	s.buttons.forget(mb::Launch + 1);
	data.tracks[1].requested.store(was);
	data.tracks[1].running.store(was);

	// A track.
	s.learn(mb::Launch, TRACK);
	auto *launch = named<IconButton>(*s.editor, "m1_launch");
	const bool first = data.tracks[0].requested.load();
	s.hit(TRACK);
	check(data.tracks[0].requested.load() != first && launch->getToggleState() != first, "the pad of a track stops it, and its button shows it");
	s.playing(true);
	s.wait(0.3);
	s.hit(TRACK);
	const bool waits = data.tracks[0].requested.load() == first && data.tracks[0].running.load() != first;
	s.wait(BAR);
	check(waits && data.tracks[0].running.load() == first, "while it plays, it waits for the bar");
	s.playing(false);
	s.learn(mb::Arm, ARM);
	s.hit(ARM);
	const bool armed = data.tracks[0].armed.load();
	s.hit(ARM);
	check(armed && !data.tracks[0].armed.load(), "a pad arms a track, and disarms it");

	// The page, then a scene of it.
	s.learn(mb::Bank + 1, PAGE);
	s.learn(mb::Slot + 2, SCENE);
	s.hit(PAGE);
	auto *scenes = findVisible<SceneSelector>(*s.editor, [](const auto &) { return true; });
	check(s.processor->viewState().sceneBank.load() == 1 && data.editedScene.load() == 0 && scenes != nullptr, "a pad shows the page B, the scene stays");
	s.hit(SCENE);
	check(data.editedScene.load() == SceneBank::index(1, 2), "another one picks its third scene");
	data.liveMode.store(true);
	s.processor->viewState().sceneBank.store(0);
	s.playing(true);
	s.wait(0.2);
	s.hit(SCENE);
	const bool queued = data.livePendingScene.load() == 2 && data.editedScene.load() == SceneBank::index(1, 2);
	s.hit(SCENE);
	const bool back = data.livePendingScene.load() < 0;
	s.hit(SCENE);
	s.wait(BAR);
	check(queued && back && data.playingScene.load() == 2, "in Live it waits for the bar, a second hit takes it back");
	s.playing(false);
	data.liveMode.store(false);
	data.selectScene(0);
	s.wait(0.05);

	// The keys that play scenes leave a linked pad alone.
	set(s.processor->getAPVTS(), SEQ_MIDI_MODE_ID, 1.0f);
	s.wait(0.05);
	s.hit(PLAY);
	const bool still = data.isPlaying.load() && data.editedScene.load() == 0;
	s.hit(PLAY);
	check(still && !data.isPlaying.load(), "while the keys play scenes, a linked pad still does its own work");
	set(s.processor->getAPVTS(), SEQ_MIDI_MODE_ID, 0.0f);
	s.wait(0.05);

	// Rec.
	auto &take = s.processor->take();
	s.hit(REC);
	const bool taking = take.isOn();
	s.wait(0.05);
	const bool lit = named<IconButton>(*s.editor, "Record")->getToggleState();
	s.hit(REC);
	check(taking && lit && !take.isOn(), "a hit records, the next one ends it");
	s.trigger(mb::Record, true);
	s.hands.down(REC);
	s.wait(0.1);
	const bool held = take.isOn();
	s.hands.up(REC);
	s.wait(0.05);
	press(*s.editor, "Record");
	s.wait(0.1);
	check(held && take.isOn(), "as a trigger, as long as it is held; what the mouse started is not ended by a pad at rest");
	press(*s.editor, "Record");
	s.trigger(mb::Record, false);

	// The dice.
	const PatternId alpha{0, 0, 0};
	const int dice = mb::Dice;
	s.learn(dice, DICE);
	const auto empty = stepsOf(data, alpha);
	s.hit(DICE);
	const auto one = stepsOf(data, alpha);
	s.hit(DICE);
	const auto two = stepsOf(data, alpha);
	check(one != empty && two != one, "a hit, a throw");
	edits.move(false);
	check(stepsOf(data, alpha) == one, "one undo takes the last one back");
	s.wait(0.05);
	s.trigger(dice, false);
	s.playing(true);
	s.wait(0.2);
	s.hit(DICE);
	std::set<juce::String> drawn;
	const auto written = [&] { juce::String all; for (const auto &v : stepsOf(data, alpha)) all << (v.gate ? "1" : "0") << v.note << " "; return all; };
	const auto before = written();
	bool midway = true;
	for (int turn = 0; turn < 3; ++turn)
	{
		drawn.insert(written());
		const auto now = written();
		while (data.stepOf(0) > 8 || data.stepOf(0) < 4)
			s.wait(0.02);
		midway &= written() == now || turn == 0;
		while (data.stepOf(0) >= 4)
			s.wait(0.02);
	}
	drawn.insert(written());
	check(s.processor->dicePads().isTurning(dice) && drawn.size() >= 3 && midway, "as a latch, new notes at every loop, and only then");
	s.hit(DICE);
	const auto last = written();
	s.wait(2.2 * BAR);
	check(!s.processor->dicePads().isTurning(dice) && written() == last, "the next hit stops them, and the last ones stay");
	edits.move(false);
	check(stepsOf(data, alpha) == one, "one undo takes the whole series back");
	s.hit(DICE);
	edits.move(false);
	s.wait(1.2 * BAR);
	check(!s.processor->dicePads().isTurning(dice) && stepsOf(data, alpha) == one, "an undo stops the dice too");
	s.playing(false);

	// Handwritten notes: the dice never ask.
	Phrase mine;
	mine.enabled = true;
	mine.length = mine.loopEnd = 4.0;
	mine.notes.push_back({0.0, 1.0, 60, 0.8f});
	data.phrases.set(alpha, mine);
	const auto hand = notesOf(data, alpha);
	s.trigger(dice, true);
	s.hit(DICE);
	s.wait(0.05);
	check(question(*s.editor) == nullptr && notesOf(data, alpha) != hand, "over handwritten notes too, a hit throws at once and asks nothing");
	edits.move(false);
	check(notesOf(data, alpha) == hand, "one undo gives them back");
	s.trigger(dice, false);
	s.playing(true);
	s.wait(0.2);
	s.hit(DICE);
	const auto opening = notesOf(data, alpha);
	s.wait(2.2 * BAR);
	check(question(*s.editor) == nullptr && s.processor->dicePads().isTurning(dice) && opening != hand && notesOf(data, alpha) != opening, "as a latch, they go on at every loop");
	edits.move(false);
	check(notesOf(data, alpha) == hand && !s.processor->dicePads().isTurning(dice), "and one undo gives them back after the whole series");
	s.playing(false);

	// Without a window.
	data.phrases.restore(alpha, nullptr);
	s.editor.reset();
	s.hit(PLAY);
	const bool alone = data.isPlaying.load();
	s.hit(REC);
	const bool alsoRec = take.isOn();
	s.hit(REC);
	s.trigger(dice, true);
	const auto quiet = stepsOf(data, alpha);
	s.hit(DICE);
	const bool threw = stepsOf(data, alpha) != quiet;
	data.phrases.set(alpha, mine);
	s.hit(DICE);
	check(alone && alsoRec && threw && !take.isOn() && notesOf(data, alpha) != hand, "with the window closed, all of it still works");
	s.hit(PLAY);
	s.open();
	s.wait(0.05);
	check(question(*s.editor) == nullptr, "and nothing is asked when it opens again");

	// Undo, and the session.
	edits.captureMappings();
	const auto links = s.buttons.all();
	s.buttons.forget(mb::Play);
	edits.captureMappings();
	edits.move(false);
	check(s.buttons.all() == links, "an undo gives a forgotten pad back");
	s.trigger(mb::Launch, true);
	const auto kept = s.buttons.all();
	juce::MemoryBlock saved;
	s.processor->getStateInformation(saved);
	learn.clearAll();
	const bool gone = s.buttons.count() == 0;
	s.processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
	check(gone && s.buttons.all() == kept, "a session keeps the pads, and how they press");

	// Inside a DAW, its own transport decides.
	{
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
		auto hosted = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-pads-host"));
		VirtualKeyboard keys{*hosted};
		hosted->getMidiLearnManager().learnButton(mb::Play);
		keys.tap(PLAY);
		keys.tap(PLAY);
		check(!hosted->getSequencerData().isPlaying.load(), "inside a DAW, Play stays with the host");
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	}

	std::printf("%d failure(s)\n", failures);
	return failures;
}
