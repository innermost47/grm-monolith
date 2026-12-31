// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// Rec as a looper (REC-LOOP, REC-ARM): the artist chooses a track, or arms some, starts, and plays. Real keys, by the entrance of the
// controllers, while the song runs block after block.
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/sequencer/PatternBank.h"
#include "core/rolls/RollSwitch.h"
#include "widgets/sequencer/RecordMenu.h"
#include <cmath>
#include <set>

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	constexpr double QUARTER = 0.5; // s, at 120 to the minute
	constexpr double BAR = 4.0 * QUARTER;
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	using Steps = std::map<int, int>; // what is written: the step, its note

	struct Stage
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-record-ui"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
		SequencerData &data = processor->getSequencerData();
		ViewState &view = processor->viewState();
		VirtualKeyboard hands{*processor};
		double now = 0.0; // quarter notes since the song started

		Stage()
		{
			openAside(*editor);
			showView(*processor, *editor, MainView::Overview);
			hands.settle(300);
		}
		void wait(double seconds)
		{
			for (double left = seconds; left > 1e-6; left -= 0.01)
			{
				hands.wait(juce::jmin(left, 0.01));
				processor->followTake();
			}
			frames(*editor, 1);
			now += seconds / QUARTER;
		}
		void until(double quarter) { wait(juce::jmax(0.0, (quarter - now) * QUARTER)); }
		void rec() { press(*editor, "Record"); }
		void play()
		{
			press(*editor, "Play");
			now = 0.0;
		}
		void stop()
		{
			if (data.isPlaying.load())
				press(*editor, "Play");
			wait(0.05);
		}
		void mode(bool rewrites, bool grid = true, RewriteMode mode = RewriteMode::Bar)
		{
			auto *menu = named<RecordMenu>(*editor, "Record modes");
			menu->take(rewrites ? RecordMenu::Rewrite + static_cast<int>(mode) : RecordMenu::Overdub);
			if (view.recordGrid.load() != grid)
				menu->take(RecordMenu::Grid);
		}
		void track(int module) { view.module.store(module); frames(*editor); }
		void arm(int module) { press(*editor, "m" + juce::String(module + 1) + "_arm"); }
		void key(double at, int note, double length = 0.2)
		{
			until(at);
			hands.down(note);
			until(at + length);
			hands.up(note);
		}
		Steps steps(int track) const
		{
			Steps all;
			const PatternId id{0, track, 0};
			for (int i = 0; i < data.trackGrid(id).count(); ++i)
				if (const auto one = PatternBank::read(std::as_const(data).steps(id)[static_cast<std::size_t>(i)]); one.gate)
					all[i] = one.note;
			return all;
		}
		bool holds(int track, int step) const { return std::as_const(data).steps(PatternId{0, track, 0})[static_cast<std::size_t>(step)].hold.load(); }
		std::vector<PhraseNote> notes(int track) const
		{
			const auto phrase = data.phrases.get({0, track, 0});
			return phrase != nullptr ? phrase->notes : std::vector<PhraseNote>{};
		}
		// "0:60 1.5:62": where each starts, what it is.
		juce::String said(int track) const
		{
			juce::StringArray all;
			for (const auto &n : notes(track))
				all.add(juce::String(std::round(n.start * 1000.0) / 1000.0) + ":" + juce::String(n.note));
			return all.joinIntoString(" ");
		}
		void roll(int track, std::vector<PhraseNote> written, bool chords, double length = 4.0)
		{
			auto phrase = RollSwitch::blank(RollKind::Piano, data.trackGrid(PatternId{0, track, 0}));
			phrase.lent = false;
			phrase.length = phrase.loopEnd = length;
			phrase.notes = std::move(written);
			phrase.chords = chords;
			data.phrases.set({0, track, 0}, phrase);
			wait(0.02);
		}
		void blank(int track) { data.phrases.restore({0, track, 0}, nullptr); data.clearPattern({0, track, 0}); data.phrases.restore({0, track, 0}, nullptr); wait(0.02); }
		void sound(const juce::String &title)
		{
			auto &presets = processor->getPresetManager();
			for (int i = 0; i < presets.programCount(); ++i)
				if (PresetManager::titleOf(presets.programName(i)) == title)
					processor->edits().choosePreset(i);
			flushChanges();
			hands.settle();
		}
		bool undo() { const bool done = processor->edits().move(false); frames(*editor); return done; }
	};
	PhraseNote note(double start, int key, double length = 0.25) { return {start, length, key, 0.8f}; }
}

static void paintTake()
{
	Stage s;
	auto &data = s.data;

	// Paint uses its own grid even with ordinary recording quantization off.
	const PatternId painted{0, 1, 0};
	s.track(1);
	s.mode(false, false);
	data.setKey(0, 0);
	auto brush = RollSwitch::blank(RollKind::Paint, data.trackGrid(painted));
	brush.paintStep = 0.5;
	brush.length = brush.loopEnd = 4.0;
	data.phrases.set(painted, brush);
	s.wait(0.05);
	s.rec();
	s.play();
	s.key(0.52, 61, 0.44);
	s.key(1.02, 63, 0.47);
	s.until(2.4);
	const auto joined = s.notes(1);
	check(joined.size() == 1 && joined.front().note == 62 && joined.front().brush == PhraseNote::Brush::Legato &&
		joined.front().start == 0.5 && joined.front().end() == 1.5 && joined.front().offset(1.2) == 2.0,
		"two MIDI keys outside the scale become a single connected stroke on the Paint grid");
	auto next = data.phrases.edit(painted);
	next.detached = true;
	data.phrases.set(painted, next);
	s.until(2.51);
	s.hands.down(66);
	s.until(3.51);
	s.rec();
	s.hands.up(66);
	s.stop();
	const auto recorded = s.notes(1);
	check(recorded.size() == 3 && recorded[1].brush == PhraseNote::Brush::Staccato && recorded[1].note == 67 &&
		recorded[1].start == 2.5 && recorded[1].length < 0.5 && recorded[2].start == 3.0 && recorded[2].velocity > 0.65f,
		"a brush change and stopping with a key down keep both short attacks and velocity");
	data.setKey(2, 0);
	check(s.notes(1).size() == 3 && s.notes(1).front().note == 64 && s.notes(1).back().note == 69, "a recorded take follows the new root");
	check(s.undo() && s.notes(1).empty(), "a single undo removes the Paint take");

	// A held chord across the seam starts once and continues into the first cell.
	next.notes.clear();
	next.detached = false;
	data.phrases.set(painted, next);
	s.rec();
	s.play();
	s.until(3.51);
	s.hands.down(63);
	s.hands.down(68);
	s.until(4.49);
	s.hands.up(63);
	s.hands.up(68);
	s.until(4.6);
	s.rec();
	s.stop();
	const auto wrapped = s.notes(1);
	check(wrapped.size() == 4 && wrapped[0].tied && wrapped[1].tied && wrapped[0].note != wrapped[1].note &&
		wrapped[0].start == 0.0 && wrapped[0].end() == 0.5 && wrapped[2].start == 3.5 && wrapped[3].end() == 4.0,
		"a recorded Paint chord continues over the loop seam without an extra attack");
}

// A drone is written as it is held: from the press of its key to the next one. Its page then commands it.
static void droneTake()
{
	Stage s;
	constexpr int HOLDER = 1, KEY = 36, HELD = 57;
	s.sound("Duduk");
	s.track(HOLDER);
	s.roll(HOLDER, {}, true, 8.0);
	s.mode(false, false);
	s.rec();
	s.play();
	s.key(1.0, KEY);
	s.until(3.0);
	check(s.processor->dronesOf(HOLDER) == 1u, "the finger has left the key, the drone goes on");
	s.key(5.0, KEY);
	s.until(6.0);
	s.rec();
	s.stop();
	const auto taken = s.notes(HOLDER);
	check(taken.size() == 1 && taken.front().note == HELD && std::abs(taken.front().start - 1.0) < 0.05 && std::abs(taken.front().length - 4.0) < 0.05, "a drone is written with its own note, as long as it was held");
	s.play();
	s.hands.down(69);
	s.until(3.0);
	const auto notes = [&]
	{
		int count = 0;
		for (int v = 0; v < RENDER_VOICES; ++v)
			count += s.processor->roomNote(HOLDER, v) >= 0.0f;
		return count;
	};
	check(s.processor->dronesOf(HOLDER) == 0u && notes() == 1, "over its written page, the melody brings no second one in");
	s.hands.up(69);
	s.stop();
	check(s.undo() && s.notes(HOLDER).empty(), "one undo takes it back");
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Stage s;
	auto &data = s.data;
	auto &take = s.processor->take();

	// On the steps of the chosen track.
	for (int t = 0; t < place::SEATED; ++t)
		s.blank(t);
	s.track(1);
	s.mode(false);
	if (argc > 1)
	{
		s.arm(2);
		s.rec();
		frames(*s.editor);
		preview(*s.editor, argv[1]);
		s.rec();
		s.arm(2);
	}
	s.rec();
	s.play();
	s.key(1.03, 60);
	s.key(2.22, 62, 0.15); // ahead of the ninth step
	s.until(3.0);
	check(s.steps(1) == Steps{{4, 60}, {9, 62}} && s.steps(0).empty() && s.steps(2).empty(), "each note goes to the nearest step of the chosen track, and nowhere else");
	check(take.isOn() && s.said(1).isEmpty(), "without opening anything, and in no roll");
	s.key(3.9, 64, 0.15); // the first note of the next turn
	s.until(4.5);
	s.key(6.5, 65, 1.0);
	s.until(9.0);
	check(s.steps(1) == Steps{{0, 64}, {4, 60}, {9, 62}, {10, 65}}, "a note played just before the loop turns is its first step");
	check(s.holds(1, 10) && !s.holds(1, 4), "a long note holds its step, a short one does not");
	s.rec();
	s.stop();
	check(!take.isOn() && s.undo() && s.steps(1).empty(), "one undo takes the whole take back");
	s.processor->edits().move(true);
	check(s.steps(1).size() == 4, "and a redo brings it again");

	// A note ahead of its step sounds once.
	s.blank(1);
	const auto strokes = [&](double from, double to)
	{
		int count = 0;
		const auto &heard = s.hands.heard();
		double quiet = 0.0;
		const int window = static_cast<int>(0.01 * VirtualKeyboard::RATE);
		for (auto i = static_cast<std::size_t>(from * VirtualKeyboard::RATE); i + static_cast<std::size_t>(window) < heard.size() && static_cast<double>(i) < to * VirtualKeyboard::RATE; i += static_cast<std::size_t>(window))
		{
			double energy = 0.0;
			for (int k = 0; k < window; ++k)
				energy += static_cast<double>(heard[i + static_cast<std::size_t>(k)]) * heard[i + static_cast<std::size_t>(k)];
			count += energy > 6.0 * quiet + 1e-5;
			quiet = juce::jmax(energy, 0.9 * quiet);
		}
		return count;
	};
	s.rec();
	s.play();
	s.until(0.9);
	s.hands.listen();
	s.key(0.92, 60, 0.5);
	s.until(1.8);
	const int once = strokes(0.0, 0.4);
	if (once != 1)
		std::printf("Expected one onset, heard %d in 400 ms.\n", once);
	check(once == 1 && s.steps(1) == Steps{{4, 60}}, "played ahead of its step, a note is not heard twice");
	s.rec();
	s.stop();

	// Rewrite, on two bars of steps.
	s.blank(1);
	const PatternId beta{0, 1, 0};
	data.patterns.write(beta).bars.store(2);
	for (int i = 0; i < 32; i += 4)
		data.steps(beta)[static_cast<std::size_t>(i)].gate.store(true);
	const auto full = s.steps(1);
	s.mode(true);
	s.rec();
	s.play();
	s.until(8.5);
	check(s.steps(1) == full, "Rewrite: while nothing is played, nothing changes");
	s.key(13.0, 71); // the second bar of the second turn
	check(s.steps(1).size() == full.size(), "the steps ahead of the first key are still there");
	s.until(14.5);
	check(!s.steps(1).count(24) && s.steps(1).count(28), "only the next step has passed");
	s.until(15.5);
	const auto second = s.steps(1);
	check(second.size() == 6 && second.at(20) == 71 && second.count(16) && second.count(0), "the beginning of the bar survives a late start");
	s.key(20.0 + 2.0, 72, 0.2);
	s.key(20.0 + 3.0, 74, 0.2);
	s.until(24.5);
	const auto third = s.steps(1);
	check(third.size() == 8 && third.at(20) == 71 && third.at(24) == 72 && third.at(28) == 74, "each turn rewrites only from its first key");
	s.rec();
	s.stop();
	s.undo();
	check(s.steps(1) == full, "one undo gives the former bars back");

	// A two-bar roll and steps follow the same keys and the same playhead.
	s.arm(1);
	s.arm(2);
	for (const auto mode : {RewriteMode::Bar, RewriteMode::Loop, RewriteMode::FirstNote, RewriteMode::Always})
	{
		s.roll(2, {note(0, 48), note(1, 50), note(2, 52), note(2, 55), note(4, 57), note(6, 59)}, true, 8.0);
		const auto original = s.said(2);
		s.mode(true, true, mode);
		s.rec();
		s.play();
		s.until(0.5);
		const bool immediate = mode == RewriteMode::Always;
		check(s.steps(1).count(0) == !immediate && s.said(2).startsWith("0:48") == !immediate, "only immediate rewrite starts in silence");
		s.key(1.0, 72);
		s.until(1.5);
		check(s.steps(1).count(8) && s.said(2).contains("1:72 2:52 2:55"), "the new key stays and the next chord waits");
		s.until(2.5);
		check(!s.steps(1).count(8) && !s.said(2).contains("2:") && s.said(2).contains("4:57"), "both notes of the chord pass together");
		s.until(4.5);
		const bool bar = mode == RewriteMode::Bar;
		check((s.steps(1).count(16) != 0) == bar && s.said(2).contains("4:57") == bar, "only bar mode waits for another key at the bar line");
		s.until(8.5);
		check(s.steps(1).count(4) && s.said(2).contains("1:72"), "the loop boundary never clears the next key early");
		s.until(9.5);
		const bool waits = bar || mode == RewriteMode::Loop;
		check((s.steps(1).count(4) != 0) == waits && s.said(2).contains("1:72") == waits, "only continuous modes erase through the silent turn");
		s.rec();
		s.stop();
		check(s.undo() && s.steps(1) == full && s.said(2) == original, "a single undo restores both armed tracks");
	}
	s.mode(true, false, RewriteMode::Always);
	s.rec();
	s.play();
	s.until(1.5);
	s.rec();
	s.until(6.5);
	check(s.steps(1).size() == 6 && s.said(2) == "2:52 2:55 4:57 6:59", "stopping Record mid-bar leaves all later notes intact");
	s.stop();
	s.undo();
	s.arm(1);
	s.arm(2);
	s.blank(2);

	// In a roll: chords, then a melody.
	s.blank(1);
	s.mode(false);
	s.roll(1, {note(0.0, 48, 1.0), note(1.02, 50, 0.5), note(2.0, 52, 1.0)}, true);
	s.rec();
	s.play();
	s.key(4.0 + 1.03, 60, 0.4);
	s.key(4.0 + 2.03, 52, 0.4);
	s.until(8.0);
	const auto dubbed = s.notes(1);
	check(s.said(1) == "0:48 1:60 1.02:50 2:52", "Overdub: beside the chords that were there, which do not move; the same note takes the place of the same one");
	check(dubbed.size() == 4 && data.phrases.get(beta)->quantize.on(), "and what is played goes to the grid");
	s.key(8.0 + 3.0, 67, 0.3);
	s.key(12.0 + 3.05, 67, 0.3);
	s.until(16.5);
	check(s.said(1) == "0:48 1:60 1.02:50 2:52 3:67", "the same note in two turns is written once");
	s.rec();
	s.stop();
	s.undo();
	check(s.said(1) == "0:48 1.02:50 2:52" && !data.phrases.get(beta)->quantize.on(), "undone, the roll is as it was, without a grid");
	s.mode(true);
	s.rec();
	s.play();
	s.until(4.2);
	check(s.said(1) == "0:48 1.02:50 2:52", "Rewrite with idle hands leaves a roll alone");
	s.key(4.0 + 1.0, 72, 0.3);
	s.key(4.0 + 3.95, 74, 0.1); // the first of the next turn
	s.until(8.0 + 0.5);
	check(s.said(1) == "0:74 1:72", "a pickup preserves what is ahead of the new turn");
	s.until(9.5);
	check(s.said(1) == "0:74", "the pickup opens the next turn");
	s.key(8.0 + 2.0, 76, 0.3);
	s.until(8.0 + 3.0);
	check(s.said(1) == "0:74 2:76", "and the notes after it do not take it away");
	s.key(12.0 + 1.0, 77, 0.3);
	s.until(12.0 + 3.0);
	check(s.said(1) == "0:74 1:77", "a late start preserves the previous pickup");
	s.rec();
	s.stop();
	s.roll(1, {note(0.0, 48, 4.0)}, true);
	s.mode(false, false);
	s.rec();
	s.play();
	s.key(4.0 + 1.03, 60, 0.4);
	s.until(6.0);
	const auto free = s.notes(1);
	check(free.size() == 2 && std::abs(free[1].start - 1.03) < 0.02 && !data.phrases.get(beta)->quantize.on(), "off the grid, a note stays where it was played");
	s.rec();
	s.stop();
	s.mode(false);

	// The chosen track changes under a held key.
	s.roll(1, {}, true);
	s.roll(2, {}, true);
	s.track(1);
	s.rec();
	s.play();
	s.until(4.5);
	s.hands.down(60);
	s.until(5.0);
	s.track(2);
	s.until(5.5);
	s.hands.up(60);
	s.key(6.5, 62);
	s.until(8.0);
	check(s.notes(1).size() == 1 && std::abs(s.notes(1)[0].length - 1.0) < 0.05 && s.said(2) == "2.5:62", "another track is chosen under a held key: it ends where it began, the next one goes to the new track");
	s.rec();
	s.stop();

	// Armed tracks.
	s.blank(0);
	s.blank(1);
	s.roll(2, {}, true);
	s.track(3);
	s.arm(1);
	s.arm(2);
	const bool lit = named<IconButton>(*s.editor, "m2_arm")->getToggleState() && !named<IconButton>(*s.editor, "m1_arm")->getToggleState();
	const auto delta = s.steps(3);
	s.rec();
	s.play();
	s.key(4.0 + 1.0, 60);
	s.until(6.0);
	check(lit && s.steps(1) == Steps{{4, 60}} && s.said(2) == "1:60" && s.steps(3) == delta && s.steps(0).empty(), "two armed tracks take the keys together, one on its steps, the other in its roll; the chosen one does not");
	set(s.processor->getAPVTS(), "m2_key_low", 72.0f);
	s.hands.settle(300);
	s.rec();
	s.stop();

	// Keys that a track does not play.
	s.blank(1);
	s.roll(2, {}, true);
	s.rec();
	s.play();
	s.key(4.0 + 1.0, 60);
	s.key(4.0 + 2.0, 76);
	s.until(7.0);
	check(s.steps(1) == Steps{{8, 76}} && s.said(2) == "1:60 2:76", "a key outside the zone of an armed track does not enter it");
	s.rec();
	s.stop();
	set(s.processor->getAPVTS(), "m2_key_low", 0.0f);
	auto locked = *data.phrases.get({0, 2, 0});
	locked.locked[NOTE_LANE] = true;
	data.phrases.set({0, 2, 0}, locked);
	s.hands.settle(300);
	const auto shut = s.said(2);
	s.mode(true, true, RewriteMode::Always);
	s.rec();
	s.play();
	s.key(4.0 + 3.0, 64);
	s.until(8.0);
	check(s.said(2) == shut, "nothing is written in a locked roll");

	// The knobs still make curves, on every track.
	auto *knob = s.processor->getAPVTS().getParameter("m4_pos");
	for (int i = 0; i < 40; ++i)
	{
		knob->setValueNotifyingHost(0.2f + 0.01f * static_cast<float>(i));
		s.wait(0.02);
	}
	s.wait(0.2);
	s.rec();
	s.stop();
	const auto turned = data.phrases.get({0, 3, 0});
	check(turned != nullptr && turned->hasCurves(), "the knobs of a track that is not armed are still written as curves");

	s.mode(false);
	// Undo in the middle of a take.
	s.blank(1);
	s.rec();
	s.play();
	s.key(4.0 + 1.0, 60);
	s.until(6.0);
	s.undo();
	check(!take.isOn() && s.steps(1).empty(), "an undo while it records ends the take, and takes it back");
	s.stop();

	// A session.
	s.mode(true, false, RewriteMode::Loop);
	juce::MemoryBlock saved;
	s.processor->getStateInformation(saved);
	s.mode(false, true);
	s.arm(1);
	s.arm(2);
	s.processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
	check(s.view.recordRewrites.load() && s.view.rewriteMode.load() == static_cast<int>(RewriteMode::Loop) && !s.view.recordGrid.load() && data.tracks[1].armed.load() && data.tracks[2].armed.load() && !data.tracks[0].armed.load(), "a session keeps the mode, the grid and the armed tracks");
	s.arm(1);
	s.arm(2);
	s.mode(false);

	// A tanpura that plays by itself takes no keys.
	auto &state = s.processor->getAPVTS();
	s.blank(1);
	s.track(1);
	set(state, "m2_geom", static_cast<float>(GEOM_STRING));
	set(state, "m2_exciter", static_cast<float>(ExciterPluck));
	set(state, "m2_string_set", static_cast<float>(Tanpura));
	set(state, "m2_tanpura_auto", 1.0f);
	s.hands.settle(300);
	s.rec();
	s.play();
	s.key(4.0 + 1.0, 60);
	s.until(6.5);
	const auto itself = s.steps(1);
	s.rec();
	s.stop();
	check(itself.empty() && s.said(1).isEmpty(), "a tanpura that plays by itself is not written over");
	set(state, "m2_tanpura_auto", 0.0f);

	// Drums: strokes ring side by side.
	s.sound("Djembe");
	s.track(0);
	s.roll(0, {note(1.0, 36, 0.1), note(1.0, 40, 0.1), note(2.0, 36, 0.1)}, false);
	s.rec();
	s.play();
	s.key(4.0 + 1.0, 43, 0.6);
	s.until(7.5);
	check(s.said(0) == "1:36 1:40 1:43 2:36", "Overdub on a drum: no stroke goes");
	s.rec();
	s.stop();

	paintTake();
	droneTake();
	std::printf("%d failure(s)\n", failures);
	return failures;
}
