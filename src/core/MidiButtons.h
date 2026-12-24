// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/MidiRoutes.h"
#include "models/MidiButton.hpp"

namespace instrument
{
	// Which pad, or which controller, presses which button. A message that presses a button does nothing else: its note is not played.
	// The interface links, the audio thread asks; nothing is locked between them.
	class MidiButtons
	{
	public:
		explicit MidiButtons(MidiRoutes &itsRoutes);

		// Audio thread. Whether the message was for a button: `press` says what it did, if anything.
		bool take(int source, const juce::MidiMessage &message, midibutton::Press &press);
		void release(int source, const juce::MidiMessage &message); // something else learns it

		// Interface.
		void learn(int button) { learning.store(button); }
		void cancel() { learning.store(midibutton::NONE); }
		int learned() const { return learning.load(); } // the one that waits for its pad, or NONE
		bool isLinked(int button) const { return at(links, button).load() >= 0; }
		int count() const;
		void forget(int button) { at(links, button).store(NOTHING); }
		void clear();
		// Trigger: it is on while the pad is held, the dice throw once a hit. Latch: a hit turns it over, the dice throw at every loop.
		bool triggers(int button) const { return at(follows, button).load(); }
		void setTriggers(int button, bool on) { at(follows, button).store(on); }
		juce::String padOf(int button) const; // "C1, channel 10, Launchpad"

		static juce::String idOf(int button);	// for a session
		static juce::String nameOf(int button); // for the composer

		struct Links
		{
			std::array<int, midibutton::COUNT> pads{};
			std::array<bool, midibutton::COUNT> triggers{};
			bool operator==(const Links &o) const { return pads == o.pads && triggers == o.triggers; }
		};
		Links all() const;
		void set(const Links &links);
		void write(juce::XmlElement &parent) const;
		void read(const juce::XmlElement &parent); // after a clear()

	private:
		static constexpr int NOTHING = -1;
		template <class All>
		static auto &at(All &all, int button) { return all[static_cast<std::size_t>(button)]; }
		static int packed(int source, const juce::MidiMessage &message);
		static bool same(int link, int heard);
		MidiRoutes &routes;
		std::array<std::atomic<int>, midibutton::COUNT> links;	   // packed, NOTHING for none
		std::array<std::atomic<bool>, midibutton::COUNT> follows; // see triggers()
		std::atomic<int> learning{midibutton::NONE};
		std::array<int, midibutton::COUNT> last{}; // audio thread: the value it was left at
	};
}
