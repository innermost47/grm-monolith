// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/midi/MidiRoutesTest.h"
#include <memory>
#include <vector>
#include "core/engine/Engine.h"
#include "core/engine/KeyboardVoices.h"
#include "core/midi/MidiMerge.h"
#include "core/midi/MidiRoutes.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	using namespace instrument;

	bool MidiRoutesTest::run()
	{
		bool ok = true;
		const auto check = [&](bool passed, const char *what)
		{
			std::printf("    [%s] %s\n", passed ? "ok" : "FAIL", what);
			ok &= passed;
		};
		constexpr unsigned ALPHA = 1, BETA = 2, GAMMA = 4, EVERY = MidiRoutes::EVERY_PLACE, OTHERS = EVERY & ~(ALPHA | BETA | GAMMA);
		std::array<std::atomic<float>, place::PLAYED> channels{};
		MidiRoutes::Channels chosen;
		for (std::size_t m = 0; m < chosen.size(); ++m)
			chosen[m] = &channels[m];
		const auto made = std::make_unique<MidiRoutes>(chosen);
		auto &routes = *made;

		const MidiDevice keys{"id-keys", "Keys"}, pads{"id-pads", "Pads"}, away{"id-away", "Away"};
		const int fromKeys = routes.sourceOf(keys), fromPads = routes.sourceOf(pads);
		check(fromKeys != fromPads && routes.sourceOf({"id-keys", "Keys, plugged again"}) == fromKeys, "each controller keeps its place");
		check(routes.heard(MidiRoutes::HOST, 1) == EVERY && routes.heard(fromKeys, 5) == EVERY && routes.changed() == 0, "at first, everything plays every module");

		// A keyboard for the sitar, a drum pad whose channel 1 plays Beta and channel 2 Gamma.
		routes.choose(0, {keys});
		routes.choose(1, {pads});
		routes.choose(2, {pads});
		for (int p = 3; p < place::PLAYED; ++p)
			routes.choose(p, {away});
		channels[1].store(1.0f);
		channels[2].store(2.0f);
		check(routes.changed() == EVERY && routes.changed() == 0, "a module that listens elsewhere is told once");
		check(routes.heard(fromKeys, 1) == ALPHA && routes.heard(fromPads, 1) == BETA && routes.heard(fromPads, 2) == GAMMA && routes.heard(fromPads, 3) == 0, "each hears its own controller, on its own channel");
		check(routes.heard(MidiRoutes::HOST, 1) == (EVERY & ~GAMMA) && routes.heard(MidiRoutes::HOST, 2) == (EVERY & ~BETA), "a DAW tells the modules apart by the channel alone");
		check(routes.heard(MidiRoutes::WINDOW, 1) == EVERY, "the keyboard on the screen plays them all");
		routes.sourceOf(away);
		check((routes.heard(fromKeys, 1) & OTHERS) == 0 && routes.heard(routes.sourceOf(away), 1) == OTHERS, "a controller that is plugged in later is found");

		check(routes.press(fromPads, 1, 40) == BETA && routes.lastKey().source == fromPads && routes.lastKey().channel == 1 && routes.lastKey().note == 40, "the last key is known");
		channels[1].store(7.0f);
		check(routes.lift(fromPads, 1, 40) == BETA, "a key lets go of what it played, whatever was chosen since");

		const auto again = std::make_unique<MidiRoutes>(chosen);
		again->fromXml(routes.toXml().get());
		check(again->devicesOf(0) == routes.devicesOf(0) && again->devicesOf(1)[0].name == "Pads" && again->heard(again->sourceOf(keys), 1) == ALPHA, "a session keeps them, by name too");
		again->fromXml(nullptr);
		check(again->devicesOf(0).isEmpty(), "an older session listens to everything");
		for (int i = 0; i < 2 * midiroute::MOST_DEVICES; ++i)
			again->sourceOf({"many-" + juce::String(i), "Many"});
		check(again->sourceOf({"one too many", "Many"}) == MidiRoutes::HOST && again->heard(MidiRoutes::HOST, 1) != 0, "however many there are, none is lost");

		MidiMerge<3> merge;
		merge.prepare(256);
		merge[1].addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 10);
		merge[2].addEvent(juce::MidiMessage::noteOn(1, 61, 1.0f), 4);
		merge[2].addEvent(juce::MidiMessage::noteOn(1, 62, 1.0f), 10);
		merge[0].addEvent(juce::MidiMessage::noteOn(1, 63, 1.0f), 30);
		std::vector<std::pair<int, int>> order;
		merge.forEach([&](int stream, const juce::MidiMessageMetadata &one) { order.emplace_back(stream, one.getMessage().getNoteNumber()); });
		check(order == std::vector<std::pair<int, int>>{{2, 61}, {1, 60}, {2, 62}, {0, 63}}, "several controllers are read in the order of time");

		// Wheels and pedal, one hand for each module.
		auto settings = ParameterRegistry::defaults();
		for (const std::string module : {"m1_", "m2_"})
		{
			settings.values.at(module + "geom") = GEOM_BAR;
			settings.values.at(module + "exciter") = ExciterStrike;
		}
		settings.values.at("coup_1_2") = 0.0f;
		const auto model = std::make_unique<Model>();
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
			return false;
		const auto voices = std::make_unique<KeyboardVoices>();
		const int slot = voices->attack(*model, 60, 0.9, DEFAULT_SAMPLE_RATE);
		voices->applyWheel(1.0, BETA);
		auto &voice = (*voices)[slot];
		for (int i = 0; i < static_cast<int>(0.5 * DEFAULT_SAMPLE_RATE); ++i)
			voice.tick(*model);
		check(voice.body(0).bend() == 0.0 && voice.body(1).bend() > 1.0, "a wheel bends the module it is given to, and no other");
		voices->releaseKey(*model, 60, {1.0, 0.0, 0.0, 0.0});
		check(voice.isSustainedByPedal() && voice.holdsModule(0) && !voice.holdsModule(1), "a pedal holds the keys of its own module");
		voice.liftPedal(BETA);
		const bool stays = voice.holdsModule(0);
		voice.liftPedal(ALPHA);
		check(stays && !voice.holdsModule(0), "until it comes up");
		return ok;
	}
}
