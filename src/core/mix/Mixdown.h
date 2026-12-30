// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include "core/engine/EasedValue.h"
#include "core/gestures/GesturePlayer.h"
#include "core/engine/GlidingValue.h"
#include "core/mix/MixerConstants.hpp"
#include "core/mix/OutputStage.h"
#include "core/modules/PlaceConstants.hpp"
#include "core/room/RoomDSP.h"
#include "models/mix/MixLevels.hpp"
#include "models/modules/Model.hpp"
#include "models/engine/ModuleSignals.hpp"
#include "models/mix/OutputBuses.hpp"
#include "models/engine/SpotSignals.hpp"

namespace instrument
{
	// What stands between the instruments and the ear, whatever they are: the fader and the mute of each place, the room around
	// them all, the master and its never-clipping stage, and the separate output of each place for the host (dry, or in the same
	// room alone).
	class Mixdown
	{
	public:
		void prepare(double sampleRate, unsigned stems);
		void showMeters(bool visible) { metersVisible.store(visible, std::memory_order_relaxed); }
		void reset(); // no allocation
		void configure(const Model &model);
		void setLevels(const MixLevels &moved);
		// The places the mixer leaves heard, one bit each: the others fade out, and still shake their neighbours.
		void setHeard(unsigned places) { heard = places; }
		void landFaders(); // where they go, at once: nothing sounds
		void landGates();

		// A note of a module leaves from the spot its key gives it, when the keys place themselves in the room.
		void attack(int voice, int module);
		void emit(int voice, int module, double note, double mono, double left, double right);

		void beginBlock();
		void endBlock(); // the meters move
		// One sample: the faders move, then the places are mixed.
		void advance();
		void moveSources(const Model &model, double ppq, double bpm, double barQuarters);
		double level(int place) const { return faders[place].current(); }
		double gate(int place) const { return gates[place].current(); }
		double inputUnits() const { return headroom; } // of a voice, or of a place: what brings it to the scale of an audio input
		double masterGain() const { return headroom * master.current(); }
		// `notes` leave from the spots of their keys or of their module, `boards` and `others` from their own.
		void mix(const ModuleSignals &notes, const ModuleSignals &boards, const SpotSignals &others, const OutputBuses &buses, int sample);
		// Everything it still holds is dropped, the faders stay: something fed it more than anything sane can.
		void clear();

		const double *power() const { return blockPower.data(); } // of each place over the block, before the master
		float peakLeft(int place) const { return peaksLeft[static_cast<std::size_t>(place)].load(); }
		float peakRight(int place) const { return peaksRight[static_cast<std::size_t>(place)].load(); }
		float masterPeakLeft() const { return masterLeft.load(); }
		float masterPeakRight() const { return masterRight.load(); }

	private:
		template <class Action>
		void eachRoom(Action action)
		{
			action(room);
			for (auto &stem : stemRooms)
				if (stem)
					action(*stem);
		}
		void measure(double left, double right);
		void peak(int p, double l, double r);
		double gateTarget(int place) const { return (heard >> place & 1u) != 0 ? 1.0 : 0.0; }
		double masterTarget() const;
		void writeStem(int place, const ModuleSignals &notes, const ModuleSignals &boards, const SpotSignals &others, double left, double right,
					   const OutputBuses &buses, int sample);
		static void silenceIfBroken(OutputStage &stage, RoomDSP *feedingRoom, double &left, double &right);

		RoomDSP room;
		GesturePlayer motion;
		int motionCountdown = 0;
		double rate = 0.0;
		// The same room around one place alone, for each separate output the host has enabled: their sum is the main mix before its
		// output stage. Dry until its place asks for the room.
		std::unique_ptr<RoomDSP> stemRooms[place::COUNT];
		std::atomic<bool> metersVisible{false};
		bool metering = false;
		SpotSignals direct;
		std::array<double, place::COUNT> envelope{};
		double release = 0.0;
		OutputStage output, stemOutputs[place::COUNT];
		bool prepared = false;
		int spots = NUM_MODULES, places = NUM_MODULES; // those that sound, first to last
		SpotSignals sent; // to the room
		unsigned heard = place::EVERY;
		GlidingValue gates[place::COUNT];
		EasedValue faders[place::COUNT], master;
		double levels[place::COUNT]{}; // where the faders go: a level that moves never steps
		double masterLevel = 0.0, autoGain = 1.0, masterGoal = 1.0;
		double headroom = 1.0;
		double keyMix = 0.0, stemKeyMix[place::COUNT]{}; // the share of the notes whose keys place them

		std::array<double, place::COUNT> blockPower{};
		float blockLeft[place::COUNT]{}, blockRight[place::COUNT]{}, blockMasterLeft = 0.0f, blockMasterRight = 0.0f;
		std::array<std::atomic<float>, place::COUNT> peaksLeft{}, peaksRight{};
		std::atomic<float> masterLeft{0.0f}, masterRight{0.0f};
	};
}
