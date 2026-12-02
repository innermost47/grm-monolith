// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/FactoryPresetLibrary.h"
#include <initializer_list>
#include <string>
#include "core/ParameterRegistry.h"
#include "models/ExciterType.hpp"
#include "models/LfoTarget.hpp"
#include "models/MaterialId.hpp"
#include "models/ModuleGeom.hpp"

namespace instrument
{
	namespace
	{
		using Values = std::vector<std::pair<std::string, float>>;
		using Entry = std::pair<const char *, float>;

		// Parameters of one module, written without its prefix.
		void module(Values &values, int moduleIndex, std::initializer_list<Entry> entries)
		{
			const std::string prefix = ParameterRegistry::modulePrefix(moduleIndex);
			for (const auto &[suffix, value] : entries)
				values.emplace_back(prefix + suffix, value);
		}

		// Global parameters (sympathy, room, master).
		void global(Values &values, std::initializer_list<Entry> entries)
		{
			for (const auto &[id, value] : entries)
				values.emplace_back(id, value);
		}

		constexpr float on(bool b) { return b ? 1.0f : 0.0f; }
		constexpr float g(ModuleGeom geom) { return static_cast<float>(geom); }
		constexpr float mat(MaterialId m) { return static_cast<float>(m); }
		constexpr float exc(ExciterType e) { return static_cast<float>(e); }
		constexpr float lfo(LfoTarget t) { return static_cast<float>(t); }

		// Drum heads: Mylar 10 mil (0.254 mm), as Remo Ambassador / Powerstroke batter heads.
		constexpr float DRUM_HEAD = 0.000254f;
		// Tension giving a head of diameter D the fundamental f: T = sigma (pi f D / j01)^2, sigma = rho h.
		// The tunings are the usual ones of each drum (kick ~55 Hz, floor tom E2, rack tom C3, snare ~200 Hz).
		constexpr float KICK_22_TENSION = 569.0f;
		constexpr float FLOOR_TOM_16_TENSION = 676.0f;
		constexpr float RACK_TOM_12_TENSION = 958.0f;
		constexpr float SNARE_14_TENSION = 3048.0f;

		std::vector<FactoryPreset> build()
		{
			std::vector<FactoryPreset> list;
			auto add = [&](const char *name, const char *category, const char *sources, auto fill)
			{
				FactoryPreset p{name, category, {}, sources};
				fill(p.values);
				// Modules a preset does not use are switched off.
				for (int m = 0; m < 4; ++m)
				{
					bool used = false;
					for (const auto &[id, v] : p.values)
						used |= id == ParameterRegistry::modulePrefix(m) + "geom";
					if (!used)
						module(p.values, m, {{"geom", g(GEOM_OFF)}});
				}
				list.push_back(std::move(p));
			};

			add("Init", "Init", "Default parameters.", [](Values &v)
				{ module(v, 0, {{"geom", g(GEOM_STRING)}}); module(v, 1, {{"geom", g(GEOM_PLATE)}}); });

			// ---- Drums: fixed pitch from the real drum's size and head ---------------------------------
			add("Kick 22in", "Drums", "22 in (0.559 m) shell, 10 mil Mylar head tuned ~55 Hz; dense membrane (the deep 0.1 kick).", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_MEMBRANE)}, {"material", mat(MATERIAL_MYLAR)}, {"keytrack", on(false)}, {"size", 0.559f},
								  {"thickness", DRUM_HEAD}, {"tension", KICK_22_TENSION}, {"shape", 0.0f}, {"pos", 0.1f}, {"pickup", 0.3f},
								  {"loss", 0.004f}, {"tilt", -0.4f}, {"exciter", exc(ExciterStrike)}, {"hardness", 0.3f}, {"force", 6.0f},
								  {"release", 0.0f}, {"out_mix", 0.9f}, {"pan", 0.0f}});
					global(v, {{"coup_room", 6.0f}, {"coup_absorp", 0.5f}}); });

			add("Floor Tom 16in", "Drums", "16 in (0.406 m) shell, 10 mil Mylar head tuned E2 (82 Hz); exact Bessel membrane.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_MEMBRANE)}, {"material", mat(MATERIAL_MYLAR)}, {"keytrack", on(false)}, {"size", 0.406f},
								  {"thickness", DRUM_HEAD}, {"tension", FLOOR_TOM_16_TENSION}, {"shape", 0.5f}, {"pos", 0.45f}, {"pickup", 0.6f},
								  {"loss", 0.002f}, {"detune", 6.0f}, {"exciter", exc(ExciterStrike)}, {"hardness", 0.6f}, {"force", 5.0f},
								  {"release", 0.0f}, {"out_mix", 0.8f}, {"pan", 0.2f}});
					global(v, {{"coup_room", 8.0f}, {"coup_absorp", 0.35f}}); });

			add("Rack Tom 12in", "Drums", "12 in (0.305 m) shell, 10 mil Mylar head tuned C3 (131 Hz).", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_MEMBRANE)}, {"material", mat(MATERIAL_MYLAR)}, {"keytrack", on(false)}, {"size", 0.305f},
								  {"thickness", DRUM_HEAD}, {"tension", RACK_TOM_12_TENSION}, {"shape", 0.45f}, {"pos", 0.45f}, {"pickup", 0.6f},
								  {"loss", 0.002f}, {"detune", 6.0f}, {"exciter", exc(ExciterStrike)}, {"hardness", 0.65f}, {"force", 5.0f},
								  {"release", 0.0f}, {"out_mix", 0.8f}, {"pan", -0.2f}});
					global(v, {{"coup_room", 8.0f}, {"coup_absorp", 0.35f}}); });

			add("Snare 14in", "Drums", "14 in (0.356 m) 10 mil head tuned ~200 Hz; thin steel plate rattling with it as snare wires.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_MEMBRANE)}, {"material", mat(MATERIAL_MYLAR)}, {"keytrack", on(false)}, {"size", 0.356f},
								  {"thickness", DRUM_HEAD}, {"tension", SNARE_14_TENSION}, {"shape", 0.5f}, {"pos", 0.35f}, {"pickup", 0.5f},
								  {"loss", 0.004f}, {"detune", 10.0f}, {"exciter", exc(ExciterStrike)}, {"hardness", 0.85f}, {"force", 6.0f},
								  {"release", 0.0f}, {"out_mix", 0.75f}});
					module(v, 1, {{"geom", g(GEOM_PLATE)}, {"material", mat(MATERIAL_STEEL)}, {"keytrack", on(false)}, {"size", 0.3f},
								  {"thickness", 0.0004f}, {"shape", 0.6f}, {"loss", 0.01f}, {"tilt", 0.5f}, {"exciter", exc(ExciterShake)},
								  {"force", 0.5f}, {"out_mix", 0.5f}});
					global(v, {{"coup_1_2", 1.0f}, {"coup_room", 7.0f}, {"coup_absorp", 0.4f}}); });

			add("Timpani 29in", "Drums", "29 in (0.737 m) kettledrum, 0.19 mm Mylar head (Fletcher & Rossing ch. 18); air-loaded partials, pitched.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_MEMBRANE)}, {"material", mat(MATERIAL_MYLAR)}, {"keytrack", on(true)}, {"size", 0.737f},
								  {"thickness", 0.00019f}, {"tension", 3000.0f}, {"shape", 1.0f}, {"pos", 0.6f}, {"pickup", 0.5f},
								  {"loss", 0.0008f}, {"detune", 3.0f}, {"exciter", exc(ExciterStrike)}, {"hardness", 0.35f}, {"force", 6.0f},
								  {"release", 0.3f}, {"out_mix", 0.8f}});
					global(v, {{"coup_room", 25.0f}, {"coup_absorp", 0.2f}}); });

			add("Shaker", "Drums", "Small wooden shell with grains: PhISEM grain collisions (Cook 1997).", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_PLATE)}, {"material", mat(MATERIAL_SPRUCE)}, {"keytrack", on(false)}, {"size", 0.08f},
								  {"thickness", 0.003f}, {"shape", 0.3f}, {"loss", 0.02f}, {"tilt", 0.6f}, {"exciter", exc(ExciterShake)},
								  {"hardness", 0.5f}, {"force", 6.0f}, {"out_mix", 0.8f}});
					global(v, {{"coup_room", 5.0f}, {"coup_absorp", 0.5f}}); });

			// ---- Mallets and bells --------------------------------------------------------------------
			add("Marimba", "Mallets", "Honduras rosewood bars ~2 cm thick tuned 1:4:10 over closed-tube resonators (Bork 1995).", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_BAR)}, {"material", mat(MATERIAL_ROSEWOOD)}, {"thickness", 0.02f}, {"shape", 1.0f},
								  {"pos", 0.5f}, {"pickup", 0.1f}, {"loss", 0.004f}, {"tilt", -0.3f}, {"exciter", exc(ExciterStrike)},
								  {"hardness", 0.3f}, {"force", 5.0f}, {"release", 0.1f}, {"out_mix", 0.8f}});
					module(v, 1, {{"geom", g(GEOM_CLOSED_TUBE)}, {"thickness", 0.025f}, {"pos", 0.95f}, {"pickup", 0.95f},
								  {"loss", 0.002f}, {"force", 0.1f}, {"out_mix", 0.5f}});
					global(v, {{"coup_1_2", 0.8f}, {"coup_room", 12.0f}}); });

			add("Vibraphone", "Mallets", "Aluminium bars 12.7 mm thick tuned 1:4:10, closed-tube resonators, motor tremolo.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_BAR)}, {"material", mat(MATERIAL_ALUMINIUM)}, {"thickness", 0.0127f}, {"shape", 1.0f},
								  {"pos", 0.5f}, {"pickup", 0.1f}, {"loss", 0.0002f}, {"exciter", exc(ExciterStrike)}, {"hardness", 0.5f},
								  {"force", 4.0f}, {"release", 0.7f}, {"out_mix", 0.8f}, {"lfo_target", lfo(LfoPickup)}, {"lfo_rate", 5.5f},
								  {"lfo_depth", 0.4f}});
					module(v, 1, {{"geom", g(GEOM_CLOSED_TUBE)}, {"thickness", 0.025f}, {"pos", 0.95f}, {"pickup", 0.95f},
								  {"loss", 0.001f}, {"force", 0.1f}, {"out_mix", 0.4f}});
					global(v, {{"coup_1_2", 0.7f}, {"coup_room", 12.0f}}); });

			add("Glockenspiel", "Mallets", "Steel bars about 6 mm thick, untuned free-bar overtones, brass mallets.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_BAR)}, {"material", mat(MATERIAL_STEEL)}, {"thickness", 0.006f}, {"shape", 0.0f},
								  {"pos", 0.5f}, {"pickup", 0.1f}, {"loss", 0.0001f}, {"exciter", exc(ExciterStrike)}, {"hardness", 0.95f},
								  {"force", 3.0f}, {"release", 0.2f}, {"out_mix", 0.7f}});
					global(v, {{"coup_room", 15.0f}}); });

			add("Church Bell", "Mallets", "Bell bronze (81Cu-19Sn) minor-third bell partials (Rossing & Perrin 1987), split degenerate modes.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_BELL)}, {"material", mat(MATERIAL_BELL_BRONZE)}, {"thickness", 0.04f}, {"shape", 1.0f},
								  {"pos", 0.95f}, {"pickup", 0.4f}, {"loss", 0.0001f}, {"detune", 4.0f}, {"exciter", exc(ExciterStrike)},
								  {"hardness", 0.9f}, {"force", 6.0f}, {"release", 0.0f}, {"out_mix", 0.8f}});
					global(v, {{"coup_room", 40.0f}, {"coup_absorp", 0.1f}}); });

			add("Gong", "Mallets", "Flat bell-bronze disc 0.6 m, 1.5 mm thick, at its own pitch; soft mallet.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_BELL)}, {"material", mat(MATERIAL_BELL_BRONZE)}, {"keytrack", on(false)}, {"size", 0.6f},
								  {"thickness", 0.0015f}, {"shape", 0.0f}, {"pos", 0.3f}, {"pickup", 0.7f}, {"loss", 0.0003f},
								  {"tilt", 0.3f}, {"detune", 8.0f}, {"exciter", exc(ExciterStrike)}, {"hardness", 0.25f}, {"force", 8.0f},
								  {"release", 0.0f}, {"out_mix", 0.8f}});
					global(v, {{"coup_room", 30.0f}, {"coup_absorp", 0.15f}}); });

			// ---- Strings ----------------------------------------------------------------------------
			add("Grand Piano", "Strings",
				"Steel string ~1.06 mm at ~670 N struck at 1/8 by a felt hammer (Chaigne & Askenfelt, JASA 95, 1994); "
				"unison courses beating; 9 mm spruce soundboard (Fletcher & Rossing ch. 12).",
				[](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_STRING)}, {"material", mat(MATERIAL_STEEL)}, {"thickness", 0.00106f}, {"tension", 670.0f},
								  {"pos", 0.125f}, {"pickup", 0.9f}, {"loss", 0.0004f}, {"tilt", 0.2f}, {"detune", 2.0f},
								  {"exciter", exc(ExciterStrike)}, {"hardness", 0.6f}, {"force", 5.0f}, {"release", 0.85f}, {"out_mix", 0.8f}});
					module(v, 1, {{"geom", g(GEOM_PLATE)}, {"material", mat(MATERIAL_SPRUCE)}, {"keytrack", on(false)}, {"size", 1.4f},
								  {"thickness", 0.009f}, {"shape", 0.3f}, {"loss", 0.005f}, {"force", 0.1f}, {"out_mix", 0.4f}});
					global(v, {{"coup_1_2", 0.6f}, {"coup_room", 14.0f}, {"coup_absorp", 0.3f}}); });

			add("Concert Harp", "Strings", "Nylon strings ~1 mm at ~100 N plucked mid-length by the finger; thin spruce soundboard.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_STRING)}, {"material", mat(MATERIAL_NYLON)}, {"thickness", 0.001f}, {"tension", 100.0f},
								  {"pos", 0.45f}, {"pickup", 0.85f}, {"loss", 0.0008f}, {"exciter", exc(ExciterPluck)}, {"hardness", 0.2f},
								  {"force", 5.0f}, {"release", 0.0f}, {"out_mix", 0.8f}});
					module(v, 1, {{"geom", g(GEOM_PLATE)}, {"material", mat(MATERIAL_SPRUCE)}, {"keytrack", on(false)}, {"size", 0.9f},
								  {"thickness", 0.003f}, {"shape", 1.0f}, {"loss", 0.006f}, {"force", 0.1f}, {"out_mix", 0.4f}});
					global(v, {{"coup_1_2", 0.6f}, {"coup_room", 18.0f}, {"coup_absorp", 0.2f}}); });

			add("Violin", "Strings", "Synthetic A string ~0.7 mm at ~50 N bowed at 1/10 (Askenfelt 1989); 2.8 mm spruce top; vibrato 5.5 Hz.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_STRING)}, {"material", mat(MATERIAL_NYLON)}, {"thickness", 0.0007f}, {"tension", 50.0f},
								  {"pos", 0.1f}, {"pickup", 0.95f}, {"loss", 0.001f}, {"exciter", exc(ExciterBow)}, {"hardness", 0.45f},
								  {"force", 3.0f}, {"release", 0.6f}, {"out_mix", 0.8f}, {"lfo_target", lfo(LfoPitch)}, {"lfo_rate", 5.5f},
								  {"lfo_depth", 0.02f}});
					module(v, 1, {{"geom", g(GEOM_PLATE)}, {"material", mat(MATERIAL_SPRUCE)}, {"keytrack", on(false)}, {"size", 0.35f},
								  {"thickness", 0.0028f}, {"shape", 0.4f}, {"loss", 0.01f}, {"force", 0.1f}, {"out_mix", 0.5f}});
					global(v, {{"coup_1_2", 0.7f}, {"coup_room", 15.0f}, {"coup_absorp", 0.25f}}); });

			add("Cello", "Strings", "Synthetic string ~1.2 mm at ~130 N, bowed; 4.5 mm spruce top.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_STRING)}, {"material", mat(MATERIAL_NYLON)}, {"thickness", 0.0012f}, {"tension", 130.0f},
								  {"pos", 0.1f}, {"pickup", 0.95f}, {"loss", 0.0008f}, {"exciter", exc(ExciterBow)}, {"hardness", 0.4f},
								  {"force", 4.0f}, {"release", 0.5f}, {"out_mix", 0.8f}, {"lfo_target", lfo(LfoPitch)}, {"lfo_rate", 5.0f},
								  {"lfo_depth", 0.015f}});
					module(v, 1, {{"geom", g(GEOM_PLATE)}, {"material", mat(MATERIAL_SPRUCE)}, {"keytrack", on(false)}, {"size", 0.75f},
								  {"thickness", 0.0045f}, {"shape", 0.4f}, {"loss", 0.008f}, {"force", 0.1f}, {"out_mix", 0.5f}});
					global(v, {{"coup_1_2", 0.7f}, {"coup_room", 15.0f}, {"coup_absorp", 0.25f}}); });

			// ---- Winds -------------------------------------------------------------------------------
			add("Concert Flute", "Winds", "Boehm flute: 19 mm bore, open at both ends, jet drive (Fletcher & Rossing ch. 16).", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_OPEN_TUBE)}, {"thickness", 0.0095f}, {"pos", 0.02f}, {"pickup", 0.98f}, {"loss", 0.0005f},
								  {"exciter", exc(ExciterBlow)}, {"hardness", 0.4f}, {"force", 4.0f}, {"release", 0.8f}, {"out_mix", 0.8f},
								  {"lfo_target", lfo(LfoPitch)}, {"lfo_rate", 5.0f}, {"lfo_depth", 0.012f}});
					global(v, {{"coup_room", 16.0f}, {"coup_absorp", 0.25f}}); });

			add("Clarinet", "Winds", "Cylindrical 15 mm bore closed by the reed: odd harmonics (Fletcher & Rossing ch. 15).", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_CLOSED_TUBE)}, {"thickness", 0.0075f}, {"pos", 0.01f}, {"pickup", 0.98f},
								  {"loss", 0.0005f}, {"exciter", exc(ExciterReed)}, {"hardness", 0.4f}, {"force", 10.0f}, {"release", 0.8f},
								  {"out_mix", 0.8f}});
					global(v, {{"coup_room", 14.0f}, {"coup_absorp", 0.3f}}); });

			add("Didgeridoo", "Winds", "1.3 m flared bore (narrow 3 cm to 9 cm bell) blown by the lips at its own drone (Fletcher 1983).", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_CONE)}, {"keytrack", on(false)}, {"size", 1.3f}, {"thickness", 0.045f}, {"shape", 0.33f},
								  {"pos", 0.15f}, {"pickup", 0.98f}, {"loss", 0.0005f}, {"exciter", exc(ExciterReed)}, {"hardness", 0.3f},
								  {"force", 12.0f}, {"release", 0.7f}, {"out_mix", 0.9f}, {"lfo_target", lfo(LfoShape)}, {"lfo_rate", 0.4f},
								  {"lfo_depth", 0.15f}});
					module(v, 1, {{"geom", g(GEOM_VOCAL_TRACT)}, {"size", 0.17f}, {"shape", 0.85f}, {"force", 0.1f}, {"out_mix", 0.3f}});
					global(v, {{"coup_1_2", 0.5f}, {"coup_room", 10.0f}, {"coup_absorp", 0.3f}, {"coup_level", 12.0f}}); });

			// ---- Voices ------------------------------------------------------------------------------
			add("Choir Aah", "Voices", "Men (17 cm tract) and women (14.5 cm, an octave up) singing /a/: Peterson & Barney formants, Rosenberg glottis.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_VOCAL_TRACT)}, {"size", 0.17f}, {"shape", 0.0f}, {"exciter", exc(ExciterVoice)},
								  {"hardness", 0.4f}, {"force", 5.0f}, {"release", 0.6f}, {"out_mix", 0.7f}, {"pan", -0.3f}});
					module(v, 1, {{"geom", g(GEOM_VOCAL_TRACT)}, {"size", 0.145f}, {"shape", 0.0f}, {"pitch", 12.0f},
								  {"exciter", exc(ExciterVoice)}, {"hardness", 0.3f}, {"force", 4.0f}, {"release", 0.6f}, {"out_mix", 0.6f},
								  {"pan", 0.3f}});
					global(v, {{"coup_1_2", 0.0f}, {"coup_room", 30.0f}, {"coup_absorp", 0.12f}}); });

			add("Choir Ooh", "Voices", "The same choir on /u/.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_VOCAL_TRACT)}, {"size", 0.17f}, {"shape", 1.0f}, {"exciter", exc(ExciterVoice)},
								  {"hardness", 0.3f}, {"force", 5.0f}, {"release", 0.6f}, {"out_mix", 0.8f}, {"pan", -0.3f}});
					module(v, 1, {{"geom", g(GEOM_VOCAL_TRACT)}, {"size", 0.145f}, {"shape", 1.0f}, {"pitch", 12.0f},
								  {"exciter", exc(ExciterVoice)}, {"hardness", 0.25f}, {"force", 4.0f}, {"release", 0.6f}, {"out_mix", 0.7f},
								  {"pan", 0.3f}});
					global(v, {{"coup_1_2", 0.0f}, {"coup_room", 30.0f}, {"coup_absorp", 0.12f}}); });

			// ---- Pads --------------------------------------------------------------------------------
			add("Deep Bowed Pad", "Pads", "A bowed dense membrane singing into a bowed steel plate, slow shape drift, large hall.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_MEMBRANE)}, {"material", mat(MATERIAL_MYLAR)}, {"thickness", DRUM_HEAD}, {"tension", 1500.0f},
								  {"shape", 0.0f}, {"pos", 0.3f}, {"loss", 0.0002f}, {"exciter", exc(ExciterBow)}, {"hardness", 0.3f},
								  {"force", 3.0f}, {"release", 0.3f}, {"out_mix", 0.7f}, {"pan", -0.4f}, {"lfo_target", lfo(LfoShape)},
								  {"lfo_rate", 0.1f}, {"lfo_depth", 0.3f}});
					module(v, 1, {{"geom", g(GEOM_PLATE)}, {"material", mat(MATERIAL_STEEL)}, {"thickness", 0.001f}, {"shape", 0.5f},
								  {"pos", 0.3f}, {"loss", 0.0002f}, {"exciter", exc(ExciterBow)}, {"hardness", 0.2f}, {"force", 2.0f},
								  {"release", 0.3f}, {"out_mix", 0.5f}, {"pan", 0.4f}, {"lfo_target", lfo(LfoPickup)}, {"lfo_rate", 0.13f},
								  {"lfo_depth", 0.4f}});
					global(v, {{"coup_1_2", 0.5f}, {"coup_room", 45.0f}, {"coup_absorp", 0.08f}}); });

			add("Glass Harmonica", "Pads", "Rubbed soda-lime glass bowl (Franklin's armonica), slow vibrato.", [](Values &v)
				{
					module(v, 0, {{"geom", g(GEOM_BELL)}, {"material", mat(MATERIAL_GLASS)}, {"thickness", 0.003f}, {"shape", 0.2f},
								  {"pos", 0.95f}, {"pickup", 0.5f}, {"loss", 0.0001f}, {"exciter", exc(ExciterBow)}, {"hardness", 0.15f},
								  {"force", 8.0f}, {"release", 0.4f}, {"out_mix", 0.8f}, {"lfo_target", lfo(LfoPitch)}, {"lfo_rate", 4.5f},
								  {"lfo_depth", 0.008f}});
					global(v, {{"coup_room", 25.0f}, {"coup_absorp", 0.15f}}); });

			return list;
		}
	}

	const std::vector<FactoryPreset> &FactoryPresetLibrary::presets()
	{
		static const std::vector<FactoryPreset> list = build();
		return list;
	}

	Settings FactoryPresetLibrary::settingsOf(const FactoryPreset &preset)
	{
		auto settings = ParameterRegistry::defaults();
		for (const auto &[id, value] : preset.values)
			settings.values[id] = value;
		return settings;
	}
}
