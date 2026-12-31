// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/KeysPage.h"
#include "core/engine/CoreConstants.hpp"
#include "core/feel/FeelConstants.hpp"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/strings/MeendConstants.hpp"
#include "core/midi/MidiRouteConstants.hpp"
#include "core/midi/NoteDelayConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "core/midi/TouchConstants.hpp"
#include "core/midi/WheelConstants.hpp"
#include "core/player/HesitationConstants.hpp"
#include "core/winds/VocalConstants.hpp"
#include "PluginProcessor.h"
#include "models/drums/DrumId.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/strings/StringSet.hpp"
#include "models/midi/Voicing.hpp"
#include "widgets/keys/ComputerKeysPill.h"
#include "widgets/keys/ControllerMenu.h"

KeysPage::KeysPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	using namespace instrument;
	section("Played by");
	if (context.processor.standalone() != nullptr)
	{
		menu(std::make_unique<ControllerMenu>(context, m), "Controllers", "The controllers that play this module: one, several, or every one");
		menu(std::make_unique<ComputerKeysPill>(context), "Computer keyboard", "Where the letters of the computer play, and how hard. The middle row is the white keys of a piano, the one over it the black ones.");
	}
	menu(midiroute::CHANNEL_ID, "MIDI channel", "This module only hears what is played on this channel. In a DAW, each track can have its own.");
	toggle("keytrack", "Follows the notes", "Its body is tuned to each key; off, every key plays the body as it is");
	toggle("keyboard", "Keyboard", "The keys of the keyboard play it");
	toggle(SEQ_ROUTE_ID, "Sequencer", "Its track of the sequencer plays it");
	following = &toggle(feel::ON, "Feel", "While the song plays, its written part follows what is played on the other modules and the inputs. Never what is played on this one.");
	blank = &toggle(feel::BLANK, "Feel on blank pages", "Where nothing is written, it answers the others with notes of its own. Off, a blank page stays silent.");
	follow(feel::ON);
	section("Keys", 4);
	menu(keyrange::LOW_ID, "From", "First key that plays this module").setPitches(0);
	menu(keyrange::HIGH_ID, "To", "Last key that plays this module").setPitches(0);
	menu(keyrange::OCTAVE_ID, "Octave", "Octave the keys sound on a module that follows the notes");
	menu(wheels::RANGE_ID, "Pitch wheel", "How far the pitch wheel bends held notes. A sitar and a guzheng bend by their own reach.");
	mouth = &toggle(vocal::MOUTH_KEYS_ID, "Mouth keys", "From C1 the places where the mouth shuts, from C2 the vowels that open it, from C3 the melody. Off, every key is a note.");
	words = &toggle(vocal::WORD_KEYS_ID, "Word keys", "Each key sings the next syllable of the song that is written in the Voice roll. Off, or as a mouth, the keys are what they were.");
	ties = &toggle(vocal::TIED_KEYS_ID, "Tied keys hold the vowel", "A key taken before the other is left goes on with its vowel. Off, it sings the next syllable.");
	rests = &toggle(vocal::REST_LINE_ID, "A rest begins the next line", "After a silence, the keys leave the end of the line and begin the next one");
	follow(vocal::MOUTH_KEYS_ID);
	follow(vocal::WORD_KEYS_ID);
	section("Touch");
	voicing = &menu("voicing", "Notes at once", "Mono plays the last held key. Legato connects overlapping keys. Per-string modes need a string set.");
	menu(touch::TRIGGER_ID, "Sounds", "Plays the module as the key goes down, or as it comes back up");
	knob(notedelay::TIME_ID, "Delay", "How long after the key this module answers. The sequencer keeps its own timing.");
	voicing->lineOf = [this](int kept) { return static_cast<int>(watcher.heardVoicing(static_cast<Voicing>(kept))); };
	voicing->isHeard = [this](int choice)
	{
		return watcher.heardVoicing(static_cast<Voicing>(choice)) == static_cast<Voicing>(choice);
	};
	knob(touch::WEIGHT_ID, "Weight", "How heavy the keys feel. To the right, it takes a harder stroke for the same note: easier to play softly. To the left, a light finger is enough. What is written keeps its strength.");
	knob(hesitation::ID, "Hesitation", "How unsure a soft touch is. Played softly, no two notes are quite alike, and a held one trembles a little: the breath or the arm looks for its strength. A firm touch never does. At 0, the hand is perfect.");
	toggle(notedelay::SOFTER_ID, "Softer is later", "The softer the key, the longer the delay: none at full velocity");
	automatic = &toggle(meend::AUTO_ID, "Meend by keys", "Sitar legato: the pull follows the spacing of the keys on this string. Off, its time is set by hand.");
	travel = &knob(meend::TIME_ID, "Meend time", "How long the string is pulled from one note to the next");
	follow("voicing");
	follow(meend::AUTO_ID);
	refresh();
}

void KeysPage::refreshMeend()
{
	const bool pulls = watcher.hasStringOptions() && instrument::courses::pulledLayout(static_cast<instrument::StringSet>(watcher.stringSet()));
	show(*automatic, pulls);
	show(*travel, pulls);
	automatic->setEnabled(instrument::legato(static_cast<instrument::Voicing>(read("voicing"))));
	travel->setEnabled(automatic->isEnabled() && read(instrument::meend::AUTO_ID) == 0);
}

void KeysPage::refresh()
{
	for (auto *part : {mouth, words, ties, rests})
		show(*part, watcher.saysWords());
	words->setEnabled(read(instrument::vocal::MOUTH_KEYS_ID) == 0);
	for (auto *part : {ties, rests})
		part->setEnabled(watcher.keyMeaning() == instrument::KeyMeaning::Words);
	voicing->setEnabled(watcher.choosesVoicing());
	voicing->refresh();
	following->setEnabled(!watcher.isTanpura()); // a tanpura keeps its own turn
	blank->setEnabled(following->isEnabled() && read(instrument::feel::ON) != 0);
	refreshMeend();
	repaint();
}
