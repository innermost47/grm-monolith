// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>
#include "models/rolls/PhraseLanes.hpp"
#include "models/rolls/PhraseTouch.hpp"
#include "models/rolls/SungTouch.hpp"
#include "models/sequencer/PatternId.hpp"
#include "models/sequencer/SequencerGrid.hpp"
#include "core/player/speech/MouthListener.h"
#include "core/rolls/RewriteTurns.h"

namespace instrument
{
	struct Phrase;
	class Engine;
	class TrackParts;

	// Watches the knobs of the modules while their phrases play, from the audio thread: whatever moves them (mouse, MIDI
	// controller, host) is stamped at its own place, before any smoothing. A knob in the hand is heard instead of its curve;
	// while a take is on, what it does is handed to the interface without lock.
	class PhraseRecorder : public MouthListener
	{
	public:
		using Knobs = std::array<std::array<const std::atomic<float> *, PHRASE_LANES>, SEQ_TRACKS>;
		explicit PhraseRecorder(const Knobs &parameters = {}) : knobs(parameters) {}

		// Interface: a take begins or ends, and what happened since the last call.
		void arm(bool on);
		bool armed() const { return taking.load(std::memory_order_acquire); }
		void listenTo(unsigned these) { listening.store(these, std::memory_order_relaxed); } // the tracks that take the keys, one bit each
		void rewrite(int mode, bool grid);
		bool pull(PhraseTouch &touch);
		bool pull(SungTouch &touch); // what the mouths did
		// The mouse holds this knob, or lets it go.
		void hold(int track, int target, bool on) { held[static_cast<std::size_t>(track)][static_cast<std::size_t>(target)].store(on, std::memory_order_relaxed); }

		// Audio thread. Suppress the old attack and queue its removal at the same instant.
		bool sweepStep(PatternId id, int step, double song, const SequencerGrid &grid);
		bool sweepRoll(PatternId id, double song, double position, double perSample, const SequencerGrid &grid, const Phrase &phrase);
		void watch(int track, double position, double song, std::uint32_t writes = 0); // KnobsHold::writes: a sound that comes into the knobs is no hand
		void idle();
		void perform(Engine &engine, int note, bool on, float velocity, unsigned modules, int root, int scale);
		void resetKeys();
		double lastBeat(std::size_t track) const { return beats[track].load(std::memory_order_relaxed); }
		double lastPlace(std::size_t track) const { return places[track].load(std::memory_order_relaxed); } // in the phrase, at that beat
		void moved(int module, const MouthMove &move, int note) override;
		void key(int note, float velocity, unsigned modules = ~0u, const Engine *engine = nullptr); // those it plays; from the engine, the touch and the word of each
		// Whether the knob is in the musician's hand.
		bool touched(int track, int target) const
		{
			const auto &t = tracks[static_cast<std::size_t>(track)];
			return t.rolling && t.song - t.moved[static_cast<std::size_t>(target)] <= PHRASE_TOUCH_QUARTERS;
		}

	private:
		struct Track
		{
			bool rolling = false;
			double position = 0.0, song = 0.0;
			std::array<float, PHRASE_LANES> seen{};
			std::array<double, PHRASE_LANES> moved{}, told{};
			std::uint32_t writes = 0;
			RewriteTurns turns;
			Quantize grid;
			double loopStart = 0.0, place = 0.0;
			bool writable = false;
			PaintBrush paint{};
			std::array<unsigned char, MIDI_KEY_COUNT> sounding{}; // actual key + 1 for each physical key
		};
		void push(const PhraseTouch &touch);
		bool rewriting(int track) const;
		bool startsRewrite(int track); // the first thing the hands play in a pass that replaces
		std::atomic<int> rewriteMode{-1};
		std::atomic<bool> useGrid{false};
		std::atomic<unsigned> revision{0};
		static constexpr int CAPACITY = 4096;
		Knobs knobs;
		std::atomic<bool> taking{false};
		std::atomic<unsigned> listening{0u};
		std::array<unsigned, 128> down{}; // the tracks where each key was pressed: it is let go there, whoever listens then
		std::array<std::array<std::atomic<bool>, PHRASE_LANES>, SEQ_TRACKS> held{};
		juce::AbstractFifo fifo{CAPACITY};
		std::array<PhraseTouch, CAPACITY> queue;
		static constexpr int MOVES = 1024;
		juce::AbstractFifo mouthFifo{MOVES};
		std::array<SungTouch, MOVES> mouthQueue;
		std::array<std::atomic<double>, SEQ_TRACKS> beats{}, places{};
		std::array<Track, SEQ_TRACKS> tracks;
	};
}
