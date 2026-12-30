// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstdint>
#include "core/engine/CoreConstants.hpp"
#include "models/feel/FeelReply.hpp"

namespace instrument
{
	class AttackField;
	class Engine;
	class TrackParts;
	struct Model;
	struct SequencerData;

	// The notes that the tracks with nothing written find by themselves, in answer to the gestures they hear. Which note, how hard and for
	// how long; the engine sounds it. Audio thread, never allocates.
	class FeelReplies
	{
	public:
		FeelReplies(Engine &itsEngine, const TrackParts &itsParts, const Model &solved) : engine(itsEngine), parts(itsParts), model(solved) {}
		void listen(AttackField &field, const SequencerData *session);
		void prepare(double rate) { sampleRate = rate; }
		void reset();
		void checkParts(); // a launch or a stop may have taken the place of an answer
		void rest(unsigned modules); // the hands that play those modules have left them
		bool due() const; // play() has something to do
		bool play(); // once per sample; true: a gesture has just been heard
		bool sound() const { return responding; }

	private:
		void answer(int track);
		void finish(int track);
		void lift(int track);
		Engine &engine;
		const TrackParts &parts;
		const Model &model;
		AttackField *feel = nullptr;
		const SequencerData *score = nullptr;
		double sampleRate = 48000.0;
		std::array<FeelReply, SEQ_TRACKS> replies{};
		std::uint64_t observed = 0; // the last gesture that was looked at
		std::array<std::uint64_t, SEQ_TRACKS> answered{}; // and the last one each track heard
		bool responding = false;
	};
}
