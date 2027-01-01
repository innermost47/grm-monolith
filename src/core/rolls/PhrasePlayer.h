// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/gestures/GestureSource.h"
#include "core/sequencer/PatternCue.h"
#include "core/rolls/PhraseRecorder.h"
#include "core/rolls/sung/SungLine.h"
#include "core/sequencer/tracks/TrackKeys.h"
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	class Engine;
	struct OutputBuses;
	struct TransportState;

	// Plays the tracks set to a phrase. Everything derives from the musical position, so seeking, looping, tempo
	// changes and offline rendering give the same notes and the same curves. Audio thread, never allocates.
	class PhrasePlayer final : public GestureSource
	{
	public:
		PhrasePlayer(SequencerData &sequencer, const PatternCue &playing, PhraseRecorder *tape = nullptr) : data(sequencer), cue(playing), recorder(tape) {}

		// Renders the range, split at every note of a phrase. `transport` gives the position of sample 0 of the block.
		void render(Engine &engine, const OutputBuses &buses, const TransportState &transport, double sampleRate, int start, int count);
		void stop(Engine &engine);
		// The phrase it plays there, as long as nothing else is rendered; nullptr when it has not come to this pattern yet.
		const Phrase *taken(int track, PatternId pattern) const
		{
			const auto &one = tracks[static_cast<std::size_t>(track)];
			return one.pattern == pattern ? one.phrase : nullptr;
		}

		bool records() const { return recorder != nullptr && recorder->armed(); } // what is written may give way at any moment

		void gestures(int module, double ppq, GestureFrame &frame) const override;
		double pitchOf(int module, int key, double ppq) const override;
		double waveOf(int module, int key, double ppq) const override;
		double untilRest(int module, double ppq) const override;
		double untilNote(int module) const override;
		double breathAt(int module) const override;

	private:
		static constexpr double NOTHING = -1.0;
		struct Track
		{
			PatternId pattern;
			const Phrase *phrase = nullptr;
			bool sounding = false;
			bool flexible = false;
			bool fresh = false; // it has just come to this pattern
			bool led = false; // the sequencer plays this module; otherwise nothing of its page reaches the keys
			HeldStroke held;
			TrackKeys keys; // in place of the held note, when the notes ring together
			SungLine line; // or one voice, with its words
			bool holds() const { return sounding || keys.any() || line.sings(); }
			double position = 0.0;
			double sentence = 0.0; // where what it plays leaves time to breathe, past the end of the loop when it goes on there
			double struck = NOTHING; // up to where the strokes on the open strings have been played
		};
		bool inHand(int module, int target) const { return recorder != nullptr && recorder->touched(module, target); }
		void play(int track, double elapsed, Engine &engine, double perSample = 0.0);
		void slide(int track, const PhraseNote *note, bool turned, Engine &engine); // the one voice of a line
		void readSentence(int track, double position);
		bool plays(int track, const Engine &engine) const;
		bool leads(int track, const Engine &engine) const;
		const Phrase *led(int module) const; // what the sequencer has the module do; nullptr when its switch is off or its track stopped
		// What sounds there: strikes the open strings on its way, and gives the note of the melody.
		const PhraseNote *listen(int track, double position, Engine &engine);
		void take(int track, bool playing, Engine &engine); // the pattern of the cue
		SequencerData &data;
		const PatternCue &cue;
		PhraseRecorder *recorder;
		std::array<Track, SEQ_TRACKS> tracks;
		double pace = 2.0; // quarters a second
		double breathing = 0.0; // quarters, of the shortest rest one can breathe in
	};
}
