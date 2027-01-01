// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// Each pattern of a track may have its own instrument (PATTERN-SOUNDS): the gestures of the artist, one after the other, by the
// keys of the patterns, the browser of a module, its menus and its knobs; and what is heard of them, bar after bar.
#include "support/stage/EditorHarness.hpp"
#include "support/stage/SoundBrowsing.hpp"
#include "support/reference/TestPart.h"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/modules/ModuleInstrument.h"
#include "core/sequencer/PatternInstruments.h"
#include "core/scenes/SceneBank.h"
#include "models/bodies/ModuleGeom.hpp"
#include "widgets/modules/InstrumentMenu.h"
#include "widgets/rolls/LaneDrone.h"
#include "widgets/knobs/ParamMenu.h"
#include "widgets/sequencer/PatternKeys.h"
#include "widgets/sequencer/SceneSelector.h"
#include "widgets/sequencer/tracks/TrackLine.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	constexpr double BAR = 2.0; // s, at 120 to the minute
	constexpr int NOTE = 60;
	constexpr const char *PIANO = "Piano";
	// Of a note that begins, dB (Stage::pitchAt): the sitar at the pitch of its key, whose octave is strong too (-10 to -18 measured),
	// and the piano an octave up (-31 to -65).
	constexpr double SITAR = -23.0, OCTAVE_UP = -27.0;
	int failures = 0;

	std::function<void()> tell;
	void check(bool condition, const juce::String &what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
		failures += !condition;
		if (!condition && tell)
			tell();
	}

	struct Stage
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-pattern-sound-ui"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
		SequencerData &data = processor->getSequencerData();
		VirtualKeyboard song{*processor};

		Stage()
		{
			::tell = [this] { tell(); };
			openAside(*editor);
			showView(*processor, *editor, MainView::Overview);
			look();
		}
		~Stage() { ::tell = nullptr; }
		float read(const juce::String &id) { return processor->getAPVTS().getRawParameterValue(id)->load(); }
		// The window goes on for a while: the timers run.
		// What each pattern has, when something is not as it should be.
		void tell()
		{
			std::printf("    scene %d, in hand: %s (pattern %d), pitch %.1f;", data.editedScene.load() + 1, inHand().toRawUTF8(), data.shown(0).pattern + 1, read("m1_pitch"));
			for (int p = 0; p < SEQ_PATTERNS; ++p)
				std::printf(" %d %s%s", p + 1, of(p).toRawUTF8(), data.isEdited(PatternId{data.editedScene.load(), 0, p}) ? "*" : "");
			std::printf("\n");
		}
		void look(int milliseconds = 60)
		{
			for (const auto end = juce::Time::getMillisecondCounterHiRes() + milliseconds; juce::Time::getMillisecondCounterHiRes() < end; juce::Thread::sleep(5))
				frames(*editor, 1);
			frames(*editor);
		}
		PatternKeys &keys(int track = 0) { return *named<PatternKeys>(*editor, "m" + juce::String(track + 1) + "_patterns"); }
		void click(int slot, int track = 0)
		{
			auto &row = keys(track).getRow();
			const auto at = row.slotBounds(slot).getCentre();
			dragMouse(row, at, at);
			look();
		}
		bool take(const juce::String &sound, int track = 0)
		{
			const bool taken = takeSound(*editor, named<juce::Button>(*editor, "m" + juce::String(track + 1) + "_sounds"), sound);
			look();
			// These scenes are written in steps: the roll that comes with a sound has its own (RollFitUiTests).
			data.lendRoll(data.shown(track), RollKind::Steps);
			look();
			return taken;
		}
		void write(PatternId id, int note = NOTE)
		{
			auto &step = data.steps(id)[0];
			step.note.store(note);
			step.gate.store(true);
		}
		// A hand on a knob of the window, or on the parameter when it is not in sight.
		void turn(const juce::String &id, float value)
		{
			auto *knob = processor->getAPVTS().getParameter(id);
			knob->beginChangeGesture();
			knob->setValueNotifyingHost(knob->convertTo0to1(value));
			knob->endChangeGesture();
			look();
		}
		bool is(const juce::String &id, float value) { return std::abs(read(id) - value) < 1e-3f; }
		void undo(bool redo = false)
		{
			processor->edits().move(redo);
			look();
		}
		void live(bool on)
		{
			if (auto *switched = button(*editor, "LIVE"); switched != nullptr && switched->getToggleState() != on)
				switched->setToggleState(on, juce::sendNotificationSync);
			look();
		}
		void play(bool on)
		{
			if (data.isPlaying.load() != on)
				press(*editor, "Play");
		}
		void wait(double bars)
		{
			song.wait(bars * BAR);
			look();
		}
		// What a track has under the hand, and what a pattern would say of it.
		juce::String inHand(int track = 0) { return PatternInstruments::nameOf(PatternInstruments::take(processor->currentSound(), track)); }
		juce::String of(int slot, int track = 0, int scene = -1)
		{
			const auto one = processor->instrumentOf({scene < 0 ? data.editedScene.load() : scene, track, slot});
			return one ? PatternInstruments::nameOf(one->part) : juce::String("none");
		}
		// The first note of a bar that was listened to: how much louder it is at the pitch of its key than an octave above, dB.
		double pitchAt(double bar) { return song.tone(261.63, bar * BAR + 0.03) - song.tone(523.25, bar * BAR + 0.03); }
	};

	// Sitar in the first pattern, a piano an octave up in the second: heard apart at once.
	bool dress(Stage &s)
	{
		s.write({0, 0, 0});
		const bool sitar = s.take("Sitar");
		s.click(1);
		const bool piano = s.take("Piano");
		s.write({0, 0, 1});
		s.turn("m1_pitch", 12.0f);
		s.click(0);
		return sitar && piano;
	}

	void flow()
	{
		Stage s;
		s.write({0, 0, 0});
		check(s.take("Sitar") && s.inHand() == "Sitar", "Alpha is a sitar, its first pattern is written");
		s.click(1);
		check(s.data.shown(0).pattern == 1 && s.inHand() == "Sitar" && s.of(1) == "Sitar", "a blank pattern still has the sitar");
		check(s.take("Bansuri") && s.inHand() == "Bansuri" && s.of(1) == "Bansuri" && s.of(0) == "Sitar", "a flute is chosen there: the first pattern keeps its sitar");
		check(s.keys().getRow().tip(0).contains("Sitar") && s.keys().getRow().tip(1).contains("Bansuri"), "each key says who plays its pattern");
		const float gain = s.read("m1_gain");
		s.click(0);
		check(s.inHand() == "Sitar" && s.read("m1_geom") == GEOM_STRING, "back on the first one: the sitar, in the knobs too");
		s.click(1);
		check(s.inHand() == "Bansuri" && s.read("m1_geom") == GEOM_OPEN_TUBE && s.read("m1_gain") == gain, "and the flute on the second");

		// A menu of the card.
		auto *body = control<ParamMenu>(*s.editor, "m1_geom");
		check(body != nullptr, "the menu of the body is on the card");
		s.click(2);
		check(s.inHand() == "Bansuri", "a third pattern takes the instrument of the one it is opened from");
		if ((body = control<ParamMenu>(*s.editor, "m1_geom")) != nullptr)
			body->choose(GEOM_BELL);
		s.look();
		check(s.read("m1_geom") == GEOM_BELL && s.of(1) == "Bansuri" && s.of(0) == "Sitar", "a body picked in the menu is for the pattern in sight");

		// Knobs: editing the borrowed sound separates the patterns.
		s.click(0);
		s.turn("m1_tension", 77.0f);
		s.click(3);
		const bool lent = s.inHand() == "Sitar" && s.is("m1_tension", 77.0f);
		s.write({0, 0, 3});
		s.turn("m1_tension", 66.0f);
		s.click(1);
		const bool flute = s.is("m1_tension", 66.0f);
		s.click(0);
		check(lent && !flute && s.is("m1_tension", 77.0f), "a knob turned on the same instrument leaves the parent alone");

		check(press(*s.editor, "m1_bar_more"), "lengthen the pattern by one page");
		s.look();
		press(*s.editor, "m1_dice_joins");
		s.click(4);
		check(s.data.trackGrid(0).bars == 2 && !s.data.drawOf(0).joins &&
			  !s.data.isEdited(s.data.shown(0)), "a blank pattern borrows length and dice but no notes");
		s.click(1);
		s.click(4);
		check(s.data.trackGrid(0).bars == 1 && s.data.drawOf(0).joins, "still blank, it follows a different parent");
		s.click(0);
		s.click(4);
		s.write({0, 0, 4});
		press(*s.editor, "m1_bar_less");
		s.look();
		press(*s.editor, "m1_dice_joins");
		s.click(0);
		check(s.data.trackGrid(0).bars == 2 && !s.data.drawOf(0).joins, "the parent keeps its own length and dice");
		s.click(4);
		check(s.data.trackGrid(0).bars == 1 && s.data.drawOf(0).joins, "the written child now keeps its own settings");
		s.click(0);

		// Place and player.
		s.turn("m1_keyboard", 0.0f);
		s.turn("m1_sequencer", 0.0f);
		s.turn("m1_pan", -0.5f);
		s.turn("m1_distance", 3.0f);
		s.turn("m1_out_mix", 0.4f);
		s.turn("m1_mute", 1.0f);
		s.click(1);
		check(!s.is("m1_pan", -0.5f) && !s.is("m1_distance", 3.0f) && s.is("m1_mute", 0.0f) && s.is("m1_keyboard", 1.0f) && s.is("m1_sequencer", 1.0f), "a separate position and player on the second pattern");
		s.click(0);
		check(s.is("m1_keyboard", 0.0f) && s.is("m1_sequencer", 0.0f) && s.is("m1_pan", -0.5f) && s.is("m1_out_mix", 0.4f) && s.is("m1_distance", 3.0f) && s.is("m1_mute", 1.0f), "returning restores position, routing, fader and mute");
		s.turn("m1_mute", 0.0f);
		s.click(1);

		// Names and rests.
		s.processor->edits().changeSound([&] { s.processor->nameInstrument(0, {"Night flute", ModuleInstrument::id([&](const std::string &suffix) { return s.read("m1_" + juce::String(suffix)); })}); });
		s.look();
		const float rest = s.processor->knobRests().of("m1_hardness");
		s.click(0);
		const bool other = s.inHand() == "Sitar";
		s.click(1);
		check(other && s.inHand() == "Night flute" && s.of(1) == "Night flute" && s.processor->knobRests().of("m1_hardness") == rest, "a name, and where a knob goes back to, are those of one instrument");
	}

	void eight()
	{
		Stage s;
		const juce::StringArray sounds{"Sitar", "Bansuri", "Piano", "Daf", "Quena", "Ney", "Didgeridoo", "Sarod"}, names{"Sitar", "Bansuri", PIANO, "Daf", "Quena", "Ney", "Closed Tube", "Sarod"};
		bool taken = true;
		for (int p = 0; p < SEQ_PATTERNS; ++p)
		{
			s.click(p);
			taken &= s.take(sounds[p]);
			s.write({0, 0, p});
		}
		bool right = true;
		for (int p = SEQ_PATTERNS; --p >= 0;)
		{
			s.click(p);
			right &= s.inHand() == names[p] && s.of(p) == s.inHand();
		}
		check(taken && right, "eight patterns, eight instruments");
		s.click(4);
		check(s.take("Xiao") && s.of(4).containsIgnoreCase("Xiao") && s.of(3).containsIgnoreCase("Daf") && s.of(5).containsIgnoreCase("Ney"), "a ninth choice takes the place of the pattern's own");
		s.write({0, 1, 0});
		s.click(1);
		const auto before = s.of(0, 1);
		check(s.take("Tabla: Tabla (dayan)", 1) && s.of(1) == "Bansuri" && s.of(1, 1) == s.of(0, 1) && s.of(0, 1) != before, "another track has its own, one for all its patterns");

		// The instrument of one, for all.
		// The dice.
		s.click(6);
		const bool cast = press(*s.editor, "m1_assembly_dice");
		s.look();
		check(cast && s.read("m1_geom") == GEOM_STRING && s.of(5) == "Ney" && s.of(7) == "Sarod", "the dice assemble one for the pattern in sight");
		s.undo();
		check(s.inHand() == "Closed Tube" && s.of(6) == "Closed Tube", "undone, its tube is there again");
		s.click(2);
		s.keys().act(SlotMenu::Act::Spread, {0, 0, 2});
		s.look();
		bool all = true;
		for (int p = 0; p < SEQ_PATTERNS; ++p)
			all &= s.of(p) == PIANO;
		check(all && s.keys().offerOf({0, 0, 2}).spread.isEmpty(), "given to every pattern, there is one left, and nothing more to give");
		s.undo();
		check(s.of(0) == "Sitar" && s.of(7) == "Sarod" && s.keys().offerOf({0, 0, 2}).spread.contains(PIANO), "undone, each has its own again");
	}

	void heard()
	{
		Stage s;
		check(dress(s), "a sitar, then a piano an octave up");
		s.song.settle(400);
		s.song.listen();
		s.play(true);
		s.song.wait(BAR * 0.5);
		s.click(1);
		s.song.wait(BAR * 0.01);
		check(s.inHand() == PIANO && s.data.heardOn(0).pattern == 1, "without Live the second is heard and seen before the next step");
		auto *sounds = named<juce::Button>(*s.editor, "m1_sounds");
		auto *browser = openBrowser(*s.editor, sounds);
		check(browser && showsSound(*browser, PIANO), "the library follows the pattern in sight before the next bar");
		if (browser)
			browser->onDone();
		s.song.wait(BAR * 0.25);
		s.click(2);
		s.click(1);
		s.song.wait(BAR * 1.0);
		s.click(0);
		s.song.wait(BAR * 1.0);
		const double first = s.pitchAt(0.0), second = s.pitchAt(1.0), third = s.pitchAt(2.0);
		std::printf("    at its own pitch rather than an octave up: %.1f dB, %.1f dB, %.1f dB\n", first, second, third);
		check(first > SITAR && third > SITAR && second < OCTAVE_UP, "each bar begins with the instrument of its pattern, from its first note");

		// Another module is turned while a Live launch is pending.
		s.play(false);
		s.song.wait(0.1);
		s.click(0);
		s.write({0, 1, 0}, 72);
		s.take("Piano", 1);
		s.turn("m2_out_mix", 1.0f);
		s.song.settle(400);
		s.song.listen();
		s.play(true);
		s.live(true);
		s.song.wait(BAR * 0.05);
		s.click(1);
		s.turn("m2_out_mix", 0.0f);
		s.song.settle(300);
		s.look();
		s.song.wait(BAR * 0.3);
		check(s.data.heardOn(0).pattern == 0 && s.data.chosen(0, 0).pattern == 1, "(the bar has not come)");
		const float late = s.processor->getModulePeakL(1); // of that track alone: a note dies away, however long the solver takes
		s.turn("m2_out_mix", 1.0f);
		s.song.settle(300);
		const float back = s.processor->getModulePeakL(1);
		std::printf("    the other track, faded out while a pattern waits: %.6f, then back: %.6f\n", late, back);
		check(back > 1e-4f && back > 10.0f * late, "the fader of another track moves while a pattern waits");
		s.play(false);
		s.song.wait(0.1);

		s.live(false);
		// At rest, by hand: what is in sight is what is heard.
		s.turn("m2_mute", 1.0f);
		for (const int slot : {1, 0})
		{
			s.click(slot);
			s.song.settle(700);
			s.song.listen();
			browser = openBrowser(*s.editor, sounds);
			s.song.tap(NOTE, 0.7f, 0.4, 0.0);
			check(browser && showsSound(*browser, slot == 0 ? "Sitar" : PIANO), "a MIDI note leaves the pattern's selection alone");
			if (browser)
				browser->onDone();
			const double octave = s.song.tone(261.63, 0.05) - s.song.tone(523.25, 0.05);
			std::printf("    a key at rest: %.1f dB\n", octave);
			check(slot == 0 ? octave > SITAR : octave < OCTAVE_UP, slot == 0 ? "at rest a key plays the sitar of the first pattern" : "at rest a key plays the piano of the second");
		}
	}

	void lively()
	{
		Stage s;
		check(dress(s), "a sitar, then a piano an octave up");
		s.live(true);
		s.song.settle(400);
		s.song.listen();
		s.play(true);
		s.song.wait(BAR * 0.5);
		s.click(1);
		check(s.inHand() == "Sitar" && s.data.shown(0).pattern == 0, "live, the first pattern stays in sight, with its sitar");
		s.turn("m1_tension", 71.0f);
		s.song.wait(BAR * 1.0);
		s.look();
		check(s.inHand() == PIANO && s.data.shown(0).pattern == 1 && !s.is("m1_tension", 71.0f), "at the bar the second comes in, with its piano");
		s.undo();
		check(s.data.heardOn(0).pattern == 1 && s.inHand() == PIANO, "a knob of the first is undone: nothing is launched");
		s.undo(true);
		s.click(0);
		s.song.wait(BAR * 1.0);
		s.look();
		check(s.inHand() == "Sitar" && s.is("m1_tension", 71.0f), "and done again: it is on the sitar when it comes back");
		const double first = s.pitchAt(0.0), second = s.pitchAt(1.0), third = s.pitchAt(2.0);
		std::printf("    at its own pitch rather than an octave up: %.1f dB, %.1f dB, %.1f dB\n", first, second, third);
		check(first > SITAR && third > SITAR && second < OCTAVE_UP, "each bar begins with the instrument of its pattern, live too");
		s.play(false);
		s.song.wait(0.1);
		s.live(false);

		s.live(true);
		s.click(0);
		s.play(true);
		s.song.wait(BAR * 0.25);
		s.click(1);
		s.click(1);
		check(s.data.chosen(0, 0).pattern == 0 && s.inHand() == "Sitar", "a second click cancels the queued module too");
		s.click(1);
		s.play(false);
		s.song.wait(0.1);
		s.look();
		check(s.data.shown(0).pattern == 1 && s.inHand() == PIANO, "stopping brings the pending module and pattern into view together");
		s.live(false);
	}

	// A host that plays: each block is asked for once.
	class RollingHost final : public juce::AudioPlayHead
	{
	public:
		juce::Optional<PositionInfo> getPosition() const override
		{
			PositionInfo now;
			now.setBpm(120.0);
			now.setIsPlaying(true);
			now.setPpqPosition(at);
			at += VirtualKeyboard::BLOCK / VirtualKeyboard::RATE * 2.0;
			return now;
		}

	private:
		mutable double at = 0.0;
	};

	// In a host, the keys play the scenes: each with its own patterns.
	void keyed()
	{
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
		RollingHost host;
		Stage s;
		check(dress(s), "in a host, a sitar, then a piano an octave up");
		SceneBank::paste(s.data, 1, SceneBank::copy(s.data, 0));
		s.data.choose({1, 0, 1});
		s.data.choose({0, 0, 0});
		set(s.processor->getAPVTS(), SEQ_MIDI_MODE_ID, static_cast<float>(SEQ_MIDI_MODE_SCENES));
		s.processor->setPlayHead(&host);
		s.look();
		s.song.settle(300);
		s.song.wait(0.2);
		for (const int scene : {0, 1})
		{
			s.song.listen();
			s.song.down(SEQ_SCENE_KEY_FIRST + scene);
			s.song.wait(BAR * 0.6);
			double most = -200.0, octave = 0.0; // of its first note, wherever the step was
			for (double at = 0.0; at < 0.4; at += 0.02)
				if (const double loud = std::max(s.song.tone(261.63, at), s.song.tone(523.25, at)); loud > most)
				{
					most = loud;
					octave = s.song.tone(261.63, at) - s.song.tone(523.25, at);
				}
			s.song.up(SEQ_SCENE_KEY_FIRST + scene);
			s.song.wait(0.3);
			std::printf("    the first note of a scene started by its key: %.1f dB, loud as %.1f dB\n", octave, most);
			check(scene == 0 ? octave > SITAR : octave < OCTAVE_UP, scene == 0 ? "a key starts a scene on its sitar" : "and another one, on its piano");
		}
		s.processor->setPlayHead(nullptr);
	}

	void undone()
	{
		Stage s;
		s.write({0, 0, 0});
		s.take("Sitar");
		s.click(1);
		s.take("Bansuri");
		s.undo();
		check(s.inHand() == "Sitar" && s.of(1) == "Sitar" && s.of(0) == "Sitar", "a choice undone: the sitar again");
		s.undo(true);
		check(s.inHand() == "Bansuri" && s.of(0) == "Sitar", "done again: the flute, the first one untouched");

		s.turn("m1_hardness", 0.21f);
		s.click(0);
		const float sitar = s.read("m1_hardness");
		s.undo();
		check(s.data.shown(0).pattern == 1 && s.inHand() == "Bansuri" && !s.is("m1_hardness", 0.21f), "a knob undone from another pattern: the one it was turned on comes back in sight");
		s.click(0);
		check(s.read("m1_hardness") == sitar, "and the instrument of the other is as it was");
		s.undo(true);
		check(s.inHand() == "Bansuri" && s.is("m1_hardness", 0.21f), "done again, the same way");

		s.click(0);
		s.undo();
		s.undo();
		check(s.data.shown(0).pattern == 1 && s.inHand() == "Sitar", "a choice undone from another pattern");
		s.undo(true);
		s.data.selectScene(5);
		s.look();
		s.undo();
		check(s.data.editedScene.load() == 0 && s.inHand() == "Sitar" && s.of(1) == "Sitar", "and from another scene");
		s.undo(true);
		check(s.inHand() == "Bansuri" && s.of(0) == "Sitar", "done again");
		int steps = 0;
		while (s.processor->edits().move(false) && ++steps < 50)
			;
		s.look();
		check(steps == 2 && s.of(0) == s.of(1) && s.of(0) != "Sitar", "all undone: what there was at first");
		while (s.processor->edits().move(true))
			;
		s.look();
		check(s.of(0) == "Sitar" && s.of(1) == "Bansuri", "all done again");
	}

	void copied()
	{
		Stage s;
		check(dress(s), "a sitar, then a piano an octave up");
		s.write({0, 1, 0});
		s.take("Daf", 1);
		s.keys().act(SlotMenu::Act::Copy, {0, 0, 1});
		s.keys().act(SlotMenu::Act::Paste, {0, 0, 4});
		s.look();
		check(s.data.shown(0).pattern == 4 && s.inHand() == PIANO && s.is("m1_pitch", 12.0f) && s.of(0) == "Sitar", "a pattern pasted on its track comes with its instrument");
		s.turn("m1_pitch", 7.0f);
		s.click(1);
		check(s.is("m1_pitch", 12.0f), "the pasted pattern can be tuned independently");
		s.undo();
		s.undo();
		check(s.of(4) == "Sitar" && !s.data.isEdited(PatternId{0, 0, 4}), "undone, the pattern and its instrument are gone");
		s.undo(true);
		check(s.of(4) == PIANO && s.data.isEdited(PatternId{0, 0, 4}), "done again, both are there");

		s.keys().act(SlotMenu::Act::Clone, {0, 0, 1});
		s.look();
		check(s.data.shown(0).pattern == 2 && s.inHand() == PIANO, "a clone too");
		if (auto *line = named<PatternKeys>(*s.editor, "m2_patterns"))
			line->act(SlotMenu::Act::Paste, {0, 1, 3});
		s.look();
		check(s.data.isEdited(PatternId{0, 1, 3}) && s.of(3, 1) == s.of(0, 1) && s.of(3, 1) != PIANO, "on another track, the notes alone");
		s.keys().act(SlotMenu::Act::Clear, {0, 0, 2});
		answer(*s.editor, "Clear");
		s.look();
		check(!s.data.isEdited(PatternId{0, 0, 2}) && s.of(0) == "Sitar" && s.of(1) == PIANO, "one is cleared, the others keep theirs");

		// Whole scenes.
		auto &scenes = *findVisible<SceneSelector>(*s.editor, [](const auto &) { return true; });
		scenes.act(SlotMenu::Act::Clone, 0);
		s.look();
		const int clone = s.data.editedScene.load();
		check(clone != 0 && s.of(0) == "Sitar" && s.of(1) == PIANO, "a scene is cloned with the instruments of its patterns");
		s.click(1);
		s.take("Ney");
		check(s.of(1).containsIgnoreCase("Ney") && s.of(1, 0, 0) == PIANO, "one chosen in the clone leaves the first scene as it is");
		scenes.act(SlotMenu::Act::Copy, clone);
		scenes.act(SlotMenu::Act::Paste, 9);
		s.look();
		check(s.of(0, 0, 9) == "Sitar" && s.of(1, 0, 9).containsIgnoreCase("Ney"), "and copied, pasted");
		s.data.selectScene(0);
		s.look();
		check(s.of(1) == PIANO && s.inHand() == s.of(s.data.shown(0).pattern), "back on the first scene, its own");
	}

	void templates()
	{
		Stage s;
		auto &presets = s.processor->getPresetManager();
		const auto load = [&](const juce::String &title)
		{
			for (int i = 0; i < presets.programCount(); ++i)
				if (PresetManager::titleOf(presets.programName(i)) == title)
					s.processor->edits().choosePreset(i);
			s.look();
		};
		load("Sitar");
		s.click(1);
		s.take("Bansuri");
		s.click(0);
		check(s.inHand() == "Sitar", "nothing written, the first time: a template, a flute on the second pattern, and back to the template on the first");

		// Two scenes from the same template.
		const float originalTension = s.read("m1_tension");
		s.write({0, 0, 0});
		s.look();
		s.data.selectScene(1);
		s.write({1, 0, 0});
		s.look();
		load("Sitar");
		s.turn("m1_tension", 60.0f);
		s.take("Quena");
		check(s.of(0).containsIgnoreCase("Quena") && s.of(0, 0, 0) == "Sitar" && s.of(1, 0, 0) == "Bansuri", "an instrument chosen in a scene leaves the other scene of the same template");
		s.undo();
		s.data.selectScene(0);
		s.look();
		check(s.is("m1_tension", originalTension), "the template does not link the knobs of different patterns");

		load("Piano");
		check(s.of(0) == s.of(1) && s.inHand() == PIANO, "a template is for the whole scene");
		s.undo();
		check(s.of(0) == "Sitar" && s.of(1) == "Bansuri", "undone, the patterns have theirs again");
		s.click(1);
		check(presets.saveUser("Flutes") && s.of(0) == "Sitar" && s.inHand() == "Bansuri", "a template is saved from what is in sight, and changes nothing");
		s.data.selectScene(7);
		s.look();
		load("Flutes");
		check(s.inHand() == "Bansuri" && s.of(0) == "Bansuri", "loaded elsewhere, it is the flute");
		s.data.selectScene(0);
		s.look();
		check(s.of(0) == "Sitar" && s.of(1) == "Bansuri", "the scene it was saved from keeps both");
	}

	void kept()
	{
		Stage s;
		check(dress(s), "a sitar, then a piano an octave up");
		s.turn("m1_pan", -0.65f);
		s.turn("m1_distance", 2.75f);
		s.turn("m1_key_low", NOTE);
		s.turn("m1_key_high", NOTE);
		s.turn("m1_sequencer", 0.0f);
		s.turn("m1_feel_middle", 0.23f);
		s.click(1);
		s.turn("m1_key_low", NOTE + 1);
		s.turn("m1_key_high", NOTE + 1);
		s.turn("m1_feel_middle", 0.88f);
		s.take("Ney", 2);
		s.processor->edits().changeSound([&] { s.processor->nameInstrument(0, {"Old piano", ModuleInstrument::id([&](const std::string &suffix) { return s.read("m1_" + juce::String(suffix)); })}); });
		s.look();
		juce::MemoryBlock session;
		s.processor->getStateInformation(session);

		Stage again;
		again.processor->setStateInformation(session.getData(), static_cast<int>(session.getSize()));
		again.look(120);
		check(again.data.shown(0).pattern == 1 && again.inHand() == "Old piano" && again.is("m1_pitch", 12.0f) && again.of(0) == "Sitar", "saved and opened again: each pattern has its instrument, under its name");
		check(again.is("m1_key_low", NOTE + 1) && again.is("m1_key_high", NOTE + 1) && again.is("m1_feel_middle", 0.88f) &&
			  again.is("m1_sequencer", 1.0f), "the second pattern has its trigger key, Feel and sequencer");
		again.click(0);
		check(again.is("m1_key_low", NOTE) && again.is("m1_key_high", NOTE) && again.is("m1_feel_middle", 0.23f) &&
			  again.is("m1_sequencer", 0.0f) && again.is("m1_pan", -0.65f) && again.is("m1_distance", 2.75f),
			  "the first pattern restores its trigger, player, Feel and place after a session round trip");
		check(again.inHand() == "Sitar" && !again.is("m1_pitch", 12.0f) && again.of(1) == "Old piano", "the one that was not in sight too");
		bool same = true;
		const auto before = s.data.sounds.get(0), after = again.data.sounds.get(0);
		for (int slot : {0, 1})
		{
			const auto one = s.processor->instrumentOf({0, 0, slot}), other = again.processor->instrumentOf({0, 0, slot});
			same &= one && other && one->part == other->part;
		}
		check(before && after && same, "to the last knob, and the place it goes back to");

		// After recalling the first pattern the neighbouring key belongs only to the second.
		again.processor->showMeters(false);
		again.song.settle();
		again.song.down(NOTE + 1);
		again.song.wait(0.06);
		const auto peak = [&] { return std::max(again.processor->getModulePeakL(0), again.processor->getModulePeakR(0)); };
		const auto outside = peak();
		again.song.up(NOTE + 1);
		again.song.down(NOTE);
		again.song.wait(0.06);
		check(outside < 1e-6f && peak() > 1e-6f, "the recalled sitar responds to its own MIDI key only");
		again.song.up(NOTE);
		again.song.wait(0.02);

		// A session from before: nothing of this is written in it while a track has one instrument.
		Stage plain;
		plain.write({0, 0, 0});
		plain.take("Sitar");
		plain.write({0, 0, 1});
		plain.look();
		check(!plain.data.toXml()->toString().contains("INSTRUMENTS") && s.data.toXml()->toString().contains("INSTRUMENTS"), "a session whose tracks have one instrument each is written as before");
	}

	// What plays by itself, or across a bar.
	void rolling()
	{
		Stage s;
		check(dress(s), "a sitar, then a piano an octave up");
		auto &held = s.data.steps(PatternId{0, 0, 0})[0];
		held.hold.store(true);
		s.song.settle(400);
		s.play(true);
		s.song.wait(BAR * 0.5);
		s.click(1);
		s.song.wait(BAR * 0.9);
		check(s.data.heardOn(0).pattern == 1 && s.inHand() == PIANO, "a step held across the bar gives way to the pattern that comes in");
		s.play(false);
		s.song.wait(0.1);
		held.hold.store(false);

		// A roll in the second one: its notes on the piano.
		s.click(1);
		check(enterRoll(*s.editor, 0), "a roll is opened on the second pattern");
		auto phrase = s.data.phrases.edit({0, 0, 1});
		phrase.notes.clear();
		phrase.notes.push_back({0.0, 1.0, NOTE, 0.8f});
		s.data.phrases.set({0, 0, 1}, phrase);
		s.click(0);
		s.look();
		check(s.inHand() == "Sitar", "the first one in sight");
		s.song.settle(400);
		s.song.listen();
		s.play(true);
		s.song.wait(BAR * 0.5);
		s.click(1);
		s.song.wait(BAR * 1.0);
		const double first = s.pitchAt(0.0), second = s.pitchAt(1.0);
		std::printf("    steps on the sitar %.1f dB, a roll on the piano %.1f dB\n", first, second);
		check(first > SITAR && second < OCTAVE_UP, "steps on one instrument, then a roll on the other");
		s.play(false);
		s.song.wait(0.1);
	}

	// In the menu of the strings, on the page of the module.
	bool pickStrings(Stage &s, int set)
	{
		showView(*s.processor, *s.editor, MainView::Focus);
		auto *menu = control<InstrumentMenu>(*s.editor, "m1_string_set");
		if (menu != nullptr)
			menu->choose(set);
		showView(*s.processor, *s.editor, MainView::Overview);
		s.look();
		return menu != nullptr;
	}

	// A tanpura that plays by itself: its patterns are under the hand like those of any track.
	void alone()
	{
		Stage s;
		const auto drones = [&s] { return s.is("m1_tanpura_auto", 1.0f); };
		const auto ribbons = [&s] { return named<LaneDrone>(*s.editor, "m1_drone"); };
		const auto reachable = [&s, &ribbons](int track)
		{
			auto *keys = named<PatternKeys>(*s.editor, "m" + juce::String(track + 1) + "_patterns");
			if (keys == nullptr || !keys->isShowing())
				return false;
			if (const auto *strings = ribbons(); strings != nullptr && s.editor->getLocalArea(strings, strings->getLocalBounds()).intersects(s.editor->getLocalArea(keys, keys->getLocalBounds())))
				return false;
			for (int slot = 0; slot < SEQ_PATTERNS; ++slot)
				if (keys->getRow().slotBounds(slot).getWidth() < 8.0f || !keys->getLocalBounds().toFloat().contains(keys->getRow().slotBounds(slot)))
					return false;
			return true;
		};
		check(pickStrings(s, Tanpura) && s.inHand() == "Tanpura", "Alpha is a tanpura");
		if (auto *itself = named<juce::Button>(*s.editor, "m1_tanpura_auto"); itself != nullptr && !drones())
			itself->setToggleState(true, juce::sendNotificationSync);
		s.look();
		check(drones() && ribbons() != nullptr, "it plays by itself: its strings are in its lane");
		check(reachable(0), "the keys of its patterns are beside them, all eight");
		s.click(1);
		check(s.data.shown(0).pattern == 1 && drones(), "a click opens the second pattern: still the tanpura");
		check(s.take("Sitar") && !drones() && ribbons() == nullptr, "a sitar takes the second one, with its steps");
		s.write({0, 0, 1});
		s.click(0);
		check(s.inHand() == "Tanpura" && drones() && ribbons() != nullptr && reachable(0), "back on the first: the tanpura, by itself");
		auto *up = named<juce::Button>(*s.editor, "m1_pattern_octave_up");
		check(up == nullptr || !up->isEnabled(), "no note to move there");

		// Switched off, then on again: it is the same tanpura, with its patterns.
		s.turn("m1_power", 0.0f);
		s.turn("m1_power", 1.0f);
		check(s.inHand() == "Tanpura" && drones() && reachable(0), "switched off, then on again: the tanpura and the keys of its patterns");

		// Live, from one to the other.
		s.live(true);
		s.play(true);
		s.wait(0.3);
		s.click(1);
		const bool waits = s.keys().getRow().look(1).waiting && drones();
		s.wait(1.0);
		check(waits && s.data.heardOn(0).pattern == 1 && s.inHand() == "Sitar" && !drones(), "launched live, the sitar waits for the bar, then plays");
		s.click(0);
		s.wait(1.0);
		check(s.data.heardOn(0).pattern == 0 && drones(), "and the tanpura comes back the same way");
		s.play(false);
		s.live(false);

		// Another track opened: the line of this one has them too.
		s.editor->setSize(s.editor->getConstrainer()->getMinimumWidth(), s.editor->getConstrainer()->getMinimumHeight());
		s.look();
		check(reachable(0), "in the smallest window too");
		auto *line = named<TrackLine>(*s.editor, "m2_line");
		check(line != nullptr, "the second track is a line under it");
		press(*s.editor, "m2_track_fold");
		press(*s.editor, "m1_track_fold");
		s.look();
		check(named<TrackLine>(*s.editor, "m1_line") != nullptr && reachable(0), "once another track is open and this one folded, the line of the tanpura still has them");
		s.click(1);
		check(s.data.shown(0).pattern == 1 && !drones(), "and they answer there");
	}
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	if (argc > 2 && juce::String(argv[1]) == "--part")
		TestPart::current().read(argv[2]);
	int place = 0;
	for (auto *one : {&flow, &heard, &lively, &eight, &undone, &keyed, &copied, &templates, &kept, &rolling, &alone})
	{
		if (!TestPart::current().holds(place++))
			continue;
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
		one();
	}
	std::printf(failures == 0 ? "ALL PASSED\n" : "FAILED\n");
	return failures == 0 ? 0 : 1;
}
