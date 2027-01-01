// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// What the notes show and take when they are sung: a syllable on each, the way from one to the next, and what a hand draws of the line.
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/WordReader.h"
#include "core/rolls/sung/SungSheet.h"
#include "core/rolls/sung/SungTimes.h"
#include "core/rolls/sung/VoiceBrush.h"
#include "models/window/ui.hpp"
#include "style/TextWidth.h"

using instrument::NOTE_LANE;
using instrument::Phrase;
using instrument::PhraseNote;
using instrument::SungSheet;
using instrument::SungSound;
using instrument::SungWord;
using instrument::VoiceBrush;
using instrument::WordReader;
using Touched = PhraseSheet::Touched;

namespace
{
	constexpr double USUAL_SWING = 0.4, WIDEST = 3.0, SWING_PIXELS = 60.0; // semitones on each side; px for one more
	constexpr double SWING_RATE = 5.5;									   // Hz, a singer's (Prame 1994: 5.5 to 6)
	constexpr float WORD = 13.0f, OVER = 15.0f, FIELD_HEIGHT = 20.0f, FIELD_LEAST = 74.0f, NARROWEST = 9.0f; // px
	constexpr float PALE = 0.45f, READ = 0.5f;							   // opacity: a word nobody can say; the dots under a first reading
	constexpr float GLIDE = 9.0f;										   // px, the most a way between two notes takes of each
	constexpr int GRAINS = 26;											   // of a consonant without voice

	juce::Font wordFont() { return juce::FontOptions(WORD, juce::Font::bold); }
	juce::String typed(const SungWord &word) { return word.holds ? juce::String("_") : juce::String::fromUTF8(word.text.c_str()) + (word.joins ? "-" : ""); }
}

void PhraseRoll::setVoice(bool roll, bool says, double seconds)
{
	const bool was = voiceTools.isVisible();
	voiceTools.refresh(roll, sheet.isLocked(NOTE_LANE), sheet.getTrack());
	secondsPerQuarter = juce::jmax(1.0e-3, seconds);
	if (was != roll)
	{
		stopWriting();
		resized();
	}
	if (std::exchange(speaks, says) != says)
		repaint();
}

instrument::StepTouch PhraseRoll::touchOf(const PhraseNote &note) const
{
	instrument::StepTouch touch;
	if (!note.word.holds)
		touch.words = note.word.sounds;
	return touch;
}

std::optional<std::size_t> PhraseRoll::chosenNote() const
{
	const auto &notes = sheet.drawn().notes;
	if (taken.size() != 1)
		return std::nullopt;
	const auto found = std::find(notes.begin(), notes.end(), taken.front());
	return found == notes.end() ? std::nullopt : std::make_optional(static_cast<std::size_t>(found - notes.begin()));
}

void PhraseRoll::chooseNote(std::size_t index)
{
	if (index < sheet.drawn().notes.size())
		take({sheet.drawn().notes[index]});
}

void PhraseRoll::reword(const SungWord &word, bool done)
{
	const auto at = chosenNote();
	if (!at || sheet.isLocked(NOTE_LANE))
		return;
	if (!std::exchange(shaping, true))
		sheet.begin();
	auto p = sheet.phrase();
	p.notes[*at].word = word;
	taken = {p.notes[*at]};
	sheet.publish(std::move(p), Touched::Notes);
	repaint();
	if (!done)
		return;
	shaping = false;
	sheet.end();
	preview.playOn(sheet.getTrack());
	preview.once(taken.front().note, taken.front().velocity, touchOf(taken.front()));
}

void PhraseRoll::writeWords()
{
	const auto &notes = sheet.drawn().notes;
	if (const auto at = chosenNote())
		return openWord(*at);
	const auto bare = std::find_if(notes.begin(), notes.end(), [](const auto &n) { return n.word.none(); });
	openWord(bare == notes.end() ? 0 : static_cast<std::size_t>(bare - notes.begin()));
}

void PhraseRoll::openWord(std::size_t index)
{
	const auto &notes = sheet.drawn().notes;
	if (index >= notes.size() || sheet.isLocked(NOTE_LANE) || !sheet.drawn().voice)
		return stopWriting();
	const auto &note = notes[index];
	if (note.start < frame.start || note.start >= frame.end - 0.1 * (frame.end - frame.start)) // it is brought in sight
	{
		const double span = frame.end - frame.start, from = juce::jmax(0.0, note.start - 0.15 * span);
		sheet.setView(from, from + span);
	}
	writing = index;
	take({sheet.drawn().notes[index]});
	reveal();
	word.setVisible(true);
	word.begin(typed(taken.front().word));
	placeWord();
	word.toFront(true);
	word.grabKeyboardFocus();
}

void PhraseRoll::placeWord()
{
	if (!writing || *writing >= sheet.drawn().notes.size())
		return;
	const auto box = frame.bounds(sheet.drawn().notes[*writing]);
	const auto plot = plotArea();
	const float width = juce::jmax(FIELD_LEAST, juce::jmin(160.0f, box.getWidth()));
	const float y = box.getY() - FIELD_HEIGHT - 1.0f >= plot.getY() ? box.getY() - FIELD_HEIGHT - 1.0f : box.getBottom() + 1.0f;
	word.setBounds(juce::Rectangle<float>(juce::jlimit(plot.getX(), juce::jmax(plot.getX(), plot.getRight() - width), box.getX() - 1.0f), juce::jlimit(plot.getY(), juce::jmax(plot.getY(), plot.getBottom() - FIELD_HEIGHT), y), width, FIELD_HEIGHT).toNearestInt());
}

void PhraseRoll::stopWriting()
{
	if (!writing.has_value() && !word.isVisible())
		return;
	writing.reset();
	word.setVisible(false);
	repaint();
}

void PhraseRoll::wrote(const juce::String &text, WordField::Then then)
{
	if (!writing)
		return;
	const auto at = *writing;
	const auto &notes = sheet.drawn().notes;
	if (at >= notes.size())
		return stopWriting();
	auto next = at + 1;
	if (text.trim() != typed(notes[at].word))
	{
		auto words = WordReader::line(text, sheet.drawn().spelling);
		if (words.empty())
			words.push_back({});
		sheet.edit(Touched::Notes, [&](Phrase &p) { next = SungSheet::write(p, sheet.grid().barQuarters(), at, words); });
		chooseNote(at);
		if (then == WordField::Then::Stay)
			preview.once(taken.front().note, taken.front().velocity, touchOf(taken.front()));
	}
	if (then == WordField::Then::Next && next < sheet.drawn().notes.size())
		return openWord(next);
	if (then == WordField::Then::Back && at > 0)
		return openWord(at - 1);
	const bool held = word.hasKeyboardFocus(true);
	stopWriting();
	if (held)
		grabKeyboardFocus();
}

void PhraseRoll::wordMenu(juce::PopupMenu &menu, bool locked) const
{
	const auto at = chosenNote();
	const auto &notes = sheet.drawn().notes;
	menu.addItem(Words, "Write the words", at.has_value() && !locked);
	menu.addItem(WordsLater, "Words from here, one note later", at && !locked);
	menu.addItem(WordsEarlier, "Words from here, one note earlier", at && *at > 0 && notes[*at - 1].word.none() && !locked);
	menu.addItem(NoWords, taken.size() > 1 ? "Take these words away" : "Take the word away", !locked && std::any_of(taken.begin(), taken.end(), [](const auto &n) { return !n.word.none(); }));
}

void PhraseRoll::runWords(int item)
{
	if (item == Words)
		return writeWords();
	const auto at = chosenNote();
	sheet.edit(Touched::Notes, [&](Phrase &p)
	{
		if (item == NoWords)
			SungSheet::silence(p, taken);
		else if (at)
			SungSheet::slide(p, sheet.grid().barQuarters(), *at, item == WordsLater);
	});
	if (at)
		chooseNote(*at);
}

// The line of the voice, or its vibrato: over the notes the hand crosses.
void PhraseRoll::drawVoice(const juce::MouseEvent &e)
{
	auto p = before;
	if (drag == Drag::Trace)
	{
		const instrument::PitchPoint here{frame.time(e.position.x), pitchUnder(e.position, e.mods)};
		// A hand that goes back takes its line again from there.
		while (!stroke.empty() && ((stroke.back().time >= here.time) == (here.time >= grabTime)))
			stroke.pop_back();
		stroke.push_back(here);
		auto line = stroke;
		std::sort(line.begin(), line.end(), [](const auto &a, const auto &b) { return a.time < b.time; });
		VoiceBrush::draw(p, line);
	}
	else
	{
		const double swing = juce::jlimit(0.0, WIDEST, USUAL_SWING + (grab.y - e.position.y) / SWING_PIXELS);
		VoiceBrush::shake(p, juce::jmin(grabTime, frame.time(e.position.x)), juce::jmax(grabTime, frame.time(e.position.x)), swing, SWING_RATE, secondsPerQuarter);
	}
	sheet.publish(std::move(p), Touched::Notes);
}

void PhraseRoll::straighten(const PhraseNote &note)
{
	sheet.edit(Touched::Notes, [&](Phrase &p)
	{
		for (auto &n : p.notes)
			if (n == note)
				VoiceBrush::straighten(n);
	});
}

void PhraseRoll::paintWords(juce::Graphics &g) const
{
	const auto &p = sheet.drawn();
	if (!p.voice)
		return;
	const auto &palette = ui::palette();
	juce::Graphics::ScopedSaveState save(g);
	g.reduceClipRegion(plotArea().toNearestInt());
	const auto seen = [&](double from, double to) { return to > frame.start && from < frame.end; };
	const double knobs = knob();
	const auto y = [&](const PhraseNote &n, double time) { return frame.row(n.note).getCentreY() - static_cast<float>(instrument::PhraseLine::pitchAt(p, n, time, knobs) - n.note) * frame.rowHeight(); };
	// Notes that touch are on one breath: the voice goes from one to the other.
	g.setColour(sheet.ink().withMultipliedAlpha(0.8f));
	for (std::size_t i = 1; i < p.notes.size(); ++i)
	{
		const auto &from = p.notes[i - 1], &to = p.notes[i];
		if (from.end() < to.start - instrument::SungTimes::TOUCH || !seen(from.start, to.end()) || from.note == to.note)
			continue;
		const float x = frame.x(to.start), before_ = juce::jmin(GLIDE, 0.3f * (x - frame.x(from.start))), after = juce::jmin(GLIDE, 0.3f * (frame.x(to.end()) - x));
		const juce::Point<float> a(x - before_, y(from, juce::jmax(from.start, frame.time(x - before_)))), b(x + after, y(to, juce::jmin(to.end() - 1e-6, frame.time(x + after))));
		juce::Path way;
		way.startNewSubPath(a);
		way.cubicTo({x, a.y}, {x, b.y}, b);
		g.strokePath(way, juce::PathStrokeType(juce::jmin(3.0f, 0.4f * frame.rowHeight()), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
	}
	// A consonant without voice is a cloud of breath.
	g.setColour(juce::Colour(palette.warmWhite).withAlpha(speaks ? 0.6f : 0.6f * PALE));
	for (const auto &sound : words)
	{
		if (sound.part == SungSound::Part::Vowel || sound.sound < 0 || instrument::SpokenSounds::at(sound.sound).voiced || sound.note >= p.notes.size() || !seen(sound.start, sound.end()))
			continue;
		const float left = frame.x(sound.start), width = juce::jmax(2.0f, frame.x(sound.end()) - left), middle = frame.row(p.notes[sound.note].note).getCentreY(), high = juce::jmin(22.0f, 1.4f * frame.rowHeight());
		juce::Random scatter(static_cast<juce::int64>(sound.note * 31 + static_cast<std::size_t>(sound.place) + 7)); // the same at each refresh
		for (int k = 0; k < GRAINS; ++k)
		{
			const float across = scatter.nextFloat(), down = scatter.nextFloat() - 0.5f;
			g.fillEllipse(left + width * across, middle + high * down, 1.4f, 1.4f);
		}
	}
	g.setFont(wordFont());
	for (std::size_t i = 0; i < p.notes.size(); ++i)
	{
		const auto &n = p.notes[i];
		if (n.word.none() || !seen(n.start, n.end()) || (writing && *writing == i))
			continue;
		const auto box = frame.bounds(n);
		float right = plotArea().getRight();
		for (std::size_t k = i + 1; k < p.notes.size(); ++k) // as far as the next word on the same height
			if (!p.notes[k].word.none() && std::abs(p.notes[k].note - n.note) * frame.rowHeight() < OVER)
			{
				right = frame.x(p.notes[k].start) - 2.0f;
				break;
			}
		float up = 0.0f; // a line that climbs pushes its word up
		for (const auto &point : n.contour)
			if (point.time * n.span() * frame.area.getWidth() / juce::jmax(1e-6, frame.end - frame.start) < 40.0)
				up = juce::jmax(up, point.value * frame.rowHeight());
		const float left = juce::jmax(box.getX(), frame.area.getX()) + 1.0f, top = box.getY() - OVER - up;
		const juce::Rectangle<float> place(left, top >= plotArea().getY() ? top : box.getBottom() + 1.0f, right - left, OVER);
		if (place.getWidth() < NARROWEST)
			continue;
		const auto text = n.word.holds ? juce::String("_") : juce::String::fromUTF8(n.word.text.c_str()) + (n.word.joins ? " -" : "");
		const float alpha = speaks ? 1.0f : PALE;
		g.setColour(juce::Colour(palette.warmWhite).withAlpha(alpha));
		g.drawText(text, place, juce::Justification::centredLeft, true);
		if (n.word.stress > 0.0f)
		{
			g.setColour(juce::Colour(palette.goldLight).withAlpha(alpha));
			g.fillRoundedRectangle(place.getX(), place.getY() - 1.0f, 4.0f + 14.0f * n.word.stress, 2.0f, 1.0f);
		}
		if (n.word.chosen || n.word.holds)
			continue;
		g.setColour(juce::Colour(palette.mediumGrey).withAlpha(READ * alpha));
		const float end = juce::jmin(place.getRight(), place.getX() + static_cast<float>(ui::textWidth(wordFont(), juce::String::fromUTF8(n.word.text.c_str()))));
		for (float x = place.getX(); x < end; x += 4.0f)
			g.fillRect(x, place.getBottom() - 1.0f, 1.5f, 1.5f);
	}
	if (p.waiting.empty())
		return;
	// Words that have no note yet wait after the last one.
	const double end = p.notes.empty() ? 0.0 : p.notes.back().end();
	const float row = p.notes.empty() ? plotArea().getCentreY() : frame.row(p.notes.back().note).getCentreY();
	g.setColour(juce::Colour(palette.warmWhite).withAlpha(PALE));
	g.drawText(WordReader::text(p.waiting), juce::Rectangle<float>(frame.x(end) + 8.0f, row - 0.5f * OVER, plotArea().getRight() - frame.x(end) - 8.0f, OVER), juce::Justification::centredLeft, true);
}
