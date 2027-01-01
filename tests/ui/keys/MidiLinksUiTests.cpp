// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// Several controls for one knob or one button, several of these for one control, on two devices or in a DAW that names none (MIDI-MULTI).
#include "support/stage/SongStage.hpp"
#include "support/measure/AllocationTracker.h"
#include "core/modules/ParameterRegistry.h"
#include "core/projects/ProjectStarts.h"
#include "core/projects/StandaloneSession.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;
namespace mb = instrument::midibutton;

namespace
{
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	int indexOf(const char *id)
	{
		const auto &defs = ParameterRegistry::definitions();
		return static_cast<int>(std::find_if(defs.begin(), defs.end(), [id](const auto &def) { return def.id == id; }) - defs.begin());
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	SongStage s;
	auto &learn = s.processor->getMidiLearnManager();
	auto &routes = s.processor->midiRoutes();
	auto &edits = s.processor->edits();
	const MidiDevice desk{"id-desk", "Desk"}, pads{"id-pads", "Pads"};
	const int fromDesk = routes.sourceOf(desk), fromPads = routes.sourceOf(pads);
	routes.connected({desk, pads});
	const int knob = indexOf("m1_pos"), pan = indexOf("m1_pan"), other = indexOf("m2_pos");
	const auto at = [&](int index) { return s.processor->getAPVTS().getParameter(ParameterRegistry::definitions()[static_cast<std::size_t>(index)].id)->getValue(); };
	const auto is = [&](int index, int value) { return std::abs(at(index) - static_cast<float>(value) / 127.0f) < 0.01f; };
	const auto turn = [&](int source, int cc, int value, int channel = 1) { learn.processMidiMessage(juce::MidiMessage::controllerEvent(channel, cc, value), source); };
	const auto teach = [&](int index, int source, int cc, int channel = 1) { learn.startLearn(index); turn(source, cc, 64, channel); };
	constexpr int FADER = 21, WHEEL = 22;

	// Two controls of one device, then the same CC of another.
	teach(knob, fromDesk, FADER);
	teach(knob, fromDesk, WHEEL);
	teach(knob, fromPads, FADER);
	check(learn.mappingCount(knob) == 3, "each control that is learned joins the others");
	turn(fromDesk, FADER, 10);
	const bool first = is(knob, 10);
	turn(fromDesk, WHEEL, 90);
	const bool second = is(knob, 90);
	turn(fromPads, FADER, 40);
	check(first && second && is(knob, 40), "the last one that moves has the knob");
	teach(knob, fromDesk, FADER);
	check(learn.mappingCount(knob) == 3, "the same control twice is one link");
	s.wait(0.05);
	const auto names = learn.label(learn.mappingsOf(knob)[0], true) + learn.label(learn.mappingsOf(knob)[2], true);
	check(names.contains("Desk") && names.contains("Pads"), "each link says its device");

	// One control for several knobs, and one that is forgotten alone.
	teach(pan, fromDesk, FADER);
	turn(fromDesk, FADER, 100);
	check(is(knob, 100) && is(pan, 100), "one control moves two knobs");
	turn(fromPads, FADER, 30);
	check(is(knob, 30) && is(pan, 100), "the same number on the other device does not");
	edits.captureMappings();
	learn.clearMapping(knob, learn.mappingsOf(knob)[0]);
	edits.captureMappings();
	turn(fromDesk, FADER, 5);
	check(learn.mappingCount(knob) == 2 && is(knob, 30) && is(pan, 5), "one link goes alone");
	check(edits.move(false) && learn.mappingCount(knob) == 3 && edits.move(true) && learn.mappingCount(knob) == 2, "undo brings it back, redo takes it away");

	// A DAW names no device: the channel alone tells them apart.
	teach(other, MidiRoutes::HOST, FADER, 3);
	turn(MidiRoutes::HOST, FADER, 77, 3);
	const bool heard = is(other, 77);
	turn(MidiRoutes::HOST, FADER, 20, 4);
	check(heard && is(other, 77), "in a DAW, the channel tells two of them apart");

	// Unplugged, then back.
	routes.connected({pads});
	turn(fromPads, FADER, 64);
	check(learn.mappingCount(knob) == 2 && is(knob, 64) && learn.label(learn.mappingsOf(pan)[0], true).contains("Desk"), "a device that is unplugged keeps its links and its name");
	routes.connected({desk, pads});
	turn(fromDesk, FADER, 12);
	check(is(pan, 12), "and plays again when it is back");

	// Two pads on Play, as a trigger.
	s.trigger(mb::Play, true);
	const auto stroke = [&](int source, int note, bool down)
	{
		mb::Presses told;
		learn.take(source, down ? juce::MidiMessage::noteOn(1, note, 0.8f) : juce::MidiMessage::noteOff(1, note), told);
		return told.count == 0 ? 0 : told.events[0].down ? 1 : -1;
	};
	constexpr int ONE = 36, TWO = 37;
	for (const int source : {fromDesk, fromPads})
	{
		learn.learnButton(mb::Play, true);
		stroke(source, ONE, true);
		stroke(source, ONE, false);
	}
	learn.learnButton(mb::Play, true);
	stroke(fromPads, TWO, true);
	stroke(fromPads, TWO, false);
	check(s.buttons.controlsOf(mb::Play).size() == 3, "a button has three pads, on two devices");
	const bool pressed = stroke(fromDesk, ONE, true) == 1;
	stroke(fromPads, TWO, true);
	const bool stays = stroke(fromDesk, ONE, false) == 0;
	check(pressed && stays && stroke(fromPads, TWO, false) == -1, "held by two pads, it is let go with the last one");
	s.buttons.forget(mb::Play, s.buttons.controlsOf(mb::Play)[0]);
	check(s.buttons.controlsOf(mb::Play).size() == 2 && stroke(fromDesk, ONE, true) == 0 && stroke(fromPads, ONE, true) == 1, "one pad goes alone");
	stroke(fromPads, ONE, false);

	// Written and read again.
	const auto xml = learn.toXml();
	const auto knobs = learn.mappings();
	const auto buttons = s.buttons.controlsOf(mb::Play);
	learn.clearAll();
	const bool empty = learn.linkedCount() == 0 && s.buttons.count() == 0;
	learn.fromXml(*xml);
	check(empty && learn.mappings() == knobs && s.buttons.controlsOf(mb::Play) == buttons && s.buttons.triggers(mb::Play), "a session keeps them all");

	// A session of before: a CC without channel or device listens to everything.
	juce::XmlElement old("MIDI_LEARN");
	auto *map = old.createNewChildElement("MAP");
	map->setAttribute("id", "m1_pos");
	map->setAttribute("cc", FADER);
	learn.fromXml(old);
	turn(fromPads, FADER, 33, 9);
	const bool any = is(knob, 33);
	turn(fromDesk, FADER, 99, 2);
	check(any && is(knob, 99) && learn.getMappedCC(knob) == FADER, "an older session hears its controller wherever it is");
	teach(knob, fromDesk, FADER);
	check(learn.mappingCount(knob) == 1, "and learning it again does not double it");
	check(std::abs(at(knob) - 64.0f / 127.0f) < 0.01f, "the move that teaches is also the first one it follows");

	// Full.
	learn.clearAll();
	int kept = 0;
	for (int c = 1; c <= 16; ++c)
		for (int cc = 1; cc < 30; ++cc)
			teach(knob, fromDesk, cc, c);
	kept = learn.mappingCount(knob);
	turn(fromDesk, 1, 11, 1);
	const bool oldest = is(knob, 11);
	teach(pan, fromDesk, 100);
	check(kept == MidiLinks::ROOM && oldest && learn.mappingCount(pan) == 0, "when there is no room left, those that are there stay");

	// Nothing is allocated where sound is made.
	AllocationTracker::begin();
	mb::Presses told;
	const auto message = juce::MidiMessage::controllerEvent(1, 1, 50);
	learn.take(fromDesk, message, told);
	learn.startLearn(pan);
	learn.take(fromDesk, juce::MidiMessage::noteOn(1, 50, 0.5f), told);
	check(AllocationTracker::end() == 0, "learning and following allocate nothing");

	// A new project has nothing of the one before; its controls neither.
	learn.clearAll();
	teach(knob, fromDesk, FADER);
	s.learn(mb::Arm, 41);
	juce::PropertySet settings;
	juce::AudioDeviceManager devices;
	s.processor->runAlone(devices, settings, {});
	s.processor->standalone()->project.start(ProjectStarts::all().front());
	flushChanges();
	s.wait(0.05);
	check(learn.linkedCount() == 0 && s.buttons.count() == 0, "a new project has no control of the project before");
	const float still = at(knob);
	turn(fromDesk, FADER, still > 0.5f ? 0 : 127);
	check(at(knob) == still, "and its knobs do not follow them");

	std::printf("%s\n", failures == 0 ? "MidiLinks: all passed" : "MidiLinks: FAILED");
	return failures == 0 ? 0 : 1;
}
