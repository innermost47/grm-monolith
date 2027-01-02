// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/ModuleControls.h"
#include "models/speech/Pronunciation.hpp"
#include "core/bodies/BodyConstants.hpp"
#include "core/strings/bridge/StringBridgeConstants.hpp"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/Flutes.h"
#include "core/winds/ReedKnobs.hpp"
#include "core/winds/Reeds.h"
#include "core/winds/SungBreath.h"
#include "core/winds/MouthConstants.hpp"
#include "models/drums/DrumId.hpp"
#include "models/drums/DrumPad.hpp"
#include "models/drums/JingleId.hpp"
#include <algorithm>
#include <map>
#include <set>
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/bodies/topologies/TopologyRegistry.h"
#include "models/bodies/ExciterType.hpp"
#include "models/gestures/LfoTarget.hpp"
#include "core/gestures/PhraseLane.h"
#include "models/bodies/ModuleGeom.hpp"

namespace instrument
{
	namespace
	{
		struct Naming
		{
			const char *label;
			const char *meaning;
		};

		// What the force and hardness knobs set for each exciter (see the exciters' noteOn / update).
		constexpr Naming FORCE[EXCITER_TYPE_COUNT] = {{"Force", "force"},	{"Force", "force"},	  {"Pressure", "pressure"},
													  {"Breath", "breath"}, {"Breath", "breath"}, {"Breath", "breath"},
													  {"Shake", "shake"}, {"Breath", "breath"}};
		constexpr Naming HARDNESS[EXCITER_TYPE_COUNT] = {{"Hardness", "hardness"},	   {"Hardness", "hardness"},
														 {"Bow Speed", "bow-speed"},   {"Overblow", "overblow"},
														 {"Embouchure", "embouchure"}, {"Pressed", "pressed"},
														 {"Grains", "grains"}, {"Lip Tension", "embouchure"}};
		// Where the exciter drives the body.
		constexpr Naming DRIVE_POINT[EXCITER_TYPE_COUNT] = {{"Strike Point", "position"},  {"Pluck Point", "pluck-point"},
															{"Bow Point", "bow-point"},	   {"Drive Point", "drive-point"},
															{"Drive Point", "drive-point"}, {"Drive Point", "drive-point"},
															{"Hit Point", "hit-point"}, {"Drive Point", "drive-point"}};
		// What the shape knob changes on each body.
		constexpr Naming SHAPE[GEOM_COUNT] = {{"Shape", "shape"},	  {"Shape", "shape"},		  {"Undercut", "undercut"},
											  {"Dense / Kettle", "kettle"}, {"Flat / Bell", "bell"}, {"Aspect", "aspect"},
											  {"Shape", "shape"},	  {"Shape", "shape"},		  {"Taper", "taper"},
											  {"Shape", "shape"}};

		// The icon of each knob that is an LFO target, when its meaning does not change.
		const std::map<std::string, std::string> &meanings()
		{
			static const std::map<std::string, std::string> m = {{"pos", "position"}, {flutes::LIPS_ID, "lips"}, {LIPS_VOWEL_ID, "vowel"}, {LIPS_MOUTH_ID, "mouth"}, {LIPS_AMOUNT_ID, "force"},
				{"lip_call", "pressed"}, {"lip_interval", "pitch"}, {"lip_toot", "overblow"}, {"lip_nose", "breath"}, {LIPS_SHUT_ID, "burst"},
				{vocal::HARMONIC_ID, "harmonic"}, {vocal::RING_ID, "larynx"}, {vocal::FOLDS_ID, "size"}, {vocal::FADE_ID, "breath"}, {vocal::BELLY_ID, "force"}, {vocal::FEELING_ID, "pressed"}, {vocal::PHRASING_ID, "breath"}, {vocal::SLIDE_ID, "pitch"}, {vocal::SCOOP_ID, "pitch"}, {vocal::VIBRATO_ID, "pitch"}, {vocal::ARTICULATION_ID, "mouth"}, {vocal::PUSH_ID, "force"}, {vocal::RELEASED_ID, "burst"}, {vocal::SIDES_ID, "mouth"}, {vocal::ENDINGS_ID, "breath"}, {vocal::TEETH_ID, "mouth"}, {vocal::TREMBLE_ID, "pitch"}, {vocal::WEIGHT_ID, "size"}, {vocal::ROOM_ID, "mouth"}, {vocal::BLEND_ID, "mouth"}, {vocal::QUICK_ID, "mouth"}, {vocal::TIP_ID, "mouth"}, {vocal::GROOVE_ID, "mouth"}, {vocal::MURMUR_ID, "breath"}, {vocal::STRIKE_ID, "force"}, {vocal::READY_ID, "mouth"}, {vocal::SEAL_ID, "mouth"}, {vocal::LARYNX_ID, "size"}, {vocal::THROAT_WIDTH_ID, "size"}, {vocal::SOFTNESS_ID, "mouth"}, {vocal::CHEST_ID, "size"}, {vocal::SPREAD_ID, "pitch"}, {vocal::DENSITY_ID, "size"}, {vocal::DAMPING_ID, "breath"}, {vocal::HARDNESS_ID, "force"}, {mouth::ORGANS[0].id, mouth::ORGANS[0].meaning}, {mouth::ORGANS[1].id, mouth::ORGANS[1].meaning},
				{mouth::ORGANS[2].id, mouth::ORGANS[2].meaning}, {mouth::ORGANS[3].id, mouth::ORGANS[3].meaning},
				{mouth::ORGANS[4].id, mouth::ORGANS[4].meaning}, {mouth::ORGANS[5].id, mouth::ORGANS[5].meaning}};
			return m;
		}

		// Whether these strings can stand on a body, or already do: a piano stays on its own table until its strings have a name.
		bool carries(const ControlContext &context) { return !context.piano || context.stringSet == PianoStrings; }
		bool stands(const ControlContext &context) { return carries(context) && body::known(context.body); }

		// The knobs of the body under the bridge, named as short as a knob is wide.
		ControlView bodyKnob(const std::string &suffix, const ControlContext &context)
		{
			static const std::map<std::string, const char *> names = {{body::KIND_ID, "Body"}, {body::WOOD_ID, "Table"}, {body::WIDTH_ID, "Table Width"},
				{body::THICKNESS_ID, "Thickness"}, {body::ARCH_ID, "Arch"}, {body::TENSION_ID, "Skin Tension"}, {body::DEPTH_ID, "Bowl Depth"},
				{body::HOLE_ID, "Sound Hole"}, {body::SEAT_ID, "Bridge Seat"}, {body::BRIDGE_ID, "Bridge Height"}, {body::LISTEN_ID, "String / Body"}, {body::CARRIER_ID, "Bridge"}};
			const bool string = context.geom == GEOM_STRING && context.keytrack && carries(context), built = string && body::known(context.body);
			const bool skin = built && TableWoods::get(context.table).skin();
			const bool heard = suffix == body::KIND_ID ? string : suffix == body::ARCH_ID ? built && !skin : suffix == body::TENSION_ID ? skin : built;
			return {names.at(suffix), suffix, heard};
		}

		std::string registryName(const std::string &suffix)
		{
			const std::string id = ParameterRegistry::modulePrefix(0) + suffix;
			for (const auto &d : ParameterRegistry::definitions())
				if (d.id == id)
					return d.name;
			return suffix;
		}

		// Singing words: what a knob does not do there, and why.
		constexpr const char *ONLY_AIR = "No effect while singing words: what is heard is the air of the mouth, and this knob works on what a body is made of. Its value is kept.";
		constexpr const char *ONLY_WORDS = "For a voice in the style Singing words: the other styles have neither this throat nor these breaths.";
		constexpr const char *BETWEEN_WORDS = "A word puts this organ where its sounds need it. The knob is heard on the notes that have no word.";
		constexpr const char *SHAPED[] = {mouth::ORGANS[0].id, mouth::ORGANS[1].id, mouth::ORGANS[2].id, mouth::ORGANS[3].id};

		ControlView named(const Naming &n, bool heard) { return {n.label, n.meaning, heard}; }
	}

	ControlView ModuleControls::view(const std::string &suffix, const ControlContext &context)
	{
		const int geom = context.geom, exciter = context.exciter;
		const bool keytrack = context.keytrack;
		const auto known = meanings().find(suffix);
		ControlView v{registryName(suffix), known != meanings().end() ? known->second : suffix, true};
		const Topology *topology = TopologyRegistry::forGeometry(geom);
		if (topology == nullptr)
		{
			v.heard = suffix == "geom";
			return v;
		}

		if (suffix.rfind(body::PREFIX, 0) == 0)
			return bodyKnob(suffix, context);
		if (suffix.rfind(PAD_PREFIX, 0) == 0) // the strokes of a drum whose keys are not notes
		{
			v.heard = geom == GEOM_MEMBRANE && context.drum != DrumFree && !keytrack;
			return v;
		}
		const int e = std::clamp(exciter, 0, EXCITER_TYPE_COUNT - 1);
		if (suffix == PhraseLane::BREATH) // the knob called Breath is how strong the player is
			return {"Blowing", "overblow", e == ExciterLips || SungBreath::is(e, context.voiceStyle) || Flutes::is(geom, e, context.flute) || Reeds::is(geom, e, context.reed)};
		if (suffix == bridge::CURVE_ID)
			return {"Jawari", "shape", geom == GEOM_STRING && keytrack && (!context.piano || stands(context)) &&
				bridge::topOf(context.stringBridge, context.stringSet, context.body, context.carrier).jawari};
		if (suffix.rfind("lip_", 0) == 0)
		{
			const auto gone = {LIPS_VOWEL_ID, LIPS_AMOUNT_ID, LIPS_MOUTH_ID};
			v.heard = e == ExciterLips && std::none_of(gone.begin(), gone.end(), [&](const char *id) { return suffix == id; });
			return v;
		}
		if (suffix.rfind(flutes::JET_PREFIX, 0) == 0 || suffix.rfind(flutes::PLAY_PREFIX, 0) == 0)
		{
			const bool ofVibrato = suffix != flutes::VIBRATO_ID && suffix.rfind(flutes::VIBRATO_ID, 0) == 0;
			const bool ofFlutes = suffix.rfind(flutes::JET_PREFIX, 0) == 0 || suffix == flutes::LEAP_ID || suffix == flutes::WHEEL_ID || suffix == flutes::PLAY[0].id;
			v.heard = (Flutes::is(geom, e, context.flute) || (!ofFlutes && Reeds::is(geom, e, context.reed))) && (suffix != flutes::FILM_ID || geom == GEOM_OPEN_TUBE) &&
				(suffix != flutes::NATURAL_ID || keytrack) && (suffix != flutes::PIPES_ID || (keytrack && !context.natural)) && (!ofVibrato || context.vibrato);
			return v;
		}
		if (suffix.rfind(reeds::PREFIX, 0) == 0)
		{
			v.heard = Reeds::is(geom, e, context.reed);
			return v;
		}
		const bool air = isAirColumn(geom);
		const bool vocal = geom == GEOM_VOCAL_TRACT;
		// On a keytracked solid, the network keeps the note by trading one dimension for another: the modes keep
		// their ratios, and only a bow (which feels the body's mobility) hears the trade.
		const bool tradedAway = keytrack && topology->followsNote() && !air && geom != GEOM_STRING && e != ExciterBow;

		// A set of jingles brings its own partials, struck and heard everywhere.
		if (geom == GEOM_BELL && context.jingles != JingleNone && (suffix == "shape" || suffix == "pos" || suffix == "pickup"))
			v.heard = false;
		// Only an overtone voice focuses its tract on a harmonic of the note.
		if (suffix == vocal::HARMONIC_ID)
		{
			v.heard = vocal && e == ExciterVoice && context.voiceStyle == vocal::Overtone;
			return v;
		}
		if (suffix == vocal::RING_ID || suffix == vocal::FOLDS_ID || suffix == vocal::FADE_ID || suffix == vocal::BELLY_ID || suffix == vocal::WHEEL_ID) // the drawn pulses have no folds
		{
			v.heard = e == ExciterVoice && (suffix == vocal::FADE_ID || context.voiceStyle != vocal::Legacy) && (suffix != vocal::RING_ID || vocal);
			return v;
		}
		const bool pronunciation = suffix.compare(0, 6, "voice_") == 0 && std::any_of(std::begin(PRONUNCIATIONS), std::end(PRONUNCIATIONS), [&](const auto &path) { return suffix == path.id; });
		if (pronunciation)
			v.meaning = "mouth";
		if (pronunciation || suffix == vocal::FEELING_ID || suffix == vocal::PHRASING_ID || suffix == vocal::SLIDE_ID || suffix == vocal::SCOOP_ID || suffix == vocal::VIBRATO_ID
			|| suffix == vocal::ARTICULATION_ID || suffix == vocal::PUSH_ID || suffix == vocal::RELEASED_ID || suffix == vocal::SIDES_ID || suffix == vocal::ENDINGS_ID || suffix == vocal::TEETH_ID || suffix == vocal::TREMBLE_ID || suffix == vocal::WEIGHT_ID
			|| suffix == vocal::ROOM_ID || suffix == vocal::BLEND_ID || suffix == vocal::QUICK_ID || suffix == vocal::TIP_ID || suffix == vocal::GROOVE_ID || suffix == vocal::MURMUR_ID || suffix == vocal::STRIKE_ID || suffix == vocal::READY_ID || suffix == vocal::SEAL_ID
			|| suffix == vocal::PAIRS_ID || suffix == vocal::LARYNX_ID || suffix == vocal::THROAT_WIDTH_ID || suffix == vocal::SOFTNESS_ID || suffix == vocal::CHEST_ID || suffix == vocal::SPREAD_ID || suffix == vocal::DENSITY_ID || suffix == vocal::DAMPING_ID || suffix == vocal::HARDNESS_ID)
		{
			v.heard = e == ExciterVoice && context.voiceStyle == vocal::Words;
			v.why = v.heard || e != ExciterVoice ? "" : ONLY_WORDS;
			return v;
		}
		if (vocal && e == ExciterVoice && context.voiceStyle == vocal::Words && (suffix == "loss" || suffix == "release")) // of a body: what is heard there is the air
		{
			v.heard = false;
			v.why = ONLY_AIR;
			return v;
		}
		if (suffix.rfind(mouth::PREFIX, 0) == 0)
		{
			// The ear of an overtone singer holds the mouth; only a voice sends air through the nose, and
			// whoever blows shuts it off.
			const bool sung = e == ExciterVoice && context.voiceStyle != vocal::Legacy;
			v.heard = e == ExciterLips ? suffix != mouth::of(LfoVelum).id
				: vocal && (suffix == mouth::of(LfoVelum).id ? sung : e != ExciterVoice || context.voiceStyle != vocal::Overtone);
			if (sung && vocal && context.voiceStyle == vocal::Words && std::find(std::begin(SHAPED), std::end(SHAPED), suffix) != std::end(SHAPED))
				v.why = BETWEEN_WORDS;
			return v;
		}
		if (suffix == "force")
			return named(FORCE[e], true);
		if (suffix == "hardness")
			return named(HARDNESS[e], true);
		if (suffix == "pos")
			return named(DRIVE_POINT[e], !vocal); // the tract is driven at the glottis and heard at the lips
		if (suffix == "shape" && geom == GEOM_STRING && (e == ExciterStrike || context.stringSet == PianoStrings) && keytrack)
			return {"Piano", "shape", true};
		if (suffix == "shape" && Flutes::is(geom, e, context.flute))
			return {"Breath Noise", "breath", true};
		if (suffix == "shape")
			return named(SHAPE[std::clamp(geom, 0, GEOM_COUNT - 1)], !vocal && geom != GEOM_STRING && geom != GEOM_OPEN_TUBE && geom != GEOM_CLOSED_TUBE &&
				!(geom == GEOM_MEMBRANE && context.drum > DrumZones)); // a drum brings its own modes
		if (suffix == "thickness")
		{
			if (geom == GEOM_STRING)
				return {"Diameter", "diameter", true};
			if (air)
				return {"Bore Radius", "bore-radius", true};
			v.heard = !vocal && !tradedAway;
		}
		else if (suffix == "tension")
		{
			v.label = geom == GEOM_MEMBRANE ? "Tension N/m" : "Tension N";
			v.heard = geom == GEOM_STRING || (geom == GEOM_MEMBRANE && !tradedAway);
		}
		else if (suffix == "size" && vocal)
			return {"Tract Length", "tract-length", true};
		// A keytracked size still counts: the network scales every note from it (the instrument's scale).
		else if (suffix == "pitch") // a vocal tract keeps its formants: only an exciter that plays the note follows
			v.heard = topology->followsNote() || readsNoteFrequency(e);
		else if (temperament::isScale(suffix)) // a body that keeps its own pitch has no scale
			v.heard = (keytrack && topology->followsNote()) || readsNoteFrequency(e);
		else if (suffix == "keytrack")
			v.heard = topology->followsNote();
		else if (suffix == "material")
			v.heard = !air && !vocal;
		else if (suffix == "pickup")
			v.heard = !vocal && (context.pickup || geom != GEOM_STRING || !keytrack || !stands(context));
		else if (suffix == "tilt") // a column's wall losses outweigh the loss the tilt shapes
			v.heard = (!air || e == ExciterLips) && !vocal;
		else if (suffix == "detune")
			v.heard = topology->hasDoublets();
		else if (suffix == "release") // a column's wall losses end a struck sound before the damper acts
			v.heard = !((air || vocal) && isImpulsive(e));
		else
		{
			const auto &snare = ParameterRegistry::snareUnitSuffixes();
			if (std::find(snare.begin(), snare.end(), suffix) != snare.end())
				v.heard = drivesSnareUnit(geom) && (context.snares || suffix == snare.front()); // the others wait for them
		}
		return v;
	}

	const std::vector<std::string> &ModuleControls::targetMeanings()
	{
		static const std::vector<std::string> all = []
		{
			std::set<std::string> found;
			for (int geom = GEOM_OFF; geom < GEOM_COUNT; ++geom)
				for (int exciter = 0; exciter < EXCITER_TYPE_COUNT; ++exciter)
					for (bool keytrack : {false, true})
						for (int t = LfoNone + 1; t < LfoRateBase; ++t)
							found.insert(view(ParameterRegistry::lfoTargetSuffix(t), {geom, exciter, keytrack}).meaning);
			return std::vector<std::string>(found.begin(), found.end());
		}();
		return all;
	}
}
