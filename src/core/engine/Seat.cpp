// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/engine/Seat.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/mix/MixerConstants.hpp"
#include "core/mix/PanLaw.h"

namespace instrument
{
	void Seat::sit(std::shared_ptr<Instrument> instrument)
	{
		who = std::move(instrument);
		reset();
	}

	void Seat::prepare(double sampleRate)
	{
		if (who)
			who->prepare(sampleRate);
	}

	void Seat::reset()
	{
		if (who)
			who->reset();
		keys = {};
		line = NO_KEY;
		hand = {};
		silent = true;
		at = 0;
		settle();
	}

	void Seat::settle()
	{
		for (auto &way : ways)
		{
			way.level.snap(way.levelGoal);
			way.left.snap(way.leftGoal);
			way.right.snap(way.rightGoal);
		}
	}

	void Seat::configure(const SeatPlan &wanted)
	{
		plan = wanted;
		dismiss();
		for (std::size_t k = 0; k < ways.size(); ++k)
		{
			auto &way = ways[k];
			const auto &stand = plan.stands[k];
			way.levelGoal = static_cast<int>(k) < plan.count ? stand.level : 0.0;
			double left, right;
			PanLaw::gains(stand.pan, left, right);
			way.leftGoal = way.levelGoal * left;
			way.rightGoal = way.levelGoal * right;
		}
		if (who == nullptr || who->resting())
			settle();
	}

	void Seat::dismiss()
	{
		const unsigned here = (1u << plan.count) - 1u;
		for (auto &player : keys)
			for (auto &key : player)
			{
				const unsigned gone = std::exchange(key.pieces, key.pieces & here) & ~here;
				for (int k = plan.count; who != nullptr && k < place::MOST_PIECES; ++k)
					if ((gone >> k & 1u) != 0)
						who->lift(k, key.note, -1.0);
			}
	}

	unsigned Seat::piecesOf(int key) const
	{
		unsigned pieces = 0;
		for (int k = 0; who != nullptr && k < plan.count; ++k)
			pieces |= plan.stands[static_cast<std::size_t>(k)].hearsKey(key) ? 1u << k : 0u;
		return pieces;
	}

	bool Seat::heldByAnother(int note, int piece) const
	{
		for (const auto &player : keys)
			for (const auto &key : player)
				if (key.note == note && (key.pieces >> piece & 1u) != 0)
					return true;
		return false;
	}

	void Seat::press(Player player, int key, double strength, const StepTouch &touch)
	{
		const unsigned pieces = piecesOf(key);
		if (pieces == 0)
			return;
		const int note = std::clamp(key + (player == Player::Hand ? plan.place.keyShift : 0), MIDI_NOTE_MIN, MIDI_NOTE_MAX);
		if (held(player, key).pieces != 0 && held(player, key).note != note)
			lift(player, key); // its octave has changed under the finger
		held(player, key) = {note, pieces};
		for (int k = 0; k < plan.count; ++k)
			if ((pieces >> k & 1u) != 0)
				who->press(k, note, strength, touch);
	}

	void Seat::lift(Player player, int key, double strength)
	{
		const auto was = std::exchange(held(player, key), {});
		for (int k = 0; who != nullptr && k < place::MOST_PIECES; ++k)
			if ((was.pieces >> k & 1u) != 0 && !heldByAnother(was.note, k))
				who->lift(k, was.note, strength);
	}

	void Seat::startLine(int key, double strength, const StepTouch &touch)
	{
		endLine();
		press(Player::Line, key, strength, touch);
		line = key;
	}

	void Seat::slideLine(int key, double strength, const StepTouch &touch)
	{
		if (line != NO_KEY && line != key)
		{
			auto &from = held(Player::Line, line);
			const unsigned pieces = piecesOf(key);
			bool slid = from.pieces != 0 && from.pieces == pieces;
			for (int k = 0; slid && k < plan.count; ++k)
				slid = (pieces >> k & 1u) == 0 || who->slide(k, from.note, key);
			if (slid)
			{
				from = {};
				held(Player::Line, key) = {key, pieces};
				line = key;
				return;
			}
		}
		startLine(key, strength, touch);
	}

	void Seat::endLine()
	{
		if (line != NO_KEY)
			lift(Player::Line, std::exchange(line, NO_KEY));
	}

	void Seat::setPedal(double lift)
	{
		if (who)
			who->setPedal(lift);
	}

	void Seat::setHand(double HandControls::*control, double value)
	{
		hand.*control = value;
		if (who)
			who->setHand(hand);
	}

	void Seat::setKeyPressure(int key, double amount)
	{
		const auto &down = held(Player::Hand, key);
		for (int k = 0; who != nullptr && k < plan.count; ++k)
			if ((down.pieces >> k & 1u) != 0)
				who->setKeyPressure(k, down.note, amount);
	}

	void Seat::render(const TransportState &transport, int count)
	{
		at = 0;
		silent = who == nullptr || who->resting();
		if (silent)
			return;
		double *out[place::MOST_PIECES];
		for (int k = 0; k < place::MOST_PIECES; ++k)
		{
			out[k] = sound[k];
			std::fill_n(sound[k], count, 0.0);
		}
		who->render(transport, out, count);
	}

	void Seat::read(int place, double level, SpotSignals &out)
	{
		// The same safety net as the modules': an instrument that runs away is silenced, it never reaches the room.
		for (int k = 0; !silent && k < plan.count; ++k)
			if (!(std::abs(sound[k][at]) < MODULE_DIVERGENCE_LIMIT))
			{
				who->reset();
				silent = true;
			}
		for (int k = 0; k < place::pieces(place); ++k)
		{
			auto &way = ways[static_cast<std::size_t>(k)];
			const double gain = way.level.toward(way.levelGoal, mixer::GATE_SMOOTHING);
			const double left = way.left.toward(way.leftGoal, mixer::GATE_SMOOTHING), right = way.right.toward(way.rightGoal, mixer::GATE_SMOOTHING);
			const double x = silent ? 0.0 : sound[k][at] * level;
			const int s = place::spot(place, k);
			out.source[s] = x * gain;
			out.left[s] = x * left;
			out.right[s] = x * right;
		}
		++at;
	}

	double Seat::sounding() const
	{
		double sum = 0.0;
		for (int k = 0; !silent && at > 0 && k < plan.count; ++k)
			sum += sound[k][at - 1];
		return sum;
	}
}
