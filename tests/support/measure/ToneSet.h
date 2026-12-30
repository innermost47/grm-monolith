// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "core/modules/Instrument.h"

namespace grmtest
{
	// The plainest instrument that can sit in a place: a set of tones, one note each, that ring from a key to its lift, then die
	// away. It writes down what it was asked, and when.
	class ToneSet final : public instrument::Instrument
	{
	public:
		struct Asked
		{
			int piece, note;
			bool press;
			long long at; // samples it has rendered since prepare(), or since it last rested
			bool operator==(const Asked &o) const { return piece == o.piece && note == o.note && press == o.press && at == o.at; }
		};
		static constexpr int PIECES = 3;
		static constexpr double LEVEL = 4.0; // under the headroom of the mixdown, clear of its compressor
		static constexpr double RELEASE = 0.01; // s, a straight line down to silence

		void prepare(double sampleRate) override;
		void reset() override;
		void press(int piece, int note, double strength, const instrument::StepTouch &touch) override;
		void lift(int piece, int note, double strength) override;
		bool slide(int piece, int from, int to) override;
		void render(const instrument::TransportState &transport, double *const *out, int count) override;
		bool resting() const override;

		std::vector<Asked> asked;
		bool broken = false; // it gives nonsense from now on, until reset()
		bool slides = false;
		bool rings = false; // a lift does not stop it, as nothing stops a bell

	private:
		void tell(int piece, int note, bool press) { asked.push_back({piece, note, press, rendered}); }
		struct Tone
		{
			int note = -1;
			double phase = 0.0, strength = 0.0, left = 1.0; // of its release
			bool lifted = false;
		};
		std::array<Tone, PIECES> tones;
		double rate = 48000.0;
		long long rendered = 0;
	};
}
