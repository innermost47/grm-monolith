// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/SourcePage.h"
#include "core/strings/PluckConstants.hpp"
#include "core/drums/ShakeConstants.hpp"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/Flutes.h"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/LipWheels.hpp"
#include "core/winds/ReedKnobs.hpp"
#include "core/winds/Reeds.h"
#include "core/winds/VocalConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "widgets/bodies/VowelMenu.h"
#include "widgets/modules/InstrumentMenu.h"

SourcePage::SourcePage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m), exciter(watched.exciter())
{
	section(nameOf(exciter), exciter == instrument::ExciterBlow || exciter == instrument::ExciterReed || exciter == instrument::ExciterVoice ? 3 : 2);
	if (exciter == instrument::ExciterPluck)
		makePluck();
	else if (exciter == instrument::ExciterVoice)
		makeVoice();
	else if (exciter == instrument::ExciterBlow)
		makeBlow();
	else if (exciter == instrument::ExciterLips)
		makeLips();
	else if (exciter == instrument::ExciterReed)
		makeReed();
	else
		makeShake();
	refresh();
}

bool SourcePage::has(const ModuleControlWatcher &watched)
{
	const int id = watched.exciter();
	return id == instrument::ExciterPluck || id == instrument::ExciterShake || id == instrument::ExciterVoice || id == instrument::ExciterLips || watched.isPipe() || watched.isReed();
}

juce::String SourcePage::nameOf(int id) { return id == instrument::ExciterPluck ? "Pluck" : id == instrument::ExciterShake ? "Shake" : id == instrument::ExciterBlow ? "Blow" : id == instrument::ExciterLips ? "Lips" : id == instrument::ExciterReed ? "Reed" : "Voice"; }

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
	vowel = &menu(std::make_unique<VowelMenu>(ui, module), "Vowel", "Where the mouth stands. Choosing one turns the knobs of the mouth, and each of them still turns afterwards.");
	air = &menu(AIR_ID, "Air", "How much air leaks behind the closed folds, from a clean voice to a whisper.");
	throat = &menu(THROAT_ID, "Throat", "The folds above the vocal folds. Squeezed: they narrow the way out, as in Mongolian singing. Kargyraa: slack and close, they beat once for two pulses, an octave below the key.");
	pushing = &menu(WHEEL_ID, "Modulation wheel", "Pitch vibrato: the note bends to and fro. Breath: the wheel pushes harder than the key asked for, and brought back down it calms the note, however hard it was struck. Calm to growl, for Singing words: the wheel stirs the singer, from wherever Feeling is up to fury, and its very top growls. The key still gives the breath.");
	section("The breath in it");
	knobs({"force", "hardness", FEELING_ID, PHRASING_ID, HARMONIC_ID, BELLY_ID, FADE_ID});
	section("The line, and the body");
	knobs({SLIDE_ID, SCOOP_ID, VIBRATO_ID, RING_ID, FOLDS_ID, "release"});
	follow(STYLE_ID);
}

void SourcePage::makeShake()
{
	menu(instrument::shaking::CADENCE_ID, "Cadence");
	say(0, "The shaking lasts as long as the note is held. On a note value, the shakes land on the beat of the transport. Once per note plays a single shake, a little different each time.");
	section("The shake");
	knobs({"force", "hardness", "release"});
}

void SourcePage::makeBlow()
{
	using namespace instrument::flutes;
	menu(std::make_unique<InstrumentMenu>(ui, module, PARAMETER), "Flute", "Choosing one sets every knob of this page, and the pipe with them. From there, each of them turns: any flute can become any other.");
	wheel = &menu(WHEEL_ID, "Modulation wheel", "Breath: the wheel blows harder than the key asked for. The note swells, then leaps to its next harmonic, and comes back lower than it left.");
	bend = &menu(PITCH_WHEEL_ID, "Pitch wheel", "Pitch bends the note. Lip opening lets more air through, or less: louder or softer, at the same speed.");
	section("The breath");
	knobs({"force", "hardness", LEAP_ID, SLIDE.id, PLAY[0].id, "shape", "release", VIBRATO_ID, PLAY[2].id, PLAY[3].id});
	section("The mouthpiece");
	knobs({JET[0].id, JET[1].id, JET[2].id, JET[3].id, JET[4].id, JET[5].id, JET[6].id, FILM_ID});
	pipes = &toggle(PIPES_ID, "One pipe a note", "As on a panpipe: each note has a pipe of its own bore, instead of holes along a single one");
	natural = &toggle(NATURAL_ID, "One pipe, no holes", "A single long pipe: each key takes the harmonic of it that is nearest, by the breath alone. On an Open Tube they are all there, on a Closed Tube one in two");
	follow(PARAMETER);
	follow(NATURAL_ID);
}

void SourcePage::makeReed()
{
	using namespace instrument;
	menu(std::make_unique<InstrumentMenu>(ui, module, reeds::PARAMETER), "Reed instrument", "Choosing one sets every knob of this page, and the pipe with them. From there, each of them turns: any of them can become any other.");
	wheel = &menu(reeds::WHEEL_ID, "Modulation wheel", "Breath: the wheel blows harder than the key asked for, louder and brighter. Brought back down, it calms the note. Brightness: the lips give the reed more room, and the harmonics stand out, at the same note and nearly the same strength.");
	bend = &menu(flutes::PITCH_WHEEL_ID, "Pitch wheel", "Pitch bends the note. Lip opening bites the reed or lets it go: the note rises or sags, thinner or fuller, most of all near the top of the instrument.");
	section("The breath");
	knobs({"force", "hardness", flutes::SLIDE.id, "release", flutes::VIBRATO_ID, flutes::PLAY[2].id, flutes::PLAY[3].id});
	section("The reed");
	knobs({reeds::REED[0].id, reeds::REED[1].id, reeds::REED[2].id, reeds::REED[3].id, reeds::REED[4].id, reeds::REED[5].id});
	follow(reeds::PARAMETER);
}

void SourcePage::refreshReed()
{
	const bool cane = instrument::Reeds::is(watcher.body(), exciter, read(instrument::reeds::PARAMETER));
	for (auto *part : std::initializer_list<juce::Component *>{wheel, bend})
		part->setEnabled(cane);
	say(0, cane ? "A reed has a weight: it follows the pipe up to its own resonance and no further. Low, it makes the sound dark, and it is the highest note there is. The pipe is cut again whenever the reed changes, so that the notes stay in tune."
				: "The plain reed answers at once, whatever the note. An instrument from the list has one of cane, and everything under it.");
	repaint();
}

void SourcePage::makeLips()
{
	using namespace instrument;
	menu(lipwheels::WHEEL_ID, "Modulation wheel", "Tongue: it goes to the front and the top of the mouth, and the highs open. Breath: the lips are blown harder than the key asked for.");
	menu(lipwheels::PITCH_WHEEL_ID, "Pitch wheel", "Pitch bends the note, tube and lips together. Lip tension leaves the tube as it is: the lips pull against it, then let go.");
	say(0, "The wheels do what a player does with the mouth, whose organs are on the Sound page. How far the pitch wheel goes is on the Keys page.");
	section("The breath");
	knobs({"force", "hardness", "release", "lip_call", "lip_interval", "lip_toot", "lip_nose", LIPS_SHUT_ID});
}

void SourcePage::refreshBlow()
{
	const bool flute = instrument::Flutes::is(watcher.body(), exciter, read(instrument::flutes::PARAMETER));
	for (auto *part : std::initializer_list<juce::Component *>{wheel, bend, pipes, natural})
		part->setEnabled(flute);
	pipes->setEnabled(flute && read(instrument::flutes::NATURAL_ID) == 0);
	say(0, flute ? "The key strikes the note, then the breath is alive: with the modulation wheel, or a breath controller, the artist blows harder. Bringing the wheel back down calms the note, however hard it was struck. Finger Slide is the time the fingers take between two notes that are tied."
				 : "Bellows blow an organ pipe, always the same way. A flute from the list has a mouth, and everything under it.");
	repaint();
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
	pushing->setEnabled(style != Legacy);
	vowel->setEnabled(tract && style != Overtone && style != Legacy); // an overtone singer moves the tongue by ear
	say(0, style == Legacy ? "Original 0.6.0 choir with fixed breath noise. Choir gives a clean pad."
		   : style == Overtone && tract ? "On a low note held, Harmonic walks along the overtones: A at 110 Hz with a 0.17 m tract is a good place to begin."
		   : style == Words				? "Singing words: each key sings the next syllable. Feeling goes from calm to fury, and on to a growl. Phrasing beats time with the hand while the transport runs, and lets the end of a written sentence fall."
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
	if (pipes != nullptr)
		refreshBlow();
	else if (wheel != nullptr)
		refreshReed();
}
