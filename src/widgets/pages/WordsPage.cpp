// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/WordsPage.h"
#include "core/winds/VocalConstants.hpp"
#include "models/speech/Pronunciation.hpp"

WordsPage::WordsPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	using namespace instrument::vocal;
	section("The belly");
	say(0, "Belly Attack: the breath loads behind a shut mouth and goes at once. Consonant Push: it leans on every consonant. Ready Mouth: no wait after a key. Endings: the last p, t or k is heard.");
	knobs({STRIKE_ID, PUSH_ID, READY_ID, ENDINGS_ID});
	section("From sound to sound");
	say(1, "Articulation: from a mouth that chews to one that reaches every place. Blend: the tongue goes to its vowel during the consonant. Tongue Speed: how fast a mouth shuts and lets go. "
		   "Vowel Room: too little, and the voice comes back late.");
	knobs({ARTICULATION_ID, BLEND_ID, QUICK_ID, ROOM_ID});
	section("Consonants", 2, 7);
	say(2, "p t k Breath: how long they wait for the voice. b d g Voice: how much it goes on behind a shut mouth. Nose Shut: no air lost there. Side Air: an l by the sides of the tongue. "
		   "Teeth, Tongue Tip and Groove shape an s.");
	knobs({RELEASED_ID, MURMUR_ID, SEAL_ID, SIDES_ID, TEETH_ID, TIP_ID, GROOVE_ID});
	section("Pronunciation", 2, 6);
	say(3, juce::String::fromUTF8("R Shape moves from the uvula to a tongue roll. Close E moves from \xc3\xa8 to \xc3\xa9. Shape in the Voice roll changes just one sound."));
	for (const auto &path : instrument::PRONUNCIATIONS)
	{
		knobs({path.id});
		dial(path.id).getSlider().setTooltip(path.help);
	}
	refresh();
}
