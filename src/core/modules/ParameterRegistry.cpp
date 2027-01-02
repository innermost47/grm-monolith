// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/ParameterRegistry.h"
#include "core/bodies/BodyConstants.hpp"
#include "core/dice/DiceConstants.hpp"
#include "core/drums/DrumConstants.hpp"
#include "core/feel/FeelConstants.hpp"
#include "core/feel/MirrorConstants.hpp"
#include "core/feel/answer/ExchangeConstants.hpp"
#include "core/feel/answer/TimingConstants.hpp"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/ReedConstants.hpp"
#include "core/winds/ReedKnobs.hpp"
#include "core/winds/LipWheels.hpp"
#include "core/drums/JingleConstants.hpp"
#include "core/mix/InputConstants.hpp"
#include "core/drones/DroneConstants.hpp"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/midi/MidiRouteConstants.hpp"
#include "core/mix/MixerConstants.hpp"
#include "core/modules/ModulePower.hpp"
#include "core/midi/NoteDelayConstants.hpp"
#include "core/room/keys/RoomKeyConstants.hpp"
#include "models/drums/DrumPad.hpp"
#include "models/room/RoomKeyShape.hpp"
#include "core/drums/ShakeConstants.hpp"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/midi/TouchConstants.hpp"
#include "core/player/speech/Feeling.h"
#include "models/speech/SpeechManner.hpp"
#include "models/winds/PitchLine.hpp"
#include "models/winds/VoiceFlesh.hpp"
#include "core/midi/WheelConstants.hpp"
#include <algorithm>
#include <iterator>
#include "core/strings/StringSetConstants.hpp"
#include "core/piano/HammerConstants.hpp"
#include "core/strings/bridge/StringBridgeConstants.hpp"
#include "core/strings/PluckConstants.hpp"
#include "core/strings/sympathetic/TarabTuning.h"
#include "core/strings/sympathetic/SitarKeys.hpp"
#include "core/winds/VocalConstants.hpp"
#include "core/winds/MouthConstants.hpp"
#include "models/winds/Breathing.hpp"
#include "models/winds/MouthGesture.hpp"
#include "core/player/BreathConstants.hpp"
#include "core/player/HesitationConstants.hpp"
#include <cmath>
#include <string>
#include <utility>
#include "core/engine/CoreConstants.hpp"
#include "core/strings/MeendConstants.hpp"
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "core/bodies/MaterialLibrary.h"
#include "core/room/absorption/SurfaceMaterialLibrary.h"
#include "core/modules/PlayerConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/gestures/LfoParams.hpp"
#include "models/gestures/LfoTarget.hpp"
#include "models/bodies/MaterialId.hpp"
#include "models/bodies/ModuleGeom.hpp"

namespace instrument
{
	namespace
	{
		constexpr float toFloat(double v) { return static_cast<float>(v); }

		const std::vector<std::string> GEOMETRY_NAMES = {
			"Off", "String", "Bar", "Membrane", "Bell / Disc", "Plate", "Open Tube", "Closed Tube", "Cone", "Vocal Tract"};
		const std::vector<std::string> EXCITER_NAMES = {"Strike", "Pluck", "Bow", "Blow", "Reed", "Voice", "Shake", "Lips"};
		const char *const ROOM_SURFACE_NAMES[ROOM_SURFACE_COUNT] = {"Walls", "Floor", "Ceiling"};
		const std::vector<std::string> LFO_WAVE_NAMES = {"Sine", "Triangle", "Saw", "Square", "Chaos", "Smooth S&H"};

		// The knob each LFO target moves; a target is named as its knob.
		constexpr const char *LFO_TARGET_SUFFIXES[LfoRateBase] = {"", "pitch", "tension", "size", "thickness", "shape", "pos",
																	   "pickup", "loss", "tilt", "pan", "force", "hardness",
																	   "lip_vowel", "lip_call", "lip_interval", "lip_toot", "lip_nose", "lip_amount",
																	   vocal::HARMONIC_ID, LIPS_MOUTH_ID,
																	   mouth::ORGANS[0].id, mouth::ORGANS[1].id, mouth::ORGANS[2].id,
																	   mouth::ORGANS[3].id, mouth::ORGANS[4].id, mouth::ORGANS[5].id, LIPS_SHUT_ID};
		constexpr const char *LIP_NAMES[] = {"Vowel", "Call", "Call Pitch", "Toot", "Nose", "Vowel Amount"};
		constexpr const char *LFO_TARGET_NONE = "None";

		struct ModuleDefaults
		{
			int geom;
			int material;
			float outMix;
		};
		constexpr ModuleDefaults MODULE_DEFAULTS[NUM_MODULES] = {
			{GEOM_STRING, MATERIAL_STEEL, 0.7f},
			{GEOM_PLATE, MATERIAL_STEEL, 0.7f},
			{GEOM_OFF, MATERIAL_STEEL, 0.7f},
			{GEOM_OFF, MATERIAL_STEEL, 0.7f}};

		void addLfoParameters(std::vector<ParamDef> &p, const std::string &module, int slot)
		{
			const auto prefix = ParameterRegistry::lfoPrefix(module, slot);
			const std::string name = slot == 0 ? "LFO " : "LFO " + std::to_string(slot + 1) + " ";
			// LFO: its targets carry the names of the knobs they move.
			std::vector<std::string> lfoTargetNames = {LFO_TARGET_NONE};
			for (int t = LfoNone + 1; t < LFO_TARGET_COUNT; ++t)
			{
				if (t == LfoDistance)
				{
					lfoTargetNames.emplace_back("Distance");
					continue;
				}
				if (t >= LfoRateBase)
				{
					const int index = (t - LfoRateBase) % LFOS_PER_MODULE;
					lfoTargetNames.push_back(std::string("LFO ") + (index == 0 ? "" : std::to_string(index + 1) + " ")
						+ (t < LfoDepthBase ? "Rate" : "Depth"));
					continue;
				}
				if (mouth::isOrgan(t))
				{
					lfoTargetNames.emplace_back(mouth::of(t).name);
					continue;
				}
				if (t == LfoHarmonic)
				{
					lfoTargetNames.emplace_back(vocal::HARMONIC_NAME);
					continue;
				}
				if (t == LfoShut)
				{
					lfoTargetNames.emplace_back(LIPS_SHUT_NAME);
					continue;
				}
				if (t == LfoMouth)
				{
					lfoTargetNames.emplace_back(LIPS_MOUTH_NAME);
					continue;
				}
				if (t >= LfoVowel)
				{
					lfoTargetNames.emplace_back(LIP_NAMES[t - LfoVowel]);
					continue;
				}
				const std::string id = module + LFO_TARGET_SUFFIXES[t];
				const auto knob = std::find_if(p.begin(), p.end(), [&id](const ParamDef &d) { return d.id == id; });
				lfoTargetNames.push_back(knob != p.end() ? knob->name : LFO_TARGET_SUFFIXES[t]);
			}
			p.push_back(ParamDef::Choice(prefix + "lfo_wave", name + "Wave", LFO_WAVE_NAMES, 0));
			p.push_back(ParamDef::Choice(prefix + gestures::TARGET_ID, name + "Target", lfoTargetNames, LfoNone));
			p.push_back(ParamDef::LogFloat(prefix + "lfo_rate", name + "Rate", toFloat(LFO_RATE_MIN), toFloat(LFO_RATE_MAX), 2.0f, "Hz"));
			p.push_back(ParamDef::Float(prefix + "lfo_depth", name + "Depth", 0.0f, 1.0f, 0.0f, ""));
			p.push_back(ParamDef::Bool(prefix + "lfo_sync", name + "BPM Sync", false));
			std::vector<std::string> lfoSyncDivisions;
			for (int division = 0; division < LFO_SYNC_DIVISION_COUNT; ++division)
				lfoSyncDivisions.emplace_back(lfoSyncDivisionLabel(division));
			p.push_back(ParamDef::Choice(prefix + "lfo_sync_division", name + "Sync Division", std::move(lfoSyncDivisions), 5));
		}

		// What a gesture moves beside its first knob, and by how much, in any module.
		void addGestureRoutes(std::vector<ParamDef> &p)
		{
			std::vector<std::string> modules = {"Own"};
			modules.insert(modules.end(), std::begin(MODULE_NAMES), std::end(MODULE_NAMES));
			const auto first = std::find_if(p.begin(), p.end(), [](const ParamDef &d) { return d.id == ParameterRegistry::modulePrefix(0) + gestures::TARGET_ID; });
			const auto targets = first->choices;
			for (int m = 0; m < NUM_MODULES; ++m)
				for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
					for (int route = 0; route < gestures::ROUTES; ++route)
					{
						const auto id = [prefix = ParameterRegistry::lfoPrefix(ParameterRegistry::modulePrefix(m), slot), route](const char *base) { return prefix + gestures::routeId(base, route); };
						const std::string name = "LFO " + std::to_string(slot + 1) + " Target " + std::to_string(route + 1);
						if (route > 0)
							p.push_back(ParamDef::Choice(id(gestures::TARGET_ID), name, targets, LfoNone));
						p.push_back(ParamDef::Menu(id(gestures::MODULE_ID), name + " Module", modules, gestures::OWN));
						p.push_back(ParamDef::Float(id(gestures::AMOUNT_ID), name + " Amount", -1.0f, 1.0f, 1.0f, ""));
					}
		}

		// The body under the bridge of a string, as built for a sitar until another kind is chosen.
		void addBodies(std::vector<ParamDef> &p)
		{
			std::vector<std::string> kinds;
			for (const auto &shape : body::SHAPES)
				kinds.emplace_back(shape.name);
			const auto &usual = body::SHAPES[BodySitar];
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const auto id = [prefix = ParameterRegistry::modulePrefix(m)](const char *suffix) { return prefix + suffix; };
				p.push_back(ParamDef::Menu(id(body::KIND_ID), "Body Kind", kinds));
				p.push_back(ParamDef::Menu(id(body::WOOD_ID), "Table Wood", TableWoods::names(), usual.wood));
				p.push_back(ParamDef::LogFloat(id(body::WIDTH_ID), "Table Width", body::MIN_WIDTH_CM, body::MAX_WIDTH_CM, toFloat(usual.width * 1e2), "cm"));
				p.push_back(ParamDef::LogFloat(id(body::THICKNESS_ID), "Table Thickness", body::MIN_THICKNESS_MM, body::MAX_THICKNESS_MM, toFloat(usual.thickness * 1e3), "mm"));
				p.push_back(ParamDef::Float(id(body::ARCH_ID), "Table Arch", 0.0f, body::MAX_ARCH_MM, toFloat(usual.arch * 1e3), "mm"));
				p.push_back(ParamDef::LogFloat(id(body::TENSION_ID), "Skin Tension", body::MIN_TENSION, body::MAX_TENSION, toFloat(usual.tension), "N/m"));
				p.push_back(ParamDef::LogFloat(id(body::DEPTH_ID), "Bowl Depth", body::MIN_DEPTH_CM, body::MAX_DEPTH_CM, toFloat(usual.depth * 1e2), "cm"));
				p.push_back(ParamDef::Float(id(body::HOLE_ID), "Sound Hole", 0.0f, body::MAX_HOLE_CM, toFloat(usual.hole * 1e2), "cm"));
				p.push_back(ParamDef::Float(id(body::SEAT_ID), "Bridge Seat", -1.0f, 1.0f, 0.0f, ""));
				p.push_back(ParamDef::LogFloat(id(body::BRIDGE_ID), "Bridge Thickness", body::MIN_BRIDGE_MM, body::MAX_BRIDGE_MM, toFloat(body::bridgeOf(BodySitar, BridgeAsBuilt).thickness * 1e3), "mm"));
				p.push_back(ParamDef::Float(id(body::LISTEN_ID), "String / Body", 0.0f, 1.0f, 1.0f, ""));
			}
		}

		// What an instrument can be assembled from, beside its body: the matter of its strings, its bridge, what strikes them.
		void addAssembly(std::vector<ParamDef> &p)
		{
			auto matters = MaterialLibrary::names();
			matters.insert(matters.begin(), courses::AS_BUILT_NAME);
			std::vector<std::string> bridges;
			for (const auto &shape : body::BRIDGES)
				bridges.emplace_back(shape.name);
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const auto prefix = ParameterRegistry::modulePrefix(m);
				p.push_back(ParamDef::Menu(prefix + courses::MATTER_ID, "String Matter", matters));
				p.push_back(ParamDef::Menu(prefix + body::CARRIER_ID, "Bridge", bridges));
				p.push_back(ParamDef::Menu(prefix + hammer::TOOL_ID, "Struck With", {std::begin(hammer::TOOLS), std::end(hammer::TOOLS)}));
			}
		}

		// How each pad of a drum is struck, besides its stroke, its place and its force.
		template <class Holder>
		void addKnob(std::vector<ParamDef> &p, const std::string &prefix, const flutes::Knob<Holder> &knob)
		{
			const float usual = static_cast<float>(Holder{}.*knob.value * knob.shown);
			p.push_back((knob.logarithmic ? ParamDef::LogFloat : ParamDef::Float)(prefix + knob.id, knob.name, knob.least, knob.most, usual, knob.unit));
		}

		// How a flute is made, and how it is blown.
		void addBreath(std::vector<ParamDef> &p)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = ParameterRegistry::modulePrefix(i);
				for (const auto &knob : flutes::JET)
					addKnob(p, prefix, knob);
				p.push_back(ParamDef::Bool(prefix + flutes::PIPES_ID, "One Pipe A Note", false));
				for (const auto &knob : flutes::PLAY)
					addKnob(p, prefix, knob);
				p.push_back(ParamDef::Menu(prefix + flutes::WHEEL_ID, "Modulation Wheel", {std::begin(flutes::WHEELS), std::end(flutes::WHEELS)}, 1));
				p.push_back(ParamDef::Menu(prefix + flutes::PITCH_WHEEL_ID, "Pitch Wheel Moves", {std::begin(flutes::PITCH_WHEELS), std::end(flutes::PITCH_WHEELS)}));
			}
		}

		// The fingers on the keys, and what the wheels do to them on what is blown.
		void addTouch(std::vector<ParamDef> &p)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = ParameterRegistry::modulePrefix(i);
				addKnob(p, prefix, flutes::SLIDE);
				p.push_back(ParamDef::Menu(prefix + lipwheels::WHEEL_ID, "Lips Modulation Wheel", {std::begin(lipwheels::WHEELS), std::end(lipwheels::WHEELS)}, lipwheels::Tongue));
				p.push_back(ParamDef::Menu(prefix + lipwheels::PITCH_WHEEL_ID, "Lips Pitch Wheel", {std::begin(lipwheels::PITCH_WHEELS), std::end(lipwheels::PITCH_WHEELS)}, 1));
				p.push_back(ParamDef::Float(prefix + touch::WEIGHT_ID, "Key Weight", -100.0f, 100.0f, 0.0f, "%"));
			}
		}

		// What a reed instrument is made of, beside its pipe; and the flute that has no hole.
		void addReeds(std::vector<ParamDef> &p)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = ParameterRegistry::modulePrefix(i);
				p.push_back(ParamDef::Menu(prefix + reeds::PARAMETER, "Reed Instrument", {std::begin(reeds::NAMES), std::end(reeds::NAMES)}));
				for (const auto &knob : reeds::REED)
					addKnob(p, prefix, knob);
				p.push_back(ParamDef::Bool(prefix + flutes::NATURAL_ID, "One Pipe, Its Harmonics", false));
			}
		}

		void addReedWheels(std::vector<ParamDef> &p)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(ParameterRegistry::modulePrefix(i) + reeds::WHEEL_ID, "Reed Modulation Wheel", {std::begin(reeds::WHEELS), std::end(reeds::WHEELS)}, reeds::Breath));
		}

		// The body of a singer, beside the mouth.
		void addVoice(std::vector<ParamDef> &p)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = ParameterRegistry::modulePrefix(i);
				p.push_back(ParamDef::Float(prefix + vocal::RING_ID, "Ring", 0.0f, 100.0f, 0.0f, "%"));
				p.push_back(ParamDef::LogFloat(prefix + vocal::FOLDS_ID, "Fold Size", toFloat(vocal::SMALLEST_FOLDS), toFloat(vocal::LARGEST_FOLDS), 1.0f, "x"));
				p.push_back(ParamDef::LogFloat(prefix + vocal::FADE_ID, "Fade", toFloat(1e3 * vocal::SHORTEST_FADE), toFloat(1e3 * vocal::LONGEST_FADE), toFloat(1e3 * vocal::USUAL_FADE), "ms"));
			}
		}

		// How a singer pushes.
		void addVoicePush(std::vector<ParamDef> &p)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = ParameterRegistry::modulePrefix(i);
				p.push_back(ParamDef::Float(prefix + vocal::BELLY_ID, "Belly", 0.0f, 100.0f, 0.0f, "%"));
				p.push_back(ParamDef::Menu(prefix + vocal::WHEEL_ID, "Voice Modulation Wheel", {std::begin(vocal::WHEELS), std::end(vocal::WHEELS)}));
			}
		}

		void addMouthKeys(std::vector<ParamDef> &p)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Bool(ParameterRegistry::modulePrefix(i) + vocal::MOUTH_KEYS_ID, "Mouth Keys", false));
		}

		void addWordKeys(std::vector<ParamDef> &p)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = ParameterRegistry::modulePrefix(i);
				p.push_back(ParamDef::Bool(prefix + vocal::WORD_KEYS_ID, "Word Keys", false));
				p.push_back(ParamDef::Bool(prefix + vocal::TIED_KEYS_ID, "Tied Keys Hold the Vowel", true));
				p.push_back(ParamDef::Bool(prefix + vocal::REST_LINE_ID, "Rest Begins the Next Line", true));
			}
		}

		// What the singer feels, and how much they shape a line by themselves.
		void addVoiceFeeling(std::vector<ParamDef> &p)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = ParameterRegistry::modulePrefix(i);
				p.push_back(ParamDef::Float(prefix + vocal::FEELING_ID, "Feeling", 0.0f, 100.0f, toFloat(100.0 * Feeling::PLAIN), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::PHRASING_ID, "Phrasing", 0.0f, 100.0f, 0.0f, "%"));
			}
		}

		// The line of whoever sings words, from note to note.
		void addVoiceLine(std::vector<ParamDef> &p)
		{
			const PitchLine usual;
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = ParameterRegistry::modulePrefix(i);
				p.push_back(ParamDef::Float(prefix + vocal::SLIDE_ID, "Slide", 0.0f, 100.0f, toFloat(100.0 * usual.slide), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::SCOOP_ID, "Scoop", 0.0f, toFloat(vocal::WIDEST_SCOOP), toFloat(usual.scoop), "cents"));
				p.push_back(ParamDef::Float(prefix + vocal::VIBRATO_ID, "Vibrato", 0.0f, toFloat(vocal::WIDEST_VIBRATO), toFloat(usual.vibrato), "cents"));
			}
		}

		// How whoever sings words says them.
		void addSpeechManner(std::vector<ParamDef> &p)
		{
			const SpeechManner usual;
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = ParameterRegistry::modulePrefix(i);
				p.push_back(ParamDef::Float(prefix + vocal::ARTICULATION_ID, "Articulation", 0.0f, 100.0f, toFloat(100.0 * usual.articulation), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::PUSH_ID, "Consonant Push", 0.0f, 100.0f, toFloat(100.0 * usual.push), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::RELEASED_ID, "p t k Breath", 0.0f, 300.0f, toFloat(100.0 * usual.release), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::SIDES_ID, "Side Air", 0.0f, 100.0f, toFloat(100.0 * usual.sides), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::ENDINGS_ID, "Endings", 0.0f, 100.0f, toFloat(100.0 * usual.endings), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::TEETH_ID, "Teeth", 0.0f, 100.0f, toFloat(100.0 * usual.teeth), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::TREMBLE_ID, "Tremble", 0.0f, 300.0f, toFloat(100.0 * usual.tremble), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::WEIGHT_ID, "Fold Weight", 0.0f, 100.0f, toFloat(100.0 * usual.weight), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::ROOM_ID, "Vowel Room", 0.0f, 100.0f, toFloat(100.0 * usual.room), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::BLEND_ID, "Blend", 0.0f, 100.0f, toFloat(100.0 * usual.blend), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::QUICK_ID, "Tongue Speed", 0.0f, 100.0f, toFloat(100.0 * usual.quick), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::TIP_ID, "Tongue Tip", 0.0f, 100.0f, toFloat(100.0 * usual.tip), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::GROOVE_ID, "Groove", 0.0f, 100.0f, toFloat(100.0 * usual.groove), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::MURMUR_ID, "b d g Voice", 0.0f, 200.0f, toFloat(100.0 * usual.murmur), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::STRIKE_ID, "Belly Attack", 0.0f, 100.0f, toFloat(100.0 * usual.attack), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::READY_ID, "Ready Mouth", 0.0f, 100.0f, toFloat(100.0 * usual.ready), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::SEAL_ID, "Nose Shut", 0.0f, 100.0f, toFloat(100.0 * usual.seal), "%"));
			}
		}

		// What the voice that sings words is made of.
		void addVoiceFlesh(std::vector<ParamDef> &p)
		{
			const VoiceFlesh person;
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = ParameterRegistry::modulePrefix(i);
				p.push_back(ParamDef::Menu(prefix + vocal::PAIRS_ID, "Pairs of Folds", {"One pair", "Two pairs", "Three pairs", "Four pairs"}, 0));
				p.push_back(ParamDef::Float(prefix + vocal::LARYNX_ID, "Larynx Width", 50.0f, 200.0f, toFloat(100.0 * person.larynx), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::THROAT_WIDTH_ID, "Throat Width", 50.0f, 200.0f, toFloat(100.0 * person.throat), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::SOFTNESS_ID, "Soft Flesh", 0.0f, 400.0f, toFloat(100.0 * person.softness), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::CHEST_ID, "Chest", 0.0f, 100.0f, toFloat(100.0 * person.chest), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::SPREAD_ID, "Pair Spread", 0.0f, 1200.0f, toFloat(1200.0 * person.spread), "cents"));
				p.push_back(ParamDef::Float(prefix + vocal::DENSITY_ID, "Fold Density", 30.0f, 300.0f, toFloat(100.0 * person.density), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::DAMPING_ID, "Fold Damping", 10.0f, 250.0f, toFloat(100.0 * person.damping), "%"));
				p.push_back(ParamDef::Float(prefix + vocal::HARDNESS_ID, "Fold Hardness", 10.0f, 1000.0f, toFloat(100.0 * person.hardness), "%"));
			}
		}

		// How unsure of itself the player of a module is when they play softly.
		void addHesitation(std::vector<ParamDef> &p)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Float(ParameterRegistry::modulePrefix(i) + hesitation::ID, "Hesitation", 0.0f, 100.0f, 0.0f, "%"));
		}

		// The notes a module holds under the melody of the others.
		void addDrones(std::vector<ParamDef> &p)
		{
			std::vector<std::string> pitches{drones::NONE};
			for (int note = MIDI_NOTE_MIN; note <= MIDI_NOTE_MAX; ++note)
				pitches.push_back(Tuning::noteName(note));
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = ParameterRegistry::modulePrefix(i);
				p.push_back(ParamDef::Bool(prefix + drones::ON_ID, "Holds Drones", false));
				p.push_back(ParamDef::Menu(prefix + drones::START_ID, "Drones Start", {std::begin(drones::STARTS), std::end(drones::STARTS)}, drones::WithPlaying));
				p.push_back(ParamDef::Float(prefix + drones::AFTER_ID, "Drones Hold On", 0.0f, toFloat(drones::LONGEST_AFTER), toFloat(drones::AFTER), "s"));
				p.push_back(ParamDef::Float(prefix + drones::STRENGTH_ID, "Drones Strength", 0.0f, 100.0f, toFloat(drones::STRENGTH), "%"));
				for (int d = 0; d < DronePlay::MOST; ++d)
				{
					const auto name = "Drone " + std::to_string(d + 1);
					p.push_back(ParamDef::Menu(prefix + drones::keyId(d), name + " Key", pitches));
					p.push_back(ParamDef::Menu(prefix + drones::noteId(d), name + " Note", pitches));
				}
			}
		}

		void addPadBlows(std::vector<ParamDef> &p)
		{
			for (int m = 0; m < NUM_MODULES; ++m)
				for (int pad = 0; pad < DRUM_PADS; ++pad)
				{
					const auto name = "Pad " + std::to_string(pad + 1);
					const auto id = [&](const char *what) { return ParameterRegistry::modulePrefix(m) + ParameterRegistry::padId(pad, what); };
					p.push_back(ParamDef::Float(id(PAD_HARDNESS_ID), name + " Hardness", -1.0f, 1.0f, 0.0f, ""));
					p.push_back(ParamDef::Float(id(PAD_GAIN_ID), name + " Mix Gain", toFloat(-mixer::MOST_GAIN), toFloat(mixer::MOST_GAIN), 0.0f, "dB"));
				}
		}

		void addModuleParameters(std::vector<ParamDef> &p, int moduleIndex)
		{
			const std::string prefix = ParameterRegistry::modulePrefix(moduleIndex);
			const auto &d = MODULE_DEFAULTS[moduleIndex];

			// Body
			p.push_back(ParamDef::Choice(prefix + "geom", "Body", GEOMETRY_NAMES, d.geom));
			p.push_back(ParamDef::Choice(prefix + "material", "Material", MaterialLibrary::names(), d.material));
			p.push_back(ParamDef::Bool(prefix + "keytrack", "Keytrack", true));
			p.push_back(ParamDef::Float(prefix + "pitch", "Tune", toFloat(PARAM_PITCH_MIN), toFloat(PARAM_PITCH_MAX), 0.0f, "st"));
			p.push_back(ParamDef::LogFloat(prefix + "size", "Size", toFloat(PARAM_SIZE_MIN), toFloat(PARAM_SIZE_MAX), DEFAULT_BODY_SIZE, "m"));
			p.push_back(ParamDef::LogFloat(prefix + "thickness", "Thickness", toFloat(PARAM_THICKNESS_MIN), toFloat(PARAM_THICKNESS_MAX), DEFAULT_BODY_THICKNESS, "m"));
			p.push_back(ParamDef::LogFloat(prefix + "tension", "Tension", toFloat(PARAM_TENSION_MIN), toFloat(PARAM_TENSION_MAX), DEFAULT_BODY_TENSION, "N"));
			p.push_back(ParamDef::Float(prefix + "shape", "Shape", toFloat(PARAM_UNIT_MIN), toFloat(PARAM_UNIT_MAX), 0.0f, ""));

			// Resonance
			p.push_back(ParamDef::Float(prefix + "pos", "Strike Point", toFloat(PARAM_POSITION_MIN), toFloat(PARAM_POSITION_MAX), DEFAULT_STRIKE_POSITION, ""));
			p.push_back(ParamDef::Float(prefix + "pickup", "Listen Point", toFloat(PARAM_POSITION_MIN), toFloat(PARAM_POSITION_MAX), 0.80f, ""));
			p.push_back(ParamDef::LogFloat(prefix + "loss", "Loss (1/Q)", toFloat(PARAM_LOSS_MIN), toFloat(PARAM_LOSS_MAX), DEFAULT_BODY_LOSS, ""));
			p.push_back(ParamDef::Float(prefix + "tilt", "Brightness", toFloat(PARAM_TILT_MIN), toFloat(PARAM_TILT_MAX), 0.0f, ""));
			p.push_back(ParamDef::Float(prefix + "detune", "Beating", 0.0f, toFloat(PARAM_DETUNE_MAX_CENTS), 0.0f, "ct"));

			// Snare unit (its own head and strands, driven by the body)
			std::vector<std::string> strandCounts;
			for (int count : SNARE_STRAND_COUNTS)
				strandCounts.push_back(std::to_string(count));
			const auto &snare = ParameterRegistry::snareUnitSuffixes();
			p.push_back(ParamDef::Float(prefix + snare[0], "Snares", toFloat(PARAM_UNIT_MIN), toFloat(PARAM_UNIT_MAX), 0.0f, ""));
			p.push_back(ParamDef::LogFloat(prefix + snare[1], "Head", toFloat(SNARE_HEAD_TENSION_MIN), toFloat(SNARE_HEAD_TENSION_MAX), toFloat(SNARE_HEAD_TENSION_DEFAULT), "N/m"));
			p.push_back(ParamDef::Float(prefix + snare[2], "Coupling", toFloat(PARAM_UNIT_MIN), toFloat(PARAM_UNIT_MAX), toFloat(SNARE_COUPLING_DEFAULT), ""));
			p.push_back(ParamDef::Choice(prefix + snare[3], "Strands", strandCounts, SNARE_STRAND_DEFAULT_CHOICE));
			p.push_back(ParamDef::Float(prefix + snare[4], "Level", toFloat(PARAM_UNIT_MIN), toFloat(PARAM_UNIT_MAX), toFloat(SNARE_LEVEL_DEFAULT), ""));

			// Excitation
			p.push_back(ParamDef::Choice(prefix + "exciter", "Exciter", EXCITER_NAMES, ExciterStrike));
			p.push_back(ParamDef::LogFloat(prefix + "force", "Force", toFloat(PARAM_FORCE_MIN), toFloat(PARAM_FORCE_MAX), DEFAULT_STRIKE_FORCE, ""));
			p.push_back(ParamDef::Float(prefix + "hardness", "Hardness", toFloat(PARAM_UNIT_MIN), toFloat(PARAM_UNIT_MAX), DEFAULT_HARDNESS, ""));
			p.push_back(ParamDef::Float(prefix + "release", "Damper", toFloat(PARAM_UNIT_MIN), toFloat(PARAM_UNIT_MAX), DEFAULT_DAMPER, ""));

			// Mix
			p.push_back(ParamDef::Float(prefix + "out_mix", "Out Send", 0.0f, 1.0f, d.outMix, ""));
			p.push_back(ParamDef::Float(prefix + "pan", "Pan", toFloat(PARAM_PAN_MIN), toFloat(PARAM_PAN_MAX), toFloat(PARAM_PAN_DEFAULT), "L/R"));
			p.push_back(ParamDef::LogFloat(prefix + "distance", "Distance", toFloat(ROOM_SOURCE_DISTANCE_MIN), toFloat(ROOM_SOURCE_DISTANCE_MAX), toFloat(ROOM_SOURCE_DISTANCE_DEFAULT), "m"));

			addLfoParameters(p, prefix, 0);
		}
	}

	std::string ParameterRegistry::modulePrefix(int moduleIndex)
	{
		return "m" + std::to_string(moduleIndex + 1) + "_";
	}

	std::string ParameterRegistry::lfoPrefix(const std::string &module, int slot)
	{
		return slot == 0 ? module : module + std::to_string(slot + 1) + "_";
	}

	std::string ParameterRegistry::lfoTargetSuffix(int target)
	{
		if (target <= LfoNone || target >= LFO_TARGET_COUNT)
			return "";
		if (target == LfoDistance)
			return "distance";
		if (target < LfoRateBase)
			return LFO_TARGET_SUFFIXES[target];
		return lfoPrefix("", (target - LfoRateBase) % LFOS_PER_MODULE) + (target < LfoDepthBase ? "lfo_rate" : "lfo_depth");
	}

	const std::vector<std::string> &ParameterRegistry::snareUnitSuffixes()
	{
		static const std::vector<std::string> suffixes = {"snares", "snare_head", "snare_coupling", "snare_strands", "snare_level"};
		return suffixes;
	}

	std::string ParameterRegistry::couplingId(int a, int b)
	{
		return "coup_" + std::to_string(std::min(a, b) + 1) + "_" + std::to_string(std::max(a, b) + 1);
	}

	const std::vector<ParamDef> &ParameterRegistry::definitions()
	{
		static const std::vector<ParamDef> defs = []
		{
			std::vector<ParamDef> p;

			for (int i = 0; i < NUM_MODULES; ++i)
				addModuleParameters(p, i);

			for (int a = 0; a < NUM_MODULES; ++a)
			{
				for (int b = a + 1; b < NUM_MODULES; ++b)
				{
					const std::string label = "Sympathy " + std::to_string(a + 1) + "-" + std::to_string(b + 1);
					p.push_back(ParamDef::Float(couplingId(a, b), label, 0.0f, 1.0f, (a == 0 && b == 1) ? 0.5f : 0.0f, ""));
				}
			}

			p.push_back(ParamDef::LogFloat("coup_room", "Room Size", toFloat(ROOM_SIZE_MIN), toFloat(ROOM_SIZE_MAX), toFloat(ROOM_SIZE_DEFAULT), "m"));
			for (int surface = 0; surface < ROOM_SURFACE_COUNT; ++surface)
			{
				const auto rs = static_cast<RoomSurface>(surface);
				p.push_back(ParamDef::Choice(roomSurfaceId(rs), ROOM_SURFACE_NAMES[surface], SurfaceMaterialLibrary::names(rs), SurfaceMaterialLibrary::defaultChoice(rs)));
			}
			p.push_back(ParamDef::Float("coup_furnish", "Furnishing", toFloat(ROOM_FURNISHING_MIN), toFloat(ROOM_FURNISHING_MAX), toFloat(ROOM_FURNISHING_DEFAULT), ""));
			p.push_back(ParamDef::Float("coup_level", "Master Level", -30.0f, 12.0f, 0.0f, "dB"));

			auto midiMode = ParamDef::Choice(SEQ_MIDI_MODE_ID, "MIDI Mode", {"Keys play notes", "Keys play scenes"}, SEQ_MIDI_MODE_NOTES);
			midiMode.session = true;
			p.push_back(midiMode);

			// Appended so existing scene sounds keep their parameter indices.
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Float(modulePrefix(i) + "key_spread", "Key Spread", -1.0f, 1.0f, 0.15f, "L/R"));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Bool(modulePrefix(i) + "keyboard", "Keyboard", true));
			p.push_back(ParamDef::Bool(ROOM_KEY_ID, "Key Distance", false));
			p.push_back(ParamDef::Float(ROOM_KEY_DEPTH_ID, "Depth", toFloat(PARAM_UNIT_MIN), toFloat(PARAM_UNIT_MAX),
									   toFloat(ROOM_KEY_DEPTH_DEFAULT), ""));
			p.push_back(ParamDef::Float(ROOM_KEY_PHASE_ID, "Phase", toFloat(-ROOM_KEY_HALF_TURN),
									   toFloat(ROOM_KEY_HALF_TURN), 0.0f, "deg"));

			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto id = [i](int t) { return modulePrefix(i) + lfoTargetSuffix(t); };
				const auto label = [](int t) { return LIP_NAMES[t - LfoVowel]; };
				p.push_back(ParamDef::Float(id(LfoVowel), label(LfoVowel), 0.0f, 1.0f, toFloat(LIPS_VOWEL_DEFAULT)));
				p.push_back(ParamDef::Float(id(LfoCall), label(LfoCall), 0.0f, 1.0f, 0.0f));
				p.push_back(ParamDef::Float(id(LfoCallPitch), label(LfoCallPitch), toFloat(-LIPS_CALL_MAX), toFloat(LIPS_CRY_MAX), toFloat(LIPS_CALL_INTERVAL), "st"));
				p.push_back(ParamDef::Bool(id(LfoToot), label(LfoToot), false));
				p.push_back(ParamDef::Bool(id(LfoNose), label(LfoNose), false));
			}
			// Append slots to preserve all existing MIDI Learn indices.
			for (int i = 0; i < NUM_MODULES; ++i)
				for (int slot = 1; slot < LEGACY_LFO_SLOTS; ++slot)
					addLfoParameters(p, modulePrefix(i), slot);
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Float(modulePrefix(i) + lfoTargetSuffix(LfoVowelAmount),
					LIP_NAMES[LfoVowelAmount - LfoVowel], 0.0f, 1.0f, toFloat(LIPS_AMOUNT_DEFAULT)));
			for (int i = 0; i < NUM_MODULES; ++i)
				for (int slot = LEGACY_LFO_SLOTS; slot < LFOS_PER_MODULE; ++slot)
					addLfoParameters(p, modulePrefix(i), slot);
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Bool(modulePrefix(i) + "lid_closed", "Closed Lid", false));
				p.push_back(ParamDef::Bool(modulePrefix(i) + "player_side", "Player Side", false));
				p.push_back(ParamDef::Bool(modulePrefix(i) + "board_solo", "Soundboard Solo", false));
			}
			std::vector<std::string> coursesByNumber{"Automatic"};
			for (int i = 1; i <= courses::HARP_COUNT; ++i)
				coursesByNumber.push_back("String " + std::to_string(i));
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Menu(modulePrefix(i) + "string_set", "String Set",
					{std::begin(courses::NAMES), std::end(courses::NAMES)}));
				p.push_back(ParamDef::Menu(modulePrefix(i) + "string_course", "String Number", coursesByNumber));
			}
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + "string_bridge", "String Bridge",
					{std::begin(bridge::NAMES), std::end(bridge::NAMES)}));
			std::vector<std::string> pitches;
			for (int note = MIDI_NOTE_MIN; note <= MIDI_NOTE_MAX; ++note)
				pitches.push_back(TarabTuning::noteLabel(note));
			auto pins = pitches;
			pins.insert(pins.begin(), {"Follow raga", "Mute"});
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = modulePrefix(i);
				p.push_back(ParamDef::Bool(prefix + tarab::ENABLE_ID, "Tarab Strings"));
				p.push_back(ParamDef::Bool(prefix + tarab::SOLO_ID, "Tarab Solo"));
				p.push_back(ParamDef::Float(prefix + tarab::LEVEL_ID, "Tarab Pickup", -tarab::PICKUP_LIMIT_DB, tarab::PICKUP_LIMIT_DB, 0.0f, "dB"));
				p.push_back(ParamDef::Menu(prefix + tarab::RAGA_ID, "Tarab Raga",
					{std::begin(tarab::RAGAS), std::end(tarab::RAGAS)}));
				p.push_back(ParamDef::Menu(prefix + tarab::TONIC_ID, "Tarab Sa", pitches, tarab::DEFAULT_SA));
				for (int slot = 0; slot < tarab::CAPACITY; ++slot)
					p.push_back(ParamDef::Menu(prefix + TarabTuning::wireId(slot), "Tarab " + std::to_string(slot + 1), pins));
			}
			const std::vector<std::string> air{std::begin(vocal::AIRS), std::end(vocal::AIRS)};
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = modulePrefix(i);
				p.push_back(ParamDef::Menu(prefix + vocal::STYLE_ID, "Voice Style",
					{std::begin(vocal::STYLES), std::end(vocal::STYLES)}));
				p.push_back(ParamDef::Menu(prefix + vocal::AIR_ID, "Voice Air", air));
				p.push_back(ParamDef::Float(prefix + vocal::HARMONIC_ID, vocal::HARMONIC_NAME, toFloat(vocal::FIRST_PARTIAL),
					toFloat(vocal::LAST_PARTIAL), toFloat(vocal::DEFAULT_PARTIAL), ""));
			}
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::LogFloat(modulePrefix(i) + bridge::CURVE_ID, "Jawari", bridge::MIN_CURVE, bridge::MAX_CURVE, 1.0f, "x"));
			std::vector<std::string> spans, widths{"Contact - follow tool"};
			for (int mm : pluck::SPANS)
				spans.push_back("Free length " + std::to_string(mm) + " mm");
			for (int mm : pluck::WIDTHS)
				widths.push_back("Contact " + std::to_string(mm) + " mm");
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = modulePrefix(i);
				p.push_back(ParamDef::Menu(prefix + pluck::TOOL, "Pluck Tool", {std::begin(pluck::NAMES), std::end(pluck::NAMES)}));
				p.push_back(ParamDef::Menu(prefix + pluck::SPAN, "Pluck Span", spans, pluck::DEFAULT_SPAN));
				p.push_back(ParamDef::Menu(prefix + pluck::WIDTH, "Pluck Width", widths));
			}
			std::vector<std::string> threads;
			for (int mm : bridge::THREAD_MM)
				threads.push_back(mm ? "Jawari - Jiva " + std::to_string(mm) + " mm" : "Jiva - Auto (Tanpura 5 mm)");
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + bridge::THREAD_ID, "Jiva", threads));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + "voicing", "Voicing",
					{"Polyphonic", "Mono", "Mono - Legato", "One voice per string", "One voice per string - Legato"}));
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = modulePrefix(i);
				p.push_back(ParamDef::Bool(prefix + meend::AUTO_ID, "Auto Meend", true));
				p.push_back(ParamDef::LogFloat(prefix + meend::TIME_ID, "Meend Time", meend::MIN_MS,
					meend::MAX_MS, meend::DEFAULT_MS, "ms"));
			}
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = modulePrefix(i);
				p.push_back(ParamDef::Bool(prefix + chikari::ENABLE_ID, "Chikari", false));
				p.push_back(ParamDef::Bool(prefix + chikari::PA_ID, "Chikari Pa", true));
			}
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Bool(modulePrefix(i) + tarab::PLAY_ID, "Play Tarab", false));
			}
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto prefix = modulePrefix(i);
				p.push_back(ParamDef::Bool(prefix + tarab::SWEEP_ID, "Tarab Sweep", false));
				p.push_back(ParamDef::Bool(prefix + tarab::AUTO_ID, "Tarab Auto", true));
				p.push_back(ParamDef::Float(prefix + tarab::GAP_ID, "Tarab Gap", tarab::MIN_GAP_MS,
					tarab::MAX_GAP_MS, tarab::DEFAULT_GAP_MS, "ms"));
			}
			for (int i = 0; i < NUM_MODULES; ++i)
				for (int j = 0; j < sitar::COUNT; ++j)
					p.push_back(ParamDef::Menu(modulePrefix(i) + sitar::id(j), "Key " + sitar::label(j), pitches, sitar::defaultKey(j)));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Bool(modulePrefix(i) + SEQ_ROUTE_ID, "Sequencer", true));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Bool(modulePrefix(i) + AUTO_TANPURA_ID, "Auto tanpura", false));
			for (int i = 0; i < NUM_MODULES; ++i)
				for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
					p.push_back(ParamDef::Bool(lfoPrefix(modulePrefix(i), slot) + LFO_TRIPLET_ID, "LFO triplet", false));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Bool(modulePrefix(i) + LIPS_DIDJ_ID, "Didgeridoo tract", false));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Bool(modulePrefix(i) + LIPS_PHONATION_ID, "Coupled lip voice", false));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Float(modulePrefix(i) + LIPS_MOUTH_ID, LIPS_MOUTH_NAME, 0.0f, 1.0f, toFloat(LIPS_MOUTH_DEFAULT)));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + drums::PARAMETER, "Drum", {std::begin(drums::NAMES), std::end(drums::NAMES)}));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + jingles::PARAMETER, "Bells", {std::begin(jingles::NAMES), std::end(jingles::NAMES)}));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + flutes::PARAMETER, "Flute", {std::begin(flutes::NAMES), std::end(flutes::NAMES)}));
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Menu(modulePrefix(i) + keyrange::LOW_ID, "First Key", pitches, MIDI_NOTE_MIN));
				p.push_back(ParamDef::Menu(modulePrefix(i) + keyrange::HIGH_ID, "Last Key", pitches, MIDI_NOTE_MAX));
				p.push_back(ParamDef::Menu(modulePrefix(i) + keyrange::OCTAVE_ID, "Octave",
					{std::begin(keyrange::OCTAVE_NAMES), std::end(keyrange::OCTAVE_NAMES)}, keyrange::OCTAVES));
			}
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + shaking::CADENCE_ID, "Shake Rate",
					{std::begin(shaking::CADENCES), std::end(shaking::CADENCES)}));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + wheels::RANGE_ID, "Pitch Wheel",
					{std::begin(wheels::RANGES), std::end(wheels::RANGES)}, wheels::DEFAULT_RANGE));
			p.push_back(ParamDef::Bool(ROOM_ON_ID, "Room", true));
			const auto degree = [&](const std::string &module, int d, const std::string &name)
			{
				p.push_back(ParamDef::Float(module + temperament::degreeId(d), name, toFloat(-temperament::MAX_COMMAS), toFloat(temperament::MAX_COMMAS), 0.0f, "commas"));
			};
			for (int i = 0; i < OCTAVE_SEMITONES; ++i) // the scale all modules shared: read in older sounds, no longer played
				degree({}, i, "Tune " + Tuning::pitchClassName(i));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + touch::TRIGGER_ID, "Key Trigger",
					{std::begin(touch::TRIGGERS), std::end(touch::TRIGGERS)}));
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Menu(modulePrefix(i) + roomkeys::CURVE_ID, "Key Distance Curve",
					{std::begin(roomkeys::CURVES), std::end(roomkeys::CURVES)}));
				p.push_back(ParamDef::Float(modulePrefix(i) + roomkeys::PHASE_ID, "Key Distance Phase", toFloat(-ROOM_KEY_HALF_TURN),
										   toFloat(ROOM_KEY_HALF_TURN), 0.0f, "deg"));
			}
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Bool(modulePrefix(i) + STEM_ROOM_ID, "Output In Room", false));
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Float(modulePrefix(i) + notedelay::TIME_ID, "Note Delay", 0.0f, notedelay::MAX_MS, 0.0f, "ms"));
				p.push_back(ParamDef::Bool(modulePrefix(i) + notedelay::SOFTER_ID, "Softer Is Later", false));
			}
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + vocal::SINGER_ID, "Singer", {std::begin(vocal::SINGERS), std::end(vocal::SINGERS)}));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + vocal::THROAT_ID, "Throat", {std::begin(vocal::THROATS), std::end(vocal::THROATS)}));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Bool(modulePrefix(i) + power::ID, "Module On", true));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Menu(modulePrefix(i) + breath::PARAMETER, "Breathing", {std::begin(breath::NAMES), std::end(breath::NAMES)}, static_cast<int>(CircularBreath)));
			MouthGesture rest;
			for (int i = 0; i < NUM_MODULES; ++i)
				for (int t = LfoJaw; t < LfoJaw + mouth::COUNT; ++t)
					p.push_back(ParamDef::Float(modulePrefix(i) + mouth::of(t).id, mouth::of(t).name, 0.0f, 1.0f, toFloat(*rest.organ(t)), ""));
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Bool(modulePrefix(i) + LIPS_SHUT_ID, LIPS_SHUT_NAME, false));
			for (const auto &[id, name] : {std::pair{mixer::MUTE_ID, "Mute"}, {mixer::SOLO_ID, "Solo"}})
				for (int i = 0; i < NUM_MODULES; ++i)
				{
					p.push_back(ParamDef::Bool(modulePrefix(i) + id, name, false));
					p.back().session = true;
				}
			std::vector<std::string> tonics;
			for (int i = 0; i < OCTAVE_SEMITONES; ++i)
				tonics.push_back(Tuning::pitchClassName(i));
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Menu(modulePrefix(i) + temperament::TONIC_ID, "Scale Tonic", tonics));
				for (int d = 0; d < OCTAVE_SEMITONES; ++d)
					degree(modulePrefix(i), d, "Scale Degree " + std::to_string(d + 1));
			}
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Menu(modulePrefix(i) + roomkeys::REPEATS_ID, "Key Distance Repeats",
					{std::begin(roomkeys::REPEATS), std::end(roomkeys::REPEATS)}));
				for (int k = 0; k < RoomKeyShape::POINTS; ++k)
					p.push_back(ParamDef::Float(modulePrefix(i) + roomkeys::pointId(k), "Key Distance Point " + std::to_string(k + 1), 0.0f, 1.0f, 0.5f, ""));
			}
			addGestureRoutes(p);
			addBodies(p);
			std::vector<std::string> strokes{"As built"};
			for (int key = 0; key < drums::STROKES; ++key)
				strokes.push_back("Stroke of " + Tuning::pitchClassName(key));
			strokes.push_back("Silent");
			for (int i = 0; i < NUM_MODULES; ++i)
				for (int pad = 0; pad < DRUM_PADS; ++pad)
				{
					const auto name = "Pad " + std::to_string(pad + 1);
					p.push_back(ParamDef::Menu(modulePrefix(i) + padId(pad, PAD_STROKE_ID), name + " Stroke", strokes));
					p.push_back(ParamDef::Float(modulePrefix(i) + padId(pad, PAD_PLACE_ID), name + " Place", -1.0f, 1.0f, 0.0f, ""));
					p.push_back(ParamDef::Float(modulePrefix(i) + padId(pad, PAD_FORCE_ID), name + " Force", 0.0f, toFloat(drums::MOST_PAD_FORCE), 1.0f, "x"));
				}
			std::vector<std::string> channels{"Every channel"};
			for (int c = 1; c <= midiroute::CHANNELS; ++c)
				channels.push_back("Channel " + std::to_string(c));
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Menu(modulePrefix(i) + midiroute::CHANNEL_ID, "MIDI Channel", channels));
				p.back().session = true;
			}
			for (int i = 0; i < NUM_MODULES; ++i)
				p.push_back(ParamDef::Float(modulePrefix(i) + mixer::GAIN_ID, "Gain", toFloat(-mixer::MOST_GAIN), toFloat(mixer::MOST_GAIN), 0.0f, "dB"));
			for (int i = 0; i < NUM_MODULES; ++i)
				for (int k = 0; k < AUTO_WIRES; ++k)
				{
					const auto number = std::to_string(k + 1);
					p.push_back(ParamDef::Float(modulePrefix(i) + courses::TANPURA_GAP_ID + number, "Tanpura Wait " + number, toFloat(courses::TANPURA_LEAST_GAP), toFloat(courses::TANPURA_MOST_GAP), toFloat(courses::TANPURA_GAPS[k]), "s"));
					p.push_back(ParamDef::Float(modulePrefix(i) + courses::TANPURA_TOUCH_ID + number, "Tanpura Force " + number, 0.0f, 1.0f, courses::TANPURA_TOUCH));
				}
			addAssembly(p);
			addPadBlows(p);
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Float(modulePrefix(i) + dice::INTENSITY_ID, "Dice Intensity", 0.0f, 1.0f, 0.5f, ""));
				p.back().session = p.back().retired = true;
			}
			p.push_back(ParamDef::LogFloat(dice::WAVE_ID, "Dice Wave", 2.0f, 32.0f, 8.0f, "throws"));
			p.back().session = p.back().retired = true;
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Float(modulePrefix(i) + dice::FLOOR_ID, "Dice Lowest", 0.0f, 1.0f, 0.15f, ""));
				p.back().session = p.back().retired = true;
			}
			std::vector<std::string> sources{"Off"};
			for (int c = 1; c <= input::CHANNELS; ++c)
				sources.push_back("Mono " + std::to_string(c));
			for (int c = 1; c < input::CHANNELS; ++c)
				sources.push_back("Stereo " + std::to_string(c) + " + " + std::to_string(c + 1));
			for (int place = place::FIRST_INPUT; place < place::COUNT; ++place)
			{
				const auto first = p.size();
				const auto prefix = modulePrefix(place);
				p.push_back(ParamDef::Menu(prefix + input::SOURCE, "Input Source", sources));
				p.push_back(ParamDef::Float(prefix + "pan", "Pan", -1.0f, 1.0f, input::PANS[place - place::FIRST_INPUT], "L/R"));
				p.push_back(ParamDef::LogFloat(prefix + "distance", "Distance", toFloat(ROOM_SOURCE_DISTANCE_MIN), toFloat(ROOM_SOURCE_DISTANCE_MAX), 1.5f, "m"));
				p.push_back(ParamDef::Float(prefix + mixer::GAIN_ID, "Gain", toFloat(-mixer::MOST_GAIN), toFloat(mixer::MOST_GAIN), 0.0f, "dB"));
				p.push_back(ParamDef::Float(prefix + mixer::LEVEL_ID, "Out Send", 0.0f, 1.0f, 1.0f, ""));
				p.push_back(ParamDef::Float(prefix + input::COMPRESSION, "Compression", 0.0f, 1.0f, 1.0f, ""));
				p.push_back(ParamDef::Bool(prefix + mixer::MUTE_ID, "Mute", false));
				p.push_back(ParamDef::Bool(prefix + mixer::SOLO_ID, "Solo", false));
				for (int m = 0; m < NUM_MODULES; ++m)
					p.push_back(ParamDef::Float(couplingId(m, place), std::string(input::name(place)) + " to " + MODULE_NAMES[m], 0.0f, 1.0f, 0.0f, ""));
				for (auto i = first; i < p.size(); ++i)
					p[i].session = true;
			}
			// Append after every existing strip to keep host parameter indices stable.
			for (int place = place::FIRST_INPUT; place < place::COUNT; ++place)
			{
				const auto first = p.size();
				const auto prefix = modulePrefix(place);
				p.push_back(ParamDef::Float(prefix + feel::SENSITIVITY, "Level", -36.0f, 24.0f, 0.0f, "dB"));
				p.push_back(ParamDef::Float(prefix + feel::THRESHOLD, "Threshold", feel::MIN_DB, -18.0f, feel::THRESHOLD_DB, "dB"));
				p.push_back(ParamDef::Float(prefix + feel::CURVE, "Curve", 0.5f, 2.0f, 1.0f, ""));
				for (auto i = first; i < p.size(); ++i)
					p[i].session = true;
			}
			for (int place = place::FIRST_INPUT; place < place::COUNT; ++place)
			{
				p.push_back(ParamDef::Float(modulePrefix(place) + feel::TONE, "Tone", 0.0f, 1.0f, feel::TONE_SHARE, ""));
				p.back().session = true;
			}
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Bool(modulePrefix(i) + feel::ON, "Feel", false));
				p.back().session = true;
				p.push_back(ParamDef::Bool(modulePrefix(i) + feel::BLANK, "Feel On Blank Pages", false));
				p.back().session = true;
			}
			{
				const auto first = p.size();
				p.push_back(ParamDef::Float(feel::REACTION_ID, "Reaction", 0.2f, 6.0f, static_cast<float>(feel::REACTION), "s"));
				p.push_back(ParamDef::Float(feel::AFTERGLOW_ID, "Afterglow", 1.0f, 60.0f, static_cast<float>(feel::MOMENTUM), "s"));
				p.push_back(ParamDef::Float(feel::DEPTH_ID, "Depth", 0.0f, 1.5f, 1.0f, ""));
				p.back().retired = true;
				p.push_back(ParamDef::Bool(feel::REST_ID, "Rests On The Drone", true));
				p.push_back(ParamDef::Bool(feel::LEARNS_ID, "Learns The Touch", true));
				for (auto i = first; i < p.size(); ++i)
					p[i].session = true;
			}
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const auto first = p.size();
				p.push_back(ParamDef::Float(modulePrefix(i) + feel::LEAST_ID, "Feel Min", 0.02f, 0.98f, feel::LEAST, ""));
				p.push_back(ParamDef::Float(modulePrefix(i) + feel::MIDDLE_ID, "Feel Middle", 0.02f, 0.98f, 0.5f, ""));
				p.push_back(ParamDef::Float(modulePrefix(i) + feel::MOST_ID, "Feel Max", 0.02f, 0.98f, feel::MOST, ""));
				for (auto j = first; j < p.size(); ++j)
					p[j].session = true;
			}
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Menu(modulePrefix(i) + player::ID, "Player", {std::begin(player::NAMES), std::end(player::NAMES)}));
				p.back().session = true;
			}
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Float(modulePrefix(i) + timing::LOOSE_ID, "Feel Loose", 0.0f, 1.0f, timing::LOOSE, ""));
				p.back().session = true;
			}
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Float(modulePrefix(i) + mirror::ID, "Feel Mirror", 0.0f, 1.0f, mirror::SHARE, ""));
				p.back().session = true;
			}
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Float(modulePrefix(i) + feel::HEED_ID, "Feel Sensitivity", 0.0f, feel::MOST_SHARE, 1.0f, ""));
				p.back().session = true;
				p.push_back(ParamDef::Float(modulePrefix(i) + feel::INFLUENCE_ID, "Feel Influence", 0.0f, feel::MOST_SHARE, 1.0f, ""));
				p.back().session = true;
			}
			for (int place = place::FIRST_INPUT; place < place::COUNT; ++place)
			{
				p.push_back(ParamDef::Float(modulePrefix(place) + feel::INFLUENCE_ID, "Influence", 0.0f, feel::MOST_SHARE, 1.0f, ""));
				p.back().session = true;
			}
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				p.push_back(ParamDef::Float(modulePrefix(i) + exchange::ID, "Feel Answers", 0.0f, 1.0f, exchange::SHARE, ""));
				p.back().session = true;
			}
			addBreath(p);
			addTouch(p);
			addReeds(p);
			addReedWheels(p);
			addDrones(p);
			addVoice(p);
			addVoicePush(p);
			addHesitation(p);
			addMouthKeys(p);
			addWordKeys(p);
			addVoiceFeeling(p);
			addVoiceLine(p);
			addSpeechManner(p);
			addVoiceFlesh(p);
			// A new gesture appends the controls of all four singers after the existing host parameters.
			for (const auto &path : PRONUNCIATIONS)
				for (int i = 0; i < NUM_MODULES; ++i)
					p.push_back(ParamDef::Float(ParameterRegistry::modulePrefix(i) + path.id, path.name, 0.0f, 100.0f, 0.0f, "%"));
			return p;
		}();

		return defs;
	}

	std::string ParameterRegistry::padId(int pad, const char *what) { return PAD_PREFIX + std::to_string(pad + 1) + "_" + what; }

	std::string ParameterRegistry::roomSurfaceId(RoomSurface surface)
	{
		static const char *const IDS[ROOM_SURFACE_COUNT] = {"coup_walls", "coup_floor", "coup_ceiling"};
		return IDS[std::clamp(static_cast<int>(surface), 0, ROOM_SURFACE_COUNT - 1)];
	}

	bool ParameterRegistry::isSession(const std::string &id)
	{
		for (const auto &def : definitions())
			if (def.id == id)
				return def.session;
		return false;
	}

	Settings ParameterRegistry::defaults()
	{
		Settings settings;
		for (const auto &def : definitions())
			settings.values[def.id] = def.defaultValue;
		return settings;
	}

	bool ParameterRegistry::sanitize(const Settings &in, Settings &out)
	{
		for (const auto &def : definitions())
		{
			const float value = in.get(def.id, def.defaultValue);
			if (!std::isfinite(value))
				return false;
			out.values[def.id] = std::clamp(value, def.min, def.max);
		}
		return true;
	}

	Settings ParameterRegistry::snapshot(const ParameterSource &source)
	{
		const auto &defs = definitions();
		Settings settings;
		for (std::size_t i = 0; i < defs.size(); ++i)
			settings.values[defs[i].id] = source.valueAt(i);
		return settings;
	}
}
