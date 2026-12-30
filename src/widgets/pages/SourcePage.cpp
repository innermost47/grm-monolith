// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/SourcePage.h"
#include "core/strings/PluckConstants.hpp"
#include "core/drums/ShakeConstants.hpp"
#include "core/winds/VocalConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "widgets/modules/InstrumentMenu.h"

SourcePage::SourcePage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m), exciter(watched.exciter())
{
	section(nameOf(exciter));
	if (exciter == instrument::ExciterPluck)
		makePluck();
	else if (exciter == instrument::ExciterVoice)
		makeVoice();
	else
		makeShake();
	refresh();
}

bool SourcePage::has(int id) { return id == instrument::ExciterPluck || id == instrument::ExciterShake || id == instrument::ExciterVoice; }

juce::String SourcePage::nameOf(int id) { return id == instrument::ExciterPluck ? "Pluck" : id == instrument::ExciterShake ? "Shake" : "Voice"; }

void SourcePage::makePluck()
{
	using namespace instrument::pluck;
	menu(TOOL, "Finger or pick");
	span = &menu(SPAN, "Length past the grip", "Exposed length from grip to tip.");
	width = &menu(WIDTH, "Width of the contact", "Width of the contact along the string.");
	section("The stroke");
	knobs({"force", "hardness", "pos", "release"});
	follow(TOOL);
}

void SourcePage::makeVoice()
{
	using namespace instrument::vocal;
	menu(std::make_unique<InstrumentMenu>(ui, module, SINGER_ID), "Singer", "The formants of a man, a woman or a child. The note stays the one that is played.");
	air = &menu(AIR_ID, "Air", "How much air leaks behind the closed folds, from a clean voice to a whisper.");
	throat = &menu(THROAT_ID, "Throat", "The folds above the vocal folds. Squeezed: they narrow the way out, as in Mongolian singing. Kargyraa: slack and close, they beat once for two pulses, an octave below the key.");
	section("The breath in it");
	knobs({"force", "hardness", HARMONIC_ID, "release"});
	follow(STYLE_ID);
}

void SourcePage::makeShake()
{
	menu(instrument::shaking::CADENCE_ID, "Cadence");
	say(0, "The shaking lasts as long as the note is held. On a note value, the shakes land on the beat of the transport. Once per note plays a single shake, a little different each time.");
	section("The shake");
	knobs({"force", "hardness", "release"});
}

void SourcePage::refreshPluck()
{
	using namespace instrument::pluck;
	const int tool = read(TOOL);
	const bool string = watcher.body() == instrument::GEOM_STRING;
	span->setEnabled(tool >= Mizrab);
	width->setEnabled(string && tool != Classic);
	say(0, tool == Classic ? juce::String("Classic preserves the original pluck. A finger or a pick changes the release on any body.")
		   : tool == Coconut ? juce::String("The java of the sarod: a thick triangle of polished coconut shell, thinned at its tip.")
						   : juce::String(tool >= Mizrab ? "A longer tip bends more and releases more slowly. " : "The finger sets the release. Hardness controls the push. ") +
								 (string ? "A wider contact softens the upper partials." : "Contact width applies to strings only."));
	repaint();
}

void SourcePage::refreshVoice()
{
	using namespace instrument::vocal;
	const int style = read(STYLE_ID);
	const bool tract = watcher.body() == instrument::GEOM_VOCAL_TRACT;
	air->setEnabled(style != Legacy);
	throat->setEnabled(style != Legacy);
	say(0, style == Legacy ? "Original 0.6.0 choir with fixed breath noise. Choir gives a clean pad."
		   : style == Overtone && tract ? "On a low note held, Harmonic walks along the overtones: A at 110 Hz with a 0.17 m tract is a good place to begin."
		   : style == Overtone			? "A Vocal Tract is what focuses a harmonic. Other bodies hear a steady solo voice."
										: "Choir layers three singers. Solo holds one steady voice. Overtone with a Vocal Tract gives a second pitch.");
	repaint();
}

void SourcePage::refresh()
{
	refreshKnobs();
	if (span != nullptr)
		refreshPluck();
	if (air != nullptr)
		refreshVoice();
}
