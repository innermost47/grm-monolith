// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/mix/Mixdown.h"
#include "core/room/DirectPathDesign.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	void Mixdown::prepare(double sampleRate, unsigned stems)
	{
		rate = sampleRate;
		motion.reset();
		motionCountdown = 0;
		headroom = std::pow(10.0, MASTER_HEADROOM_DB / DB_PER_AMPLITUDE_DECADE);
		release = std::exp(-1.0 / (sampleRate * mixer::METER_MEMORY_SECONDS));
		envelope.fill(0.0);
		for (int p = 0; p < place::COUNT; ++p)
			if ((stems >> p & 1u) == 0)
				stemRooms[p].reset();
			else if (!stemRooms[p])
				stemRooms[p] = std::make_unique<RoomDSP>();
		eachRoom([sampleRate](RoomDSP &r) { r.prepare(sampleRate); });
		output.prepare(sampleRate);
		for (auto &stem : stemOutputs)
			stem.prepare(sampleRate);
		landGates();
		prepared = true;
	}

	void Mixdown::clear()
	{
		envelope.fill(0.0);
		if (prepared)
			eachRoom([](RoomDSP &r) { r.reset(); });
		output.reset();
		for (auto &stem : stemOutputs)
			stem.reset();
	}

	void Mixdown::reset()
	{
		clear();
		motion.reset();
		motionCountdown = 0;
		landGates();
		beginBlock();
		endBlock();
	}

	void Mixdown::configure(const Model &model)
	{
		for (int p = 0; p < place::COUNT; ++p)
			levels[p] = model.place(p).outMix;
		masterLevel = model.masterLevel;
		autoGain = model.masterAutoGain;
		masterGoal = masterTarget();
		room.applyConfig(model.room);
		spots = room.listening();
		places = std::min(spots, place::COUNT);
		room.keyRenderer().configure(model.roomKeys);
		for (int p = 0; p < place::COUNT; ++p)
			if (auto *stem = stemRooms[p].get())
			{
				stem->applyConfig(model.room, model.place(p).stemInRoom);
				stem->keyRenderer().configure(model.roomKeys, model.place(p).stemInRoom);
			}
	}

	void Mixdown::moveSources(const Model &model, double ppq, double bpm, double barQuarters)
	{
		if (!prepared || --motionCountdown > 0)
			return;
		motionCountdown = LFO_CONTROL_INTERVAL_SAMPLES;
		const auto &plan = model.gestures;
		motion.advance(plan, [&model](int g) -> const LfoParams & { return model.modules[g / LFOS_PER_MODULE].lfoAt(g % LFOS_PER_MODULE); },
			LFO_CONTROL_INTERVAL_SAMPLES / rate, ppq, bpm, barQuarters);
		const RoomGeometry geometry(model.room.width);
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			if (!(plan.movingPlaces & (1u << m)))
				continue;
			const auto i = static_cast<std::size_t>(m);
			const auto &place = model.modules[m];
			const double pan = DirectPathDesign::movingPan(place.pan, motion.given(plan.pan[i]).value_or(0.0));
			const double metres = DirectPathDesign::movingDistance(place.distance, motion.given(plan.distance[i]).value_or(0.0));
			const double distance = DirectPathDesign::distance(geometry, metres, pan);
			room.move(m, distance, rate);
			if (auto *stem = stemRooms[m].get())
				stem->move(m, distance, rate);
		}
	}

	void Mixdown::setLevels(const MixLevels &moved)
	{
		std::copy_n(moved.places, place::COUNT, levels);
		masterLevel = moved.master;
		masterGoal = masterTarget();
	}

	double Mixdown::masterTarget() const { return std::pow(10.0, masterLevel / DB_PER_AMPLITUDE_DECADE) * autoGain; }

	void Mixdown::landFaders()
	{
		for (int p = 0; p < place::COUNT; ++p)
			faders[p].snap(levels[p]);
		master.snap(masterGoal);
	}

	void Mixdown::landGates()
	{
		for (int p = 0; p < place::COUNT; ++p)
			gates[p].snap(gateTarget(p));
	}

	void Mixdown::attack(int voice, int module)
	{
		eachRoom([&](RoomDSP &r) { r.keyRenderer().attack(voice, module); });
	}

	void Mixdown::emit(int voice, int module, double note, double mono, double left, double right)
	{
		if (const double gain = headroom * keyMix; prepared && gain > 0.0)
			room.keyRenderer().emit(voice, module, note, mono * gain, left * gain, right * gain);
		if (const double gain = stemKeyMix[module]; stemRooms[module] && gain > 0.0)
			stemRooms[module]->keyRenderer().emit(voice, module, note, mono * gain, left * gain, right * gain);
	}

	void Mixdown::beginBlock()
	{
		metering = metersVisible.load(std::memory_order_relaxed);
		if (!metering)
			envelope.fill(0.0);
		blockPower.fill(0.0);
		std::fill_n(blockLeft, place::COUNT, 0.0f);
		std::fill_n(blockRight, place::COUNT, 0.0f);
		blockMasterLeft = blockMasterRight = 0.0f;
	}

	void Mixdown::endBlock()
	{
		for (std::size_t p = 0; p < peaksLeft.size(); ++p)
		{
			peaksLeft[p].store(blockLeft[p]);
			peaksRight[p].store(blockRight[p]);
		}
		masterLeft.store(blockMasterLeft);
		masterRight.store(blockMasterRight);
	}

	void Mixdown::advance()
	{
		for (int p = 0; p < places; ++p)
		{
			gates[p].toward(gateTarget(p), mixer::GATE_SMOOTHING);
			faders[p].toward(levels[p], mixer::GATE_SMOOTHING);
			stemKeyMix[p] = stemRooms[p] ? headroom * stemRooms[p]->keyRenderer().beginSample() : 0.0;
		}
		master.toward(masterGoal, mixer::GATE_SMOOTHING);
		keyMix = room.keyRenderer().beginSample();
	}

	// Safety net behind the modules' own: a value that is not finite never stays in the room or the output stage,
	// it costs one silent sample instead of silencing the plugin for good.
	void Mixdown::silenceIfBroken(OutputStage &stage, RoomDSP *feedingRoom, double &left, double &right)
	{
		if (std::isfinite(left) && std::isfinite(right))
			return;
		stage.reset();
		if (feedingRoom != nullptr)
			feedingRoom->reset();
		left = right = 0.0;
	}

	void Mixdown::writeStem(int place, const ModuleSignals &notes, const ModuleSignals &boards, const SpotSignals &others, double left, double right,
							const OutputBuses &buses, int sample)
	{
		if (auto *around = stemRooms[place].get())
		{
			SpotSignals alone;
			if (place::isModule(place))
			{
				// What the keys do not place themselves, like the main mix.
				const double manual = headroom - stemKeyMix[place];
				alone.source[place] = notes.source[place] * manual + boards.source[place] * headroom;
				alone.left[place] = notes.left[place] * manual + boards.left[place] * headroom;
				alone.right[place] = notes.right[place] * manual + boards.right[place] * headroom;
			}
			else
				for (int piece = 0; piece < place::pieces(place); ++piece)
					if (const int s = place::spot(place, piece); s < spots)
					{
						alone.source[s] = others.source[s] * headroom;
						alone.left[s] = others.left[s] * headroom;
						alone.right[s] = others.right[s] * headroom;
					}
			around->process(alone, left, right);
			left *= master.current();
			right *= master.current();
		}
		stemOutputs[place].process(left, right, left, right);
		silenceIfBroken(stemOutputs[place], stemRooms[place].get(), left, right);
		buses.placeLeft[place][sample] = static_cast<float>(left);
		if (buses.placeRight[place] != nullptr)
			buses.placeRight[place][sample] = static_cast<float>(right);
	}

	void Mixdown::measure(double left, double right)
	{
		// Only the shared reflections need estimating. Subtract the actual direct paths, including key arrivals.
		for (int s = place::COUNT; s < spots; ++s)
		{
			const int p = place::placeOf(s);
			direct.left[p] += direct.left[s];
			direct.right[p] += direct.right[s];
			direct.source[p] += direct.source[s];
		}
		double total = 0.0;
		for (int p = 0; p < places; ++p)
		{
			left -= direct.left[p];
			right -= direct.right[p];
			auto &level = envelope[static_cast<std::size_t>(p)];
			level = std::max({level * release, std::abs(direct.source[p]), std::abs(direct.left[p]), std::abs(direct.right[p])});
			if (level < ROOM_REST_LEVEL)
				level = 0.0;
			total += level;
		}
		const double scale = total > 0.0 ? 1.0 / total : 0.0;
		for (int p = 0; p < places; ++p)
		{
			const double share = envelope[static_cast<std::size_t>(p)] * scale;
			peak(p, (direct.left[p] + share * left) * master.current(), (direct.right[p] + share * right) * master.current());
		}
	}

	void Mixdown::peak(int p, double l, double r)
	{
		blockLeft[p] = std::max(blockLeft[p], static_cast<float>(std::abs(l)));
		blockRight[p] = std::max(blockRight[p], static_cast<float>(std::abs(r)));
	}

	void Mixdown::mix(const ModuleSignals &notes, const ModuleSignals &boards, const SpotSignals &others, const OutputBuses &buses, int sample)
	{
		// Keep dry levels for the engine and separate host outputs.
		double left[place::COUNT]{}, right[place::COUNT]{};
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			left[m] = notes.left[m] + boards.left[m];
			right[m] = notes.right[m] + boards.right[m];
		}
		for (int s = NUM_MODULES; s < spots; ++s)
		{
			left[place::placeOf(s)] += others.left[s];
			right[place::placeOf(s)] += others.right[s];
		}
		const double atOutput = masterGain(), unmastered = 1.0 / (master.current() * master.current());
		for (int p = 0; p < places; ++p)
		{
			const double l = left[p] * atOutput, r = right[p] * atOutput;
			if (!metering)
				peak(p, l, r);
			blockPower[static_cast<std::size_t>(p)] += (l * l + r * r) * unmastered;
			if (buses.hasStem(p))
				writeStem(p, notes, boards, others, l, r, buses, sample);
		}

		const double manual = headroom * (1.0 - keyMix);
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			sent.source[m] = notes.source[m] * manual + boards.source[m] * headroom;
			sent.left[m] = notes.left[m] * manual + boards.left[m] * headroom;
			sent.right[m] = notes.right[m] * manual + boards.right[m] * headroom;
		}
		for (int s = NUM_MODULES; s < spots; ++s)
		{
			sent.source[s] = others.source[s] * headroom;
			sent.left[s] = others.left[s] * headroom;
			sent.right[s] = others.right[s] * headroom;
		}
		double l, r;
		room.process(sent, l, r, metering ? &direct : nullptr);
		if (metering)
			measure(l, r);
		double outLeft, outRight;
		output.process(l * master.current(), r * master.current(), outLeft, outRight);
		silenceIfBroken(output, &room, outLeft, outRight);
		const float a = static_cast<float>(outLeft), b = buses.mainRight != nullptr ? static_cast<float>(outRight) : a;
		buses.mainLeft[sample] = a;
		if (buses.mainRight != nullptr)
			buses.mainRight[sample] = b;
		blockMasterLeft = std::max(blockMasterLeft, std::abs(a));
		blockMasterRight = std::max(blockMasterRight, std::abs(b));
	}
}
