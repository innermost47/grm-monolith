// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/NetworkSolver.h"
#include "core/BodyDesigns.h"
#include "core/DrumConstants.hpp"
#include "core/Drums.h"
#include "core/LoadedHead.h"
#include "core/FluteConstants.hpp"
#include "core/GestureRouting.h"
#include "core/JingleConstants.hpp"
#include "core/KeyRangeConstants.hpp"
#include "core/MixerConstants.hpp"
#include "core/ModulePower.hpp"
#include "core/ShakeConstants.hpp"
#include "core/TemperamentConstants.hpp"
#include "core/TouchConstants.hpp"
#include "core/WheelConstants.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <tuple>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include "grm.hpp"
#include "core/CoreConstants.hpp"
#include "core/DirectPathDesign.h"
#include "core/EarlyReflectionDesign.h"
#include "core/MaterialLibrary.h"
#include "core/NoteDelayConstants.hpp"
#include "core/NoteMapSolver.h"
#include "core/PianoScaleSolver.h"
#include "core/SoundboardSolver.h"
#include "core/StringSetSolver.h"
#include "core/StringBridgeSolver.h"
#include "core/TarabSolver.h"
#include "core/SitarKeys.hpp"
#include "core/StringSetConstants.hpp"
#include "core/ChikariSolver.h"
#include "core/VocalSolver.h"
#include "core/MouthConstants.hpp"
#include "core/player/BreathConstants.hpp"
#include "core/PluckSolver.h"
#include "core/PluckConstants.hpp"
#include "core/MeendSolver.h"
#include "core/MeendConstants.hpp"
#include "core/DamperSolver.h"
#include "core/ParameterRegistry.h"
#include "core/RoomGeometry.h"
#include "core/RoomKeyConstants.hpp"
#include "core/RoomKeyDesign.h"
#include "core/SurfaceMaterialLibrary.h"
#include "core/topologies/TopologyRegistry.h"

namespace instrument
{
	namespace
	{
		int readChoice(const Settings &s, const std::string &id)
		{
			return static_cast<int>(std::lround(s[id]));
		}

		// Relative spread (1 sigma) to an uncertainty in dex (log10 units).
		// Seconds, from string `i` of a tanpura that plays by itself to the next one.
		double readGap(const Settings &s, const std::string &prefix, int i)
		{
			return std::max(courses::TANPURA_LEAST_GAP, static_cast<double>(s.get(prefix + courses::TANPURA_GAP_ID + std::to_string(i + 1), static_cast<float>(courses::TANPURA_GAPS[i]))));
		}

		double relativeToDex(double relative)
		{
			return std::log10(1.0 + relative);
		}

		std::string transmissionNode(int a, int b)
		{
			return "transmission_" + std::to_string(a) + "_" + std::to_string(b);
		}

		// Network-wide indices of one body's primitive nodes (grm::Values holds every node by global index).
		struct PrimitiveNodes
		{
			int density, young, thickness, size, tension;
		};

		BodyModuleParams withPrimitives(const BodyModuleParams &base, const PrimitiveNodes &n, const grm::Values &v)
		{
			BodyModuleParams q = base;
			q.density = v[n.density];
			q.young = v[n.young];
			q.thickness = v[n.thickness];
			q.size = v[n.size];
			q.tension = v[n.tension];
			return q;
		}
	}

	// What belongs to a place, whoever holds it.
	void NetworkSolver::readPlace(const Settings &s, const std::string &p, PlaceParams &place)
	{
		place.keyboardEnabled = s[p + "keyboard"] >= 0.5f;
		std::tie(place.lowKey, place.highKey) = std::minmax(readChoice(s, p + keyrange::LOW_ID), readChoice(s, p + keyrange::HIGH_ID));
		place.keyShift = OCTAVE_SEMITONES * (readChoice(s, p + keyrange::OCTAVE_ID) - keyrange::OCTAVES);
		place.sequencerEnabled = s.get(p + SEQ_ROUTE_ID, 1.f) >= 0.5f;
		place.stemInRoom = s.get(p + STEM_ROOM_ID, 0.0f) >= 0.5f;
		place.noteDelay = s.get(p + notedelay::TIME_ID, 0.0f) / 1000.0;
		place.softerIsLater = s.get(p + notedelay::SOFTER_ID, 0.0f) >= 0.5f;
		place.outMix = mixer::levelOf(s, p);
		place.pan = s[p + "pan"];
		place.distance = s[p + "distance"];
	}

	// The places after the modules, when something sits there. Moving the place moves its whole set: each instrument has its spot
	// around it, and its share of the keys.
	void NetworkSolver::readSeats(const Settings &s, Model &outModel)
	{
		for (int p = NUM_MODULES; p < place::COUNT; ++p)
		{
			const auto prefix = ParameterRegistry::modulePrefix(p);
			auto &seat = outModel.seats[static_cast<std::size_t>(p - NUM_MODULES)];
			seat = {};
			seat.count = std::clamp(readChoice(s, prefix + place::PIECES_ID), 0, place::pieces(p));
			if (seat.count == 0)
				continue;
			readPlace(s, prefix, seat.place);
			for (int k = 0; k < seat.count; ++k)
			{
				const auto id = prefix + place::PIECE_ID + std::to_string(k + 1) + "_";
				auto &stand = seat.stands[static_cast<std::size_t>(k)];
				stand.level = s.get(id + mixer::LEVEL_ID, 1.0f);
				stand.pan = std::clamp(seat.place.pan + s[id + "pan"], -1.0, 1.0);
				stand.distance = seat.place.distance + s[id + "distance"];
				std::tie(stand.lowKey, stand.highKey) = std::minmax(static_cast<int>(s.get(id + keyrange::LOW_ID, MIDI_NOTE_MIN)),
					static_cast<int>(s.get(id + keyrange::HIGH_ID, MIDI_NOTE_MAX)));
			}
		}
	}

	RoomStands NetworkSolver::standsOf(const Model &model)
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

	void NetworkSolver::readModuleParameters(const Settings &s, Model &outModel)
	{
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			const std::string p = ParameterRegistry::modulePrefix(i);
			auto &m = outModel.modules[i];

			m.geom = power::soundingBody(s.get(p + power::ID, 1.0f), readChoice(s, p + "geom"));
			m.material = readChoice(s, p + "material");
			m.exciter = readChoice(s, p + "exciter");
			m.pick = m.exciter == ExciterPluck ? PluckSolver::solve(readChoice(s, p + pluck::TOOL),
				readChoice(s, p + pluck::SPAN), readChoice(s, p + pluck::WIDTH)) : PluckPlan{};
			m.vocal = m.exciter == ExciterVoice
				? VocalSolver::solve(readChoice(s, p + vocal::STYLE_ID), readChoice(s, p + vocal::AIR_ID), static_cast<int>(s.get(p + vocal::THROAT_ID, 0.0f))) : VocalPlan{};
			m.harmonic = s[p + vocal::HARMONIC_ID];
			m.singer = static_cast<int>(s.get(p + vocal::SINGER_ID, SingerMan));
			m.breathing = static_cast<Breathing>(std::clamp(static_cast<int>(s.get(p + breath::PARAMETER, 0.0f)), 0, BREATHING_COUNT - 1));
			m.keytrack = s[p + "keytrack"] >= 0.5f;
			readPlace(s, p, m);
			if (!m.keytrack)
				m.keyShift = 0; // a body that keeps its own pitch, or a drum's strokes, has no octave to play in
			m.pitchOffset = s[p + "pitch"];
			m.size = s[p + "size"];
			m.thickness = s[p + "thickness"];
			m.tension = s[p + "tension"];
			m.drum = readChoice(s, p + drums::PARAMETER);
			LoadedHead::of(m.drum); // solved here, only read by the audio thread
			if (Drums::playsStrokes(m))
				for (int pad = 0; pad < DRUM_PADS; ++pad)
					m.pads[static_cast<size_t>(pad)] = {readChoice(s, p + ParameterRegistry::padId(pad, PAD_STROKE_ID)),
						s.get(p + ParameterRegistry::padId(pad, PAD_PLACE_ID), 0.0f), s.get(p + ParameterRegistry::padId(pad, PAD_FORCE_ID), 1.0f)};
			m.jingles = readChoice(s, p + jingles::PARAMETER);
			m.flute = readChoice(s, p + flutes::PARAMETER);
			m.bendRange = readChoice(s, p + wheels::RANGE_ID);
			m.onRelease = s.get(p + touch::TRIGGER_ID, 0.0f) >= 0.5f;
			m.shakeCadence = readChoice(s, p + shaking::CADENCE_ID);
			m.stringSet = static_cast<StringSet>(readChoice(s, p + "string_set"));
			m.stringCourse = readChoice(s, p + "string_course");
			m.voicing = static_cast<Voicing>(readChoice(s, p + "voicing"));
			m.stringBridge = static_cast<StringBridge>(readChoice(s, p + "string_bridge"));
			m.jawariCurve = s.get(p + bridge::CURVE_ID, 1.0f);
			m.jawariThread = static_cast<int>(std::lround(s.get(p + bridge::THREAD_ID, 0.0f)));
			m.body = BodyDesigns::read([&s, &p](const std::string &knob) { return static_cast<double>(s[p + knob]); });
			m.boardSolo = s[p + "board_solo"] >= 0.5f;
			m.lidShadow = s[p + "lid_closed"] >= 0.5f && s[p + "player_side"] < 0.5f;
			m.shape = s[p + "shape"];
			m.pos = s[p + "pos"];
			m.pickup = s[p + "pickup"];
			m.loss = s[p + "loss"];
			m.tilt = s[p + "tilt"];
			m.detune = s[p + "detune"];
			const auto &snare = ParameterRegistry::snareUnitSuffixes();
			m.snare.strainer = s[p + snare[0]];
			m.snare.headTension = s[p + snare[1]];
			m.snare.coupling = s[p + snare[2]];
			m.snare.strands = SNARE_STRAND_COUNTS[std::clamp(readChoice(s, p + snare[3]), 0, SNARE_STRAND_COUNT_CHOICES - 1)];
			m.snare.level = s[p + snare[4]];
			if (m.exciter == ExciterLips && isAirColumn(m.geom))
				m.thickness = std::max(m.thickness, LIPS_NARROWEST_BORE);
			m.force = s[p + "force"];
			m.hardness = s[p + "hardness"];
			m.lips.call = s[p + "lip_call"];
			m.lips.interval = s[p + "lip_interval"];
			m.lips.toot = s[p + "lip_toot"] >= 0.5f;
			m.lips.nose = s[p + "lip_nose"] >= 0.5f;
			m.lips.shut = s[p + LIPS_SHUT_ID] >= 0.5f;
			for (int t = LfoJaw; t < LfoJaw + mouth::COUNT; ++t)
				*m.mouth.organ(t) = s[p + mouth::of(t).id];
			m.release = s[p + "release"];
			m.keySpread = s[p + "key_spread"];

			const auto &material = MaterialLibrary::get(m.material);
			m.density = material.density;
			m.young = material.young;
			m.poisson = material.poisson;

			for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
			{
				auto &lfo = m.lfoAt(slot);
				const auto prefix = ParameterRegistry::lfoPrefix(p, slot);
				lfo.wave = readChoice(s, prefix + "lfo_wave");
				lfo.rate = s[prefix + "lfo_rate"];
				lfo.depth = s[prefix + "lfo_depth"];
				lfo.syncToBpm = s[prefix + "lfo_sync"] >= 0.5f;
				lfo.triplet = s.get(prefix + LFO_TRIPLET_ID, 0.f) >= 0.5f;
				lfo.syncDivision = readChoice(s, prefix + "lfo_sync_division");
				for (int r = 0; r < gestures::ROUTES; ++r)
				{
					auto &route = lfo.routes[static_cast<std::size_t>(r)];
					route.target = readChoice(s, prefix + gestures::routeId(gestures::TARGET_ID, r));
					route.module = gestures::moduleOf(readChoice(s, prefix + gestures::routeId(gestures::MODULE_ID, r)), i);
					route.amount = s.get(prefix + gestures::routeId(gestures::AMOUNT_ID, r), 1.0f);
				}
			}
		}
	}

	void NetworkSolver::planGestures(Model &outModel)
	{
		GestureRouting::Gestures all;
		std::array<bool, NUM_MODULES> on{};
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			on[static_cast<std::size_t>(i)] = outModel.modules[i].geom != GEOM_OFF;
			for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
				all[static_cast<std::size_t>(GesturePlan::indexOf(i, slot))] = outModel.modules[i].lfoAt(slot);
		}
		outModel.gestures = GestureRouting(all).plan(on);
	}

	// For every active body: its fundamental and impedance at its own size, from its laws (relations) and
	// the published properties of its material (measurements with their spread). The uncertainty of the
	// material propagates to both.
	void NetworkSolver::solveBodies(Model &outModel)
	{
		grm::Network net;
		std::map<std::string, grm::Measurement> measurements;
		bool any = false;

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			const auto &m = outModel.modules[i];
			const Topology *topology = TopologyRegistry::forGeometry(m.geom);
			if (topology == nullptr)
				continue;
			any = true;

			const std::string id = std::to_string(i);
			const auto &material = MaterialLibrary::get(m.material);
			const std::string primitives[] = {"density_" + id, "young_" + id, "thickness_" + id, "size_" + id, "tension_" + id};

			net.add_node(primitives[0], m.density);
			net.add_node(primitives[1], m.young);
			net.add_node(primitives[2], m.thickness);
			net.add_node(primitives[3], m.size);
			net.add_node(primitives[4], m.tension);
			measurements[primitives[0]] = {m.density, relativeToDex(material.densitySpread)};
			measurements[primitives[1]] = {m.young, relativeToDex(material.youngSpread)};
			measurements[primitives[2]] = {m.thickness, GRM_EXACT_SIGMA_DEX};
			measurements[primitives[3]] = {m.size, GRM_EXACT_SIGMA_DEX};
			measurements[primitives[4]] = {m.tension, GRM_EXACT_SIGMA_DEX};

			const PrimitiveNodes nodes{net.index(primitives[0]), net.index(primitives[1]), net.index(primitives[2]),
									   net.index(primitives[3]), net.index(primitives[4])};

			auto addLaw = [&](const std::string &output, double guess, double (Topology::*law)(const BodyModuleParams &) const)
			{
				net.add_node(output, guess);
				const int outputNode = net.index(output);
				const BodyModuleParams base = m;
				net.add_fn(output + "_law", {output, primitives[0], primitives[1], primitives[2], primitives[3], primitives[4]},
						   [topology, base, nodes, outputNode, law](const grm::Values &v)
						   {
							   const double value = (topology->*law)(withPrimitives(base, nodes, v));
							   return std::log10(std::max(v[outputNode], 1e-30)) - std::log10(std::max(value, 1e-30));
						   },
						   GRM_EXACT_SIGMA_DEX);
			};
			addLaw("fundamental_" + id, topology->fundamental(m), &Topology::fundamental);
			addLaw("impedance_" + id, topology->impedance(m), &Topology::impedance);
		}

		if (!any)
			return;

		// Impedance transmission of every pair of active bodies: tau = 4 Za Zb / (Za + Zb)^2
		// (fraction of the power a wave carries across a junction of impedances Za and Zb; Cremer & Heckl §5).
		bool paired[NUM_MODULES][NUM_MODULES] = {};
		for (int a = 0; a < NUM_MODULES; ++a)
		{
			for (int b = a + 1; b < NUM_MODULES; ++b)
			{
				if (TopologyRegistry::forGeometry(outModel.modules[a].geom) == nullptr || TopologyRegistry::forGeometry(outModel.modules[b].geom) == nullptr)
					continue;
				paired[a][b] = true;
				const std::string za = "impedance_" + std::to_string(a), zb = "impedance_" + std::to_string(b);
				const std::string tau = transmissionNode(a, b);
				net.add_node(tau, 0.5);
				const int nodeA = net.index(za), nodeB = net.index(zb), nodeTau = net.index(tau);
				net.add_fn(tau + "_law", {tau, za, zb}, [nodeA, nodeB, nodeTau](const grm::Values &v)
						   {
							   const double sum = v[nodeA] + v[nodeB];
							   return std::log10(std::max(v[nodeTau], 1e-30)) - std::log10(std::max(4.0 * v[nodeA] * v[nodeB] / (sum * sum), 1e-30)); },
						   GRM_EXACT_SIGMA_DEX);
			}
		}

		const auto result = net.solve(measurements);
		for (int a = 0; a < NUM_MODULES; ++a)
		{
			for (int b = a + 1; b < NUM_MODULES; ++b)
			{
				const double value = paired[a][b] ? result[transmissionNode(a, b)] : 0.0;
				outModel.coupling.transmission[a][b] = outModel.coupling.transmission[b][a] = value;
			}
		}
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			auto &m = outModel.modules[i];
			if (TopologyRegistry::forGeometry(m.geom) == nullptr)
				continue;
			const std::string id = std::to_string(i);
			m.physicalF0 = result["fundamental_" + id];
			m.impedance = result["impedance_" + id];
		}
	}

	// Every keytracked body gets, from its own network, the body it is on every note (NoteMapSolver).
	void NetworkSolver::solveNoteMaps(const Settings &settings, Model &outModel)
	{
		bool hasKeys = false;
		bool stringsOnly = true;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			const auto &m = outModel.modules[i];
			const Topology *topology = TopologyRegistry::forGeometry(m.geom);
			const bool piano = m.geom == GEOM_STRING && m.exciter == ExciterStrike && m.shape > 0.0;
			if (m.geom == GEOM_STRING && m.keytrack && !piano && m.stringSet != GenericStrings)
				StringSetSolver::solve(m, outModel.noteMaps[i]);
			else if (topology != nullptr && m.keytrack && topology->followsNote())
				NoteMapSolver::solve(*topology, m, outModel.noteMaps[i]);
			// Zero selects the legacy string even if an old preset modulates its unused shape knob.
			if (piano && outModel.noteMaps[i].active)
			{
				outModel.noteMaps[i].pianoKeys = PianoScaleSolver::reference().data();
				auto &map = outModel.noteMaps[i];
				map.soundboard = &SoundboardSolver::reference();
				const double g = std::tan(PI * std::min(map.soundboard->corner / outModel.solvedSampleRate, MODE_NYQUIST_RATIO));
				map.lidCoefficient = g / (1.0 + g);
				map.lidDepth = m.lidShadow ? m.shape * (1.0 - map.soundboard->closedGain) : 0.0;
				outModel.noteMaps[i].damperWeights = DamperSolver::reference().data();
			}
			if (outModel.noteMaps[i].active && courses::oneNoteAString(outModel.noteMaps[i].stringSet) && m.voicing == Voicing::Poly)
				outModel.modules[i].voicing = Voicing::PerWire;
			StringBridgeSolver::apply(m, outModel.noteMaps[i]);
			MeendSolver::apply(m, outModel.noteMaps[i]);
			auto &map = outModel.noteMaps[i];
			const auto prefix = ParameterRegistry::modulePrefix(i);
			outModel.modules[i].autoTanpura = map.active && map.stringSet == Tanpura &&
				settings.get(prefix + AUTO_TANPURA_ID, 0.f) >= 0.5f;
			if (map.active && map.stringSet == Sitar && legato(m.voicing))
			{
				const bool automatic = settings.get(prefix + meend::AUTO_ID, 1.f) >= 0.5f;
				map.timing = MeendSolver::timing(automatic ? 0.0 : settings.get(prefix + meend::TIME_ID, meend::DEFAULT_MS));
				map.finger = PluckSolver::solve(pluck::Pad, pluck::DEFAULT_SPAN, 0);
			}
			ChikariSolver::apply(map, readChoice(settings, prefix + tarab::RAGA_ID), readChoice(settings, prefix + tarab::TONIC_ID),
				m.isPlayed() && settings[prefix + chikari::ENABLE_ID] >= 0.5f, settings[prefix + chikari::PA_ID] >= 0.5f, outModel.temperaments[i]);
			TarabSolver::apply(settings, prefix, m, map, outModel.temperaments[i]);
			// Reserve the bass below the open melody wire only on the sitar module.
			const bool reserveBass = map.stringSet == Sitar && map.active &&
				(map.chikari.enabled || map.tarab.play || map.tarab.rates.slow > 0.0);
			map.melodyFloor = reserveBass ? courses::SITAR_KEYS[courses::SITAR_COUNT - 1] : MIDI_NOTE_MIN;
			map.gestures.fill(0);
			for (int j = 0; j < sitar::COUNT; ++j)
			{
				const int action = sitar::defaultKey(j);
				if (!map.chikari.handles(action) && !map.tarab.handles(action))
					continue;
				const int key = static_cast<int>(std::lround(settings.get(prefix + sitar::id(j), static_cast<float>(action))));
				if (key >= MIDI_NOTE_MIN && key <= MIDI_NOTE_MAX && !map.openKey(key))
					map.gestures[key] = static_cast<unsigned char>(action);
			}
			if (m.geom != GEOM_OFF)
			{
				hasKeys |= m.keyboardEnabled || m.sequencerEnabled;
				stringsOnly &= m.geom == GEOM_STRING && m.exciter == ExciterStrike && outModel.noteMaps[i].active
					&& m.voicing == Voicing::Poly;
			}
		}
		outModel.persistentStrings = hasKeys && stringsOnly;
	}

	void NetworkSolver::readCoupling(const Settings &s, Model &outModel)
	{
		for (int a = 0; a < NUM_MODULES; ++a)
		{
			for (int b = 0; b < NUM_MODULES; ++b)
				outModel.coupling.strength[a][b] = (a == b) ? 0.0 : s[ParameterRegistry::couplingId(a, b)];
		}
	}

	bool NetworkSolver::solve(const Settings &s, double sampleRate, Model &outModel, RoomDesignCache *roomCache) noexcept
	{
		try
		{
			Settings sanitized;
			if (!(sampleRate > 0.0) || !std::isfinite(sampleRate) || !ParameterRegistry::sanitize(s, sanitized))
				return false;

			const auto result = std::make_unique<Model>(); // too large for the stack of a host's thread
			RoomDesignCache uncached;
			solveInto(sanitized, sampleRate, roomCache != nullptr ? *roomCache : uncached, *result);
			if (!hasOnlyFiniteValues(*result))
				return false;
			outModel = *result;
			return true;
		}
		catch (...)
		{
			return false;
		}
	}

	bool NetworkSolver::hasOnlyFiniteValues(const Model &model)
	{
		auto finite = [](std::initializer_list<double> values)
		{
			for (double v : values)
			{
				if (!std::isfinite(v))
					return false;
			}
			return true;
		};

		for (const auto &m : model.modules)
		{
			for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
			{
				if (!finite({m.lfoAt(slot).rate, m.lfoAt(slot).depth}))
					return false;
				for (const auto &route : m.lfoAt(slot).routes)
					if (!finite({route.amount}))
						return false;
			}
			if (!finite({m.pitchOffset, m.size, m.thickness, m.tension, m.shape, m.pos, m.pickup, m.loss, m.tilt, m.detune, m.snare.strainer, m.snare.headTension, m.snare.coupling, m.snare.level,
						 m.force, m.hardness, m.jawariCurve, m.release, m.outMix, m.pan, m.keySpread, m.density, m.young, m.poisson, m.physicalF0,
						 m.impedance, m.pick.release, m.pick.width, m.pick.mass, m.pick.stiffness, m.vocal.weight, m.vocal.leak, m.harmonic,
						 m.lips.call, m.lips.interval,
						 m.mouth.jaw, m.mouth.tongue, m.mouth.height, m.mouth.lips, m.mouth.larynx, m.mouth.velum}))
				return false;
		}

		for (const auto &seat : model.seats)
			for (int k = 0; k < seat.count; ++k)
				if (const auto &stand = seat.stands[static_cast<std::size_t>(k)]; !finite({seat.place.outMix, stand.level, stand.pan, stand.distance}))
					return false;

		for (const auto &map : model.noteMaps)
		{
			if (map.jawari)
			{
				const auto &profile = *map.jawari;
				if (!finite({profile.tangent, profile.threadPosition, profile.threadLift, profile.spring, profile.damping}))
					return false;
				for (int i = 0; i < bridge::CONTACTS; ++i)
					if (!finite({profile.distance[i], profile.gap[i]}))
						return false;
			}
			if (!finite({map.tarab.level, map.tarab.loss, map.tarab.tilt, map.tarab.pickup, map.listen}))
				return false;
			for (int k = 0; k < map.body.count; ++k)
				if (!finite({map.body.frequency[k], map.body.loss[k], map.body.port[k], map.body.pressure[k]}))
					return false;
			const auto validWire = [&finite](const auto &wire)
			{
				return !wire || finite({wire->hz, wire->length, wire->tension, wire->port, wire->mass, wire->dispersion});
			};
			for (const auto *wire : map.tarab.wires)
				if (!validWire(wire))
					return false;
			for (const auto &wire : map.chikari.wires)
				if (!validWire(wire))
					return false;
			for (const auto &n : map.notes)
			{
				if (!finite({n.logSize, n.logThickness, n.logTension}))
					return false;
			}
		}

		for (int a = 0; a < NUM_MODULES; ++a)
		{
			for (int b = 0; b < NUM_MODULES; ++b)
			{
				if (!finite({model.coupling.strength[a][b], model.coupling.transmission[a][b]}))
					return false;
			}
		}

		auto finiteLoss = [&finite](const LineLoss &loss)
		{
			if (!finite({loss.gain, loss.pole}))
				return false;
			for (const auto &c : loss.eq)
			{
				if (!finite({c.b0, c.b1, c.b2, c.a1, c.a2}))
					return false;
			}
			return true;
		};

		const auto finiteImages = [&](const ImageTap (&images)[ROOM_IMAGE_SOURCES])
		{
			for (const auto &tap : images)
				if (!finite({tap.length, tap.gainLeft, tap.gainRight, tap.airPole}))
					return false;
			return true;
		};
		const auto &r = model.room;
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			if (!finiteLoss(r.loss[i]) || !finiteLoss(r.decay_loss[i]))
				return false;
		}
		for (int m = 0; m < r.spots; ++m)
		{
			if (!finiteLoss(r.direct_loss[m]) || !finite({r.direct_len[m], r.direct_gain[m]}))
				return false;
			if (!finiteImages(r.images[m]))
				return false;
		}
		if (model.roomKeys.enabled)
		{
			if (!finite({model.roomKeys.depth}))
				return false;
			for (const auto &shape : model.roomKeys.shapes)
				if (!finite({shape.phaseDegrees}))
					return false;
			for (const auto &paths : model.roomKeys.paths)
				for (const auto &path : paths)
					if (!finite({path.length, path.gain, path.pole}) || !finiteImages(path.images))
						return false;
		}
		for (const LineLoss &loss : r.surface_loss)
		{
			if (!finiteLoss(loss))
				return false;
		}
		if (!finiteLoss(r.late_loss))
			return false;
		for (double g : r.diffuser_gain)
		{
			if (!std::isfinite(g))
				return false;
		}
		return finite({r.wet, model.masterLevel, model.masterAutoGain, model.solvedSampleRate});
	}

	void NetworkSolver::solveInto(const Settings &s, double sampleRate, RoomDesignCache &roomCache, Model &outModel)
	{
		outModel.solvedSampleRate = sampleRate;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			const auto prefix = ParameterRegistry::modulePrefix(i);
			const int tonic = static_cast<int>(std::lround(s.get(prefix + temperament::TONIC_ID, 0.0f)));
			for (int d = 0; d < OCTAVE_SEMITONES; ++d)
				outModel.temperaments[i].offset[static_cast<size_t>(Tuning::pitchClass(tonic + d))] =
					temperament::COMMA_SEMITONES * s.get(prefix + temperament::degreeId(d), 0.0f);
		}
		readModuleParameters(s, outModel);
		readSeats(s, outModel);
		planGestures(outModel);
		solveBodies(outModel);
		solveNoteMaps(s, outModel);
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			if (!outModel.modules[m].autoTanpura)
				continue;
			const auto prefix = ParameterRegistry::modulePrefix(m);
			grm::Network rhythm;
			rhythm.add_node("rate", sampleRate);
			rhythm.add_log("sample rate", {{"rate", 1.0}}, std::log10(sampleRate), GRM_EXACT_SIGMA_DEX);
			for (int i = 0; i < AUTO_WIRES; ++i)
			{
				const auto id = "gap" + std::to_string(i);
				rhythm.add_node(id, sampleRate);
				rhythm.add_log(id + " seconds", {{id, 1.0}, {"rate", -1.0}}, std::log10(readGap(s, prefix, i)), GRM_EXACT_SIGMA_DEX);
			}
			const auto solved = rhythm.solve();
			if (!solved.converged || !(solved.cost <= 1.0))
				throw std::domain_error("Unresolved tanpura cycle");
			double elapsed = 0.0;
			for (int i = 0; i < AUTO_WIRES; ++i)
			{
				const auto start = std::lround(elapsed);
				elapsed += solved["gap" + std::to_string(i)];
				outModel.tanpuraSamples[m][i] = static_cast<int>(std::lround(elapsed) - start);
				outModel.tanpuraTouch[m][i] = s.get(prefix + courses::TANPURA_TOUCH_ID + std::to_string(i + 1), courses::TANPURA_TOUCH);
			}
		}
		readCoupling(s, outModel);
		solveRoom(s, sampleRate, roomCache, outModel);
		solveMasterGain(outModel);
	}

	void NetworkSolver::solveRoom(const Settings &s, double sampleRate, RoomDesignCache &roomCache, Model &outModel)
	{
		outModel.masterLevel = s["coup_level"];

		// The room's own design comes from the cache (RoomDesignCache: only its size, finish or the sample rate
		// changes it); each module's direct sound and image sources from where it stands.
		const double size = s["coup_room"];
		RoomFinish finish;
		for (int surface = 0; surface < ROOM_SURFACE_COUNT; ++surface)
		{
			const auto rs = static_cast<RoomSurface>(surface);
			finish.material[surface] = SurfaceMaterialLibrary::materialOf(rs, readChoice(s, ParameterRegistry::roomSurfaceId(rs)));
		}
		finish.furnishedShare = s["coup_furnish"];
		outModel.room = roomCache.design(size, finish, sampleRate);

		const RoomGeometry geometry(size);

		const auto stands = standsOf(outModel);
		DirectPathDesign::design(geometry, stands, sampleRate, outModel.room);
		EarlyReflectionDesign::designImages(geometry, stands, sampleRate, outModel.room);
		auto &keys = outModel.roomKeys;
		outModel.room.heard = s.get(ROOM_ON_ID, 1.0f) >= 0.5f;
		keys.enabled = outModel.room.heard && s[ROOM_KEY_ID] >= 0.5f;
		keys.depth = s[ROOM_KEY_DEPTH_ID];
		for (int m = 0; m < NUM_MODULES; ++m)
			keys.shapes[m] = RoomKeyDesign::shape(m, [&s](const std::string &id) { return s.get(id, 0.0f); });
		if (keys.enabled)
			RoomKeyDesign::design(geometry, stands, sampleRate, keys);
	}

	void NetworkSolver::solveMasterGain(Model &outModel)
	{
		int active_mods = 0;
		for (const auto &m : outModel.modules)
		{
			if (m.geom != GEOM_OFF)
				active_mods++;
		}

		outModel.masterAutoGain = active_mods > 0 ? std::clamp(1.0 / std::sqrt(static_cast<double>(active_mods) * 0.75 + 0.25), 0.4, 1.0) : 1.0;
	}
}
