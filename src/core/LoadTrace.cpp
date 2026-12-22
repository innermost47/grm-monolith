// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/LoadTrace.h"
#include <algorithm>
#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <intrin.h>
#endif

namespace instrument
{
	namespace
	{
		std::atomic<int> computing{0};
		std::atomic<int> instances{0};

		// Processor cycles this thread has run for, and those that have gone by.
		void readCycles(std::uint64_t &ran, std::uint64_t &clock)
		{
#if JUCE_WINDOWS
			ULONG64 cycles = 0;
			QueryThreadCycleTime(GetCurrentThread(), &cycles);
			ran = cycles;
			clock = __rdtsc();
#else
			ran = clock = 0;
#endif
		}

		double seconds(std::chrono::steady_clock::duration d) { return std::chrono::duration<double>(d).count(); }
	}

	LoadTrace::Block::Block(LoadTrace &owner, int samples, double sampleRate) : trace(owner), start(std::chrono::steady_clock::now())
	{
		load.together = ++computing;
		load.at = seconds(start - trace.origin);
		load.lasts = sampleRate > 0.0 ? samples / sampleRate : 0.0;
		load.gap = trace.started ? seconds(start - trace.previous) : 0.0;
		trace.previous = start;
		trace.started = true;
		readCycles(ranBefore, clockBefore);
	}

	LoadTrace::Block::~Block()
	{
		std::uint64_t ran, clock;
		readCycles(ran, clock);
		load.took = seconds(std::chrono::steady_clock::now() - start);
		if (clock > clockBefore)
			load.running = std::min(1.0, static_cast<double>(ran - ranBefore) / static_cast<double>(clock - clockBefore));
		load.together = std::max(load.together, computing.fetch_sub(1));
		trace.push(load);
	}

	LoadTrace::LoadTrace(juce::File folder)
		: target(folder.getChildFile(juce::Time::getCurrentTime().formatted("%Y-%m-%d_%H-%M-%S") + "_" +
									 juce::String(++instances) + ".txt").getNonexistentSibling())
	{
	}

	juce::File LoadTrace::defaultFolder()
	{
		return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("GRM Monolith").getChildFile("Load");
	}

	void LoadTrace::push(const BlockLoad &load)
	{
		const auto slot = fifo.write(1);
		if (slot.blockSize1 > 0)
			ring[static_cast<size_t>(slot.startIndex1)] = load;
		else if (slot.blockSize2 > 0)
			ring[static_cast<size_t>(slot.startIndex2)] = load;
	}

	bool LoadTrace::late(const BlockLoad &load)
	{
		return load.took > LATE_LOAD * load.lasts || (load.gap > LATE_GAP * load.lasts && load.gap < PAUSE_SECONDS);
	}

	juce::String LoadTrace::describe(const BlockLoad &load)
	{
		return juce::String::formatted("%9.3f s  LATE  %3.0f %% of %.1f ms, running %3.0f %%, %.1f ms after the last one, %d notes, %d together%s\n",
									   load.at, 100.0 * load.took / load.lasts, 1000.0 * load.lasts, 100.0 * load.running,
									   1000.0 * load.gap, load.notes, load.together, load.newModel ? ", new model" : "");
	}

	juce::String LoadTrace::summary(const juce::String &name, unsigned outputs) const
	{
		return juce::String::formatted("  mean %3.0f %%, worst %3.0f %%, %d late of %d blocks, %d new models, up to %d notes, %d together, outputs %u, ",
									   100.0 * computed / sound, 100.0 * worst, lateBlocks, blocks, models, mostNotes, mostTogether, outputs) + name + "\n";
	}

	void LoadTrace::write(const juce::String &name, unsigned outputs)
	{
		juce::String text;
		const auto read = fifo.read(fifo.getNumReady());
		read.forEach([&](int index)
		{
			const auto &load = ring[static_cast<size_t>(index)];
			if (!(load.lasts > 0.0))
				return;
			++blocks;
			sound += load.lasts;
			computed += load.took;
			worst = std::max(worst, load.took / load.lasts);
			models += load.newModel;
			mostNotes = std::max(mostNotes, load.notes);
			mostTogether = std::max(mostTogether, load.together);
			if (late(load))
			{
				++lateBlocks;
				text << describe(load);
			}
			if (sound >= SUMMARY_SECONDS)
			{
				text << juce::String::formatted("%9.3f s", load.at) << summary(name, outputs);
				blocks = lateBlocks = models = mostNotes = mostTogether = 0;
				sound = computed = worst = 0.0;
			}
		});
		if (text.isNotEmpty() && target.getParentDirectory().createDirectory().wasOk())
			target.appendText(text);
	}
}
