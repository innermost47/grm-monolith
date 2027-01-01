// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <map>
#include <mutex>
#include <string>
#include "models/sequencer/PatternId.hpp"
#include "models/rolls/PhraseView.hpp"
#include "models/dice/TakeRules.hpp"
#include "core/engine/CoreConstants.hpp"
#include "core/modules/PlaceConstants.hpp"
#include "models/rolls/PhraseLanes.hpp"
#include "models/window/Look.hpp"
#include "models/room/RoomFraming.hpp"

namespace instrument
{
	enum class MainView { Overview, Focus, Stage, Gestures, Room, Look, Feel, Count }; // saved with the session: new ones at the end
	inline constexpr const char *MAIN_VIEW_NAMES[static_cast<int>(MainView::Count)] = {"Overview", "Focus", "Stage", "Gestures", "Room", "Look", "Feel"};
	enum class FocusSide { Gestures, Breath, Listens, Count };
	enum class FocusTopic { Sound, Source, Strings, Tarab, Chikari, Drum, Keys, Body, Drones, Mouth, Words, Throat, Count }; // saved too

	struct FocusPlace
	{
		static constexpr int UNOPENED = -1;
		std::atomic<int> topic{UNOPENED}, side{static_cast<int>(FocusSide::Gestures)};
		std::array<std::atomic<int>, static_cast<size_t>(FocusTopic::Count)> parts{};
	};

	// What the window shows, kept with the session: closing the window, the host's project or the Standalone finds it again.
	// Written by the interface, read by whichever thread saves the session.
	// The length the next note is written with: that of the last one a hand gave its length to, until another grid is chosen.
	struct NoteSize
	{
		std::atomic<double> length{0.0}, grid{0.0}; // quarters; 0: none yet
		void keep(double quarters, double snap)
		{
			length.store(quarters);
			grid.store(snap);
		}
		double next(double snap, double usual) const { return length.load() > 0.0 && grid.load() == snap ? length.load() : usual; }
	};

	struct ViewState
	{
		std::atomic<int> view{static_cast<int>(MainView::Overview)};
		std::atomic<bool> sequencer{true}, keyboard{false}, mixer{false}; // docked under the view
		// Heights chosen for what is docked, px, 0 for the usual one: the sequencer with its lanes, with every track folded, with a phrase open, with one track in detail, the others.
		std::atomic<int> stepsHeight{0}, linesHeight{0}, phraseHeight{0}, detailHeight{0}, keyboardHeight{0}, mixerHeight{0};
		std::atomic<bool> pagesFollow{true};			  // the pages of steps and the phrases of the lanes, the playhead
		std::atomic<bool> curvesHidden{false};			  // those of a phrase, under its notes
		std::atomic<bool> tuneAll{false};				  // the tuning column acts on every module
		std::atomic<bool> oneTrack{false};				  // the sequencer shows one of its tracks, whole, instead of them all
		std::atomic<bool> phraseWhole{false};			  // a phrase has the room of the view too
		std::atomic<bool> mouthShown{true};				  // beside the notes of a voice roll, with the sounds of a syllable
		std::atomic<bool> mouthFollows{true};			  // that mouth, whoever sings; else it stays on the syllable that is chosen
		std::atomic<bool> wordsShown{false};			  // in the same place, the words of the song instead
		std::atomic<bool> oneOctave{true};				  // the notes of a flute roll stand where the fingers are
		std::atomic<bool> padsHeard{true};				  // a pad sounds when it is clicked, and when it is changed
		std::atomic<bool> notesHeard{true};				  // those a hand writes, in the rolls and in the steps
		std::atomic<bool> bodyPlayed{false};			  // in Focus, a click on the drawing of a body sounds it; else it pulls its knobs
		std::atomic<bool> keyDistance{false};			  // over the keyboard: how far the modules stand, else the keys that play them
		std::atomic<bool> recordRewrites{false}; // otherwise overdub
		std::atomic<int> rewriteMode{static_cast<int>(RewriteMode::Bar)};
		std::atomic<bool> recordGrid{true};				  // and brings its notes to the grid of the track
		std::atomic<bool> mapping{false}; // beside the view, what the controllers move; a project never opens on it
		std::atomic<int> sceneBank{0};	// the page of scenes that is shown, and that pads reach
		std::atomic<int> module{0};		// the one Focus shows
		std::atomic<int> track{0};		// the one the sequencer works on
		std::array<FocusPlace, NUM_MODULES> focus{};
		std::atomic<unsigned> restored{0}; // a session may reopen the very same view and module
		std::atomic<int> roomSubject{0}, homeTab{0}, trackScroll{0};

		// Every view shows the module that is worked on, but Focus: there, its module and the track of the sequencer are two choices.
		void chooseTrack(int chosen)
		{
			track.store(chosen);
			if (shown() != MainView::Focus)
				module.store(chosen);
		}
		FocusPlace &focusOf(int index) { return focus[static_cast<size_t>(index)]; }

		std::array<std::atomic<int>, NUM_MODULES> gesture{}; // the selected gesture of each module
		std::array<std::atomic<int>, NUM_MODULES> foldedCurves{}; // of its phrases, one bit a lane (PhraseLanes)
		static_assert(PHRASE_LANES <= 31);
		enum class AirBoard { Usual, Open, Folded, Count }; // usual: open over a flute roll that has room, a line otherwise
		std::array<std::atomic<int>, NUM_MODULES> airBoards{}; // over the notes of whoever blows
		std::array<std::array<std::atomic<int>, PHRASE_LANES>, NUM_MODULES> curveHeights{}; // px of those that are open, 0 for the usual one
		enum class SungKeys { Never, Notes, Mouth, Words, Count }; // of a voice (core/modules/SungKeys)
		std::array<std::atomic<int>, NUM_MODULES> sungKeys{}, givenKeys{}; // as the artist chose them last, and as the sound came with them
		std::array<std::atomic<int>, place::PLAYED> cards{}; // of the Overview, open or folded (OpenCards)
		std::atomic<int> openTracks{0}; // of the sequencer (OpenTracks)
		std::array<std::atomic<int>, NUM_MODULES> laneCurveHeights{}; // embedded automation, px per track, zero for automatic
		mutable std::mutex rollMutex;
		std::map<PatternId, PhraseView> rollViews, laneViews; // full editor and embedded sequencer have independent zoom
		RoomFraming room;
		Look look;

		NoteSize noteSize; // of every roll

		std::atomic<int> inputStrip{-1}, beside{-1}; // UI only, outside the keyboard and sequencer selection
		std::atomic<int> masterBeside{-1};			  // the module that was shown when the master was chosen, -1 when it is not
		int mixPlace()
		{
			if (beside != module.load())
				inputStrip = -1;
			const int chosen = inputStrip.load();
			return chosen >= 0 ? chosen : module.load();
		}
		void choosePlace(int p)
		{
			if (p < NUM_MODULES)
				module.store(p);
			beside = module.load();
			inputStrip = p >= NUM_MODULES ? p : -1;
			masterBeside = -1;
		}
		// The mixer shows the master until another strip, or another module anywhere, is chosen. The other views keep their module.
		void chooseMaster() { masterBeside = module.load(); }
		bool showsMaster() const { return masterBeside.load() == module.load(); }

		std::atomic<bool> takeReturns{false}; // a session has just come: its take is still to be opened
		// The take that is open in the editor, from the folder of the recordings; empty when there is none.
		std::string openTake() const
		{
			const std::lock_guard<std::mutex> lock(takeMutex);
			return take;
		}
		void openTake(std::string name)
		{
			const std::lock_guard<std::mutex> lock(takeMutex);
			take = std::move(name);
		}

		MainView shown() const { return static_cast<MainView>(view.load()); }

	private:
		mutable std::mutex takeMutex;
		std::string take;
	};
}
