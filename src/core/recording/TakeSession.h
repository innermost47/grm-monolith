// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_data_structures/juce_data_structures.h>
#include "core/recording/TakeEdit.h"
#include "core/recording/TakePeaks.h"
#include "core/recording/TakePlayer.h"
#include "models/recording/TakeAct.hpp"
#include "models/recording/TakeSight.hpp"

namespace instrument
{
	// The take that is open in the editor: what is made of it, how it is looked at, what is heard. It outlives the window. Every
	// gesture ends here, whether it comes from a button, a key or the picture. Message thread.
	class TakeSession
	{
	public:
		using Stretch = TakeEdit::Stretch;
		TakeSession(TakePlayer &player, juce::PropertySet &settings);

		bool open(const juce::File &take); // false when it is no sound that can be read
		void close();					   // what was made of it is kept beside it
		bool isOpen() const { return take != juce::File(); }
		const juce::File &file() const { return take; }
		bool isThere() const { return there; } // its file, on its disk
		// With each picture. `held`: a hand is on the take, that does not turn its pages.
		void tick(bool held);

		bool can(TakeAct act) const;
		bool is(TakeAct act) const;
		bool act(TakeAct act); // false when it cannot
		juce::String whyNoBars() const;

		void choose(Stretch stretch);  // empty: nothing
		void chosen();				   // the hand has let go of it
		void stand(std::int64_t at);   // the playhead; it is heard from there when it plays
		void look(std::int64_t from, std::int64_t span);
		void zoom(double by, std::int64_t around);
		void touch(std::int64_t at);   // chooses the clip that is there, or brings it back
		void grabFades();
		void fade(TakeFades fades);
		void releaseFades();
		void dropFades(); // as they were when they were grabbed
		std::int64_t magnet(std::int64_t at, std::int64_t within) const; // to the nearest bar, when they are shown

		// From the list: that take, as it was left; again, it stops.
		void listen(const juce::File &which);
		juce::String rename(const juce::File &which, const juce::String &name, juce::File &renamed); // what to say, empty when it is done
		juce::String remove(const juce::File &which);

		const TakeEdit &edit() const { return made; }
		const TakeSight &sight() const { return seen; }
		const TakeTempo &tempo() const { return bars; }
		const TakePeaks *peaks() const { return shape.get(); }
		double rate() const { return framesPerSecond; }
		double seconds(std::int64_t frames) const { return static_cast<double>(frames) / framesPerSecond; }
		std::int64_t heard() const { return seen.original ? made.frames() : made.heard(); }
		std::int64_t playhead() const;
		bool isPlaying() const { return plays; }
		const juce::String &problem() const { return trouble; }
		void say(const juce::String &problem);
		int version() const { return changes; } // grows with what is seen of it, but for the playhead
		int files() const { return written; }	// grows when a list of takes must be read again

	private:
		std::shared_ptr<const TakeProgram> program() const;
		void play(std::int64_t from); // in what is heard
		void pause();
		void again(std::int64_t at); // what is heard has changed while it plays
		bool changed(bool did);
		void save();
		void letGo(const juce::File &which);
		std::int64_t shortest() const { return juce::jmin<std::int64_t>(made.length(), static_cast<std::int64_t>(CLOSEST * framesPerSecond)); }
		bool kept(const char *key, bool usual) const { return settings.getBoolValue(key, usual); }

		static constexpr double CLOSEST = 0.5, SHORTEST_LOOP = 0.02; // s
		static constexpr double ZOOM = 0.6, ROOM = 0.08;			 // of a button; around a stretch that fills the view
		static constexpr int LOOK_FRAMES = 60;						 // how often its file is looked for
		static constexpr const char *FOLLOW_KEY = "takeFollow", *BARS_KEY = "takeBars", *ALONE_KEY = "takeAlone";

		TakePlayer &player;
		juce::PropertySet &settings;
		juce::File take;
		TakeEdit made;
		TakeSight seen;
		TakeTempo bars;
		std::unique_ptr<TakePeaks> shape;
		double framesPerSecond = 48000.0;
		std::int64_t began = 0; // where it was asked to play from
		bool plays = false, there = true;
		bool wide = true; // all of it is in sight, and stays so when its length changes
		juce::String trouble;
		int changes = 0, written = 0, ticks = 0;
	};
}
