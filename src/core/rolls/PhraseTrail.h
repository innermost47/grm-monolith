// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "core/feel/FeelConstants.hpp"
#include "models/feel/AttackTrace.hpp"

namespace instrument
{
	// A rolling history on the performance clock. Held notes cannot be evicted by a busy passage.
	class PhraseTrail
	{
	public:
		void clear()
		{
			for (auto &slot : keys)
				slot.start.store(-1.0);
			count.store(0);
			sustained = false;
			voices = 0;
		}

		void press(const AttackMoment &note)
		{
			auto &slot = keys[static_cast<std::size_t>(note.key)];
			if (auto old = slot.read(); old.start >= 0.0 && old.end < 0.0)
				finish(slot, old, note.start);
			slot.publish(note);
			++voices;
		}

		void lift(int key, double at)
		{
			auto &slot = keys[static_cast<std::size_t>(key)];
			auto note = slot.read();
			if (note.start < 0.0 || note.end >= 0.0 || note.lifted >= 0.0)
				return;
			note.lifted = at;
			if (sustained)
				slot.publish(note);
			else
				finish(slot, note, at);
		}

		void pedal(bool down, double at, bool all = false)
		{
			if (all || (sustained && !down))
				for (auto &slot : keys)
				{
					auto note = slot.read();
					if (note.start >= 0.0 && note.end < 0.0 && (all || note.lifted >= 0.0))
						finish(slot, note, at);
				}
			sustained = down;
		}

		bool held() const { return voices > 0; } // audio thread
		AttackMoment last(int key) const { return keys[static_cast<std::size_t>(key)].read(); }
		template <typename Visit>
		void visit(double since, Visit &&visitNote) const
		{
			const auto size = count.load();
			for (std::uint64_t i = 0; i < size && i < past.size(); ++i)
			{
				const auto note = past[(size - i - 1) % past.size()].read();
				if (note.start < 0.0)
					continue;
				if (note.end < since)
					break;
				visitNote(note);
			}
			for (const auto &key : keys)
				if (auto note = key.read(); note.start >= 0.0 && note.end < 0.0)
					visitNote(note);
		}

	private:
		void finish(AttackTrace &slot, AttackMoment note, double at)
		{
			note.end = at;
			slot.publish(note);
			const auto index = count.load();
			past[index % past.size()].publish(note);
			count.store(index + 1);
			--voices;
		}
		std::array<AttackTrace, MIDI_KEY_COUNT> keys{};
		std::array<AttackTrace, feel::HISTORY> past{};
		std::atomic<std::uint64_t> count{0};
		bool sustained = false;
		int voices = 0;
	};
}
