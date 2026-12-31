// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/PlaceSolver.h"
#include <algorithm>
#include <cmath>
#include <tuple>
#include "core/room/DirectPathDesign.h"
#include "core/room/EarlyReflectionDesign.h"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/mix/InputConstants.hpp"
#include "core/feel/MirrorConstants.hpp"
#include "core/feel/answer/ExchangeConstants.hpp"
#include "core/mix/MixerConstants.hpp"
#include "core/modules/ModulePower.hpp"
#include "core/midi/NoteDelayConstants.hpp"
#include "core/midi/TouchConstants.hpp"
#include "core/player/HesitationConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/modules/PlayerConstants.hpp"
#include "core/strings/StringRules.hpp"

namespace instrument
{
	namespace
	{
		int whole(const Settings &s, const std::string &id, int fallback = 0) { return static_cast<int>(std::lround(s.get(id, static_cast<float>(fallback)))); }

		bool isTanpura(const Settings &s, const std::string &p)
		{
			const int body = power::soundingBody(s.get(p + power::ID, 1.0f), whole(s, p + "geom"));
			return strings::isTanpura(strings::present(body, whole(s, p + "keytrack") != 0), whole(s, p + "string_set"));
		}
	}

	void PlaceSolver::read(const Settings &s, const std::string &p, PlaceParams &place)
	{
		place.keyboardEnabled = s[p + "keyboard"] >= 0.5f;
		std::tie(place.lowKey, place.highKey) = std::minmax(whole(s, p + keyrange::LOW_ID), whole(s, p + keyrange::HIGH_ID));
		place.keyShift = OCTAVE_SEMITONES * (whole(s, p + keyrange::OCTAVE_ID) - keyrange::OCTAVES);
		place.sequencerEnabled = s.get(p + SEQ_ROUTE_ID, 1.f) >= 0.5f;
		place.feel = s.get(p + feel::ON, 0.0f) >= 0.5f && !isTanpura(s, p); // it keeps its own turn
		place.player = whole(s, p + player::ID);
		place.fillsBlank = s.get(p + feel::BLANK, 0.0f) >= 0.5f;
		place.feelRange = FeelRange::of(s.get(p + feel::LEAST_ID, feel::LEAST), s.get(p + feel::MIDDLE_ID, 0.5f), s.get(p + feel::MOST_ID, feel::MOST));
		place.loose = s.get(p + timing::LOOSE_ID, timing::LOOSE);
		place.mirror = s.get(p + mirror::ID, 0.0f) / mirror::SHARE;
		place.answers = s.get(p + exchange::ID, 0.0f);
		place.heed = s.get(p + feel::HEED_ID, 1.0f);
		place.influence = place.feel ? 1.0 : s.get(p + feel::INFLUENCE_ID, 1.0f); // the knob of whoever leads: it sleeps while it follows
		place.stemInRoom = s.get(p + STEM_ROOM_ID, 0.0f) >= 0.5f;
		place.noteDelay = s.get(p + notedelay::TIME_ID, 0.0f) / 1000.0;
		place.softerIsLater = s.get(p + notedelay::SOFTER_ID, 0.0f) >= 0.5f;
		const double weight = s.get(p + touch::WEIGHT_ID, 0.0f) / 100.0;
		place.touch = weight == 0.0 ? 1.0 : std::exp2(touch::WEIGHT_OCTAVES * weight);
		place.hesitation = s.get(p + hesitation::ID, 0.0f) / 100.0;
		place.outMix = mixer::levelOf(s, p);
		place.pan = s[p + "pan"];
		place.distance = s[p + "distance"];
		place.mouthKeys = whole(s, p + vocal::MOUTH_KEYS_ID) != 0 && whole(s, p + "exciter") == ExciterVoice && whole(s, p + vocal::STYLE_ID) == vocal::Words;
		place.wordKeys = !place.mouthKeys && s.get(p + vocal::WORD_KEYS_ID, 0.0f) >= 0.5f && whole(s, p + "exciter") == ExciterVoice && whole(s, p + vocal::STYLE_ID) == vocal::Words;
		place.tiesWords = s.get(p + vocal::TIED_KEYS_ID, 1.0f) >= 0.5f;
		place.restsWords = s.get(p + vocal::REST_LINE_ID, 1.0f) >= 0.5f;
	}

	SeatPlan PlaceSolver::readSeat(const Settings &s, int place)
	{
		SeatPlan seat;
		const auto prefix = ParameterRegistry::modulePrefix(place);
		if (input::external(place) && whole(s, prefix + input::SOURCE) > 0)
		{
			seat.source = whole(s, prefix + input::SOURCE);
			seat.listening = {FeelInput::amplitude(s.get(prefix + feel::SENSITIVITY, 0.0f)),
				FeelInput::amplitude(s.get(prefix + feel::THRESHOLD, feel::THRESHOLD_DB)), s.get(prefix + feel::CURVE, 1.0f), s.get(prefix + feel::TONE, feel::TONE_SHARE)};
			seat.place.influence = s.get(prefix + feel::INFLUENCE_ID, 1.0f);
			seat.compression = s[prefix + input::COMPRESSION];
			seat.count = 1;
			seat.place.outMix = mixer::levelOf(s, prefix);
			seat.stands[0].pan = seat.place.pan = s[prefix + "pan"];
			seat.stands[0].distance = seat.place.distance = s[prefix + "distance"];
			for (int m = 0; m < NUM_MODULES; ++m)
				seat.ties[m] = s[ParameterRegistry::couplingId(m, place)];
			return seat;
		}
		seat.count = std::clamp(whole(s, prefix + place::PIECES_ID), 0, place::pieces(place));
		if (seat.count == 0)
			return seat;
		read(s, prefix, seat.place);
		for (int k = 0; k < seat.count; ++k)
		{
			const auto id = prefix + place::PIECE_ID + std::to_string(k + 1) + "_";
			auto &stand = seat.stands[static_cast<std::size_t>(k)];
			stand.level = s.get(id + mixer::LEVEL_ID, 1.0f);
			stand.pan = std::clamp(seat.place.pan + s[id + "pan"], -1.0, 1.0);
			stand.distance = seat.place.distance + s[id + "distance"];
			std::tie(stand.lowKey, stand.highKey) = std::minmax(whole(s, id + keyrange::LOW_ID, MIDI_NOTE_MIN), whole(s, id + keyrange::HIGH_ID, MIDI_NOTE_MAX));
		}
		return seat;
	}

	RoomStands PlaceSolver::standsOf(const Model &model)
	{
		RoomStands stands;
		for (int m = 0; m < NUM_MODULES; ++m)
			stands.at[static_cast<std::size_t>(m)] = {model.modules[m].pan, model.modules[m].distance};
		for (int p = NUM_MODULES; p < place::COUNT; ++p)
			for (int k = 0; k < model.seat(p).count; ++k)
			{
				const int spot = place::spot(p, k);
				const auto &stand = model.seat(p).stands[static_cast<std::size_t>(k)];
				stands.at[static_cast<std::size_t>(spot)] = {stand.pan, stand.distance};
				stands.count = std::max(stands.count, spot + 1);
			}
		return stands;
	}

	void PlaceSolver::design(const RoomGeometry &geometry, double sampleRate, Model &model)
	{
		model.room.width = geometry.width();
		const auto stands = standsOf(model);
		DirectPathDesign::design(geometry, stands, sampleRate, model.room);
		EarlyReflectionDesign::designImages(geometry, stands, sampleRate, model.room);
	}
}
