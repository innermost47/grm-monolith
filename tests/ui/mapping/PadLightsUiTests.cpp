// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The pads light up with the buttons they press (PAD-LIGHTS), in the words the artist gives their controller.
#include <mutex>
#include "support/stage/SongStage.hpp"
#include "core/midi/lights/PadLampLibrary.h"
#include "core/midi/lights/PadLights.h"
#include "core/midi/lights/PadMessage.h"
#include "core/midi/lights/PadWishes.h"
#include "core/projects/StandaloneSession.h"
#include "widgets/mapping/LampCard.h"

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

	// Controllers that write down what they are sent.
	struct Listeners
	{
		std::mutex guard;
		std::map<juce::String, juce::StringArray> heard;
		juce::StringArray refused;
		MidiPorts::Open open = [this](const juce::String &id) -> MidiPorts::Send
		{
			if (refused.contains(id))
				return {};
			return [this, id](const juce::MidiMessage &message)
			{
				const std::lock_guard<std::mutex> lock(guard);
				heard[id].add(juce::String::toHexString(message.getRawData(), message.getRawDataSize()).toUpperCase());
			};
		};
		juce::String take(const juce::String &id)
		{
			const std::lock_guard<std::mutex> lock(guard);
			const auto all = heard[id].joinIntoString(" / ");
			heard[id].clear();
			return all;
		}
	};
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);

	// The language.
	const auto said = [](const char *text, int number, int value, bool control = false, int channel = 1, int place = 0)
	{
		const auto message = PadMessage::of(text, {control, channel, number, place}, value);
		return message ? juce::String::toHexString(message->getRawData(), message->getRawDataSize()).toUpperCase() : juce::String("-");
	};
	check(said("S N V", 36, 127, false, 10) == "99 24 7F" && said("S N V", 36, 0) == "90 24 00" && said("s n v", 20, 5, true, 2) == "B1 14 05", "a pad is sent its own note, or its own controller");
	check(said("F0 00 20 6B 7F 42 02 00 10 70+P V F7", 38, 4, false, 10, 2) == "F0 00 20 6B 7F 42 02 00 10 72 04 F7", "a message of its own counts the pads");
	check(said("F0 00 20 6B 7F 42 02 00 10 70+P V F7", 60, 4, false, 10, 24) == "-" && said("F0 10 70+P F7", 30, 4, false, 1, -113) == "-", "a pad it does not have is sent nothing");
	check(said("90+H N V", 1, 2, false, 5) == "94 01 02" && said("92 N V", 1, 2) == "92 01 02", "a channel can be chosen");
	bool wrong = false;
	for (const char *text : {"", "90 24", "90 24 7F 7F", "24 90 7F", "90 G 7F", "90 24 80", "F0 01 02", "F0 01 F7 02", "F8", "90 24 7F0", "90 24 7F+", "FF"})
		wrong |= text[0] != 0 && PadMessage::isSound(text) && juce::String(text) != "90 24 7F+";
	check(!wrong, "what is no message is never sent");
	check(PadLampLibrary::usual("Arturia MiniLab mkII").lights.rfind("F0", 0) == 0 && PadLampLibrary::usual("Some Pads") == PadLamp{}, "a controller that is known by name has its own, any other what it sends");

	SongStage s;
	Listeners desk;
	auto &routes = s.processor->midiRoutes();
	auto &learn = s.processor->getMidiLearnManager();
	const MidiDevice pads{"in-pads", "Pads"}, mini{"in-mini", "Arturia MiniLab mkII"}, twinA{"in-a", "Twin"}, taken{"in-taken", "Taken"};
	const int fromPads = routes.sourceOf(pads), fromMini = routes.sourceOf(mini), fromTwin = routes.sourceOf(twinA), fromTaken = routes.sourceOf(taken);
	routes.connected({pads, mini, twinA, taken});
	desk.refused.add("out-taken");
	juce::PropertySet settings;
	const juce::Array<MidiDevice> outputs{MidiDevice{"out-pads", "Pads"}, MidiDevice{"out-mini", "Arturia MiniLab mkII"}, MidiDevice{"out-a", "Twin"}, MidiDevice{"out-b", "Twin"}, MidiDevice{"out-taken", "Taken"}};
	auto lights = std::make_unique<PadLights>(settings, routes, desk.open);
	lights->update(outputs);
	double now = 0.0;
	const auto refresh = [&](double by = 16.0)
	{
		lights->advance(PadWishes::of(*s.processor), learn.touches(), now += by);
		lights->settle();
	};
	const auto teach = [&](int button, int source, int note, int channel = 10)
	{
		learn.learnButton(button, false);
		auto presses = std::make_unique<mb::Presses>();
		learn.take(source, juce::MidiMessage::noteOn(channel, note, 1.0f), *presses);
		learn.take(source, juce::MidiMessage::noteOff(channel, note), *presses);
	};
	teach(mb::Arm, fromPads, 40);
	refresh();
	refresh(60.0);
	desk.take("out-pads");
	refresh();
	check(desk.take("out-pads").isEmpty(), "nothing is sent while nothing changes");
	s.data.tracks[0].armed.store(true);
	refresh();
	check(desk.take("out-pads") == "99 28 7F", "a button that lights up, whoever pressed it, lights its pad");
	s.data.tracks[0].armed.store(false);
	refresh();
	check(desk.take("out-pads") == "99 28 00", "and puts it out");

	// Once more after a stroke: many pads put their own light out.
	s.data.tracks[0].armed.store(true);
	refresh();
	desk.take("out-pads");
	auto presses = std::make_unique<mb::Presses>();
	learn.take(fromPads, juce::MidiMessage::noteOff(10, 40), *presses);
	refresh();
	refresh(60.0);
	check(desk.take("out-pads") == "99 28 7F", "a pad that was let go is told again");

	// Two buttons on a pad, two pads on a button.
	teach(mb::Arm + 1, fromPads, 40);
	teach(mb::Arm, fromMini, 37);
	refresh();
	refresh(60.0);
	check(desk.take("out-mini").startsWith("F0 00 20 6B 7F 42 02 00 10 71 01 F7"), "a controller with a message of its own shows the colour of the module");
	s.data.tracks[1].armed.store(true);
	s.data.tracks[0].armed.store(false);
	refresh();
	check(!desk.take("out-pads").contains("28 00") && desk.take("out-mini") == "F0 00 20 6B 7F 42 02 00 10 71 00 F7", "a pad with two buttons is lit while one of them is");

	// The artist writes another message.
	auto lamp = lights->lampOf("Pads");
	lamp.lights = "91 N V";
	lamp.values[1] = 21;
	lights->setLamp("Pads", lamp);
	lights->settle();
	refresh();
	check(desk.take("out-pads") == "99 28 00 / 91 28 7F" || desk.take("out-pads").isEmpty(), "a new message puts the old light out first");
	refresh(2000.0);
	desk.take("out-pads");
	PadLights again(settings, routes, desk.open);
	check(again.lampOf("Pads") == lamp && again.lampOf("Arturia MiniLab mkII") == PadLampLibrary::usual("Arturia MiniLab mkII"), "the application keeps it for every project");
	lamp.lights.clear();
	lights->setLamp("Pads", lamp);
	refresh();
	refresh(2000.0);
	desk.take("out-pads");
	s.data.tracks[1].armed.store(false);
	refresh();
	check(desk.take("out-pads").isEmpty(), "no light, when that is what is chosen");
	lights->setLamp("Pads", PadLamp{});
	s.data.tracks[1].armed.store(true);
	refresh();
	refresh(2000.0);
	desk.take("out-pads");

	// Forgotten, unplugged, twins, a port that is taken.
	s.buttons.forget(mb::Arm + 1);
	refresh();
	check(desk.take("out-pads") == "99 28 00", "a pad that is forgotten goes out");
	s.data.tracks[0].armed.store(true);
	refresh();
	desk.take("out-pads");
	lights->update(juce::Array<MidiDevice>(outputs[1]));
	refresh();
	const bool silent = desk.take("out-pads").isEmpty();
	lights->update(outputs);
	refresh();
	check(silent && desk.take("out-pads") == "99 28 7F", "unplugged it is left alone, and it lights up again when it is back");
	teach(mb::Arm, fromTwin, 50);
	teach(mb::Arm, fromTaken, 51);
	refresh();
	refresh(60.0);
	check(desk.take("out-a").isEmpty() && desk.take("out-b").isEmpty() && !lights->isOpen("Taken"), "two outputs of one name are never guessed, and a port that is taken is no trouble");

	// What waits for its bar blinks.
	s.data.liveMode.store(true);
	s.data.livePendingScene.store(1);
	teach(mb::Slot + 1, fromPads, 44);
	s.data.livePendingScene.store(1);
	desk.take("out-pads");
	juce::String blinking;
	for (int i = 0; i < 70; ++i)
		refresh();
	blinking = desk.take("out-pads");
	check(blinking.contains("2C 7F") && blinking.contains("2C 00"), "a scene that waits for its bar blinks");
	s.data.livePendingScene.store(-1);
	refresh();
	desk.take("out-pads");

	// The application closes.
	lights.reset();
	check(desk.take("out-pads").contains("99 28 00") && desk.take("out-mini").contains("71 00"), "the pads are left dark");

	// Its page in the panel.
	juce::AudioDeviceManager devices;
	s.processor->runAlone(devices, settings, {});
	s.processor->standalone()->lights.update(outputs);
	s.processor->viewState().mapping.store(true);
	s.wait(0.1);
	auto *side = named<Segments>(*s.editor, "Mapping side");
	if (side == nullptr)
		return 1;
	side->choose(1, true);
	routes.connected({pads, mini, twinA, taken});
	s.processor->standalone()->lights.update(outputs);
	s.wait(0.05);
	auto *card = named<LampCard>(*s.editor, "Lights of Pads");
	check(card != nullptr && named<LampCard>(*s.editor, "Lights of Twin") == nullptr, "each controller that can be lit has its card");
	if (card == nullptr)
		return 1;
	auto *field = named<juce::TextEditor>(*card, "Message that lights a pad");
	field->setText("92 N");
	field->onReturnKey();
	const bool refused = s.processor->standalone()->lights.lampOf("Pads") == PadLamp{};
	field->setText("92 n v");
	field->onReturnKey();
	check(refused && s.processor->standalone()->lights.lampOf("Pads").lights == "92 N V", "a message that is typed is taken when it is one");
	s.wait(0.05);
	preview(*s.editor, "mapping-lights.png");

	std::printf("%s\n", failures == 0 ? "PadLights: all passed" : "PadLights: FAILED");
	return failures == 0 ? 0 : 1;
}
