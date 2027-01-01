// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "PluginProcessor.h"
#include "core/feel/AttackField.h"
#include "core/tuning/MusicalScales.h"
#include "style/IconLibrary.h"
#include <cmath>
#include <utility>
#include "core/gestures/GestureTargets.h"
#include "core/rolls/NoteTraits.h"
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/sung/SungSheet.h"
#include "core/rolls/PhraseEvents.h"
#include "core/sequencer/Quantizer.h"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"
#include "style/LiveMark.h"
#include "style/MenuPlace.h"
#include "style/TextWidth.h"
#include "widgets/sequencer/ClipKeys.h"
#include "widgets/rolls/phrase/PhrasePainter.h"
#include "widgets/rolls/phrase/WaveWord.h"

using instrument::NOTE_LANE;
using instrument::Phrase;
using instrument::PhraseEdit;
using instrument::PhraseNote;
using instrument::Quantizer;
using Touched = PhraseSheet::Touched;

namespace
{
	constexpr float LOOP_HEIGHT = 9.0f, RULER_HEIGHT = 15.0f;
	constexpr float VELOCITY_PIXELS = 80.0f, LEAST_VELOCITY = 0.05f;
	constexpr int TOOLS_FROM = 90; // px, of those of a flute: after the zoom
	constexpr double MIN_ROWS = 2.0, MAX_ROWS = 72.0, PITCHES = 128.0;
	constexpr int LEAST_FITTED = 8, MOST_FITTED = 36, OCTAVE = 12;
	constexpr double AROUND = 2.0;	  // semitones left beyond a note that is brought in sight
	constexpr float BEYOND = 2.5f;	  // px, of the mark of a note out of sight
	constexpr float GOOD_ROW = 15.0f, LINED_ROW = 7.0f; // px, the least for a line under each
	constexpr float PLAYED = 0.55f, BLACK_ROW = 0.55f, ROW_LINE = 0.13f, OCTAVE_LINE = 0.45f; // opacity
	constexpr float DRONE_ROW = 0.24f, DRONE_LINE = 0.45f;
	constexpr float ATTACK_RADIUS = 3.2f, TRAIL_SHARE = 0.32f, TRAIL_INSET = 12.0f, WORD_ROOM = 40.0f, LEAST_SWAY = 12.0f, THIN = 1.4f, THICK = 4.6f; // px: how far a wave goes at the least at full width, how thick its body is at the pins and between them
	constexpr double WORD_AFTER = 1500.0; // ms of rest between two strokes before a word says so
	enum MenuItem { Add = 1, Remove, Split, Cut, Copy, CopyAll, Paste, Duplicate, DuplicateAll, Delete, SelectAll, LoopSelection, ZoomSelection, Fit, Lock, Silence, HoldAll, RemoveEvent, ToGrid, AsPlayed, Event };
	constexpr double MAGNET = 0.25;	 // semitones around a key that fall on it
	juce::Font eventFont() { return juce::Font(juce::FontOptions(9.5f, juce::Font::bold)); }
	constexpr float EVENT = 12.0f, EVENT_GAP = 2.0f; // px, of a line of events at the top
	bool isBlack(int note) { return juce::MidiMessage::isMidiNoteBlack(note); }
}

PhraseRoll::PhraseRoll(UiContext &context, PhraseSheet &shared, Ruler wanted) : PhraseBoard(shared), followLive(context.view.pagesFollow), size(context.view.noteSize), keeper(context.processor.getLiveKeeper()), ruled(wanted == Ruler::With), voiceTools(context), fluteTools(context), preview(context), brushes(context, shared), drones(context)
{
	setName("Phrase notes");
	addAndMakeVisible(brushes);
	brushes.inLane = !ruled;
	addChildComponent(fluteTools);
	fluteTools.onFold = [this] { foldRows(); };
	addChildComponent(voiceTools);
	addChildComponent(word);
	voiceTools.onWrite = [this] { writeWords(); };
	voiceTools.onMouth = [this] { if (onMouth) onMouth(); };
	word.onWrite = [this](const juce::String &text, WordField::Then then) { wrote(text, then); };
	word.onAway = [this] { stopWriting(); grabKeyboardFocus(); };
	brushes.zoom = [this](double factor) { zoomPitch(factor, frame.area.getCentreY()); };
	brushes.choose = [this](bool detached) { chooseBrush(detached); };
	brushes.reading = [this](bool chronological) { readStroke(chronological); };
	brushes.catchPhrase = [this] { keepPlaying(); };
	brushes.link = [this](unsigned interval)
	{
		if (!sheet.drawn().paint || sheet.isLocked(NOTE_LANE) || taken.empty())
			return false;
		const auto chosen = taken;
		const bool add = std::any_of(chosen.begin(), chosen.end(), [&](const auto &n) { return !(n.harmony & interval); });
		Phrase::Notes adjusted;
		sheet.edit(Touched::Notes, [&](Phrase &p)
		{
			for (auto &n : p.notes)
				if (std::any_of(chosen.begin(), chosen.end(), [&](const auto &source)
					{ return n.strokeId ? n.strokeId == source.strokeId : source == n; }))
				{
					n.harmony = add ? (n.harmony | interval) : (n.harmony & ~interval);
					adjusted.push_back(n);
				}
		});
		take(std::move(adjusted));
		return true;
	};
}

juce::Rectangle<float> PhraseRoll::plotArea() const { return getLocalBounds().toFloat().withTrimmedTop(static_cast<float>(brushes.getHeight()) + (ruled ? LOOP_HEIGHT + RULER_HEIGHT : 0.0f)); }

void PhraseRoll::resized()
{
	auto bounds = getLocalBounds();
	brushes.setBounds(bounds.removeFromTop(juce::jmin(sheet.drawn().paint ? RollBrushBar::PAINT_HEIGHT : RollBrushBar::HEIGHT, getHeight() / 3)));
	fluteTools.setBounds(TOOLS_FROM, 0, juce::jmin(fluteTools.width(), juce::jmax(0, getWidth() - TOOLS_FROM)), brushes.getHeight());
	voiceTools.setBounds(TOOLS_FROM, 0, juce::jmin(VoiceTools::width(), juce::jmax(0, getWidth() - TOOLS_FROM)), brushes.getHeight());
	PhraseBoard::resized();
	auto area = bounds.toFloat();
	if (ruled)
	{
		loopStrip = area.removeFromTop(LOOP_HEIGHT);
		ruler = area.removeFromTop(RULER_HEIGHT);
	}
	if (rowAsked > 0.0f)
		showRows(frame.area.getHeight() / rowAsked);
	if (onPitchChange)
		onPitchChange();
}

void PhraseRoll::follow()
{
	brushes.refresh();
	if (brushes.getHeight() != juce::jmin(sheet.drawn().paint ? RollBrushBar::PAINT_HEIGHT : RollBrushBar::HEIGHT, getHeight() / 3))
		resized();
	// What is taken and is no longer there was changed elsewhere, or brought to the grid: it was played at the same time then.
	const auto &notes = sheet.drawn().notes;
	Phrase::Notes still;
	for (const auto &n : taken)
	{
		auto now = std::find(notes.begin(), notes.end(), n);
		if (now == notes.end() && sheet.drawn().paint)
			now = std::find_if(notes.begin(), notes.end(), [&n](const auto &o)
			{
				if (n.degrees.empty())
					return Quantizer::isSame(n, o) && n.contour == o.contour;
				return n.start == o.start && n.length == o.length && n.degreesPerOctave == o.degreesPerOctave && n.degrees == o.degrees;
			});
		if (now == notes.end() && drag == Drag::None)
			now = std::find_if(notes.begin(), notes.end(), [&n](const auto &o) { return Quantizer::isSame(n, o); });
		if (now != notes.end())
			still.push_back(*now);
	}
	taken = std::move(still);
	const auto now = sheet.getPattern();
	if (std::exchange(place, now) != now)
	{
		marks.clear();
		liveTime = 0.0;
		tracing = false;
		drag = Drag::None;
		stopWriting();
		taken.clear();
		preview.letGo();
		if (std::exchange(editing, false))
			sheet.end();
		if (const auto &view = sheet.view(); view.high > view.low && !frame.folds()) // as this phrase was left
		{
			middleAsked = 0.5 * (view.low + view.high);
			known = notes;
			rowAsked = view.rowHeight;
			showRows(rowAsked > 0.0f && frame.area.getHeight() > 0.0f ? frame.area.getHeight() / rowAsked : view.high - view.low);
		}
		else
			fitPitch();
	}
	else if (drag == Drag::None)
		reveal();
	PhraseBoard::follow();
	placeWord();
}

void PhraseRoll::fitPitch()
{
	known = sheet.drawn().notes;
	if (frame.folds()) // every fingering
	{
		frame.low = std::max(0, frame.foldFrom - 1);
		frame.high = std::min(static_cast<int>(PITCHES), frame.foldFrom + frame.foldSpan + 1);
		return shiftPitch(0.0);
	}
	frame.fitNotes(sheet.drawn().voices().notes, juce::jlimit(LEAST_FITTED, MOST_FITTED, juce::roundToInt(frame.area.getHeight() / GOOD_ROW)));
	shiftPitch(0.0);
}

void PhraseRoll::reveal()
{
	const auto &notes = sheet.drawn().notes;
	int low = 128, high = -1; // of those that were not there
	auto from = known.begin();
	for (const auto &n : notes)
	{
		from = std::find_if(from, known.end(), [&n](const auto &k) { return k.start >= n.start; });
		bool was = false;
		for (auto k = from; k != known.end() && k->start == n.start; ++k)
			was |= *k == n;
		if (was || (sheet.drawn().drawnRoll() && !sheet.recording && !n.contour.empty()))
			continue;
		low = std::min(low, n.note);
		high = std::max(high, n.note);
	}
	known = notes;
	if (frame.folds() || high < 0 || (low >= frame.low && high + 1 <= frame.high))
		return;
	if (sheet.recording || high + 1 - low + 2.0 * AROUND > frame.rows())
		return fitPitch();
	shiftPitch(low < frame.low ? low - AROUND - frame.low : high + 1 + AROUND - frame.high);
}

void PhraseRoll::showRows(double count)
{
	const double rows = juce::jlimit(MIN_ROWS, MAX_ROWS, count);
	frame.low = juce::jlimit(0.0, PITCHES - rows, middleAsked - 0.5 * rows);
	frame.high = frame.low + rows;
}

void PhraseRoll::keepRows()
{
	rowAsked = frame.rowHeight();
	middleAsked = 0.5 * (frame.low + frame.high);
	if (!frame.folds())
		sheet.keepRows(frame.low, frame.high, rowAsked);
}

void PhraseRoll::shiftPitch(double semitones)
{
	const double by = juce::jlimit(-frame.low, PITCHES - frame.high, semitones);
	frame.low += by;
	frame.high += by;
	keepRows();
	if (onPitchChange)
		onPitchChange();
	repaint();
}

void PhraseRoll::zoomPitch(double factor, float y)
{
	const double at = frame.pitch(y), share = (at - frame.low) / frame.rows();
	showRows(frame.rows() / factor);
	shiftPitch(at - share * frame.rows() - frame.low);
}

bool PhraseRoll::climb(double share)
{
	if (share != 0.0)
		shiftPitch(share * frame.rows());
	return true;
}

void PhraseRoll::setPointed(std::optional<int> note)
{
	if (std::exchange(pointed, note) != note && onPitchChange)
		onPitchChange();
}

bool PhraseRoll::isTaken(const PhraseNote &note) const { return std::find(taken.begin(), taken.end(), note) != taken.end(); }

void PhraseRoll::take(Phrase::Notes notes)
{
	taken = std::move(notes);
	if (taken.size() == 1 && taken.front().strokeId)
		brushes.displayReading(taken.front().flow);
	repaint();
}

std::optional<std::size_t> PhraseRoll::noteAt(const Phrase &p, juce::Point<float> position) const
{
	// The last one is drawn above the others.
	for (std::size_t i = p.notes.size(); i-- > 0;)
	{
		const auto &n = p.notes[i];
		const auto box = frame.bounds(n).expanded(REACH * 0.5f, 0.0f);
		if (position.x < box.getX() || position.x > box.getRight())
			continue;
		const double time = juce::jlimit(n.start, n.end(), frame.time(position.x));
		if (p.paint && pointAt(n, position) >= 0)
			return i;
		if (p.drawnRoll() ? std::abs(position.y - noteY(n, time)) <= std::max(REACH, 0.5f * box.getHeight()) : box.contains(position))
			return i;
	}
	return {};
}

float PhraseRoll::noteY(const PhraseNote &note, double time) const
{
	return frame.row(note.note).getCentreY() - static_cast<float>(pitchOf(note, time) - note.note) * frame.rowHeight();
}

int PhraseRoll::pointAt(const PhraseNote &note, juce::Point<float> position) const
{
	if (sheet.drawn().paint)
	{
		if (position.getDistanceFrom({frame.x(note.start), noteY(note, note.start)}) <= REACH)
			return 0;
		for (std::size_t i = 1; i < note.contour.size(); ++i)
		{
			const auto &point = note.contour[i];
			const auto x = frame.x(note.start + point.time * note.span());
			const auto y = frame.row(note.note).getCentreY() - point.value * frame.rowHeight();
			if (position.getDistanceFrom({x, y}) <= REACH)
				return static_cast<int>(i);
		}
		return -1;
	}
	if (!sings() || !isTaken(note) || note.brush != PhraseNote::Brush::Free)
		return -1;
	for (std::size_t i = 1; i + 1 < note.contour.size(); ++i)
	{
		const double t = note.start + note.contour[i].time * note.span();
		if (position.getDistanceFrom({frame.x(t), noteY(note, t)}) <= REACH)
			return static_cast<int>(i);
	}
	return -1;
}

void PhraseRoll::paintUnder(juce::Graphics &g)
{
	for (int n = frame.lowest(); n <= frame.highest(); ++n)
	{
		const auto row = frame.row(n);
		if (isBlack(n))
		{
			g.setColour(juce::Colour(ui::palette().obsidian).withAlpha(BLACK_ROW));
			g.fillRect(row);
		}
		if (n % OCTAVE == 0 || row.getHeight() >= LINED_ROW)
		{
			g.setColour(juce::Colour(ui::palette().steelGrey).withAlpha(n % OCTAVE == 0 ? OCTAVE_LINE : ROW_LINE));
			g.fillRect(row.withTop(row.getBottom() - 1.0f));
		}
		int droner = drones.moduleOfNote(n);
		for (int other = frame.shown(0); frame.folds() && droner == DroneMarks::NOBODY && other < 128; ++other)
			if (frame.shown(other) == n)
				droner = drones.moduleOfNote(other);
		if (droner != DroneMarks::NOBODY)
		{
			g.setColour(ui::moduleColour(droner).withAlpha(DRONE_ROW));
			g.fillRect(row);
			g.setColour(ui::moduleColour(droner).withAlpha(DRONE_LINE));
			g.fillRect(row.withSizeKeepingCentre(row.getWidth(), 1.0f));
		}
		if (pointed && *pointed == n)
		{
			g.setColour(juce::Colour(ui::palette().warmWhite).withAlpha(0.05f));
			g.fillRect(row);
		}
	}
	paintHarmonics(g);
}

void PhraseRoll::movePlayhead()
{
	if (drones.moved())
		repaint();
	PhraseBoard::movePlayhead();
	brushes.showTool();
	if (const auto stamp = keeper.shown(sheet.getTrack()).stamp; std::exchange(drawnTurn, stamp) != stamp)
		repaint();
	const auto &field = sheet.data().feel;
	const bool waves = sheet.drawn().flexible && WaveWord::of(sheet, false).isEmpty() && field.stirs(sheet.getTrack());
	const double seen = juce::Time::getMillisecondCounterHiRes();
	if (waves || sheet.playhead() < 0.0) // the wait begins with Play
		lastWave = seen;
	const auto word = sheet.drawn().flexible ? WaveWord::of(sheet, seen - lastWave > WORD_AFTER) : juce::String();
	if (std::exchange(waving, waves) || waves || word != waveWord) // once more as it comes to rest
		repaint();
	waveWord = word;
	const bool was = tracing;
	if (!sheet.drawn().paint || !field.enabled() || field.time() < liveTime)
	{
		liveTime = 0.0;
		marks.clear();
	}
	else if (followLive.load() && liveTime != field.time())
	{
		liveTime = field.time();
		marks.clear();
		field.trail(sheet.getTrack()).visit(liveTime - instrument::feel::MEMORY, [&](const auto &note)
		{
			if (note.start <= liveTime)
				marks.push_back(note);
		});
		std::sort(marks.begin(), marks.end(), [](const auto &a, const auto &b)
		{
			return a.start == b.start ? a.key < b.key : a.start < b.start;
		});
	}
	else
		return;
	tracing = !marks.empty();
	brushes.canKeep(tracing);
	if (tracing || was)
		repaint();
}

void PhraseRoll::paintWaves(juce::Graphics &g, const Phrase &p) const
{
	juce::Graphics::ScopedSaveState save(g);
	g.reduceClipRegion(frame.area.toNearestInt());
	const auto &field = sheet.data().feel;
	const bool active = WaveWord::of(sheet, false).isEmpty(); // what is drawn is what is heard
	const auto gold = juce::Colour(ui::palette().goldLight);
	bool said = waveWord.isEmpty() || frame.area.getHeight() < WORD_ROOM;
	for (const auto &n : p.notes)
	{
		if (!n.flexible() || n.start >= frame.end || n.end() <= frame.start)
			continue;
		juce::Path body, room;
		const float sway = juce::jmax(LEAST_SWAY / static_cast<float>(instrument::serpent::REACH), frame.rowHeight()); // px for a semitone
		const double left = n.start + n.length * n.pinA, right = n.start + n.length * n.pinB;
		// Twice round, along one side and back along the other: the snake, and the spindle where it may go, seen at rest too.
		const auto round = [&](juce::Path &path, auto &&side)
		{
			constexpr int steps = 96;
			for (int i = 0; i <= 2 * steps + 1; ++i)
			{
				const bool back = i > steps;
				const double share = static_cast<double>(back ? 2 * steps + 1 - i : i) / steps, t = left + share * (right - left);
				const auto [middle, half] = side(share);
				const juce::Point<float> edge(frame.x(t), noteY(n, t) - middle + (back ? half : -half));
				i == 0 ? path.startNewSubPath(edge) : path.lineTo(edge);
			}
			path.closeSubPath();
		};
		round(body, [&](double share)
		{
			const float bend = active ? static_cast<float>(field.motion(share, sheet.getTrack())) : 0.0f;
			return std::pair{bend * sway, 0.5f * (THIN + (THICK - THIN) * static_cast<float>(instrument::Serpent::body(share)))};
		});
		round(room, [&](double share) { return std::pair{0.0f, sway * static_cast<float>(instrument::serpent::REACH * instrument::Serpent::body(share))}; });
		g.setColour(gold.withAlpha(active ? 0.13f : 0.1f));
		g.fillPath(room);
		g.setColour(gold.withAlpha(active ? 0.95f : 0.45f));
		g.fillPath(body);
		for (const double pin : {left, right})
			g.drawEllipse(juce::Rectangle<float>(2 * ATTACK_RADIUS, 2 * ATTACK_RADIUS).withCentre({frame.x(pin), noteY(n, pin)}), 1.5f);
		if (std::exchange(said, true))
			continue;
		// Once, over the first of them: why it rests.
		const auto around = room.getBounds();
		const juce::Font font(juce::FontOptions(ui::Typography{}.small));
		auto place = juce::Rectangle<float>(juce::GlyphArrangement::getStringWidth(font, waveWord) + 12.0f, 16.0f).withCentre({around.getCentreX(), around.getY() - 14.0f});
		if (place.getY() < frame.area.getY())
			place.setY(around.getBottom() + 6.0f);
		place = place.constrainedWithin(frame.area);
		g.setColour(juce::Colour(ui::palette().obsidian).withAlpha(0.82f));
		g.fillRoundedRectangle(place, 5.0f);
		g.setColour(gold);
		g.setFont(font);
		g.drawText(waveWord, place, juce::Justification::centred);
	}
}

void PhraseRoll::paintTouches(juce::Graphics &g) const
{
	if (!tracing || !sheet.data().feel.enabled())
		return;
	juce::Graphics::ScopedSaveState save(g);
	g.reduceClipRegion(frame.area.toNearestInt());
	const float edge = frame.area.getRight() - TRAIL_INSET;
	const float span = std::max(0.0f, frame.area.getWidth() - 2 * TRAIL_INSET);
	const auto x = [&](double date)
	{
		const double age = std::max(0.0, liveTime - date);
		const double recent = std::min(1.0, age / instrument::feel::AFTERGLOW);
		const double distant = std::clamp((age - instrument::feel::AFTERGLOW) / (instrument::feel::MEMORY - instrument::feel::AFTERGLOW), 0.0, 1.0);
		return edge - span * static_cast<float>((1.0f - TRAIL_SHARE) * recent + TRAIL_SHARE * distant);
	};
	const auto y = [&](int key) { return std::clamp(frame.row(key).getCentreY(), frame.area.getY(), frame.area.getBottom()); };
	const auto live = juce::Colour(ui::palette().goldLight);
	const auto chord = [&](std::size_t i)
	{
		return (i > 0 && marks[i - 1].start == marks[i].start) || (i + 1 < marks.size() && marks[i + 1].start == marks[i].start);
	};
	for (std::size_t i = 0; i < marks.size(); ++i)
	{
		const auto &note = marks[i];
		const double end = note.end < 0.0 ? liveTime : note.end;
		const double age = liveTime - end;
		const float left = x(note.start), tip = x(end), row = y(note.key);
		const float r = 1.3f + ATTACK_RADIUS * note.strength;
		if (age > instrument::feel::AFTERGLOW)
		{
			const auto fade = static_cast<float>(std::max(0.0, 1.0 - age / instrument::feel::MEMORY));
			g.setColour(live.withAlpha(0.28f * fade));
			g.fillRect(left, row - 0.65f, std::max(1.5f, tip - left), 1.3f);
			continue;
		}
		const auto alpha = static_cast<float>(1.0 - 0.75 * std::clamp(age / instrument::feel::AFTERGLOW, 0.0, 1.0));
		const auto colour = live.withAlpha(alpha);
		// Connect only successive single notes. A chord has no arbitrary top-to-bottom order.
		if (i && !chord(i) && !chord(i - 1))
		{
			const auto &prior = marks[i - 1];
			const double lift = prior.lifted >= 0.0 ? prior.lifted : prior.end;
			if (lift >= 0.0 && std::abs(note.start - lift) <= instrument::feel::JOIN_GAP)
			{
				const float join = x(std::min(lift, (prior.start + note.start) * 0.5));
				const float middle = (join + left) * 0.5f;
				juce::Path arc;
				arc.startNewSubPath(join, y(prior.key));
				arc.cubicTo(middle, y(prior.key), middle, row, left, row);
				g.setColour(colour.withMultipliedAlpha(0.56f));
				g.strokePath(arc, juce::PathStrokeType(1.4f));
			}
		}
		const float finger = note.lifted >= 0.0 ? x(note.lifted) : tip;
		g.setColour(colour.withMultipliedAlpha(0.13f));
		g.fillRoundedRectangle(left - r, row - r, std::max(2 * r, tip - left + r), 2 * r, r);
		g.setColour(colour);
		g.fillRoundedRectangle(left, row - r * 0.5f, std::max(r, finger - left), r, r * 0.5f);
		if (tip > finger)
			g.drawLine(finger, row, tip, row, 1.0f);
		const float dot = note.end < 0.0 ? r : r * 0.55f;
		g.fillEllipse(tip - dot, row - dot, 2 * dot, 2 * dot);
	}
}

void PhraseRoll::paintAdded(juce::Graphics &g) const
{
	juce::Graphics::ScopedSaveState save(g);
	g.reduceClipRegion(frame.area.toNearestInt());
	const auto &turn = keeper.shown(sheet.getTrack());
	const auto mark = [&](const auto &one, const auto &draw)
	{
		if (one.at + one.length <= frame.start || one.at >= frame.end)
			return;
		PhraseNote note;
		note.start = one.at;
		note.length = one.length;
		note.note = one.key;
		const auto box = frame.bounds(note);
		draw(juce::Point<float>(box.getX() + 0.5f * box.getHeight(), box.getCentreY()), 0.5f * juce::jlimit(6.0f, 16.0f, box.getHeight()));
	};
	for (int i = 0; i < turn.accented; ++i)
	{
		const auto &one = turn.accents[static_cast<std::size_t>(i)];
		mark(one, [&](juce::Point<float> centre, float radius) { LiveMark::accent(g, centre, radius * (0.5f + 0.5f * one.velocity)); });
	}
	const auto added = [&](const instrument::LiveTurn::Note &one)
	{
		mark(one, [&](juce::Point<float> centre, float radius) { LiveMark::paint(g, centre, radius, one.velocity); });
	};
	std::for_each(turn.begin(), turn.end(), added);
	std::for_each(turn.answers.begin(), turn.answers.begin() + turn.answered, added);
}

void PhraseRoll::paintBoard(juce::Graphics &g)
{
	const auto &palette = ui::palette();
	const auto &p = sheet.drawn();
	if (sheet.ghosts)
		for (int t = NOTE_LANE + 1; t < instrument::PHRASE_LANES; ++t)
			if (!sings() || !instrument::PhraseEvents::shows(t)) // the line and its events are those curves
				PhrasePainter::curve(g, frame, p, t, juce::Colour(palette.warmWhite).withAlpha(0.14f), 1.0f, false);
	PhrasePainter::notes(g, frame, p, sheet.getVoice(), p.enabled ? sheet.ink() : sheet.ink().withMultipliedAlpha(0.6f), true);
	if (p.paint)
	{
		if (p.flexible)
			paintWaves(g, p);
		paintTouches(g);
		if (!p.locked[NOTE_LANE] && !brushes.drawing())
		{
			g.setColour(juce::Colour(palette.warmWhite).withAlpha(0.8f));
			for (const auto &n : p.notes)
			{
				const auto dot = [&](double date, float y, float radius)
				{
					if (date >= frame.start && date < frame.end && y >= frame.area.getY() && y < frame.area.getBottom())
						g.fillEllipse(frame.x(date) - radius, y - radius, radius * 2, radius * 2);
				};
				dot(n.start, noteY(n, n.start), ATTACK_RADIUS);
				for (const auto &point : n.contour)
					if (point.time > 0.0 && point.time * n.span() < n.length)
						dot(n.start + point.time * n.span(), frame.row(n.note).getCentreY() - point.value * frame.rowHeight(), ATTACK_RADIUS * 0.72f);
			}
		}
	}
	paintStages(g);
	paintWords(g);
	paintAdded(g);
	if (ruled) // no room for it in a lane
		PhrasePainter::played(g, frame, p, juce::Colour(palette.warmWhite).withAlpha(PLAYED));
	g.setColour(juce::Colour(palette.warmWhite));
	for (const auto &n : taken)
	{
		if (!p.drawnRoll())
		{
			g.drawRoundedRectangle(frame.bounds(n).expanded(0.5f), 3.0f, 1.6f);
			continue;
		}
		const auto handle = [&](double t, float radius)
		{
			g.fillEllipse(frame.x(t) - radius, noteY(n, t) - radius, 2 * radius, 2 * radius);
		};
		for (double t : {n.start, n.end()})
			handle(t, 4.0f);
		if (sings() && n.brush == PhraseNote::Brush::Free)
			for (const auto &point : n.contour)
				handle(n.start + point.time * n.span(), 2.5f);
	}
	if (!lasso.isEmpty())
	{
		g.setColour(juce::Colour(palette.warmWhite).withAlpha(0.08f));
		g.fillRect(lasso);
		g.setColour(juce::Colour(palette.warmWhite).withAlpha(0.6f));
		g.drawRect(lasso, 1.0f);
	}
	const auto drawHand = [&](const auto &points, float alpha)
	{
		if (points.size() < 2)
			return;
		juce::Graphics::ScopedSaveState save(g);
		g.reduceClipRegion(frame.area.toNearestInt());
		juce::Path path;
		for (const auto &point : points)
		{
			const float x = frame.x(point.quarter);
			const float y = frame.row(0).getCentreY() - static_cast<float>(point.pitch) * frame.rowHeight();
			if (&point == &points.front())
				path.startNewSubPath(x, y);
			else
				path.lineTo(x, y);
		}
		g.setColour(juce::Colour(palette.goldLight).withAlpha(alpha));
		g.strokePath(path, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
	};
	if (p.paint && drag == Drag::Sing)
		drawHand(ink, 0.75f);
	else if (p.paint && taken.size() == 1)
		drawHand(taken.front().ink, 0.36f);
	if (p.notes.empty() && !displaysLock() && !tracing)
	{
		g.setColour(juce::Colour(palette.mediumGrey));
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
		g.drawText(p.paint ? "Paint in the scale. Select a time range to change its brush." : p.voice ? "A click writes a note, a double click writes what it sings." : sings() ? "Draw a voice. Drag its line to move it." : "A click writes a note, a drag makes it longer.", plotArea(), juce::Justification::centred);
	}
	if (sings())
		paintEvents(g);
	paintBeyond(g);
	if (ruled)
		paintRuler(g);
}

void PhraseRoll::paintBeyond(juce::Graphics &g) const
{
	const auto plot = plotArea();
	g.setColour(sheet.ink().withAlpha(0.8f));
	for (const auto &n : sheet.drawn().notes)
		{
		const int at = frame.shown(n.note);
		double lowest = at, highest = at;
		for (const auto &point : n.contour)
		{
			lowest = std::min(lowest, at + static_cast<double>(point.value));
			highest = std::max(highest, at + static_cast<double>(point.value));
		}
		if (const bool above = lowest >= frame.high, below = highest + 1 <= frame.low; (above || below) && n.end() > frame.start && n.start < frame.end)
			g.fillRect(juce::Rectangle<float>(frame.x(n.start), above ? plot.getY() : plot.getBottom() - BEYOND, juce::jmax(3.0f, frame.x(n.end()) - frame.x(n.start)), BEYOND).getIntersection(plot));
	}
}

void PhraseRoll::paintRuler(juce::Graphics &g) const
{
	const auto &palette = ui::palette();
	const auto &p = sheet.drawn();
	const auto grid = sheet.grid();
	g.setColour(juce::Colour(palette.obsidian));
	g.fillRect(loopStrip);
	g.setColour(juce::Colour(palette.gold).withAlpha(p.loop ? 0.75f : 0.2f));
	g.fillRoundedRectangle(loopStrip.withLeft(frame.x(p.loopStart)).withRight(frame.x(p.loopEnd)).reduced(0.0f, 1.0f), 2.0f);
	g.setColour(juce::Colour(palette.goldLight).withAlpha(p.loop ? 1.0f : 0.4f));
	g.fillRect(frame.x(p.loopStart), loopStrip.getY(), 3.0f, loopStrip.getHeight());
	g.fillRect(frame.x(p.loopEnd) - 3.0f, loopStrip.getY(), 3.0f, loopStrip.getHeight());

	g.setColour(juce::Colour(palette.charcoal));
	g.fillRect(ruler);
	g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
	const double bar = grid.barQuarters(), beat = 4.0 / grid.denominator(), perPixel = (frame.end - frame.start) / frame.area.getWidth();
	double step = beat;
	if (beat / perPixel < 38.0)
		for (step = bar; step / perPixel < 34.0;)
			step *= 2.0;
	for (double k = std::floor(frame.start / step); k * step <= std::min(frame.end, p.length); k += 1.0)
	{
		const double t = k * step;
		const bool onBar = std::abs(std::remainder(t, bar)) < 1e-6;
		g.setColour(juce::Colour(onBar ? palette.warmWhite : palette.mediumGrey));
		const float x = frame.x(t);
		g.fillRect(x, ruler.getY() + (onBar ? 2.0f : 7.0f), 1.0f, ruler.getHeight());
		g.drawText(onBar ? juce::String(static_cast<juce::int64>(std::llround(t / bar)) + 1) : PhrasePainter::position(t, grid),
			juce::Rectangle<float>(x + 3.0f, ruler.getY(), 50.0f, ruler.getHeight()), juce::Justification::centredLeft, false);
	}
}

juce::String PhraseRoll::describe(juce::Point<float> position) const
{
	const auto &p = sheet.drawn();
	const auto scaled = [this](int key)
	{
		const auto shift = TuningShifts::said(TuningShifts::at(sheet.getVoice().tuned, key));
		return shift.isEmpty() ? shift : " " + shift;
	};
	if (sheet.drawn().drawnRoll())
	{
		const double pitch = sheet.drawn().paint ? scaleKey(pitchUnder(position, {})) : pitchUnder(position, {});
		const int key = juce::roundToInt(pitch), cents = juce::roundToInt(100.0 * (pitch - key));
		return juce::String(instrument::Tuning::noteName(juce::jlimit(0, 127, key))) + (cents != 0 ? (cents > 0 ? " +" : " ") + juce::String(cents) + " ct" : juce::String());
	}
	if (const auto i = noteAt(p, position))
	{
		const double fall = instrument::NoteTraits::fall(p, p.notes[*i], sheet.getVoice());
		return juce::String(instrument::Tuning::noteName(p.notes[*i].note)) + scaled(p.notes[*i].note) + "   velocity " + juce::String(juce::roundToInt(100.0f * p.notes[*i].velocity)) + " %" +
			(fall > 0.0 ? "   dies away in " + juce::String(fall, 1) + " s" : juce::String()) + fingersOf(p.notes[*i].note);
	}
	const int key = juce::jlimit(0, 127, frame.note(position.y));
	return juce::String(instrument::Tuning::noteName(key)) + scaled(key) + fingersOf(key);
}

PhraseRoll::Drag PhraseRoll::dragAt(const Phrase &p, const juce::MouseEvent &e) const
{
	const auto at = e.position;
	if (e.mods.isMiddleButtonDown())
		return Drag::Pan;
	if (loopStrip.contains(at))
	{
		const float start = frame.x(p.loopStart), end = frame.x(p.loopEnd);
		return std::abs(at.x - end) <= REACH ? Drag::LoopEnd : std::abs(at.x - start) <= REACH ? Drag::LoopStart : at.x > start && at.x < end ? Drag::LoopMove : Drag::None;
	}
	if (ruler.contains(at))
		return Drag::Stretch;
	if (fluteTools.brush() != FluteTools::Brush::None && !e.mods.isShiftDown())
		return Drag::Breathe;
	const bool locked = p.locked[NOTE_LANE];
	if (voiceTools.brush() != VoiceTools::Brush::None && !e.mods.isShiftDown() && !locked)
		return voiceTools.brush() == VoiceTools::Brush::Line ? Drag::Trace : Drag::Shake;
	if (sheet.drawn().drawnRoll() && !sheet.framing && (!e.mods.isShiftDown() || brushes.tool() == 'c') && !e.mods.isAltDown())
	{
		if (const auto event = sings() ? eventAt(at) : std::nullopt)
			return locked || sheet.isLocked(event->target) ? Drag::None : Drag::MoveEvent;
		if (!locked && p.paint && RollBrushBar::shades(brushes.tool()) && noteAt(p, at))
			return Drag::Shade;
		if (brushes.drawing() || !noteAt(p, at))
			return locked ? Drag::None : Drag::Sing;
	}
	if (const auto i = noteAt(p, at))
	{
		if (locked)
			return Drag::Frame;
		if (e.mods.isAltDown())
			return Drag::Velocity;
		if (pointAt(p.notes[*i], at) >= 0)
			return Drag::Point;
		const auto box = frame.bounds(p.notes[*i]);
		const float edge = std::min(REACH, box.getWidth() * 0.25f);
		return at.x > box.getRight() - edge ? Drag::End : at.x < box.getX() + edge ? Drag::Start : Drag::Move;
	}
	return sheet.framing || locked || e.mods.isShiftDown() ? Drag::Frame : Drag::End;
}

double PhraseRoll::knob() const
{
	const auto &rest = sheet.getVoice().rest[instrument::LfoPitch];
	return rest ? instrument::GestureTargets::value(instrument::LfoPitch, *rest) : 0.0;
}

double PhraseRoll::pitchUnder(juce::Point<float> position, const juce::ModifierKeys &mods) const
{
	const double pitch = frame.pitch(position.y) - 0.5, key = std::round(pitch), away = pitch - key; // a row is centred on its key
	if (mods.isCommandDown())
		return pitch;
	const double left = std::max(0.0, std::abs(away) - MAGNET) / (0.5 - MAGNET) * 0.5;
	return key + std::copysign(left, away);
}

int PhraseRoll::scaleKey(double pitch) const
{
	const auto &data = sheet.data();
	return instrument::PhraseLine::nearest(pitch, instrument::MusicalScales::all()[static_cast<std::size_t>(data.keyScale.load())], data.keyRoot.load());
}

void PhraseRoll::transpose(PhraseNote &note, int semitones) const
{
	if (semitones != 0)
		note.forgetDegrees();
	if (!sheet.drawn().paint || semitones == 0)
	{
		note.note = fingered(note.note, semitones);
		return;
	}
	const int base = note.note + semitones;
	note.note = scaleKey(base);
	for (auto &point : note.contour)
		point.value = static_cast<float>(scaleKey(base + point.value) - note.note);
}

void PhraseRoll::drawLine(Phrase &p, const instrument::PhraseLine::Line &line) const
{
	const auto &data = sheet.data();
	const auto &scale = instrument::MusicalScales::all()[static_cast<std::size_t>(data.keyScale.load())];
	const double step = sheet.snap > 0.0 ? sheet.snap : sheet.grid().quarters();
	instrument::PhraseLine::draw(p, line, step, scale, data.keyRoot.load());
}

void PhraseRoll::drawHand(Phrase &p, const std::vector<instrument::InkPoint> &points, bool flow) const
{
	const auto &data = sheet.data();
	const auto &scale = instrument::MusicalScales::all()[static_cast<std::size_t>(data.keyScale.load())];
	instrument::PhraseLine::trace(p, points, sheet.snap > 0.0 ? sheet.snap : sheet.grid().quarters(), scale, data.keyRoot.load(), flow);
}

void PhraseRoll::readStroke(bool flow)
{
	if (!sheet.drawn().paint || sheet.isLocked(NOTE_LANE))
		return;
	brushes.displayReading(flow);
	if (taken.size() != 1 || taken.front().flow == flow)
		return;
	const auto selected = taken.front();
	const auto belongs = [&](const PhraseNote &n) { return selected.strokeId ? selected.strokeId == n.strokeId : selected == n; };
	const auto source = [&](const PhraseNote &n) { return belongs(n) && !n.ink.empty(); };
	const auto &notes = sheet.drawn().notes;
	if (std::count_if(notes.begin(), notes.end(), source) != 1)
		return;
	const auto original = *std::find_if(notes.begin(), notes.end(), source);
	sheet.edit(Touched::Notes, [&](Phrase &p)
	{
		p.notes.erase(std::remove_if(p.notes.begin(), p.notes.end(), belongs), p.notes.end());
		const auto first = p.notes.size();
		const auto old = std::exchange(p.detached, original.brush == PhraseNote::Brush::Staccato);
		drawHand(p, original.ink, flow);
		p.detached = old;
		for (auto i = first; i < p.notes.size(); ++i)
		{
			p.notes[i].velocity = original.velocity;
			p.notes[i].contact = original.contact;
			p.notes[i].harmony = original.harmony;
			p.notes[i].pinA = original.pinA;
			p.notes[i].pinB = original.pinB;
		}
	});
	for (const auto &n : sheet.drawn().notes)
		if (n.ink == original.ink && n.flow == flow)
			return take({n});
}

void PhraseRoll::keepPlaying()
{
	if (!sheet.drawn().paint || sheet.isLocked(NOTE_LANE) || marks.empty() || !sheet.data().feel.enabled())
		return;
	const double rate = sheet.data().displayedTempo() / instrument::SECONDS_PER_MINUTE;
	if (!(rate > 0.0))
		return;
	const double start = sheet.seesSelection() ? sheet.stretch().first : sheet.drawn().loopStart;
	const double room = (sheet.drawn().length - start) / rate;
	if (room <= 0.0)
		return;
	// Keep the most recent phrase. Overlaps remain separate voices, silence keeps its length.
	auto first = marks.size() - 1;
	while (first && marks.back().start - marks[first - 1].start < room)
	{
		const auto &prior = marks[first - 1];
		if (prior.end >= 0.0 && marks[first].start - prior.end > instrument::feel::JOIN_GAP)
			break;
		--first;
	}
	sheet.edit(Touched::Notes, [&](Phrase &p)
	{
		for (auto i = first; i < marks.size(); ++i)
		{
			const auto &note = marks[i];
			const double at = start + (note.start - marks[first].start) * rate;
			const double duration = std::max(instrument::PHRASE_MIN_NOTE, ((note.end < 0.0 ? liveTime : note.end) - note.start) * rate);
			const double length = std::min(p.length - at, duration);
			if (length < instrument::PHRASE_MIN_NOTE)
				continue;
			auto copy = instrument::PhraseLine::dab(at, length, length, scaleKey(note.key), note.strength, false);
			copy.harmony = brushes.intervals();
			if (brushes.tool() == 'A')
				copy.pinB = 1.0;
			copy.ink = {{at, static_cast<double>(note.key), 0.0}, {at + length, static_cast<double>(note.key), length / rate}};
			p.notes.push_back(std::move(copy));
		}
	});
	take({});
}

void PhraseRoll::chooseBrush(bool detached)
{
	if (!sheet.drawn().paint || sheet.isLocked(NOTE_LANE))
		return;
	const bool range = sheet.seesSelection();
	const auto [from, to] = sheet.stretch();
	sheet.edit(Touched::Notes, [&](Phrase &p)
	{
		p.detached = detached;
		if (!range && taken.empty())
			return;
		if (range)
		{
			PhraseEdit::split(p, from);
			PhraseEdit::split(p, to);
		}
		const auto notes = std::exchange(p.notes, {});
		const double step = sheet.snap > 0.0 ? sheet.snap : sheet.grid().quarters();
		for (const auto &n : notes)
		{
			if (!(range ? n.start >= from && n.start < to : isTaken(n)))
			{
				p.notes.push_back(n);
				continue;
			}
			const double end = std::min(range ? to : p.length, n.brush == PhraseNote::Brush::Staccato ? n.start + step : n.end());
			instrument::PhraseLine::Line line{{n.start, n.note + n.offset(n.start)}};
			for (const auto &point : n.contour)
				if (point.time > 0.0 && point.time < 1.0)
					line.push_back({n.start + point.time * n.span(), n.note + point.value});
			line.push_back({end, n.note + n.offset(end)});
			const auto first = p.notes.size();
			drawLine(p, line);
			if (first < p.notes.size())
				p.notes[first].ink = n.ink;
			for (auto i = first; i < p.notes.size(); ++i)
			{
				p.notes[i].velocity = n.velocity;
				p.notes[i].contact = n.contact;
				p.notes[i].harmony = n.harmony;
				p.notes[i].pinA = n.pinA;
				p.notes[i].pinB = n.pinB;
				p.notes[i].strokeId = n.strokeId;
				p.notes[i].flow = n.flow;
			}
			if (!detached && first > 0 && p.notes.size() == first + 1)
			{
				auto &previous = p.notes[first - 1];
				const auto &next = p.notes.back();
				// Keep distinct gestures independently editable when changing brushes.
				if ((next.ink.empty() || next.ink == previous.ink) && (!range || previous.start >= from) && instrument::PhraseLine::join(previous, next))
					p.notes.pop_back();
			}
		}
	});
	take({});
}


namespace
{
	float pressureOf(const juce::MouseEvent &e)
	{
		return e.source.isPen() && e.isPressureValid() ? juce::jlimit(LEAST_VELOCITY, 1.0f, e.pressure) : -1.0f;
	}

	void shadeAttack(PhraseNote &note, int brush, float part, float lift, float pressure)
	{
		const float force = note.velocity;
		const auto amount = [&](float base) { return pressure >= 0.0f ? pressure : juce::jlimit(0.0f, 1.0f, base + lift); };
		switch (brush)
		{
		case 'H': note.contact = amount(note.contact >= 0.0f ? note.contact : 0.5f); break;
		case 'F': note.velocity = std::max(LEAST_VELOCITY, amount(force)); break;
		case 'V': note.velocity = std::sqrt(force); break;
		case 'G': note.velocity = std::max(LEAST_VELOCITY, force * force * force); break;
		case 'C':
		case 'c': note.velocity = juce::jmap(brush == 'C' ? part : 1.0f - part, LEAST_VELOCITY, 1.0f); break;
		default: if (pressure >= 0.0f) note.velocity = pressure; break;
		}
	}
}

void PhraseRoll::loosen(const juce::MouseEvent &e)
{
	auto p = before;
	const double here = frame.time(e.position.x);
	for (auto &n : p.notes)
		if (n == grabbed)
		{
			const auto pin = [&](double date) { return std::clamp((date - n.start) / n.length, 0.0, 1.0); };
			const auto holds = [&](double share) { return n.flexible() && std::abs(frame.x(n.start + share * n.length) - frame.x(grabTime)) <= REACH; };
			if (!moved)
				n.pinA = 0.0, n.pinB = n.flexible() ? 0.0 : 1.0;
			else
			{
				// Taken by one of its pins, the other stays where it is.
				const double kept = holds(n.pinB) ? n.pinA : holds(n.pinA) ? n.pinB : pin(grabTime);
				n.pinA = std::min(kept, pin(here));
				n.pinB = std::max(kept, pin(here));
			}
			if (!n.flexible())
				n.pinA = n.pinB = 0.0;
			break;
		}
	sheet.publish(std::move(p), Touched::Notes);
}

void PhraseRoll::shade(const juce::MouseEvent &e)
{
	if (brush == 'A')
		return loosen(e);
	auto p = before;
	const double here = frame.time(e.position.x);
	const double length = here - grabTime;
	const float by = (grab.y - e.position.y) / VELOCITY_PIXELS;
	const float pressure = pressureOf(e);
	for (auto &n : p.notes)
	{
		const bool hit = n == grabbed;
		if (!hit && (std::abs(length) < 1.0e-9 || n.start < std::min(here, grabTime) || n.start > std::max(here, grabTime)))
			continue;
		if (!hit && (grabbed.strokeId ? n.strokeId != grabbed.strokeId : !isTaken(n)))
			continue;
		const float part = hit ? 0.0f : static_cast<float>((n.start - grabTime) / length);
		shadeAttack(n, brush, part, by * (hit ? 1.0f : part), pressure);
		if (hit && !moved)
		{
			instrument::StepTouch touch;
			touch.hardness = n.contact;
			preview.hear(n.note, n.velocity, touch);
		}
	}
	sheet.publish(std::move(p), Touched::Notes);
}

void PhraseRoll::sing(const juce::MouseEvent &e)
{
	const double pitch = pitchUnder(e.position, e.mods), t = juce::jlimit(0.0, before.length, frame.time(e.position.x));
	const int heard = before.paint ? scaleKey(pitch) : juce::jlimit(0, 127, juce::roundToInt(pitch));
	const float pressure = pressureOf(e);
	preview.slide(heard, before.paint && pressure >= 0.0f ? pressure : instrument::SEQ_DEFAULT_VELOCITY);
	auto p = before;
	if (before.paint)
	{
		if (!moved)
		{
			ink.clear();
			pressures.clear();
			intervals = brushes.intervals();
			penDown = e.eventTime;
		}
		const double elapsed = std::max(ink.empty() ? 0.0 : ink.back().elapsed, (e.eventTime - penDown).inSeconds());
		ink.push_back(instrument::InkPoint::sample(t, frame.pitch(e.position.y) - 0.5, elapsed));
		pressures.push_back(pressure);
		const auto first = p.notes.size();
		const bool detached = p.detached;
		if (brush == 'L' || brush == 'S' || RollBrushBar::shades(brush))
			p.detached = brush != 'L' && brush != 'A';
		drawHand(p, ink, brushes.flowing());
		p.detached = detached;
		const auto count = p.notes.size() - first;
		for (auto i = first; i < p.notes.size(); ++i)
		{
			p.notes[i].harmony = intervals;
			if (brush == 'A')
				p.notes[i].pinB = 1.0;
			float part = count <= 1 ? 0.0f : static_cast<float>(i - first) / static_cast<float>(count - 1);
			if (!brushes.flowing() && t < grabTime)
				part = 1.0f - part;
			const auto at = static_cast<std::size_t>(std::lround(part * static_cast<float>(pressures.size() - 1)));
			shadeAttack(p.notes[i], brush, part, (grab.y - e.position.y) * part / VELOCITY_PIXELS, pressures[at]);
		}
		return sheet.publish(std::move(p), Touched::Notes);
	}
	if (!moved)
	{
		stroke = {{t, pitch}};
		drawLine(p, stroke);
	}
	else
	{
		while (!stroke.empty() && (t >= grabTime ? stroke.back().time >= t : stroke.back().time <= t)) // going back over it draws it again
			stroke.pop_back();
		stroke.push_back({t, pitch});
		auto line = stroke;
		if (line.front().time > line.back().time)
			std::reverse(line.begin(), line.end());
		drawLine(p, line);
	}
	sheet.publish(std::move(p), Touched::Notes);
}

juce::Rectangle<float> PhraseRoll::boundsOf(const instrument::PhraseEvent &event, int row) const
{
	const float left = frame.x(event.from);
	return {left, plotArea().getY() + 2.0f + static_cast<float>(row) * (EVENT + EVENT_GAP), std::max(4.0f, frame.x(event.to) - left), EVENT};
}

std::optional<instrument::PhraseEvent> PhraseRoll::eventAt(juce::Point<float> position) const
{
	const auto y = position.y - plotArea().getY() - 1.0f;
	if (y < 0.0f || y >= std::size(instrument::PhraseEvents::KINDS) * (EVENT + EVENT_GAP))
		return {};
	const int row = static_cast<int>(y / (EVENT + EVENT_GAP));
	const int target = instrument::PhraseEvents::KINDS[row];
	std::optional<instrument::PhraseEvent> label;
	for (const auto &event : instrument::PhraseEvents::of(sheet.drawn()))
	{
		if (event.target != target || event.to < frame.start || event.from > frame.end)
			continue;
		const auto box = boundsOf(event, row);
		if (box.contains(position))
			return event;
		if (box.expanded(3.0f, 1.0f).contains(position) || eventLabel(box, target).contains(position))
			label = event;
	}
	return label;
}

juce::Rectangle<float> PhraseRoll::eventLabel(juce::Rectangle<float> box, int target) const
{
	const auto width = static_cast<float>(ui::textWidth(eventFont(), control ? juce::String(control(target).label) : juce::String()))
		+ (sheet.isLocked(target) ? EVENT : 0.0f);
	return width + 8.0f <= box.getWidth() ? box : box.withX(box.getRight() + 3.0f).withWidth(width + 2.0f);
}

void PhraseRoll::paintEvents(juce::Graphics &g) const
{
	const auto &palette = ui::palette();
	g.setFont(eventFont());
	for (const auto &event : instrument::PhraseEvents::of(sheet.drawn()))
		for (int row = 0; row < static_cast<int>(std::size(instrument::PhraseEvents::KINDS)); ++row)
		{
			if (instrument::PhraseEvents::KINDS[row] != event.target || event.to < frame.start || event.from > frame.end)
				continue;
			const auto box = boundsOf(event, row);
			g.setColour(juce::Colour(palette.goldLight));
			g.fillRoundedRectangle(box, 0.5f * EVENT);
			auto label = eventLabel(box, event.target);
			const juce::Colour ink(label == box ? palette.obsidian : palette.goldLight);
			if (sheet.isLocked(event.target))
				IconLibrary::getInstance().draw(g, ui::IconId::lockClosed, label.removeFromLeft(EVENT).reduced(1.0f), ink);
			g.setColour(ink);
			if (control)
				g.drawText(juce::String(control(event.target).label), label, juce::Justification::centred, false);
		}
}

void PhraseRoll::droneMenu(juce::PopupMenu &menu, juce::Point<float> position) const
{
	const auto &p = sheet.drawn();
	if (const auto event = eventAt(position))
		menu.addItem(RemoveEvent, "Remove the " + juce::String(control ? control(event->target).label : "event").toLowerCase(), !p.locked[static_cast<std::size_t>(event->target)]);
	for (const int target : instrument::PhraseEvents::KINDS)
		if (control && control(target).heard)
			menu.addItem(Event + target, juce::String(control(target).label) + " here", !p.locked[static_cast<std::size_t>(target)]);
	menu.addSeparator();
	const bool free = !p.locked[NOTE_LANE];
	menu.addItem(Silence, sheet.seesSelection() ? "Silence in the selection" : "Silence for a beat here", free);
	menu.addItem(HoldAll, "One line from end to end", free);
}

void PhraseRoll::runDrone(int item, juce::Point<float> position)
{
	const double at = sheet.snapped(frame.time(position.x), {}), beat = 4.0 / sheet.grid().denominator();
	const auto rest = [this](int target) { return sheet.getVoice().rest[static_cast<std::size_t>(target)].value_or(0.0f); };
	if (item == Silence)
	{
		const auto part = sheet.seesSelection() ? sheet.stretch() : PhraseSheet::Stretch{at, std::min(at + beat, sheet.drawn().length)};
		return sheet.confirm(false, "Silence", "Remove the notes in this range?", [this, part]
		{
			sheet.edit(Touched::Notes, [&](Phrase &p) { instrument::PhraseLine::silence(p, part.first, part.second); });
		});
	}
	if (item == HoldAll)
	{
		const auto hold = [this] { sheet.edit(Touched::Notes, [this](Phrase &p)
		{
			instrument::PhraseLine::hold(p, p.notes.empty() ? instrument::SEQ_DEFAULT_NOTES[sheet.getTrack()] : p.notes.front().note, p.notes.empty() ? instrument::SEQ_DEFAULT_VELOCITY : p.notes.front().velocity);
			p.curve(instrument::LfoPitch).clear();
		}); };
		if (sheet.drawn().notes.empty() && sheet.drawn().curve(instrument::LfoPitch).empty())
			return hold();
		return sheet.confirm(false, "One line from end to end", "Replace what is drawn by one held note?", hold);
	}
	if (item == RemoveEvent)
	{
		if (const auto event = eventAt(position))
			sheet.confirm(true, "Delete event", "Remove this event?", [this, event, value = rest(event->target)]
			{
				sheet.edit(Touched::Curves, [&](Phrase &p) { instrument::PhraseEvents::remove(p, *event, value); });
			});
		return;
	}
	sheet.edit(Touched::Curves, [&](Phrase &p) { instrument::PhraseEvents::write(p, item - Event, at, rest(item - Event)); });
}

void PhraseRoll::beginEdit(Drag gesture)
{
	drag = gesture;
	editing = true;
	sheet.begin();
}

bool PhraseRoll::addNote(juce::Point<float> position, const juce::ModifierKeys &mods)
{
	double t = std::max(0.0, frame.time(position.x));
	if (sheet.snap > 0.0 && !mods.isCommandDown())
		t = std::floor(t / sheet.snap + 1e-9) * sheet.snap;
	auto p = sheet.phrase();
	if (t >= p.length)
		return false;
	PhraseNote n;
	n.start = t;
	n.length = std::min(size.next(sheet.snap, sheet.snap > 0.0 ? sheet.snap : instrument::SEQ_STEP_IN_QUARTERS), p.length - t);
	n.note = juce::jlimit(instrument::SEQ_NOTE_MIN, instrument::SEQ_NOTE_MAX, frame.note(position.y));
	if (flute.natural)
		n.note = flute.keyOf(flute.harmonicOf(n.note));
	n.length = PhraseEdit::roomFor(p, n); // never over the next one
	n.settle(p.quantize.on());
	if (std::any_of(p.notes.begin(), p.notes.end(), [&](const auto &other)
		{ return other.start <= t && PhraseEdit::unison(n, other); }))
		return false;
	p.notes.push_back(n);
	if (p.voice)
	{
		p.arrange();
		instrument::SungSheet::settle(p, sheet.grid().barQuarters()); // a word that waited takes it
	}
	sheet.publish(std::move(p), Touched::Notes);
	const auto &notes = sheet.drawn().notes;
	const auto added = std::find_if(notes.begin(), notes.end(), [&](const auto &item)
	{
		return item.start == n.start && item.note == n.note;
	});
	if (added == notes.end())
		return false;
	taken = {*added};
	return true;
}

void PhraseRoll::mouseDown(const juce::MouseEvent &e)
{
	if (brushes.getBounds().contains(e.getPosition()))
		return;
	grabKeyboardFocus();
	sheet.hand = NOTE_LANE;
	preview.playOn(sheet.getTrack());
	grab = e.position;
	grabTime = frame.time(e.position.x);
	moved = false;
	const auto p = sheet.phrase();
	const auto under = noteAt(p, e.position);
	if (e.mods.isPopupMenu())
	{
		if (under && !isTaken(p.notes[*under]))
			take({p.notes[*under]});
		showMenu(e.position);
		return;
	}
	drag = dragAt(p, e);
	brush = brushes.tool();
	if (drag == Drag::Shade && under)
	{
		before = p;
		grabbed = p.notes[*under];
		beginEdit(drag);
		return shade(e);
	}
	if (drag == Drag::Pan)
		return beginPan(e);
	if (drag == Drag::None)
		return;
	if (drag == Drag::Breathe)
	{
		before = p;
		return beginEdit(drag);
	}
	if (drag == Drag::Trace || drag == Drag::Shake)
	{
		if (under && e.getNumberOfClicks() == 2)
		{
			drag = Drag::None;
			return straighten(p.notes[*under]);
		}
		take({});
		stroke.clear();
		before = p;
		return beginEdit(drag);
	}
	if (drag == Drag::MoveEvent)
	{
		before = p;
		gestureSpan = instrument::PhraseEvents::extent(p, *eventAt(grab));
		beginEdit(drag);
		return;
	}
	if (drag == Drag::Sing)
	{
		take({});
		sheet.select(0.0, 0.0);
		before = p;
		instrument::PhraseLine::detach(before, knob());
		stroke.clear();
		beginEdit(Drag::Sing);
		return sing(e);
	}
	const bool twice = e.getNumberOfClicks() == 2;
	if (!twice)
		written = false;
	if (under)
	{
		grabbed = p.notes[*under];
		if (sheet.drawn().drawnRoll() && sheet.view().hasSelection() && !e.mods.isShiftDown())
			sheet.select(0.0, 0.0);
		if (drag == Drag::Point)
			pointIndex = pointAt(grabbed, grab);
		if (twice && sheet.drawn().drawnRoll())
		{
			take({grabbed});
			drag = Drag::None;
			if (sings() && grabbed.brush != PhraseNote::Brush::Legato && !sheet.isLocked(NOTE_LANE) && grabTime > grabbed.start && grabTime < grabbed.end())
			{
				sheet.begin();
				const auto selected = taken;
				change(p, selected, [&](PhraseNote &n, double)
				{
					n.brush = PhraseNote::Brush::Free;
					const double part = (grabTime - n.start) / n.span();
					const float value = static_cast<float>(n.offset(grabTime));
					if (n.contour.empty())
						n.contour = {{0.0, 0.0f}, {1.0, 0.0f}};
					auto next = std::lower_bound(n.contour.begin(), n.contour.end(), part, [](const auto &point, double time) { return point.time < time; });
					if (next == n.contour.end() || next->time != part)
						n.contour.insert(next, instrument::GesturePoint{part, value});
				});
				sheet.end();
			}
			return;
		}
		if (twice && p.voice)
		{
			written = false;
			drag = Drag::None;
			return openWord(*under);
		}
		if (twice && std::exchange(written, false)) // the first click has just written it
		{
			drag = Drag::None;
			return;
		}
		if (twice)
		{
			take({grabbed});
			confirmTaken();
			drag = Drag::None;
			return;
		}
		if (e.mods.isShiftDown())
		{
			auto now = taken;
			const auto found = std::find(now.begin(), now.end(), grabbed);
			found != now.end() ? static_cast<void>(now.erase(found)) : now.push_back(grabbed);
			take(std::move(now));
			if (!isTaken(grabbed))
			{
				drag = Drag::None;
				return;
			}
		}
		else if (!isTaken(grabbed))
			take({grabbed});
	}
	else if (drag == Drag::End || (drag == Drag::Frame && twice && !p.locked[NOTE_LANE]))
	{
		beginEdit(Drag::End);
		if (!addNote(e.position, e.mods))
			drag = Drag::None;
		else
		{
			written = !twice;
			grabbed = taken.front();
			grabTime = grabbed.end(); // its end is in the hand
			preview.hear(grabbed.note, grabbed.velocity, touchOf(grabbed));
		}
		before = sheet.phrase();
		origin = taken;
		return;
	}
	else if (drag == Drag::Frame && !e.mods.isShiftDown())
	{
		take({});
		if (sheet.view().hasSelection())
			sheet.select(0.0, 0.0);
	}
	before = p;
	origin = taken;
	if (drag != Drag::None && drag != Drag::Stretch && drag != Drag::Frame)
		beginEdit(drag);
	if (under && drag != Drag::None)
		preview.hear(drag == Drag::Point && p.paint && pointIndex > 0
						 ? scaleKey(grabbed.note + grabbed.contour[static_cast<std::size_t>(pointIndex)].value)
						 : grabbed.note, grabbed.velocity, touchOf(grabbed));
}

void PhraseRoll::change(const Phrase &from, const Phrase::Notes &notes, const std::function<void(PhraseNote &, double)> &how)
{
	auto p = from;
	instrument::PhraseLine::detach(p, knob());
	Phrase::Notes now;
	for (std::size_t i = 0; i < p.notes.size(); ++i)
		if (std::find(notes.begin(), notes.end(), from.notes[i]) != notes.end())
		{
			auto &n = p.notes[i];
			const auto was = std::pair{n.start, n.length};
			how(n, p.length);
			if (was != std::pair{n.start, n.length})
				n.settle(p.quantize.on());
			now.push_back(n);
		}
	sheet.publish(std::move(p), Touched::Notes);
	if (sheet.drawn().notes == from.notes)
		taken = notes;
	else
		taken = std::move(now);
}

float PhraseRoll::shaded(float velocity, float y) const { return juce::jlimit(LEAST_VELOCITY, 1.0f, velocity + (grab.y - y) / VELOCITY_PIXELS); }

void PhraseRoll::mouseDrag(const juce::MouseEvent &e)
{
	if (editing && sheet.isLocked(drag == Drag::Breathe ? instrument::BREATH_LANE : NOTE_LANE))
		return;
	if (drag == Drag::None || (!moved && e.position.getDistanceFrom(grab) < CLICK_SLOP))
		return;
	moved = true;
	const double now = frame.time(e.position.x), shift = now - grabTime;
	const auto latest = [this](const auto &of)
	{
		double value = 0.0;
		for (const auto &n : origin)
			value = std::max(value, of(n));
		return value;
	};
	switch (drag)
	{
	case Drag::Pan: return pan(e);
	case Drag::Trace:
	case Drag::Shake: drawVoice(e); break;
	case Drag::MoveEvent:
	{
		if (sheet.isLocked(NOTE_LANE) || sheet.isLocked(gestureSpan.target))
			return;
		auto p = sheet.phrase();
		p.curve(gestureSpan.target) = before.curve(gestureSpan.target);
		const float rest = sheet.getVoice().rest[static_cast<std::size_t>(gestureSpan.target)].value_or(0.0f);
		instrument::PhraseEvents::move(p, gestureSpan, sheet.snapped(gestureSpan.from + shift, e.mods), rest);
		sheet.publish(std::move(p), Touched::Curves);
		break;
	}
	case Drag::Point:
		change(before, {grabbed}, [&](PhraseNote &n, double)
		{
			if (before.paint)
			{
				const int key = scaleKey(pitchUnder(e.position, e.mods));
				n.forgetDegrees();
				if (pointIndex > 0)
				{
					n.contour[static_cast<std::size_t>(pointIndex)].value = static_cast<float>(key - n.note);
					preview.move(key, n.velocity);
					return;
				}
				for (auto &point : n.contour)
					point.value = point.time == 0.0 ? 0.0f : point.value + static_cast<float>(n.note - key);
				n.note = key;
				preview.move(key, n.velocity);
				return;
			}
			const auto i = static_cast<std::size_t>(pointIndex);
			if (i == 0 || i + 1 >= n.contour.size())
				return;
			n.contour[i].time = juce::jlimit(n.contour[i - 1].time, n.contour[i + 1].time, (now - n.start) / n.span());
			n.forgetDegrees();
			const double pitch = pitchUnder(e.position, e.mods);
			n.contour[i].value = static_cast<float>((before.paint ? scaleKey(pitch) : juce::jlimit(0.0, 127.0, pitch)) - n.note);
		});
		break;
	case Drag::Sing:
		if (const auto next = brushes.tool(); before.paint && next != brush)
		{
			// A borrowed pencil owns the rest of the gesture, inside the same undo.
			before = sheet.phrase();
			brush = next;
			grab = e.position;
			grabTime = frame.time(grab.x);
			moved = false;
		}
		sing(e);
		break;
	case Drag::Shade: shade(e); break;
	case Drag::Breathe: breathe(e, false); break;
	case Drag::Stretch:
	{
		sheet.select(sheet.snapped(grabTime, e.mods), sheet.snapped(now, e.mods));
		Phrase::Notes within;
		for (const auto &n : sheet.drawn().notes)
			if (inSelection(n.start))
				within.push_back(n);
		return take(std::move(within));
	}
	case Drag::Frame:
	{
		lasso = juce::Rectangle<float>(grab, e.position).getIntersection(plotArea());
		auto within = e.mods.isShiftDown() ? origin : Phrase::Notes{};
		for (const auto &n : sheet.drawn().notes)
			if ((sheet.drawn().drawnRoll() ? [&]
			{
				const double start = std::max(n.start, frame.time(lasso.getX()));
				const double end = std::min(n.end(), frame.time(lasso.getRight()));
				if (end < start)
					return false;
				const auto inside = [&](double t) { const float y = noteY(n, t); return lasso.getY() <= y && y <= lasso.getBottom(); };
				if (inside(start) || inside(end) || (noteY(n, start) < lasso.getY()) != (noteY(n, end) < lasso.getY()))
					return true;
				for (const auto &point : n.contour)
					if (const auto t = n.start + point.time * n.span(); t >= start && t <= end && inside(t))
						return true;
				return false;
			}() : frame.bounds(n).intersects(lasso)) && std::find(within.begin(), within.end(), n) == within.end())
				within.push_back(n);
		return take(std::move(within));
	}
	case Drag::Move:
	{
		// The note under the hand falls on the grid, the others keep their distance to it.
		double earliest = before.length;
		int low = 127, high = 0;
		for (const auto &n : origin)
		{
			earliest = std::min(earliest, n.start);
			low = std::min(low, n.note);
			high = std::max(high, n.note);
		}
		const double last = latest([](const auto &n) { return n.start; });
		const double by = juce::jlimit(-earliest, std::max(-earliest, before.length - instrument::PHRASE_MIN_NOTE - last), sheet.snapped(grabbed.start + shift, e.mods) - grabbed.start);
		const int semitones = juce::jlimit(instrument::SEQ_NOTE_MIN - low, instrument::SEQ_NOTE_MAX - high, frame.note(e.position.y) - frame.note(grab.y));
		change(before, origin, [&](PhraseNote &n, double) { n.start += by; transpose(n, semitones); });
		preview.move(before.paint ? scaleKey(grabbed.note + semitones) : fingered(grabbed.note, semitones), grabbed.velocity);
		break;
	}
	case Drag::Start:
	{
		const double by = sheet.snapped(grabbed.start + shift, e.mods) - grabbed.start;
		change(before, origin, [&](PhraseNote &n, double)
		{
			const double end = n.end();
			n.start = juce::jlimit(0.0, end - instrument::PHRASE_MIN_NOTE, n.start + by);
			n.length = end - n.start;
		});
		break;
	}
	case Drag::End:
	{
		const double by = sheet.snapped(grabbed.end() + shift, e.mods) - grabbed.end();
		change(before, origin, [&](PhraseNote &n, double length) { n.length = std::max(instrument::PHRASE_MIN_NOTE, std::min(n.end() + by, length) - n.start); });
		break;
	}
	case Drag::Velocity:
		change(before, origin, [&](PhraseNote &n, double) { n.velocity = shaded(n.velocity, e.position.y); });
		break;
	case Drag::LoopStart:
	case Drag::LoopEnd:
	case Drag::LoopMove:
	{
		auto p = before;
		const double width = p.loopEnd - p.loopStart;
		if (drag == Drag::LoopStart)
			p.loopStart = juce::jlimit(0.0, p.loopEnd - instrument::PHRASE_MIN_NOTE, sheet.snapped(now, e.mods));
		else if (drag == Drag::LoopEnd)
			p.loopEnd = juce::jlimit(p.loopStart + instrument::PHRASE_MIN_NOTE, p.length, sheet.snapped(now, e.mods));
		else
		{
			p.loopStart = juce::jlimit(0.0, p.length - width, sheet.snapped(p.loopStart + shift, e.mods));
			p.loopEnd = p.loopStart + width;
		}
		sheet.publish(std::move(p), Touched::Curves);
		break;
	}
	case Drag::None: return;
	}
	setPointed(frame.note(e.position.y));
	tell(e.position);
}

void PhraseRoll::mouseUp(const juce::MouseEvent &e)
{
	if (drag == Drag::Breathe && !moved)
		breathe(e, true);
	if (drag == Drag::Stretch && !moved)
	{
		sheet.select(0.0, 0.0);
		take({});
	}
	else if (drag == Drag::Move && !moved && !e.mods.isShiftDown())
		take({grabbed});
	if ((drag == Drag::End || drag == Drag::Start) && moved && !taken.empty())
		size.keep(taken.front().length, sheet.snap);
	if (drag == Drag::Velocity && moved)
		preview.once(grabbed.note, shaded(grabbed.velocity, e.position.y));
	else
		preview.letGo();
	drag = Drag::None;
	lasso = {};
	if (std::exchange(editing, false))
		sheet.end();
	reveal();
	repaint();
}

void PhraseRoll::shapeChosen(int lane, float by, float knob, bool done)
{
	if (taken.empty() || sheet.isLocked(lane))
		return;
	if (!std::exchange(shaping, true))
	{
		before = sheet.phrase();
		origin = taken;
		sheet.begin();
	}
	if (lane == NOTE_LANE)
		change(before, origin, [by](PhraseNote &n, double) { n.velocity = juce::jlimit(LEAST_VELOCITY, 1.0f, n.velocity + by); });
	else
	{
		auto p = before;
		auto notes = origin;
		std::sort(notes.begin(), notes.end(), [](const auto &a, const auto &b) { return a.start < b.start; });
		for (std::size_t i = 0; i < notes.size();) // notes that touch are one stretch
		{
			const double from = notes[i].start;
			double to = notes[i].end();
			for (++i; i < notes.size() && notes[i].start <= to; ++i)
				to = std::max(to, notes[i].end());
			PhraseEdit::raise(p, lane, from, std::min(to, p.length), by, knob);
		}
		sheet.publish(std::move(p), Touched::Curves);
	}
	if (!done)
		return;
	shaping = false;
	sheet.end();
}

void PhraseRoll::nudge(double quarters, int semitones)
{
	if (taken.empty() || sheet.isLocked(NOTE_LANE))
		return;
	for (const auto &n : taken)
		if (n.start + quarters < -1e-9 || n.start + quarters >= sheet.drawn().length || n.note + semitones < instrument::SEQ_NOTE_MIN || n.note + semitones > instrument::SEQ_NOTE_MAX)
			return; // they move together, or not at all
	sheet.begin();
	const auto notes = taken;
	change(sheet.phrase(), notes, [&](PhraseNote &n, double) { n.start = std::max(0.0, n.start + quarters); transpose(n, semitones); });
	sheet.end();
	if (semitones != 0)
	{
		preview.playOn(sheet.getTrack());
		preview.once(taken.front().note, taken.front().velocity);
	}
}

void PhraseRoll::confirmTaken()
{
	if (taken.empty() || sheet.isLocked(NOTE_LANE))
		return;
	// A coincident stack in an older score looks like a single stroke.
	// Include its hidden copies in the count before asking for deletion.
	Phrase::Notes visible;
	for (const auto &n : sheet.drawn().notes)
		if (std::any_of(taken.begin(), taken.end(), [&](const auto &other)
			{ return n.start == other.start && n.length == other.length && PhraseEdit::unison(n, other); }))
			visible.push_back(n);
	if (visible.size() > taken.size())
		taken = std::move(visible);
	const auto count = static_cast<int>(taken.size());
	sheet.confirm(true, count == 1 ? "Delete a note" : "Delete notes", (count == 1 ? "Delete the note " + juce::String(instrument::Tuning::noteName(taken.front().note)) : "Delete these " + juce::String(count) + " notes") + "?",
		[this] { removeTaken(); });
}

void PhraseRoll::removeTaken()
{
	if (taken.empty() || sheet.isLocked(NOTE_LANE))
		return;
	const auto notes = std::exchange(taken, {});
	sheet.edit(Touched::Notes, [&](Phrase &p)
	{
		p.notes.erase(std::remove_if(p.notes.begin(), p.notes.end(), [&](const auto &n) { return std::find(notes.begin(), notes.end(), n) != notes.end(); }), p.notes.end());
	});
}

void PhraseRoll::run(int item, juce::Point<float> position)
{
	if (item >= Words)
		return runWords(item);
	if (item >= Silence)
		return runDrone(item, position);
	const auto lane = PhraseEdit::lane(NOTE_LANE) | (sings() ? PhraseEdit::lane(instrument::LfoPitch) : instrument::PhraseLanes{});
	const double at = std::min(sheet.snapped(frame.time(position.x), {}), sheet.drawn().length);
	const bool stretch = item == Delete ? sheet.view().hasSelection() : sheet.seesSelection();
	const auto [from, to] = sheet.stretch();
	// Without a stretch of time, what is taken stands for one: from its first note to its last end.
	const auto clip = [this]
	{
		instrument::PhraseClip notes;
		notes.lanes = PhraseEdit::lane(NOTE_LANE);
		double start = sheet.drawn().length, end = 0.0;
		for (const auto &n : taken)
		{
			start = std::min(start, n.start);
			end = std::max(end, n.end());
		}
		for (auto n : taken)
		{
			n.start -= start;
			notes.notes.push_back(n);
		}
		notes.length = std::max(0.0, end - start);
		return std::pair{notes, end};
	};
	if (sheet.isLocked(NOTE_LANE) && (item == Add || item == Split || item == Paste || item == Duplicate))
		return;
	switch (item)
	{
	case Add:
		sheet.begin();
		if (addNote(position, {}))
			preview.once(taken.front().note, taken.front().velocity);
		sheet.end();
		break;
	case Remove:
	case Delete: stretch ? sheet.confirmErase(lane) : confirmTaken(); break;
	case Split: sheet.edit(Touched::Notes, [&](Phrase &p) { PhraseEdit::split(p, at); }); break;
	case ToGrid:
	case AsPlayed: sheet.edit(Touched::Notes, [&](Phrase &p) { Quantizer::hold(p, taken, item == ToGrid); }); break;
	case Cut:
	case Copy:
		// Nothing chosen: the bars in sight, whole.
		if (!stretch && !taken.empty())
			sheet.keep(clip().first);
		else
			sheet.copy(stretch ? lane : PhraseEdit::everyLane(), sheet.piece());
		if (item == Cut)
			!stretch && !taken.empty() ? removeTaken() : sheet.erase(stretch ? lane : PhraseEdit::everyLane(), sheet.piece());
		break;
	case CopyAll: sheet.copy(PhraseEdit::everyLane(), sheet.stretch()); break;
	case Paste: sheet.paste(NOTE_LANE, at); break;
	case Duplicate:
		if (stretch || taken.empty())
			sheet.duplicate(stretch ? lane : PhraseEdit::everyLane(), sheet.piece());
		else
		{
			const auto [notes, end] = clip();
			const double start = sheet.snap > 0.0 ? std::ceil(end / sheet.snap - 1e-9) * sheet.snap : end;
			Phrase::Notes copies;
			sheet.edit(Touched::Notes, [&, notes = notes](Phrase &p)
			{
				if (start + notes.length > p.length)
					PhraseEdit::resize(p, start + notes.length);
				for (auto n : notes.notes)
				{
					n.start += start;
					n.settle(p.quantize.on());
					p.notes.push_back(n);
					copies.push_back(n);
				}
			});
			take(std::move(copies));
		}
		break;
	case DuplicateAll: sheet.duplicate(PhraseEdit::everyLane(), sheet.stretch()); break;
	case SelectAll: take(sheet.drawn().notes); break;
	case LoopSelection:
		sheet.edit(Touched::Curves, [&, from = from, to = to](Phrase &p)
		{
			p.loop = true;
			p.loopStart = from;
			p.loopEnd = to;
		});
		break;
	case ZoomSelection: sheet.setView(from, to); break;
	case Fit: sheet.fit(); fitPitch(); break;
	case Lock: sheet.lock(NOTE_LANE, !sheet.isLocked(NOTE_LANE)); break;
	default: break;
	}
}

void PhraseRoll::showMenu(juce::Point<float> position)
{
	const bool onNote = noteAt(sheet.drawn(), position).has_value(), stretch = sheet.view().hasSelection(), some = stretch || !taken.empty();
	juce::PopupMenu menu;
	const bool locked = sheet.isLocked(NOTE_LANE);
	if (sings())
	{
		droneMenu(menu, position);
		menu.addItem(Split, "Split here", onNote && !locked);
	}
	else
	{
		menu.addItem(onNote ? Remove : Add, onNote ? "Delete" : "Write a note here", !locked);
		menu.addItem(Split, "Split the note here", onNote && !locked);
		if (sheet.drawn().voice)
			wordMenu(menu, locked);
		if (sheet.drawn().quantize.on())
		{
			const auto any = [this](bool placed) { return std::any_of(taken.begin(), taken.end(), [placed](const auto &n) { return n.placed == placed; }); };
			menu.addItem(ToGrid, "Bring to the grid", any(true) && !locked);
			menu.addItem(AsPlayed, "Leave as played", any(false) && !locked);
		}
	}
	menu.addItem(Lock, "Lock the notes", true, locked);
	menu.addSeparator();
	const auto of = [some](const char *verb) { return juce::String(verb) + (some ? "" : " the bars in sight, with their curves"); };
	menu.addItem(Cut, of("Cut"));
	menu.addItem(Copy, of("Copy"));
	menu.addItem(CopyAll, "Copy with every curve", stretch);
	menu.addItem(Paste, "Paste here", sheet.canPaste());
	menu.addItem(Duplicate, of("Duplicate"));
	menu.addItem(DuplicateAll, stretch ? "Duplicate with every curve" : "Duplicate the whole phrase");
	if (some)
		menu.addItem(Delete, "Delete what is selected", some);
	menu.addSeparator();
	menu.addItem(LoopSelection, "Loop the selection", stretch);
	menu.addItem(ZoomSelection, "Zoom to the selection", stretch);
	menu.addItem(SelectAll, "Select every note");
	menu.addItem(Fit, "Show the whole phrase");
	menu.showMenuAsync(ui::menuOptions(*this).withTargetScreenArea(juce::Rectangle<int>(1, 1).withPosition(localPointToGlobal(position.toInt()))),
		[safe = juce::Component::SafePointer<PhraseRoll>(this), position](int result)
		{
			if (safe != nullptr && result != 0)
				safe->run(result, position);
		});
}

// The arrows and Delete stay here even when they have nothing to move: a host would take them for itself.
bool PhraseRoll::keyPressed(const juce::KeyPress &key)
{
	if (PhraseBoard::keyPressed(key))
		return true;
	const int code = key.getKeyCode();
	if (sheet.drawn().paint && !key.getModifiers().isCommandDown() && !key.getModifiers().isCtrlDown() &&
		!key.getModifiers().isAltDown() && brushes.shortcut(code))
		return true;
	const double step = sheet.snap > 0.0 ? sheet.snap : instrument::SEQ_STEP_IN_QUARTERS;
	const int interval = key.getModifiers().isShiftDown() ? OCTAVE : 1;
	const auto movePitch = [&](int direction)
	{
		int shift = direction * interval;
		if (sheet.drawn().paint && !taken.empty() && interval == 1)
			while (std::abs(shift) < OCTAVE && scaleKey(taken.front().note + shift) == taken.front().note)
				shift += direction;
		nudge(0.0, shift);
	};
	if (const auto wanted = clipActOf(key))
		act(*wanted);
	else if (code == juce::KeyPress::returnKey && sheet.drawn().voice && !sheet.isLocked(NOTE_LANE))
		writeWords();
	else if (code == juce::KeyPress::upKey)
		movePitch(1);
	else if (code == juce::KeyPress::downKey)
		movePitch(-1);
	else if (code == juce::KeyPress::rightKey)
		nudge(step, 0);
	else if (code == juce::KeyPress::leftKey)
		nudge(-step, 0);
	else if (code == juce::KeyPress::escapeKey && (sheet.view().hasSelection() || !taken.empty()))
	{
		taken.clear();
		sheet.select(0.0, 0.0);
	}
	else
		return false;
	return true;
}

void PhraseRoll::act(instrument::ClipAct wanted)
{
	using instrument::ClipAct;
	switch (wanted)
	{
	case ClipAct::SelectAll: return run(SelectAll, pasting());
	case ClipAct::Cut: return run(Cut, pasting());
	case ClipAct::Copy: return run(Copy, pasting());
	case ClipAct::Paste: return run(Paste, pasting());
	case ClipAct::Duplicate: return run(Duplicate, pasting());
	case ClipAct::Delete: return run(Delete, pasting());
	}
}

void PhraseRoll::mouseMove(const juce::MouseEvent &e)
{
	PhraseBoard::mouseMove(e);
	setPointed(plotArea().contains(e.position) ? std::optional<int>(frame.note(e.position.y)) : std::nullopt);
	using Cursor = juce::MouseCursor;
	juce::String tip;
	switch (dragAt(sheet.drawn(), e))
	{
	case Drag::LoopStart:
	case Drag::LoopEnd:
		setMouseCursor(Cursor::LeftRightResizeCursor);
		tip = "The ends of the loop";
		break;
	case Drag::Start: setMouseCursor(Cursor::LeftRightResizeCursor); break;
	case Drag::End: setMouseCursor(noteAt(sheet.drawn(), e.position) ? Cursor::LeftRightResizeCursor : Cursor::CrosshairCursor); break;
	case Drag::LoopMove:
	case Drag::Move:
		setMouseCursor(Cursor::DraggingHandCursor);
		tip = sheet.drawn().drawnRoll() ? "Drag to move. Ends resize. Shift selects. Alt adjusts velocity. Delete removes." : sheet.drawn().voice ? "Double-click: write its syllable. Drag or arrows: move, Shift and arrows: an octave. Edges: length. Alt-drag: velocity. Delete: remove. Ctrl: off the grid." : "Click: take, Shift: one more. Drag or arrows: move, Shift and arrows: an octave. Edges: length. Alt-drag: velocity. Double-click: remove. Ctrl: off the grid.";
		break;
	case Drag::Velocity: setMouseCursor(Cursor::UpDownResizeCursor); break;
	case Drag::MoveEvent:
		setMouseCursor(Cursor::DraggingHandCursor);
		tip = "Drag to move the event. Ctrl releases the grid.";
		break;
	case Drag::Point:
		setMouseCursor(Cursor::DraggingHandCursor);
		tip = sheet.drawn().paint ? "Drag a dot up or down to shape one pitch." : "Drag the point to reshape this voice.";
		break;
	case Drag::Trace:
	case Drag::Shake: setMouseCursor(Cursor::CrosshairCursor); break;
	case Drag::Shade:
		setMouseCursor(Cursor::CrosshairCursor);
		tip = "Paint the touch across this stroke. Drag up to strengthen it.";
		break;
	case Drag::Sing:
		setMouseCursor(Cursor::CrosshairCursor);
		tip = sings() ? "Drag to draw. Ctrl releases pitch. Shift selects. Alt adjusts velocity." : "Paint on the grid in the chosen scale.";
		break;
	default: setMouseCursor(Cursor::NormalCursor); break;
	}
	setTooltip(tip);
}

void PhraseRoll::mouseExit(const juce::MouseEvent &e)
{
	PhraseBoard::mouseExit(e);
	setPointed(std::nullopt);
}
