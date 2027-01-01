// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/midi/MidiLinks.h"
#include "core/midi/MidiRoutes.h"
#include "models/midi/MidiButton.hpp"

namespace instrument
{
	// Which pads, or which controllers, press which button. A pad may press several buttons without playing its note, and a button have several pads.
	// The interface links, the audio thread asks; nothing is locked between them.
	class MidiButtons
	{
		template <class All>
		static auto &at(All &all, int button) { return all[static_cast<std::size_t>(button)]; } // before whoever calls it: its type is read from here

	public:
		explicit MidiButtons(MidiRoutes &itsRoutes);

		// Audio thread. Learning consumes the stroke without pressing any button.
		bool take(int source, const juce::MidiMessage &message, midibutton::Presses &presses, bool learningParameter);
		static int packed(int source, const juce::MidiMessage &message);
		static bool isControl(int link); // a CC, rather than a note
		static int numberOf(int link);
		static int channelOf(int link); // from 1
		static int sourceOf(int link);	// as it was saved (MidiRoutes)
		static int withoutSource(int link);
		static int withSource(int link, int source);
		bool same(int link, int heard) const;
		void writeLink(juce::XmlElement &xml, int link) const;
		int readLink(const juce::XmlElement &xml) const;
		juce::String describe(int link, bool detailed) const;

		// Interface.
		// Publish the destination and its proposed mode together. Cancelling leaves the saved mode alone.
		void learn(int button, bool trigger) { learning.store(button + (trigger ? midibutton::COUNT : 0)); }
		void cancel() { learning.store(midibutton::NONE); }
		int learned() const { return learning.load() % midibutton::COUNT; } // the one that waits for its pad, or NONE
		bool isLinked(int button) const { return links.firstOf(button) >= 0; }
		const std::atomic<unsigned> &strikes(int button) const { return at(pressesSeen, button); }
		int count() const; // of the buttons that have one
		std::vector<int> controlsOf(int button) const { return links.controlsOf(button); }
		void forget(int button) { links.forget(button); }
		void forget(int button, int control) { links.remove({button, control}); }
		void rebind(int from, int to) { links.rebind(from, to); }
		void clear();
		// Trigger: it is on while the pad is held, the dice throw once a hit. Latch: a hit turns it over, the dice throw at every loop.
		bool triggers(int button) const { return at(follows, button).load(); }
		void setTriggers(int button, bool on) { at(follows, button).store(on); }
		juce::String padOf(int button) const; // "C1, channel 10, Launchpad"; "and" between several

		static juce::String idOf(int button);	// for a session
		static juce::String nameOf(int button); // for the artist

		struct Links
		{
			std::vector<MidiLink> pads;
			std::array<bool, midibutton::COUNT> triggers{};
			bool operator==(const Links &o) const { return pads == o.pads && triggers == o.triggers; }
		};
		Links all() const;
		void set(const Links &links);
		void write(juce::XmlElement &parent) const;
		void read(const juce::XmlElement &parent); // after a clear()

	private:
		static constexpr int NOTHING = -1;
		MidiRoutes &routes;
		MidiLinks links; // packed
		std::array<std::atomic<bool>, midibutton::COUNT> follows; // see triggers()
		std::atomic<int> learning{midibutton::NONE};
		// Audio thread: the value each link was left at.
		struct Left { MidiLink link; int value = 0; };
		std::array<Left, MidiLinks::ROOM> last{};
		bool isHeld(int button, int besides) const; // by another of its pads
		std::array<std::atomic<unsigned>, midibutton::COUNT> pressesSeen{}; // observed independently by each open view
	};
}
