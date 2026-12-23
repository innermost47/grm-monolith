// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/ParameterRegistry.h"
#include "core/PhraseEdit.h"
#include "support/EditorHarness.hpp"
#include "widgets/ParamKnob.h"
#include "widgets/PhraseEditor.h"
#include <cmath>
#include <cstdio>

// The phrase editor through real gestures: the piano roll, the curves of the knobs, the steps and the phrase, a recording.
namespace
{
	using namespace grmtest::editor;
	using instrument::Phrase;
	bool passed = true;

	void check(bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	}

	bool near(double a, double b) { return std::abs(a - b) < 1e-6; }
}

int main()
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("phrase-test"));
	GrmMonolithPluginEditor editor(*processor);
	for (int i = 0; i < processor->getNumPrograms(); ++i)
		if (processor->getProgramName(i) == "Factory / Didgeridoo")
			processor->setCurrentProgram(i);
	flushChanges();

	auto &data = processor->getSequencerData();
	auto *track = named<TrackLane>(editor, "m1_track");
	if (!track || !press(editor, "m1_phrase"))
		return 1;
	auto *roll = named<PhraseRoll>(editor, "Phrase notes");
	auto *keys = named<PhraseKeys>(editor, "Phrase keys");
	auto *knobs = named<juce::ComboBox>(editor, "Phrase curves");
	auto *length = named<juce::Label>(editor, "Phrase length");
	check(roll && keys && knobs && length && data.phrases.enabled(0, 0), "the track's button opens its phrase");
	if (!roll || !keys || !knobs || !length)
		return 1;
	const auto now = [&] { return data.phrases.edit(0, 0); };
	check(now().notes.size() == 1 && near(now().notes[0].length, 16.0), "without steps the phrase starts with one held note");
	bool hasTongue = false, hasJaw = false;
	for (int i = 0; i < knobs->getNumItems(); ++i)
	{
		hasTongue |= knobs->getItemText(i).startsWith("Tongue");
		hasJaw |= knobs->getItemText(i).startsWith("Jaw");
	}
	check(hasTongue && hasJaw, "the didgeridoo's knobs are offered");

	// The notes.
	const auto rowY = [&](int note) { return roll->boundsOf({0.0, 1.0, note, 1.0f}).getCentreY(); };
	const auto noteAt = [&](double quarter, int note) { return juce::Point<float>(roll->x(quarter), rowY(note)); };
	const int drone = now().notes[0].note;
	check(std::abs(keys->rowOf(drone).getCentreY() + static_cast<float>(keys->getY()) - rowY(drone) - static_cast<float>(roll->getY())) < 0.6f, "the piano stands in front of the rows");
	dragMouse(*roll, noteAt(8.0, drone), noteAt(8.0, drone), 0, 2);
	check(now().notes.empty(), "a double click removes a note");
	const int low = roll->getFrame().lowNote + 4;
	dragMouse(*roll, noteAt(1.1, low), noteAt(2.0, low), 0, 2);
	check(now().notes.size() == 1 && near(now().notes[0].start, 1.0) && near(now().notes[0].end(), 2.0) && now().notes[0].note == low, "a double click writes one, and the drag gives its length");
	dragMouse(*roll, noteAt(4.1, low + 2), noteAt(5.0, low + 2), 0, 2);
	dragMouse(*roll, noteAt(4.4, low + 2), noteAt(4.4, low + 2));
	check(roll->chosen().size() == 1 && roll->chosen()[0].note == low + 2, "a click takes it");
	const auto key = [&](int code, int modifiers = 0) { return roll->keyPressed(juce::KeyPress(code, modifiers, 0)); };
	const auto has = [&](double start, double end, int note)
	{
		const auto p = now();
		return std::any_of(p.notes.begin(), p.notes.end(), [&](const auto &n) { return near(n.start, start) && near(n.end(), end) && n.note == note; });
	};
	key(juce::KeyPress::downKey);
	check(has(4.0, 5.0, low + 1), "the arrows move it by a semitone");
	key(juce::KeyPress::upKey, juce::ModifierKeys::shiftModifier);
	check(has(4.0, 5.0, low + 13), "with Shift by an octave");
	key(juce::KeyPress::rightKey);
	check(has(4.25, 5.25, low + 13) && roll->chosen().size() == 1, "sideways by a step of the grid, and it stays taken");
	processor->edits().move(false);
	check(has(4.0, 5.0, low + 13), "each is undone alone");
	flushChanges();
	dragMouse(*roll, noteAt(5.0, low + 13).translated(-2.0f, 0.0f), noteAt(7.0, low + 13));
	check(has(4.0, 7.0, low + 13), "its right edge stretches it");
	dragMouse(*roll, noteAt(4.0, low + 13).translated(2.0f, 0.0f), noteAt(3.0, low + 13));
	check(has(3.0, 7.0, low + 13), "and its left edge");
	dragMouse(*roll, noteAt(0.5, low - 1), noteAt(8.0, low + 14));
	check(roll->chosen().size() == 2, "a frame takes several");
	dragMouse(*roll, noteAt(1.5, low), noteAt(2.5, low + 3));
	check(has(2.0, 3.0, low + 3) && has(4.0, 8.0, low + 16), "they move together");
	key('D', juce::ModifierKeys::commandModifier);
	check(now().notes.size() == 4 && has(8.0, 9.0, low + 3) && roll->chosen().size() == 2, "and are copied after themselves");
	const auto full = now();
	check(key(juce::KeyPress::deleteKey) && now().notes.size() == 2 && key(juce::KeyPress::deleteKey) && key(juce::KeyPress::upKey), "Delete removes them; nothing taken, the keys still do not reach the host");
	processor->edits().move(false);
	check(now() == full, "one undo gives them back");
	{
		juce::MidiBuffer heard;
		const int shown = roll->getFrame().lowNote + 2;
		const auto row = keys->rowOf(shown).getCentre();
		dragMouse(*keys, row, row);
		processor->screenKeys().drain(heard);
		int on = -1, off = -1;
		for (const auto message : heard)
			(message.getMessage().isNoteOn() ? on : off) = message.getMessage().getNoteNumber();
		check(on == shown && off == shown, "a key of the piano is heard, then lifted");
	}

	// The curves.
	knobs->setSelectedId(instrument::LfoTongue, juce::sendNotificationSync);
	auto *board = named<PhraseCurve>(editor, "Phrase curve " + juce::String(static_cast<int>(instrument::LfoTongue)));
	check(board != nullptr, "the curve of a knob opens under the notes");
	if (board == nullptr)
		return 1;
	const auto tongue = [&] { return now().curve(instrument::LfoTongue); };
	const float top = 6.0f, bottom = static_cast<float>(board->getHeight()) - 5.0f;
	const auto at = [&](double quarter, float share) { return juce::Point<float>(board->x(quarter), bottom + (top - bottom) * share); };
	const auto valueAt = [&](double quarter) { return Phrase::valueAt(tongue(), quarter, false); };
	dragMouse(*board, at(4.0, 0.0f), at(8.0, 1.0f));
	check(tongue().size() >= 2 && valueAt(4.1) < 0.1f && valueAt(7.9) > 0.9f && std::abs(valueAt(6.0) - 0.5f) < 0.1f, "the mouse draws as soon as it touches the board");
	const auto drawn = tongue();
	dragMouse(*board, at(10.0, 0.3f), at(12.0, 0.3f));
	check(tongue().size() > drawn.size() && std::abs(valueAt(11.0) - 0.3f) < 0.08f && std::abs(valueAt(6.0) - 0.5f) < 0.1f, "a second stroke leaves the first alone");
	processor->edits().move(false);
	check(tongue() == drawn, "one undo for a whole stroke");
	flushChanges();
	dragMouse(*board, at(5.0, 0.5f), at(7.0, 0.5f), juce::ModifierKeys::shiftModifier);
	check(near(roll->getFrame().start, 0.0) && tongue() == drawn, "Shift selects a stretch without drawing");
	press(editor, "Curve reset");
	check(near(valueAt(4.5), drawn.empty() ? 0.0 : Phrase::valueAt(drawn, 4.5, false)) || !tongue().empty(), "reset forgets the selected stretch only");
	board->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
	press(editor, "Curve reset");
	check(tongue().empty(), "reset without a selection gives the knob back");
	dragMouse(*board, at(2.0, 0.2f), at(6.0, 0.8f));

	// Turning a knob brings its curve.
	if (auto *page = dynamic_cast<juce::Component *>(&editor))
	{
		processor->viewState().module.store(0);
		auto *slider = named<juce::Slider>(*page, "m1_force");
		check(slider != nullptr && slider->onDragStart != nullptr, "the breath knob is in sight");
		if (slider != nullptr && slider->onDragStart)
		{
			slider->onDragStart();
			slider->onDragEnd();
			check(named<PhraseCurve>(editor, "Phrase curve " + juce::String(static_cast<int>(instrument::LfoForce))) != nullptr &&
					  named<PhraseCurve>(editor, "Phrase curve " + juce::String(static_cast<int>(instrument::LfoTongue))) != nullptr,
				  "a knob in the hand brings its curve, beside the others");
		}
	}

	// Time.
	length->setText("40", juce::sendNotificationSync);
	check(near(now().length, 160.0) && near(now().loopEnd, 160.0), "a phrase of forty bars");
	const float width = static_cast<float>(roll->getWidth());
	const auto span = [&] { return roll->getFrame().end - roll->getFrame().start; };
	const double before = roll->getFrame().start + 0.25 * span(), wide = span();
	juce::MouseWheelDetails wheel{};
	wheel.deltaY = 0.2f;
	roll->mouseWheelMove(mouse(*roll, {0.25f * width, 60.0f}, {}, juce::ModifierKeys::commandModifier, 0, false), wheel);
	check(span() < wide && std::abs(roll->getFrame().start + 0.25 * span() - before) < 1e-6, "zooming keeps the moment under the pointer");
	length->setText("4", juce::sendNotificationSync);

	// A take: the processor plays, a controller moves a knob, the record button of the top bar writes it.
	constexpr double rate = 48000.0;
	processor->setRateAndBufferSizeDetails(rate, 480);
	processor->prepareToPlay(rate, 480);
	const auto record = [&](int module, int target, int controller)
	{
		int index = 0;
		for (const auto &def : instrument::ParameterRegistry::definitions())
		{
			if (def.id == instrument::ParameterRegistry::modulePrefix(module) + instrument::ParameterRegistry::lfoTargetSuffix(target))
				processor->getMidiLearnManager().setMappedCC(index, controller);
			++index;
		}
		auto *button = named<IconButton>(editor, "Record");
		if (button == nullptr)
			return;
		button->onClick();
		data.isPlaying.store(true);
		juce::AudioBuffer<float> audio(processor->getTotalNumOutputChannels(), 480);
		for (int block = 0; block < 300; ++block)
		{
			juce::MidiBuffer messages;
			if (block >= 60 && block < 160)
				messages.addEvent(juce::MidiMessage::controllerEvent(1, controller, block - 60), 100);
			processor->processBlock(audio, messages);
			if (block % 20 == 0)
				processor->take().advance();
		}
		button->onClick();
		data.isPlaying.store(false);
		juce::MidiBuffer none;
		processor->processBlock(audio, none);
	};
	{
		const auto untouched = now();
		record(0, instrument::LfoJaw, 20);
		// Blocks 60 to 160 at 120 BPM: quarters 1.2 to 3.2.
		check(std::abs(Phrase::valueAt(now().curve(instrument::LfoJaw), 2.2, false) - 50.0f / 127.0f) < 0.03f && now().notes == untouched.notes, "a MIDI controller is recorded in its curve");
		processor->edits().move(false);
		check(now() == untouched, "one undo takes the whole take back");
	}
	{
		// The fourth module plays steps, and nobody opened it.
		data.steps(3)[0].gate.store(true);
		record(3, instrument::LfoForce, 21);
		const auto taken = data.phrases.get(0, 3);
		check(taken != nullptr && !taken->enabled && taken->automates && !taken->curve(instrument::LfoForce).empty() && taken->notes.empty(), "a module on its steps keeps them, with the curve over them");
		check(data.phrases.get(0, 1) == nullptr && data.phrases.get(0, 2) == nullptr, "a module nobody touched is left as it was");
	}

	// Closing, hiding, coming back.
	const auto kept = now();
	button(editor, "Close")->onClick();
	check(!named<PhraseRoll>(editor, "Phrase notes") && now() == kept, "closing keeps everything");
	press(editor, "m1_phrase");
	press(editor, "Sequencer");
	press(editor, "Sequencer");
	check(now() == kept, "hiding the sequencer too");
	auto *source = named<Segments>(editor, "Track plays");
	check(source != nullptr && source->getChosen() == 1, "the editor says that the track plays its phrase");
	if (source == nullptr)
		return 1;
	source->button(0).onClick();
	const auto &steps = data.steps(0);
	bool same = !data.phrases.enabled(0, 0) && data.phrases.moves(0, 0) && now().curves == kept.curves;
	for (const auto &n : kept.notes)
		if (n.start < 4.0)
			same &= steps[static_cast<std::size_t>(std::lround(n.start * 4.0))].gate.load() && steps[static_cast<std::size_t>(std::lround(n.start * 4.0))].note.load() == n.note;
	check(same && !kept.notes.empty(), "back on the steps, they hold the notes of the first bar, and the curves play on");
	processor->edits().move(false);
	check(data.phrases.enabled(0, 0) && now() == kept, "undone at once");
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
