// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

// Where each factory template stands, in the order it is shown. A new one is added here.
namespace instrument::factoryShelves
{
	struct Place
	{
		const char *name, *category;
	};
	inline constexpr const char *START = "Start", *TOGETHER = "Together", *STRINGS = "Strings", *WINDS = "Winds", *DRONES = "Drones", *DRUMS = "Drums", *BELLS = "Bells", *VOICES = "Voices", *BY_ONE = "Played together";
	inline constexpr Place PLACES[] = {
		{"Sitar and Tabla", TOGETHER},
		{"Sitar", STRINGS},
		{"Electric Sitar", STRINGS},
		{"Sarod", STRINGS},
		{"Guzheng", STRINGS},
		{"Piano", STRINGS},
		{"Didgeridoo", WINDS},
		{"Concert Flute", WINDS},
		{"Alto Recorder", WINDS},
		{"Bansuri", WINDS},
		{"Shakuhachi", WINDS},
		{"Ney", WINDS},
		{"Dizi", WINDS},
		{"Xiao", WINDS},
		{"Quena", WINDS},
		{"Pan Flute", WINDS},
		{"Native American Flute", WINDS},
		{"Fujara", WINDS},
		{"Koncovka", WINDS},
		{"Storm Flute", WINDS},
		{"Giant Bamboo", WINDS},
		{"Ice Flute", WINDS},
		{"Paper Flute", WINDS},
		{"Clarinet", WINDS},
		{"Bass Clarinet", WINDS},
		{"Crumhorn", WINDS},
		{"Tenor Saxophone", WINDS},
		{"Oboe", WINDS},
		{"Bassoon", WINDS},
		{"Shehnai", WINDS},
		{"Midnight Clarinet", WINDS},
		{"Duduk", DRONES},
		{"Highland Bagpipe", DRONES},
		{"Uilleann Pipes", DRONES},
		{"Launeddas", DRONES},
		{"Shehnai and Sur", DRONES},
		{"Cave Duduk", DRONES},
		{"Tabla", DRUMS},
		{"Djembe", DRUMS},
		{"Darbouka", DRUMS},
		{"Daf", DRUMS},
		{"Tambourine", BELLS},
		{"Sleigh Bells", BELLS},
		{"Ghungroo", BELLS},
		{"Manjira", BELLS},
		{"Woman Singer", VOICES},
		{"Man Singer", VOICES},
		{"Singer with Words", VOICES},
		{"Speaking Voice", VOICES},
		{"Children Choir", VOICES},
		{"Voice Organ", VOICES},
		{"Mongolian Throat", VOICES},
		{"Kargyraa", VOICES},
	};
}
