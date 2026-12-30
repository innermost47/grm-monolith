// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/feel/AttackField.h"
#include "core/mix/AudioInput.h"
#include "models/bodies/AnsweringBodies.hpp"
#include "models/engine/SpotSignals.hpp"
#include "support/stage/EditorHarness.hpp"
#include "support/stage/HostClock.hpp"
#include "widgets/mix/Fader.h"
#include "widgets/feel/InputSourceLine.h"
#include "widgets/mix/MixerDock.h"
#include "widgets/room/RoomPlan.h"
#include "widgets/bodies/SympathyGraph.h"
#include "widgets/knobs/ParamButton.h"
#include <cmath>
#include <chrono>
#include <cstdio>
#include <memory>

using namespace grmtest::editor;
using namespace instrument;

namespace
{
	bool meterLoad()
	{
		using Clock = std::chrono::steady_clock;
		grmtest::HostClock host;
		host.position.setBpm(120);
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-meter"));
		processor->setPlayHead(&host);
		auto layout = processor->getBusesLayout();
		for (auto &bus : layout.inputBuses)
			bus = juce::AudioChannelSet::stereo();
		if (!processor->setBusesLayout(layout))
			return false;
		auto &state = processor->getAPVTS();
		set(state, ROOM_ON_ID, 1.f);
		for (int c = 0; c < input::COUNT; ++c)
			set(state, ParameterRegistry::modulePrefix(place::FIRST_INPUT + c) + input::SOURCE, static_cast<float>(input::source(2 * c, true)));
		everybodyFollows(*processor, true);
		constexpr int block = 256, blocks = 256;
		processor->setRateAndBufferSizeDetails(48000.0, block);
		processor->prepareToPlay(48000.0, block);
		juce::AudioBuffer<float> buffer(2 * input::COUNT, block);
		juce::MidiBuffer midi;
		GrmMonolithPluginEditor editor(*processor);
		openAside(editor);
		showView(*processor, editor, MainView::Room);
		auto *plan = named<RoomPlan>(editor, "Room plan");
		if (!plan)
			return false;
		bool active = plan->inputLevel(0) == 0.0f;
		auto &ear = processor->getSequencerData().feel;
		double beat = 0.0;
		const auto process = [&]
		{
			host.position.setPpqPosition(beat);
			processor->processBlock(buffer, midi);
			if (host.position.getIsPlaying())
				beat += block * 2.0 / 48000.0;
		};
		for (bool visible : {false, true})
		{
			host.position.setIsPlaying(false);
			processor->showMeters(visible);
			std::array<double, blocks> times{};
			// The players pause as the transport starts, then come in: a sound already held at Play is no new stroke.
			for (int b = -80; b < blocks; ++b)
			{
				for (int c = 0; c < buffer.getNumChannels(); ++c)
					for (int i = 0; i < block; ++i)
						buffer.setSample(c, i, (b >= -40 && b < -20 ? 0.0f : 0.1f) * std::sin((i + b * block) * (0.03f + c * 0.011f)));
				if (b == -40)
				{
					frames(editor);
					for (int c = 0; c < input::COUNT; ++c)
						active &= plan->inputLevel(c) > 0.0f;
					active &= !ear.present() && ear.energy() == 0.0f && ear.lift(0) == 0.0;
					host.position.setIsPlaying(true);
				}
				const auto start = Clock::now();
				process();
				if (b >= 0)
					times[b] = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
			}
			std::sort(times.begin(), times.end());
			active &= ear.energy() > 0.0f && ear.lift(0) != 0.0;
			std::printf("  Four stereo inputs, 48 kHz, 256 frames, mixer %s: median %.1f us\n", visible ? "visible" : "hidden", times[blocks / 2]);
			for (int p = place::FIRST_INPUT; p < place::COUNT; ++p)
				active &= processor->getModulePeakL(p) > 0.f && processor->getModulePeakR(p) > 0.f;
			frames(editor);
			for (int c = 0; c < input::COUNT; ++c)
				active &= plan->inputLevel(c) > 0.0f;
		}
		const float lit = plan->inputLevel(0);
		for (int b = 0; b < blocks; ++b)
		{
			buffer.clear();
			process();
		}
		frames(editor, 30);
		processor->releaseResources();
		return active && plan->inputLevel(0) < lit && ear.energy() == 0.0f;
	}

	bool protectsSends(int rate)
	{
		AudioInput strip;
		strip.prepare(rate);
		SeatPlan plan;
		plan.source = 1;
		plan.ties[0] = plan.ties[1] = 1.0;
		strip.configure(plan);
		float sample = 0.3f;
		OutputBuses bus;
		bus.inputs[0] = &sample;
		SpotSignals direct;
		AnsweringBodies bodies;
		double heard = 0.0;
		const auto step = [&](double response, double gate)
		{
			bodies.turn();
			bodies.response[0] = response;
			heard = strip.read(plan, place::FIRST_INPUT, 0, bus, 1.0, gate, 0.01, direct, bodies).left;
			return bodies.push[0];
		};
		for (int i = 0; i < rate / 10; ++i)
			step(0.01, 0.0);
		double previous = bodies.push[0];
		if (previous <= 0.0 || heard != 0.0)
			return false;
		// A return grows on the muted strip. A second body on that strip stays quiet enough.
		for (int i = 0; i < rate / 5; ++i)
		{
			const double push = step(0.03 * std::pow(1.15, i / (rate / 100)), 0.0);
			if (std::abs(push - previous) > 0.00005)
				return false;
			previous = push;
		}
		if (previous != 0.0 || bodies.push[1] <= 0.0)
			return false;
		for (int i = 0; i < rate; ++i)
			if (step(0.0, 1.0) != 0.0 || direct.left[place::FIRST_INPUT] <= 0.0 || heard != sample)
				return false;
		sample = 0.0f;
		for (int i = 0; i < rate; ++i)
			step(0.0, 1.0);
		sample = 0.3f;
		if (step(0.0, 1.0) <= 0.0)
			return false;
		for (int i = 0; i < rate / 10; ++i)
			step(0.4, 1.0);
		if (bodies.push[0] != 0.0 || bodies.push[1] <= 0.0)
			return false;
		// Send the first body's response back to the input after ten milliseconds, with loop gain above unity.
		strip.reset();
		strip.configure(plan);
		std::vector<double> delay(static_cast<std::size_t>(rate / 100), 0.0);
		double peak = 0.0;
		for (int i = 0; i < rate; ++i)
		{
			auto &returned = delay[static_cast<std::size_t>(i) % delay.size()];
			sample = static_cast<float>(i < rate / 100 ? 0.03 * std::sin(i * 0.1) : returned);
			returned = 130.0 * step(returned, 0.0);
			peak = std::max(peak, std::abs(returned));
		}
		return peak > 0.04 && peak < 1.0 && std::all_of(delay.begin(), delay.end(), [](double v) { return v == 0.0; });
	}

	// Input buffers share their first channels with the main output.
	std::array<float, 6> listen(int first, int second, bool mute, bool couple, float compression, bool room = false, int pair = 0,
		std::vector<float> *capture = nullptr, bool feel = false)
	{
		grmtest::HostClock host;
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-input"));
		if (capture)
		{
			processor->setPlayHead(&host);
			host.position.setBpm(120.0);
			host.position.setIsPlaying(true);
			auto &data = processor->getSequencerData();
			for (auto &track : data.tracks)
				track.requested = track.running = false;
			grmtest::editor::everybodyFollows(*processor, feel);
		}
		auto layout = processor->getBusesLayout();
		for (auto &bus : layout.inputBuses)
			bus = juce::AudioChannelSet::stereo();
		if (!processor->setBusesLayout(layout))
			return {-1, -1, -1};
		auto &state = processor->getAPVTS();
		set(state, ROOM_ON_ID, room ? 1.f : 0.f);
		const int p = place::FIRST_INPUT + pair * 2;
		const juce::String a(ParameterRegistry::modulePrefix(p)), bPrefix(ParameterRegistry::modulePrefix(p + 1));
		set(state, a + "source", static_cast<float>(first));
		set(state, bPrefix + "source", static_cast<float>(second));
		set(state, a + "pan", -1.f);
		set(state, bPrefix + "pan", 1.f);
		set(state, a + "mute", mute ? 1.f : 0.f);
		set(state, a + "compression", compression);
		set(state, a + "gain", 12.f);
		if (capture && feel)
		{
			set(state, a + instrument::feel::SENSITIVITY, -30.0f);
			set(state, a + instrument::feel::THRESHOLD, -20.0f);
			set(state, bPrefix + instrument::feel::CURVE, 2.0f);
		}
		set(state, "coup_1_7", couple ? 1.f : 0.f);
		constexpr int block = 256;
		processor->setRateAndBufferSizeDetails(48000.0, block);
		processor->prepareToPlay(48000.0, block);
		processor->showMeters(true);
		juce::AudioBuffer<float> buffer(2 * input::COUNT, block);
		InputSourceLine line(processor->inputLevels(), input::source(4 * pair + 2, true), "Stereo", false, juce::Colours::white);
		juce::MidiBuffer midi;
		std::array<float, 6> peaks{};
		for (int b = 0; b < 80; ++b)
		{
			buffer.clear();
			for (int i = 0; i < block; ++i)
			{
				const float signal = static_cast<float>(std::sin((i + b * block) * 0.0576));
				buffer.setSample(4 * pair, i, 0.6f * signal);
				buffer.setSample(4 * pair + 3, i, 0.2f * signal);
			}
			if (capture)
				host.position.setPpqPosition(b * block * 2.0 / 48000.0);
			processor->processBlock(buffer, midi);
			if (capture)
				for (int c = 0; c < 2; ++c)
					capture->insert(capture->end(), buffer.getReadPointer(c), buffer.getReadPointer(c) + block);
			if (b >= 50)
			{
				for (int c = 0; c < 2; ++c)
					peaks[c] = juce::jmax(peaks[c], buffer.getMagnitude(c, 0, block));
				peaks[2] = juce::jmax(peaks[2], processor->getModulePeakL(0), processor->getModulePeakR(0));
				peaks[3] = juce::jmax(peaks[3], processor->getModulePeakR(p));
				peaks[4] = juce::jmax(peaks[4], processor->getModulePeakR(p + 1));
				peaks[5] = processor->inputLevels()->peaks[4 * pair + 3].load();
			}
		}
		if (capture && (processor->getSequencerData().feel.energy() > 0.0f) != feel)
			capture->clear();
		processor->releaseResources();
		return peaks;
	}
}

// The mixer: tall strips with a fader along its decibels, folded when the three panels are open; mute and solo.
int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
	const auto folder = juce::File::createTempFile("grm-mixer");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	auto &view = processor->viewState();
	GrmMonolithPluginEditor editor(*processor);
	openAside(editor);
	bool passed = true;
	const auto check = [&passed](bool ok, const char *what) {
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	const auto dock = [&](bool steps, bool keys) {
		view.sequencer.store(steps);
		view.keyboard.store(keys);
		view.mixer.store(true);
		showView(*processor, editor, MainView::Overview);
		showView(*processor, editor, MainView::Focus);
		return named<MixerDock>(editor, "Mixer dock");
	};
	const auto value = [&state](const char *id) { return state.getRawParameterValue(id)->load(); };

	for (const auto &[steps, keys, tall] : {std::tuple{false, false, true}, {true, false, true}, {true, true, false}})
	{
		auto *mixer = dock(steps, keys);
		bool tidy = mixer != nullptr;
		for (const auto *id : {"m1_out_mix", "m2_mute", "m3_solo", "m4_out_mix", "coup_level", "m1_pan"})
		{
			auto *part = mixer ? control(*mixer, id) : nullptr;
			const bool placed = part != nullptr && part->getParentComponent()->getLocalBounds().contains(part->getBounds()) && !part->getBounds().isEmpty();
			const bool wanted = tall || !(juce::String(id).endsWith("pan"));
			tidy &= placed == wanted;
		}
		// The strips and the master, side by side; those that carry nothing yet have nothing to turn.
		int strips = 0, right = 0;
		for (auto *child : mixer ? mixer->getChildren() : juce::Array<juce::Component *>{})
		{
			const auto *strip = dynamic_cast<const MixerStrip *>(child);
			if (strip == nullptr)
				continue;
			tidy &= strip->getX() >= right && strip->getWidth() >= 60 && (strip->getNumChildComponents() == 0) == strip->getName().startsWith("Free");
			right = strip->getRight();
			++strips;
		}
		tidy &= strips == mixer::CHANNELS + 1;
		if (auto *fader = mixer ? control<Fader>(*mixer, "m1_out_mix") : nullptr)
			tidy &= tall ? fader->getHeight() >= 90 && fader->getSlider().getSliderStyle() == juce::Slider::LinearVertical : fader->getHeight() <= 26;
		check(tidy, tall ? "tall strips: place, fader, mute, solo" : "the three panels open: folded strips");
		if (argc > 1)
			preview(editor, juce::String(argv[1]) + (tall ? (steps ? "/mixer-two.png" : "/mixer-tall.png") : "/mixer-folded.png"));
	}

	auto *mixer = dock(false, false);
	auto *fader = control<Fader>(*mixer, "m1_out_mix");
	auto &slider = fader->getSlider();
	slider.setValue(0.5, juce::sendNotificationSync);
	flushChanges();
	check(std::abs(value("m1_out_mix") - 0.5f) < 1e-4f && slider.getTextFromValue(0.5) == "-6.0 dB" && slider.valueToProportionOfLength(0.5) > 0.75, "half the amplitude is 6 dB lower, high on the travel");
	const float low = static_cast<float>(slider.getPositionOfValue(0.5));
	dragMouse(slider, {12.0f, low}, {12.0f, low - 30.0f});
	flushChanges();
	check(value("m1_out_mix") > 0.6f, "a fader pulled up is louder");
	auto *master = control<Fader>(*mixer, "coup_level");
	master->getSlider().setValue(master->getSlider().proportionOfLengthToValue(0.0), juce::sendNotificationSync);
	flushChanges();
	check(std::abs(value("coup_level") + 30.0f) < 1e-3f, "the master stops at its lowest");
	master->getSlider().setValue(0.0, juce::sendNotificationSync);

	control<ParamButton>(*mixer, "m2_mute")->getButton().setToggleState(true, juce::sendNotificationSync);
	control<ParamButton>(*mixer, "m1_solo")->getButton().setToggleState(true, juce::sendNotificationSync);
	flushChanges();
	auto &presets = processor->getPresetManager();
	const bool set = value("m2_mute") == 1.0f && value("m1_solo") == 1.0f;
	presets.loadProgram(1);
	flushChanges();
	check(set && value("m2_mute") == 1.0f && value("m1_solo") == 1.0f, "mute and solo belong to the session: a preset leaves them");

	auto *second = named<juce::Component>(*mixer, "m2_strip");
	const juce::Point<float> at(second->getWidth() * 0.5f, second->getHeight() - 14.0f);
	dragMouse(*second, at, at);
	frames(editor);
	check(view.module.load() == 1, "a click on a strip chooses its module");
	auto *in = named<MixerStrip>(*mixer, "m7_strip");
	if (in)
		dragMouse(*in, at, at);
	frames(editor);
	auto *detail = named<StripDetail>(*mixer, "Strip detail");
	check(in && detail && view.module.load() == 1 && view.mixPlace() == place::FIRST_INPUT, "choosing an input leaves the keyboard alone");
	check(detail && detail->getModule() == place::FIRST_INPUT &&
		  named<MenuPill>(*detail, "Audio source") && detail->getShown().size() == 4, "input detail chooses a source without taking the keyboard");
	auto *other = named<MixerStrip>(*mixer, "m8_strip");
	auto *third = named<MixerStrip>(*mixer, "m9_strip");
	auto *fourth = named<MixerStrip>(*mixer, "m10_strip");
	check(third && fourth && other && other->getRight() < third->getX() && third->getRight() < fourth->getX() &&
		  fourth->getRight() < detail->getX() && detail->getShown().front()->getX() < 20, "four adjacent inputs with knobs aligned left");
	if (fourth && detail)
	{
		dragMouse(*fourth, at, at);
		frames(editor);
		auto *source = named<MenuPill>(*detail, "Audio source");
		if (source)
			clickWindow(*source, source->getLocalBounds().toFloat().getCentre(), 1);
		frames(editor);
		check(detail->getModule() == place::COUNT - 1 && processor->inputLevels()->readers.load() == 3 * input::COUNT,
			  "the fourth strip opens a menu with left, right and stereo meters for each bus");
		juce::PopupMenu::dismissAllActiveMenus();
		frames(editor);
		check(value("m10_source") == 0.f && processor->inputLevels()->readers.load() == 0, "closing the preview leaves the route off");
		dragMouse(*in, at, at);
		frames(editor);
	}
	auto *masterStrip = named<MixerStrip>(*mixer, "Master strip");
	check(in && other && masterStrip && detail && second->getRight() <= in->getX() && in->getRight() <= other->getX() &&
		  other->getRight() <= detail->getX() && detail->getRight() <= masterStrip->getX(), "the detail separates Master from all channel strips");
	auto *label = detail ? named<juce::Label>(*detail, "Input name") : nullptr;
	if (label)
		label->setText("  Bass & Keys  ", juce::sendNotificationSync);
	frames(editor);
	check(label && label->isEditableOnSingleClick() && label->getText() == "Bass & Keys" &&
		  processor->inputNames().label(place::FIRST_INPUT + 1) == "Audio In 2", "each input has its own editable label");
	showView(*processor, editor, MainView::Room);
	auto *plan = named<RoomPlan>(editor, "Room plan");
	if (plan)
	{
		plan->frameModules();
		for (int p = place::FIRST_INPUT; p < place::COUNT; ++p)
			for (int i = 0; i < p; ++i)
				if (i < NUM_MODULES || input::external(i))
					check(ui::moduleColour(p) != ui::moduleColour(i), "an input has its own colour on the floor and strip");
		const auto home = plan->placeOf(0);
		grmtest::editor::set(processor->getAPVTS(), "m1_lfo_target", LfoDistance);
		grmtest::editor::set(processor->getAPVTS(), "m1_lfo_depth", 1.0f);
		grmtest::editor::set(processor->getAPVTS(), "m1_2_lfo_target", LfoPan);
		grmtest::editor::set(processor->getAPVTS(), "m1_2_lfo_depth", 1.0f);
		bool moved = false;
		for (int frame = 0; frame < 12; ++frame)
		{
			frames(editor);
			moved |= plan->placeOf(0).getDistanceFrom(home) > 1.0f;
		}
		grmtest::editor::set(processor->getAPVTS(), "m1_lfo_depth", 0.0f);
		grmtest::editor::set(processor->getAPVTS(), "m1_2_lfo_depth", 0.0f);
		frames(editor);
		check(moved && plan->placeOf(0).getDistanceFrom(home) < 0.1f, "the room follows modulation and returns to the untouched position");
		for (int i = 0; i < input::COUNT; ++i)
		{
			const auto spot = plan->placeOf(NUM_MODULES + i);
			const auto id = ParameterRegistry::modulePrefix(place::FIRST_INPUT + i);
			const float before = value((id + "distance").c_str());
			dragMouse(*plan, spot, spot.translated(12.0f, -23.0f));
			frames(editor);
			check(view.mixPlace() == place::FIRST_INPUT + i && value((id + "distance").c_str()) != before &&
				  plan->placeOf(NUM_MODULES + i).getDistanceFrom(spot) > 2.0f, "dragging the input changes its place without selecting a sequencer");
		}
	}
	check(plan != nullptr, "the room has an interactive floor");
	showView(*processor, editor, MainView::Overview);
	auto *graph = named<SympathyGraph>(editor, "Sympathy");
	auto *group = graph ? named<juce::ComboBox>(*graph, "Sympathy source") : nullptr;
	frames(editor);
	check(group && group->getItemText(1) == "Bass & Keys", "sympathy follows the input name");
	if (group)
	{
		group->setSelectedId(2, juce::sendNotificationSync);
		const auto size = graph->getBounds();
		graph->setSize(238, 120);
		for (int m = 0; m < NUM_MODULES; ++m)
			check(!graph->inputBadge().intersects(juce::Rectangle<float>(36.f, 20.f).withCentre(graph->labelAt(m, place::FIRST_INPUT))),
				  "the compact input badge leaves all three digits in view");
		graph->setBounds(size);
		const auto handle = graph->labelAt(0, place::FIRST_INPUT);
		dragMouse(*graph, handle, handle.translated(0.f, -70.f));
	}
	check(group && value("coup_1_7") > 0.4f, "the first input can shake Alpha from the sympathy graph");
	grmtest::editor::set(state, "m7_source", 1.f);
	grmtest::editor::set(state, "m8_source", static_cast<float>(input::source(2, true)));
	grmtest::editor::set(state, "m7_compression", 0.35f);
	grmtest::editor::set(state, "m10_source", static_cast<float>(input::source(6, true)));
	processor->inputNames().set(place::COUNT - 1, "Drums");
	const float distance = value("m8_distance");
	juce::MemoryBlock saved;
	processor->getStateInformation(saved);
	processor->inputNames().set(place::FIRST_INPUT, " ");
	check(processor->inputNames().label(place::FIRST_INPUT) == "Audio In 1", "a blank label restores the original name");
	grmtest::editor::set(state, "m7_source", 0.f);
	grmtest::editor::set(state, "m8_distance", 0.5f);
	grmtest::editor::set(state, "m10_source", 0.f);
	processor->inputNames().set(place::COUNT - 1, "");
	processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
	check(processor->inputNames().label(place::FIRST_INPUT) == "Bass & Keys", "the project restores the input name");
	check(processor->inputNames().label(place::COUNT - 1) == "Drums" && value("m10_source") == input::source(6, true),
		  "the fourth label and stereo route survive reopening");
	check(value("m7_source") == 1.f && value("m8_source") == input::source(2, true) && std::abs(value("m7_compression") - 0.35f) < 1e-4f &&
		  std::abs(value("m8_distance") - distance) < 1e-4f && value("coup_1_7") > 0.4f, "a session restores both sources, their placement, dynamics and ties");
	// A session from before the last two strips must never inherit an open input.
	auto legacy = processor->sessionXml();
	auto *params = legacy->getChildByName(state.state.getType().toString());
	if (params)
	{
		params->removeAttribute("inputName4");
		for (int i = params->getNumChildElements(); --i >= 0;)
		{
			auto *param = params->getChildElement(i);
			const auto id = param->getStringAttribute(APVTS_PARAM_ID);
			if (id.startsWith("m9_") || id.startsWith("m10_") || (id.startsWith("coup_") && (id.endsWith("_9") || id.endsWith("_10"))))
				params->removeChildElement(param, true);
		}
	}
	grmtest::editor::set(state, "m9_source", 1.f);
	grmtest::editor::set(state, "coup_1_10", 0.6f);
	check(params && processor->restore(*legacy) && value("m7_source") == 1.f && value("m9_source") == 0.f && value("m10_source") == 0.f &&
		  value("coup_1_10") == 0.f && processor->inputNames().label(place::COUNT - 1) == "Audio In 4", "an older project opens with both new inputs off");
	const auto off = listen(0, 0, false, false, 0.f);
	check(meterLoad(), "four stereo inputs light the floor with or without the mixer and dim at rest");
	const auto mono = listen(1, 0, false, false, 0.f);
	const auto compressed = listen(1, 0, false, false, 1.f);
	std::vector<float> dry, heard;
	const auto inputOnly = [&](std::vector<float> &samples, bool listening)
	{
		return listen(1, input::source(2, true), false, false, 1.f, true, 0, &samples, listening);
	};
	const auto direct = inputOnly(dry, false);
	inputOnly(heard, true);
	check(direct[0] > 0.f && direct[1] > 0.f && !dry.empty() && dry == heard,
		"with the tracks stopped, Feel preserves every sample of both monitored channels");
	const auto stereo = listen(0, input::source(2, true), false, false, 0.f);
	const auto both = listen(1, input::source(2, true), false, false, 0.f, true);
	const auto last = listen(input::source(4, false), input::source(6, true), false, false, 0.f, true, 1);
	const auto reflected = listen(1, 0, false, false, 0.f, true);
	const auto ringing = listen(1, 0, true, true, 0.f);
	check(off[0] == 0.f && off[1] == 0.f, "no monitoring before a source is chosen");
	check(off[5] > 0.19f && last[5] > 0.19f, "source previews read raw channels even without a route");
	check(last[0] > 0.f && last[1] > 0.f && last[4] > 0.f, "inputs three and four receive independent mono and stereo buses");
	check(mono[3] < 1e-5f && reflected[3] > 1e-4f && reflected[4] == 0.f, "the left strip meters its right reflections without lighting the next strip");
	check(mono[0] > 0.f && mono[1] < mono[0] * 0.01f && stereo[1] > 0.f && stereo[0] < stereo[1] * 0.01f, "independent mono and stereo inputs on separate host buses");
	check(both[0] > 0.f && both[1] > 0.f, "both inputs reach the room");
	check(compressed[0] > 0.f && compressed[0] < mono[0], "the voice compressor reduces a hot input");
	check(ringing[2] > 0.f && mono[2] == 0.f, "a muted source still excites the shared body by sympathy");
	check(protectsSends(44100) && protectsSends(48000) && protectsSends(96000), "a growing or sustained overload fades only its send until silence");
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
