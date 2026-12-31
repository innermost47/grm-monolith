// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/SyllableLine.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/rolls/sung/SungTimes.h"
#include "models/window/ui.hpp"
#include "style/TextWidth.h"

using instrument::SpokenSounds;
using instrument::SungSound;
using Part = SungSound::Part;

namespace
{
	constexpr float WORDS = 15.0f, CORNER = 3.0f, SIGN = 12.0f, LEAST_SIGN = 7.0f, EDGE = 5.0f, HALF = 1.5f; // px; HALF: of its length, where a consonant takes twice as much
	juce::String signOf(int sound) { return sound < 0 ? juce::String("...") : juce::String::fromUTF8(SpokenSounds::at(sound).symbol); }
}

SyllableLine::SyllableLine(PhraseSheet &shared) : PhraseBoard(shared) { setName("Sounds of the words"); }

void SyllableLine::follow()
{
	const auto now = sheet.data().phrases.get(sheet.getPattern());
	const double pace = sheet.getVoice().secondsPerQuarter;
	const bool other = std::exchange(told, now) != now, hurried = std::exchange(tempo, pace) != pace;
	if (other || hurried)
		all = instrument::SungTimes::of(sheet.drawn(), juce::jmax(1.0e-3, pace));
	if (other || hurried || frame.start != sheet.view().start || frame.end != sheet.view().end)
		PhraseBoard::follow();
}

void SyllableLine::light(std::optional<SungSound> wanted)
{
	const auto same = [&] { return chosen.has_value() == wanted.has_value() && (!chosen || (chosen->note == wanted->note && chosen->part == wanted->part && chosen->place == wanted->place)); };
	if (same())
		return;
	chosen = wanted;
	repaint();
}

juce::Rectangle<float> SyllableLine::boundsOf(const SungSound &sound) const
{
	return juce::Rectangle<float>::leftTopRightBottom(frame.x(sound.start), frame.area.getY() + WORDS, frame.x(sound.end()), frame.area.getBottom()).reduced(0.5f, 0.0f);
}

const SungSound *SyllableLine::soundAt(juce::Point<float> position) const
{
	for (const auto &sound : all)
		if (position.x >= frame.x(sound.start) && position.x < frame.x(sound.end()))
			return &sound;
	return nullptr;
}

bool SyllableLine::isDrawn(const SungSound &sound) const
{
	const auto &s = sheet.drawn().notes[sound.note].word.sounds;
	const auto &group = sound.part == Part::Before ? s.before : sound.part == Part::After ? s.after : s.vowels;
	return group[static_cast<std::size_t>(sound.place)].drawn;
}

bool SyllableLine::onEdge(const SungSound &sound, juce::Point<float> position) const { return sound.part != Part::Vowel && !displaysLock() && frame.x(sound.end()) - position.x <= EDGE; }

void SyllableLine::mouseMove(const juce::MouseEvent &e)
{
	PhraseBoard::mouseMove(e);
	const auto *sound = soundAt(e.position);
	const bool edge = sound != nullptr && onEdge(*sound, e.position);
	setMouseCursor(edge ? juce::MouseCursor::LeftRightResizeCursor : sound != nullptr ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
	setTooltip(edge ? "Pull it: a consonant twice as long, or as short as before" : "Every sound where it is heard: the vowel on its note, the consonants before. Click one to change it.");
}

void SyllableLine::mouseDown(const juce::MouseEvent &e)
{
	pulled.reset();
	if (panning = e.mods.isMiddleButtonDown(); panning)
		return beginPan(e);
	const auto *sound = soundAt(e.position);
	if (sound == nullptr)
		return;
	const auto taken = *sound;
	if (onEdge(taken, e.position))
		pulled = taken;
	if (onChoose)
		onChoose(taken);
}

void SyllableLine::mouseDrag(const juce::MouseEvent &e)
{
	if (panning)
		return pan(e);
	if (!pulled || !onStretch || pulled->note >= sheet.drawn().notes.size())
		return;
	// It ends where its vowel begins, so it is its length that the hand gives.
	const bool drawn = isDrawn(*pulled), wanted = frame.time(e.position.x) - pulled->start > (drawn ? 0.5 * HALF : HALF) * pulled->length;
	if (wanted != drawn)
		onStretch(*pulled, wanted);
}

void SyllableLine::mouseUp(const juce::MouseEvent &) { pulled.reset(); }

juce::String SyllableLine::describe(juce::Point<float> position) const
{
	const auto *sound = soundAt(position);
	if (sound == nullptr)
		return {};
	return signOf(sound->sound) + "   " + juce::String(juce::roundToInt(1000.0 * tempo * sound->length)) + " ms";
}

void SyllableLine::paintBoard(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto &notes = sheet.drawn().notes;
	juce::Graphics::ScopedSaveState save(g);
	g.reduceClipRegion(frame.area.getSmallestIntegerContainer());
	// The words, over all the notes each one takes.
	g.setFont(juce::FontOptions(SIGN));
	for (std::size_t i = 0; i < notes.size();)
	{
		if (notes[i].word.none() || notes[i].word.holds)
		{
			++i;
			continue;
		}
		juce::String text;
		double end = notes[i].end();
		const double start = notes[i].start;
		for (bool on = true; on && i < notes.size(); ++i)
		{
			text << juce::String::fromUTF8(notes[i].word.text.c_str());
			end = notes[i].end();
			on = notes[i].word.joins;
			while (i + 1 < notes.size() && notes[i + 1].word.holds)
				end = notes[++i].end();
		}
		const auto place = juce::Rectangle<float>::leftTopRightBottom(frame.x(start), frame.area.getY(), frame.x(end), frame.area.getY() + WORDS);
		if (place.getRight() <= frame.area.getX() || place.getX() >= frame.area.getRight() || place.getWidth() < LEAST_SIGN)
			continue;
		const auto seen = place.withLeft(juce::jmax(place.getX(), frame.area.getX()));
		g.setColour(juce::Colour(p.warmWhite));
		g.drawText(text, seen.withTrimmedLeft(2.0f), juce::Justification::centredLeft, true);
		const float from = seen.getX() + static_cast<float>(ui::textWidth(juce::FontOptions(SIGN), text)) + 8.0f;
		if (from < seen.getRight() - 4.0f)
		{
			g.setColour(juce::Colour(p.darkGrey));
			g.fillRect(from, seen.getCentreY(), seen.getRight() - 4.0f - from, 1.0f);
		}
	}
	const auto ink = sheet.ink().withMultipliedBrightness(0.62f);
	for (const auto &sound : all)
	{
		const auto box = boundsOf(sound);
		if (box.getRight() <= frame.area.getX() || box.getX() >= frame.area.getRight() || box.getWidth() <= 0.0f)
			continue;
		const bool vowel = sound.part == Part::Vowel, on = chosen && chosen->note == sound.note && chosen->part == sound.part && chosen->place == sound.place;
		g.setColour(vowel ? ink.withMultipliedAlpha(sound.sound < 0 ? 0.55f : 1.0f) : juce::Colour(p.steelGrey).withAlpha(sound.sound >= 0 && SpokenSounds::at(sound.sound).voiced ? 0.75f : 0.45f));
		g.fillRoundedRectangle(box, CORNER);
		if (on)
		{
			g.setColour(juce::Colour(p.goldLight));
			g.drawRoundedRectangle(box.reduced(0.5f), CORNER, 1.6f);
		}
		if (box.getWidth() < LEAST_SIGN || sound.held)
			continue;
		g.setColour(juce::Colour(p.warmWhite));
		g.setFont(juce::FontOptions(SIGN, juce::Font::bold));
		g.drawText(signOf(sound.sound), box.withLeft(juce::jmax(box.getX(), frame.area.getX())), juce::Justification::centred, false);
	}
}
