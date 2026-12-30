// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <juce_core/juce_core.h>
#include "models/engine/BlockLoad.hpp"

namespace instrument
{
	// Writes what the audio blocks of one instance cost in a text file, to find out who starves the host. A
	// development tool: the plugin holds one only when built with GRM_LOAD_TRACE. The audio thread measures and
	// never waits; the message thread writes.
	class LoadTrace
	{
	public:
		explicit LoadTrace(juce::File folder = defaultFolder());
		static juce::File defaultFolder();

		// Measures the block during its lifetime, on the audio thread.
		class Block
		{
		public:
			Block(LoadTrace &trace, int samples, double sampleRate);
			~Block();
			void newModel() { load.newModel = true; }
			void notes(int count) { load.notes = count; }

		private:
			LoadTrace &trace;
			BlockLoad load;
			std::chrono::steady_clock::time_point start;
			std::uint64_t ranBefore, clockBefore;
		};

		void push(const BlockLoad &load);
		// Message thread: writes each late block, and a summary every SUMMARY_SECONDS of sound.
		void write(const juce::String &sound, unsigned outputs);
		const juce::File &file() const { return target; }

		static constexpr double LATE_LOAD = 0.7; // of the time a block lasts
		static constexpr double LATE_GAP = 1.8;	 // times the time a block lasts
		static constexpr double SUMMARY_SECONDS = 5.0;

	private:
		static bool late(const BlockLoad &load);
		static juce::String describe(const BlockLoad &load);
		juce::String summary(const juce::String &sound, unsigned outputs) const;

		static constexpr int CAPACITY = 8192;
		static constexpr double PAUSE_SECONDS = 1.0; // a longer gap is a host that stopped asking
		std::array<BlockLoad, CAPACITY> ring{};
		juce::AbstractFifo fifo{CAPACITY};
		std::chrono::steady_clock::time_point origin = std::chrono::steady_clock::now(), previous = origin;
		bool started = false;
		juce::File target;

		int blocks = 0, lateBlocks = 0, models = 0, mostNotes = 0, mostTogether = 0;
		double sound = 0.0, computed = 0.0, worst = 0.0;
	};
}
