// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/EditorHarness.hpp"
#include "core/projects/DemoSongs.h"
#include "core/modules/ParameterRegistry.h"
#include "core/projects/ProjectBuilder.h"
#include <numeric>

// Plays the songs that come with the application, whole, as somebody who presses play would hear them.
//   GrmDemoTests [name] [--wav folder] [--solo module]
int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::String only;
	juce::File folder;
	int solo = 0;
	for (int i = 1; i < argc; ++i)
	{
		const juce::String word(argv[i]);
		if (word == "--wav" && i + 1 < argc)
			folder = juce::File(juce::String(argv[++i]));
		else if (word == "--solo" && i + 1 < argc)
			solo = juce::String(argv[++i]).getIntValue();
		else
			only = word;
	}
	bool passed = true;
	const auto check = [&passed](bool ok, const juce::String &what)
	{
		std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what.toRawUTF8());
		passed &= ok;
	};
	constexpr double RATE = 48000.0;
	constexpr int BLOCK = 512;
	const auto &songs = instrument::DemoSongs::all();
	check(songs.size() >= 5 && (only.isEmpty() || std::any_of(songs.begin(), songs.end(), [&](const auto &song) { return song.name == only; })), "the songs are there");
	for (const auto &song : songs)
	{
		if (only.isNotEmpty() && song.name != only)
			continue;
		std::printf("%s\n", song.name.toRawUTF8());
		check(song.tells.isNotEmpty() && song.look.isNotEmpty() && song.source.isNotEmpty(), "says what it is, what to look at, where it comes from");
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
		const auto presets = juce::File::createTempFile("grm-demo");
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(presets);
		processor->setRateAndBufferSizeDetails(RATE, BLOCK);
		processor->prepareToPlay(RATE, BLOCK);
		instrument::ProjectBuilder builder(*processor);
		check(builder.build(song), "is read");
		for (int m = 1; m <= instrument::NUM_MODULES && solo > 0; ++m)
			if (m != solo)
				set(processor->getAPVTS(), "m" + juce::String(m) + "_power", 0.0f);
		auto &data = processor->getSequencerData();
		double quarters = 0.0;
		bool inside = true;
		for (int t = 0; t < instrument::SEQ_TRACKS; ++t)
			if (const auto phrase = data.phrases.get({0, t}))
			{
				quarters = std::max(quarters, phrase->length);
				inside &= !phrase->notes.empty() && std::all_of(phrase->notes.begin(), phrase->notes.end(), [&](const auto &n) { return n.end() <= phrase->length + 1e-6; });
				for (int target = instrument::LfoNone + 1; target < instrument::LfoRateBase; ++target)
					inside &= phrase->curve(target).empty() || processor->getAPVTS().getParameter("m" + juce::String(t + 1) + "_" + juce::String(instrument::ParameterRegistry::lfoTargetSuffix(target))) != nullptr;
			}
		check(inside && quarters > 0.0, "its notes stand inside their phrases");

		juce::AudioBuffer<float> block(juce::jmax(2, processor->getTotalNumOutputChannels()), BLOCK);
		juce::MidiBuffer none;
		for (int i = 0; i < 20; ++i)
			processor->processBlock(block, none);
		juce::Thread::sleep(2500); // the solver
		data.isPlaying.store(true);
		const double seconds = quarters * 60.0 / data.bpm.load();
		const int blocks = static_cast<int>(seconds * RATE / BLOCK);
		std::vector<float> left, right;
		std::vector<double> loads, second;
		std::array<float, instrument::NUM_MODULES> peaks{};
		for (int i = 0; i < blocks; ++i)
		{
			const auto before = juce::Time::getMillisecondCounterHiRes();
			processor->processBlock(block, none);
			second.push_back((juce::Time::getMillisecondCounterHiRes() - before) / (1000.0 * BLOCK / RATE));
			if (second.size() == 94)
			{
				loads.push_back(std::accumulate(second.begin(), second.end(), 0.0) / 94.0);
				second.clear();
			}
			left.insert(left.end(), block.getReadPointer(0), block.getReadPointer(0) + BLOCK);
			right.insert(right.end(), block.getReadPointer(1), block.getReadPointer(1) + BLOCK);
			for (int m = 0; m < instrument::NUM_MODULES; ++m)
				peaks[static_cast<std::size_t>(m)] = std::max({peaks[static_cast<std::size_t>(m)], processor->getModulePeakL(m), processor->getModulePeakR(m)});
		}
		float peak = 0.0f;
		double energy = 0.0;
		bool finite = true;
		std::size_t silent = 0, longest = 0;
		for (std::size_t i = 0; i < left.size(); ++i)
		{
			const float now = std::max(std::abs(left[i]), std::abs(right[i]));
			finite &= std::isfinite(now);
			peak = std::max(peak, now);
			energy += 0.5 * (static_cast<double>(left[i]) * left[i] + static_cast<double>(right[i]) * right[i]);
			silent = now < 1e-4f ? silent + 1 : 0;
			longest = std::max(longest, silent);
		}
		std::sort(loads.begin(), loads.end());
		std::printf("    %.0f s, peak %.2f, rms %.1f dB, longest silence %.1f s, load median %.0f %% most %.0f %%, modules %.2f %.2f %.2f %.2f\n", seconds, peak, 10.0 * std::log10(energy / static_cast<double>(left.size()) + 1e-20),
					static_cast<double>(longest) / RATE, 100.0 * loads[loads.size() / 2], 100.0 * loads.back(), peaks[0], peaks[1], peaks[2], peaks[3]);
		check(finite && peak > 0.1f && peak <= 1.0f, "is heard, without a clip");
		if (solo == 0)
			check(static_cast<double>(longest) < 4.0 * RATE, "never stops");
		if (folder != juce::File())
		{
			folder.createDirectory();
			const auto file = folder.getChildFile(song.name + (solo > 0 ? " " + juce::String(solo) : juce::String()) + ".wav");
			file.deleteFile();
			juce::WavAudioFormat format;
			if (auto stream = file.createOutputStream())
				if (std::unique_ptr<juce::AudioFormatWriter> writer{format.createWriterFor(stream.release(), RATE, 2, 24, {}, 0)})
				{
					const float *channels[] = {left.data(), right.data()};
					writer->writeFromFloatArrays(channels, 2, static_cast<int>(left.size()));
				}
		}
		processor.reset();
		presets.deleteRecursively();
	}
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
