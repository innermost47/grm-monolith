// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/ParameterRegistry.h"
#include "core/feel/FeelConstants.hpp"
#include "core/projects/ViewMemory.h"
#include "models/gestures/LfoTarget.hpp"
#include "support/stage/EditorHarness.hpp"
#include <algorithm>
#include <cstdio>
#include <vector>

// What a refresh of the living window costs in every view while music plays: moving what moves, and drawing again only that.
namespace
{
	constexpr double RATE = 48000.0, REFRESH = 1.0 / 60.0;
	constexpr int BLOCK = 480, SETTLE = 20, FRAMES = 60;
	constexpr double BUDGET_MS = 1000.0 / 120.0; // of a refresh on a fast screen

	// Stands where the window would keep its picture, and is told what must be drawn again.
	class Watched final : public juce::CachedComponentImage
	{
	public:
		explicit Watched(juce::Component &c) : owner(c) {}
		void paint(juce::Graphics &g) override { owner.paintEntireComponent(g, true); }
		bool invalidateAll() override
		{
			dirty = owner.getLocalBounds();
			return true;
		}
		bool invalidate(const juce::Rectangle<int> &area) override
		{
			dirty.add(area.getIntersection(owner.getLocalBounds()));
			return true;
		}
		void releaseResources() override {}
		juce::RectangleList<int> dirty;

	private:
		juce::Component &owner;
	};
}

int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-frames"));
	for (int i = 0; i < processor->getNumPrograms(); ++i)
		if (processor->getProgramName(i) == "Factory / " + juce::String(argc > 1 ? argv[1] : "Didgeridoo"))
			processor->edits().choosePreset(i);
	// Each module moves a knob of the next one: in the Gestures view, four waves that never rest.
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		const juce::String prefix = juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "8_";
		set(processor->getAPVTS(), prefix + "lfo_to", static_cast<float>(1 + (m + 1) % instrument::NUM_MODULES));
		set(processor->getAPVTS(), prefix + "lfo_target", static_cast<float>(instrument::LfoPan));
		set(processor->getAPVTS(), prefix + "lfo_depth", 0.5f);
	}
	for (int m = 1; m < instrument::NUM_MODULES; ++m) // the others follow the first one: all the petals live
		set(processor->getAPVTS(), juce::String(instrument::ParameterRegistry::modulePrefix(m)) + instrument::feel::ON, 1.0f);
	auto &data = processor->getSequencerData();
	for (int track = 0; track < instrument::NUM_MODULES; ++track)
		for (int step = track; step < 16; step += 3)
			data.steps(track)[static_cast<std::size_t>(step)].gate.store(true);
	juce::AudioBuffer<float> audio(juce::jmax(2, processor->getTotalNumOutputChannels()), BLOCK);
	juce::MidiBuffer midi;
	processor->setRateAndBufferSizeDetails(RATE, BLOCK);
	processor->prepareToPlay(RATE, BLOCK);
	processor->processBlock(audio, midi);
	juce::Thread::sleep(1500); // the solver
	data.isPlaying.store(true);

	GrmMonolithPluginEditor editor(*processor);
	editor.setSize(Desk::WIDTH, Desk::HEIGHT);
	openAside(editor);
	auto *watched = new Watched(editor);
	editor.setCachedComponentImage(watched); // which it now owns
	juce::Image picture(juce::Image::RGB, Desk::WIDTH, Desk::HEIGHT, true, juce::SoftwareImageType());
	auto &view = processor->viewState();
	view.keyboard.store(true);
	view.mixer.store(true);
	double now = 100.0;
	bool passed = true;
	const std::pair<const char *, instrument::MainView> views[] = {{"Overview", instrument::MainView::Overview}, {"Focus", instrument::MainView::Focus},
		{"Gestures", instrument::MainView::Gestures}, {"Room", instrument::MainView::Room}, {"Feel", instrument::MainView::Feel}};
	for (const auto &[name, which] : views)
	{
		if (which == instrument::MainView::Feel) // its flower as large as it gets with the sequencer under it
		{
			view.keyboard.store(false);
			view.mixer.store(false);
		}
		showView(*processor, editor, which);
		std::vector<double> costs;
		double moving = 0.0, pixels = 0.0;
		float loudest = 0.0f;
		for (int i = 0; i < SETTLE + FRAMES; ++i)
		{
			for (int block = 0; block < juce::roundToInt(RATE * REFRESH / BLOCK) + (i % 3 == 0); ++block)
			{
				processor->processBlock(audio, midi);
				loudest = juce::jmax(loudest, audio.getMagnitude(0, BLOCK));
			}
			flushChanges();
			const auto start = juce::Time::getMillisecondCounterHiRes();
			editor.frame(now += REFRESH);
			const auto moved = juce::Time::getMillisecondCounterHiRes();
			auto dirty = watched->dirty;
			watched->dirty.clear();
			dirty.consolidate();
			if (!dirty.isEmpty())
			{
				juce::Graphics g(picture);
				g.reduceClipRegion(dirty);
				editor.paintEntireComponent(g, true);
			}
			if (i < SETTLE)
				continue;
			costs.push_back(juce::Time::getMillisecondCounterHiRes() - start);
			moving += (moved - start) / FRAMES;
			for (const auto &area : dirty)
				pixels += static_cast<double>(area.getWidth()) * area.getHeight() / (FRAMES * static_cast<double>(Desk::WIDTH * Desk::HEIGHT));
		}
		std::sort(costs.begin(), costs.end());
		const double median = costs[costs.size() / 2];
		const bool ok = median < BUDGET_MS && loudest > 0.001f; // silence moves nothing and would prove nothing
		passed &= ok;
		std::printf("  [%s] %-9s median %.2f ms, 95 %% %.2f ms, moving %.2f ms, %.1f %% of the window drawn again\n", ok ? "ok" : "FAIL", name, median,
			costs[costs.size() * 95 / 100], moving, 100.0 * pixels);
	}
	editor.setCachedComponentImage(nullptr);
	std::printf("[%s] A refresh fits in %.1f ms\n", passed ? "PASS" : "FAIL", BUDGET_MS);
	return passed ? 0 : 1;
}
