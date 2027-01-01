// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/engine/TrackParts.h"
#include <algorithm>
#include "core/drums/Drums.h"
#include "core/feel/AttackField.h"
#include "core/modules/PlayerPairs.h"
#include "core/player/speech/MouthTable.h"
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	unsigned TrackParts::drones() const
	{
		unsigned found = 0;
		for (int m = 0; m < NUM_MODULES; ++m)
			found |= model.modules[m].autoTanpura ? 1u << m : 0u;
		return found;
	}

	unsigned TrackParts::sounding() const
	{
		unsigned found = 0;
		for (int p = 0; p < place::PLAYED; ++p)
			found |= hasBody(p) ? 1u << p : 0u;
		return found;
	}

	bool TrackParts::hasBody(int p) const
	{
		return place::isModule(p) ? model.modules[p].geom != GEOM_OFF : seat(p).taken() && model.seat(p).count > 0;
	}

	unsigned TrackParts::spoken(int note) const { return MouthTable::keyOf(note).role != MouthKey::Role::Note ? mouths() : 0u; }

	unsigned TrackParts::mouths() const
	{
		unsigned found = 0;
		for (int m = 0; m < NUM_MODULES; ++m)
			found |= model.place(m).mouthKeys ? 1u << m : 0u;
		return found;
	}

	unsigned TrackParts::hearing(int note) const
	{
		unsigned found = 0;
		for (int p = 0; p < place::PLAYED; ++p)
			found |= model.place(p).hearsKey(note) ? 1u << p : 0u;
		return found;
	}

	bool TrackParts::pitched(int track, int key) const
	{
		if (!place::isModule(track))
			return false;
		const auto &voice = model.modules[track];
		return voice.keytrack && voice.drum == DrumFree && voice.jingles == JingleNone && sings(track, key) && !strikes(track, key);
	}

	bool TrackParts::fixed(int track) const
	{
		if (!place::isModule(track))
			return false;
		const auto &p = model.modules[track];
		return p.autoTanpura || p.holdsDrones || (p.geom == GEOM_STRING && p.stringSet == Tanpura);
	}

	bool TrackParts::acceptsStep(int i) const
	{
		if (i < 0 || i >= place::PLAYED)
			return false;
		return place::isModule(i) ? model.modules[i].sequencerEnabled && !model.modules[i].autoTanpura
								  : hasBody(i) && model.place(i).sequencerEnabled;
	}

	double TrackParts::openTo(int track) const
	{
		if (!place::isModule(track) || fixed(track) || !isImpulsive(model.modules[track].exciter))
			return 0.0;
		const auto id = score->runningPattern(track);
		return id.valid() && !score->phrases.forceLocked(id) && !score->phrases.drones(id) ? model.place(track).mirror : 0.0;
	}

	bool TrackParts::followsScore(int track) const
	{
		if (!transport.playing || !feel->hears(track) || !acceptsStep(track) || fixed(track) || !score->isAudible(track))
			return false;
		// A stopped track or an unlaunched scene is not an empty part.
		const auto id = score->runningPattern(track);
		return id.valid() && !score->phrases.notesLocked(id) && !(place::isModule(track) && model.modules[track].geom == GEOM_OFF);
	}

	bool TrackParts::isBlank(PatternId id) const
	{
		// Written attacks already supply their own articulation.
		if (score->phrases.enabled(id))
			return !score->phrases.hasNotes(id);
		const auto &steps = score->steps(id);
		return std::none_of(steps.begin(), steps.begin() + score->trackGrid(id).count(), [](const auto &step) { return step.gate.load(); });
	}

	bool TrackParts::canAnswer(int track) const { return model.place(track).fillsBlank && followsScore(track) && isBlank(score->runningPattern(track)); }

	bool TrackParts::follows() const { return feel != nullptr && score != nullptr && feel->performing(); }

	bool TrackParts::addsStrokes(int module) const { return follows() && place::isModule(module) && followsScore(module) && !isBlank(score->runningPattern(module)); }

	bool TrackParts::entersNext(int module) const
	{
		if (!follows() || !place::isModule(module) || !feel->hears(module) || !acceptsStep(module) || fixed(module) || !score->isAudible(module))
			return false;
		const auto &track = score->tracks[static_cast<std::size_t>(module)];
		const auto &body = model.modules[module];
		return track.requested.load() && !track.running.load() && body.geom != GEOM_OFF && (body.exciter == ExciterShake || Drums::playsStrokes(body));
	}

	unsigned TrackParts::handsOf(int module) const { return musicians().handsOf(module); }

	Players TrackParts::musicians() const
	{
		Players players;
		PlayerPairs::Parts parts{};
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			players.who[static_cast<std::size_t>(m)] = model.place(m).player;
			parts[static_cast<std::size_t>(m)] = PlayerPairs::partOf(model.modules[m].geom, model.modules[m].exciter, model.modules[m].drum);
		}
		return PlayerPairs::allowed(players, parts);
	}

	unsigned TrackParts::holdingDrones(unsigned droning) const
	{
		unsigned holding = 0;
		for (int m = 0; m < NUM_MODULES; ++m)
			if (score->isAudible(m) && hasBody(m))
			{
				const auto id = score->runningPattern(m);
				if (((droning >> m & 1u) != 0 && model.modules[m].autoTanpura) || (acceptsStep(m) && id.valid() && score->phrases.drones(id)))
					holding |= 1u << m;
			}
		return holding;
	}
}
