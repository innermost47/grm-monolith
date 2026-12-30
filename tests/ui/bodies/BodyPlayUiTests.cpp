// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "core/drums/Drums.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/projects/ViewMemory.h"
#include "models/bodies/BodyKind.hpp"
#include "models/drums/DrumId.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/midi/Voicing.hpp"
#include "support/stage/EditorHarness.hpp"
#include "widgets/bodies/BodyView.h"
#include "widgets/pads/PadGrid.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <map>
#include <set>

// In Focus, a hand plays a body on its drawing: which string it touches, and where, is what is heard.
namespace
{
	using namespace grmtest::editor;
	using namespace instrument;
	using On = ui::TouchLine::On;
	constexpr double RATE = 48000.0;
	constexpr int BLOCK = 480;
	constexpr int STEPS = 9; // of a hand drawn slowly across the strings of a piano

	struct Heard
	{
		std::map<int, float> notes; // each key that sounded, and how strong the module was
		std::array<float, chikari::COUNT> drones{};
		std::array<float, courses::HARP_COUNT> strings{};
		float lowest = 0.0f; // of the note, at the pitch of its key
	};

	struct Bench
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("body-play-test"));
		std::unique_ptr<GrmMonolithPluginEditor> editor;
		juce::AudioBuffer<float> sound;
		bool ok = true;

		Bench()
		{
			processor->prepareToPlay(RATE, BLOCK);
			sound.setSize(processor->getTotalNumOutputChannels(), BLOCK);
			editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
			openAside(*editor);
			for (const char *other : {"m2_geom", "m3_geom", "m4_geom"})
				knob(other, 0.0f);
			knob("m1_release", 1.0f);
			knob("m1_loss", 0.3f);
		}

		void knob(const juce::String &id, float value) { set(processor->getAPVTS(), id, value); }
		BodyView *body() const { return named<BodyView>(*editor, "m1_body"); }

		void run(int blocks, Heard &heard)
		{
			std::vector<float> all;
			for (int i = 0; i < blocks; ++i)
			{
				frames(*editor, 1);
				juce::MidiBuffer none;
				sound.clear();
				processor->processBlock(sound, none);
				const float peak = sound.getMagnitude(0, BLOCK);
				all.insert(all.end(), sound.getReadPointer(0), sound.getReadPointer(0) + BLOCK);
				for (int voice = 0; voice < VOICE_POOL_SIZE; ++voice)
					if (const int note = juce::roundToInt(processor->roomNote(0, voice)); note >= 0)
						heard.notes[note] = juce::jmax(heard.notes[note], peak);
				if (auto *drawing = body())
				{
					const auto &seen = drawing->pose().strings; // the strings move as they sound
					for (std::size_t s = 0; s < std::min(heard.strings.size(), seen.played.size()); ++s)
						heard.strings[s] = juce::jmax(heard.strings[s], seen.played[s].energy);
					for (std::size_t s = 0; s < std::min(heard.drones.size(), seen.drones.size()); ++s)
						heard.drones[s] = juce::jmax(heard.drones[s], seen.drones[s].energy);
				}
			}
			if (heard.notes.empty())
				return;
			const double turn = juce::MathConstants<double>::twoPi * Tuning::noteFrequency(heard.notes.begin()->first) / RATE;
			std::complex<double> sum;
			for (std::size_t i = 0; i < all.size(); ++i)
				sum += static_cast<double>(all[i]) * std::polar(1.0, -turn * static_cast<double>(i));
			heard.lowest = static_cast<float>(std::abs(sum));
		}

		// Once it is drawn as it is now set, what a gesture makes heard.
		template <typename Gesture>
		Heard after(const Gesture &gesture)
		{
			Heard nothing, heard;
			run(200, nothing); // what was played dies away
			editor->createComponentSnapshot(editor->getLocalBounds()); // it learns where its lines are
			gesture(*body());
			run(60, heard);
			return heard;
		}

		void check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		}
	};

	int loudest(const Heard &heard)
	{
		const auto most = std::max_element(heard.strings.begin(), heard.strings.end());
		return *most > 0.0f ? static_cast<int>(most - heard.strings.begin()) : -1;
	}

	std::string names(const Heard &heard)
	{
		std::string all;
		for (const auto &[note, level] : heard.notes)
			all += std::to_string(note) + " ";
		return all;
	}

	void click(BodyView &body, juce::Point<float> at) { dragMouse(body, at, at); }

	const ui::TouchLine *line(const std::vector<ui::TouchLine> &lines, On on, int string)
	{
		for (const auto &one : lines)
			if (one.on == on && one.string == string)
				return &one;
		return nullptr;
	}
}

int main(int argc, char **argv)
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Bench b;
	auto &view = b.processor->viewState();
	const auto instrument = [&b](StringSet set, BodyKind kind, Voicing voicing)
	{
		b.knob("m1_geom", GEOM_STRING);
		b.knob("m1_exciter", ExciterPluck);
		b.knob("m1_keytrack", 1.0f);
		b.knob("m1_string_set", static_cast<float>(set));
		b.knob("m1_material", static_cast<float>(courses::INSTRUMENTS[set].material));
		b.knob("m1_body_kind", static_cast<float>(kind));
		b.knob("m1_voicing", static_cast<float>(voicing));
	};
	instrument(ClassicalGuitar, BodyGuitar, Voicing::Poly);
	view.focusOf(0).topic.store(static_cast<int>(FocusTopic::Drum));
	showView(*b.processor, *b.editor, MainView::Focus);
	frames(*b.editor, 5);
	auto *toggle = named<IconButton>(*b.editor, "m1_played");
	if (toggle == nullptr || b.body() == nullptr)
		return missing(__LINE__);
	const auto turn = [&](bool on)
	{
		toggle->setToggleState(on, juce::sendNotificationSync);
		toggle->onClick();
		frames(*b.editor, 2);
	};

	// Off, as it comes: the drawing is pulled, not played.
	auto silent = b.after([](BodyView &body) { click(body, body.getLines().front().at(0.5f)); });
	b.check(!toggle->getToggleState() && silent.notes.empty() && b.body()->handleOf("pos").has_value(), "at first a click plays nothing, and the points are pulled");
	turn(true);
	b.after([](BodyView &) {});
	b.check(!b.body()->handleOf("pos").has_value(), "played, the points are out of the way");
	ViewState again;
	ViewMemory::fromXml(*ViewMemory::toXml(view), again);
	b.check(view.bodyPlayed.load() && again.bodyPlayed.load(), "the session keeps the choice");

	// Each string of a guitar, by itself.
	bool each = true;
	for (int s : {0, 1, 2, 3, 4, 5})
	{
		const auto heard = b.after([s](BodyView &body) { if (const auto lines = body.getLines(); const auto *one = line(lines, On::String, s)) click(body, one->at(0.3f)); });
		each &= heard.notes.size() == 1 && heard.notes.count(courses::GUITAR_KEYS[s]) == 1 && loudest(heard) == s;
		std::printf("    string %d: %s, loudest %d\n", s, names(heard).c_str(), loudest(heard));
	}
	b.check(each, "each string of a guitar sounds its own note where it is clicked");
	const auto strum = b.after([](BodyView &body)
	{
		const auto lines = body.getLines();
		const auto a = line(lines, On::String, 0)->at(0.3f), z = line(lines, On::String, courses::GUITAR_COUNT - 1)->at(0.3f);
		dragMouse(body, a + (a - z) * 0.1f, z + (z - a) * 0.1f);
	});
	std::printf("    strum: %s\n", names(strum).c_str());
	b.check(strum.notes.size() == static_cast<std::size_t>(courses::GUITAR_COUNT), "a hand drawn across them sounds the six");
	const auto along = b.after([](BodyView &body)
	{
		const auto lines = body.getLines();
		const auto *one = line(lines, On::String, 2);
		dragMouse(body, one->at(0.2f), one->at(0.6f));
	});
	b.check(along.notes.size() == 1, "a hand that goes along a string plays it once");

	// A lower scale lowers its open strings with it.
	b.knob("m1_pitch", -2.0f);
	const auto lowered = b.after([](BodyView &body) { const auto lines = body.getLines(); click(body, line(lines, On::String, 3)->at(0.3f)); });
	b.check(loudest(lowered) == 3, "tuned lower, a string is still the one that is touched");
	b.knob("m1_pitch", 0.0f);

	// A sitar whose low keys are kept for its other strings: each of its strings sounds all the same, those of its rhythm too.
	instrument(Sitar, BodySitar, Voicing::MonoLegato);
	b.knob("m1_chikari_enabled", 1.0f);
	b.knob("m1_tarab_enabled", 1.0f);
	each = true;
	for (int s = 0; s < courses::SITAR_COUNT; ++s)
	{
		const auto heard = b.after([s](BodyView &body) { if (const auto lines = body.getLines(); const auto *one = line(lines, On::String, s)) click(body, one->at(0.2f)); });
		each &= heard.notes.count(courses::SITAR_KEYS[s]) == 1 && loudest(heard) == s && *std::max_element(heard.drones.begin(), heard.drones.end()) < heard.strings[static_cast<std::size_t>(s)];
		std::printf("    sitar %d: %s, loudest %d\n", s, names(heard).c_str(), loudest(heard));
	}
	b.check(each, "each string of a sitar sounds, even those the keyboard leaves to the others");
	const auto drone = b.after([](BodyView &body) { if (const auto lines = body.getLines(); const auto *one = line(lines, On::Drone, chikari::SA)) click(body, one->at(0.2f)); });
	std::printf("    rhythm: %s, %.4f %.4f %.4f, lines %d\n", names(drone).c_str(), drone.drones[0], drone.drones[1], drone.drones[2], static_cast<int>(b.body()->getLines().size()));
	b.check(drone.notes.empty() && drone.drones[chikari::SA] > 0.0f && drone.drones[chikari::SA] > drone.drones[chikari::HIGH_SA], "and so does one of its rhythm");
	b.knob("m1_chikari_enabled", 0.0f);
	b.knob("m1_tarab_enabled", 0.0f);

	if (argc > 1)
	{
		const auto lines = b.body()->getLines();
		const auto over = line(lines, On::String, 1)->at(0.3f);
		b.body()->mouseMove(mouse(*b.body(), over, over, juce::ModifierKeys(), 0, false));
		preview(*b.editor, argv[1]);
	}

	// The strings of a piano on a guitar: one a key, however close they lie.
	instrument(PianoStrings, BodyGuitar, Voicing::Poly);
	b.knob("m1_shape", 1.0f);
	each = true;
	for (const int s : {0, 20, 39, 60})
	{
		const auto heard = b.after([s](BodyView &body) { if (const auto lines = body.getLines(); const auto *one = line(lines, On::String, s)) click(body, one->at(0.3f)); });
		each &= heard.notes.size() == 1 && std::abs(heard.notes.begin()->first - (21 + s)) <= 1;
		std::printf("    piano %d: %s\n", s, names(heard).c_str());
	}
	b.check(each, "each string of a piano sounds where it is clicked");
	const auto strung = b.body()->getLines();
	const auto low = line(strung, On::String, 5)->at(0.3f), high = line(strung, On::String, 40)->at(0.3f);
	std::set<int> swept;
	for (int step = 0; step <= STEPS; ++step) // a hand that takes its time: they are too many to be struck at once
	{
		const auto heard = b.after([&](BodyView &body)
		{
			const auto at = low + (high - low) * (static_cast<float>(step) / STEPS);
			const auto event = mouse(body, at, low, juce::ModifierKeys::leftButtonModifier, 1, step > 0);
			step == 0 ? body.mouseDown(event) : body.mouseDrag(event);
			if (step == STEPS)
				body.mouseUp(event);
		});
		for (const auto &[key, strength] : heard.notes)
			swept.insert(key);
	}
	std::printf("    a hand across them: %d notes\n", static_cast<int>(swept.size()));
	b.check(swept.size() == 36 && *swept.begin() == 26 && *swept.rbegin() == 61, "and a hand drawn across them sweeps them all");
	b.knob("m1_shape", 0.0f);

	// A drum: the stroke that lands there.
	b.knob("m1_string_set", 0.0f);
	b.knob("m1_geom", GEOM_MEMBRANE);
	b.knob("m1_exciter", ExciterStrike);
	b.knob("m1_keytrack", 0.0f);
	b.knob("m1_drum", static_cast<float>(DrumDarbouka));
	const auto head = [&](float share) { return b.after([share](BodyView &body) { click(body, body.getLines().front().at(share)); }); };
	const auto middle = head(0.05f), rim = head(0.95f);
	std::printf("    drum: %s/ %s\n", names(middle).c_str(), names(rim).c_str());
	b.check(middle.notes.size() == 1 && rim.notes.size() == 1 && middle.notes.begin()->first != rim.notes.begin()->first, "the middle and the rim of a drum have their own strokes");
	if (const auto *pads = named<PadGrid>(*b.editor, "Pads"))
	{
		const auto &kit = pads->getKit();
		bool exact = true;
		for (float place : {0.1f, 0.3f, 0.5f, 0.7f, 0.9f})
		{
			const int pad = kit.padAt(place);
			const double point = PARAM_POSITION_MIN + kit.zoneAt(pad, place) * (PARAM_POSITION_MAX - PARAM_POSITION_MIN);
			exact &= std::abs(Drums::landing(kit.stroke(pad), point) - place) < 0.02;
		}
		b.check(exact, "and the hand lands where the head is touched");
	}
	else
		b.check(false, "a drum has its pads");

	// A bar: struck on a still point of its first mode, then in the middle.
	b.knob("m1_geom", GEOM_BAR);
	b.knob("m1_drum", 0.0f);
	b.knob("m1_keytrack", 1.0f);
	const auto bar = head(0.5f), still = head(0.224f);
	std::printf("    bar: middle %.4f, still point %.4f of its lowest mode\n", bar.lowest, still.lowest);
	b.check(!bar.notes.empty() && !still.notes.empty() && bar.notes.begin()->first == still.notes.begin()->first && still.lowest < 0.2f * bar.lowest, "a bar struck on a still point of its lowest mode hardly wakes it");

	turn(false);
	silent = b.after([](BodyView &body) { click(body, body.getLines().front().at(0.5f)); });
	b.check(silent.notes.empty() && b.body()->handleOf("pos").has_value(), "turned off, the points are back");
	std::printf("%s\n", b.ok ? "PASSED" : "FAILED");
	return b.ok ? 0 : 1;
}
