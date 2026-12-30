// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/tracks/TrackGlance.h"
#include <algorithm>
#include <cmath>
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"
#include "style/LiveMark.h"

using instrument::GlanceMark;

namespace
{
	constexpr double EVERY = 0.1; // s, between two readings of what is written
	constexpr float NOTE = 4.0f, EDGE = 6.0f, HEAD = 1.5f, CELL_EDGE = 4.0f, BETWEEN = 1.0f, LEAST_CELL = 6.0f, DOT = 2.5f, LEAST_DOT = 9.0f, LEAST_HOVER = 5.0f; // px
	constexpr float SOFTEST = 0.25f, LINE = 5.0f, TAIL = 1.5f; // of a step: the length of its softest line, a share of it; its width and that of its tail, px
	constexpr float SEED = 5.0f, SEED_SHARE = 0.45f; // radius of a stroke that Feel adds, px, and no more than this share of its step
	constexpr int LEAST_SPAN = 12; // semitones from the bottom to the top, at the least
	constexpr float QUIET = 0.35f; // opacity of what is not heard now
}

TrackGlance::TrackGlance(UiContext &context, int m, const StepSheet &shared) : ui(context), module(m), data(context.processor.getSequencerData()), hand(context, m), pen(context, hand, m), sheet(shared)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "glance");
	ui.frames.add(this);
	read();
}

TrackGlance::~TrackGlance() { ui.frames.remove(this); }

void TrackGlance::settle(std::vector<GlanceMark> &read, const std::vector<int> &notes, const std::vector<int> &written) const
{
	if (written.empty())
		return;
	std::vector<int> rows(written); // of a drum: one for each of its strokes
	std::sort(rows.begin(), rows.end());
	rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
	const bool drum = hand.kit().plays();
	const float middle = 0.5f * static_cast<float>(rows.front() + rows.back());
	const float span = static_cast<float>(std::max(LEAST_SPAN, rows.back() - rows.front()));
	for (std::size_t i = 0; i < read.size(); ++i)
	{
		const auto row = static_cast<float>(std::lower_bound(rows.begin(), rows.end(), notes[i]) - rows.begin());
		read[i].struck = drum;
		const float height = !drum ? 0.5f + (static_cast<float>(notes[i]) - middle) / span : rows.size() > 1 ? row / static_cast<float>(rows.size() - 1) : 0.5f;
		read[i].height = juce::jlimit(0.0f, 1.0f, height);
	}
}

void TrackGlance::readSteps(std::vector<GlanceMark> &into) const
{
	const auto &steps = std::as_const(data).steps(module);
	const int count = data.trackGrid(module).count();
	const auto share = [count](int step) { return static_cast<float>(step) / static_cast<float>(count); };
	for (int i = 0; i < count; ++i)
	{
		const auto &step = steps[static_cast<std::size_t>(i)];
		if (!step.gate.load())
			continue;
		GlanceMark mark{share(i), share(i + 1), hand.strike(step), step.velocity.load(), StepHand::hardness(step)};
		mark.struck = true;
		int end = i + 1;
		if (step.hold.load()) // until something else is played
			while (end < count && !steps[static_cast<std::size_t>(end)].gate.load())
				++end;
		if (step.hold.load() || step.slide.load())
		{
			const bool flows = step.slide.load() && end < count;
			mark.until = share(end);
			mark.arrives = flows ? hand.strike(steps[static_cast<std::size_t>(end)]) : mark.height;
		}
		into.push_back(mark);
	}
}

void TrackGlance::readPhrase(std::vector<GlanceMark> &into) const
{
	const auto phrase = data.phrases.get(data.shown(module));
	if (phrase == nullptr || phrase->length <= 0.0)
		return;
	const bool drum = hand.kit().plays(); // its strokes have no length: each has the room of a step
	for (const auto &note : phrase->notes)
	{
		const double end = drum ? note.start + data.trackGrid(module).quarters() : note.end();
		into.push_back({static_cast<float>(note.start / phrase->length), static_cast<float>(std::min(1.0, end / phrase->length)), 0.0f, note.velocity});
	}
	const auto notes = writtenNotes();
	settle(into, notes, notes);
}

std::vector<int> TrackGlance::writtenNotes() const
{
	std::vector<int> notes;
	if (const auto phrase = data.phrases.get(data.shown(module)))
		for (const auto &note : phrase->notes)
			notes.push_back(note.note);
	return notes;
}

void TrackGlance::readAdded(std::vector<GlanceMark> &into) const
{
	const auto &turn = ui.processor.getLiveKeeper().shown(module);
	if (turn.count == 0)
		return;
	const auto now = data.trackGrid(module);
	const auto phrase = playsSteps() ? nullptr : data.phrases.get(data.shown(module));
	const double length = phrase != nullptr ? phrase->length : now.sceneQuarters();
	std::vector<int> keys;
	for (const auto &one : turn)
	{
		into.push_back({static_cast<float>(one.at / length), static_cast<float>((one.at + now.quarters()) / length), hand.strike(one.key), one.velocity});
		keys.push_back(one.key);
	}
	if (phrase != nullptr)
		settle(into, keys, writtenNotes());
}

void TrackGlance::read()
{
	const bool written = data.phrases.enabled(data.shown(module));
	const auto now = data.trackGrid(module);
	const auto phrase = written ? data.phrases.get(data.shown(module)) : nullptr;
	const double count = phrase != nullptr ? phrase->length / now.barQuarters() : now.barCount();
	const int cut = phrase != nullptr ? juce::jmax(1, static_cast<int>(std::ceil(count * now.numerator() - 1e-6))) : now.count();
	const bool sounds = data.tracks[static_cast<std::size_t>(module)].running.load() && data.isAudible(module);
	std::vector<GlanceMark> notes, given;
	readAdded(given);
	written ? readPhrase(notes) : readSteps(notes);
	if (notes == marks && given == added && count == bars && sounds == heard && cut == cells && now == grid)
		return;
	marks = std::move(notes);
	added = std::move(given);
	bars = count;
	cells = cut;
	grid = now;
	heard = sounds;
	repaint();
}

float TrackGlance::playhead() const
{
	const auto pattern = data.shown(module);
	if (!data.phrases.enabled(pattern))
	{
		const int step = data.hears(pattern) ? data.stepOf(module) : -1;
		return step >= 0 ? static_cast<float>(step) / static_cast<float>(data.trackGrid(module).count()) : -1.0f;
	}
	const auto phrase = data.phrases.get(pattern);
	const double now = data.hears(pattern) ? data.phrasePositions[static_cast<std::size_t>(module)].load() : -1.0;
	return now >= 0.0 && phrase != nullptr && phrase->length > 0.0 ? static_cast<float>(now / phrase->length) : -1.0f;
}

instrument::LoopFace TrackGlance::face() const
{
	const auto now = static_cast<double>(playhead());
	const int whole = juce::jmax(1, static_cast<int>(std::ceil(bars - 1e-6)));
	const double step = data.phrases.enabled(data.shown(module)) || cells < 1 ? 0.0 : 1.0 / cells; // a step that sounds is told whole, as on the open track
	return {whole, now >= 0.0 ? juce::jlimit(1, whole, static_cast<int>(now * bars + 1e-6) + 1) : 1, whole, 0.0, 1.0, now >= 0.0 ? now + step : -1.0};
}

juce::Rectangle<int> TrackGlance::around(float share) const { return {juce::roundToInt(share * static_cast<float>(getWidth())) - 2, 0, 5, getHeight()}; }

void TrackGlance::frame(double elapsed)
{
	if (!isShowing())
		return;
	waited += elapsed;
	const auto pattern = data.shown(module);
	const auto revision = ui.processor.edits().sequenceVersion();
	if (waited >= EVERY || pattern != drawnPattern || revision != drawnRevision)
	{
		drawnPattern = pattern;
		drawnRevision = revision;
		waited = 0.0;
		read();
	}
	const float now = playhead();
	if (std::abs(now - at) * static_cast<float>(getWidth()) < 0.5f && (now < 0.0f) == (at < 0.0f))
		return;
	for (const float one : {std::exchange(at, now), now})
		if (one >= 0.0f)
			repaint(around(one));
}

juce::Rectangle<float> TrackGlance::cell(int step, int steps) const
{
	const auto area = getLocalBounds().toFloat().reduced(0.0f, CELL_EDGE);
	const float width = area.getWidth() / static_cast<float>(playsSteps() ? cells : bars * grid.numerator());
	return area.withX(area.getX() + width * static_cast<float>(step)).withWidth(width * static_cast<float>(steps)).getIntersection(area).reduced(BETWEEN, 0.0f);
}

int TrackGlance::stepAt(float x) const
{
	if (!playsSteps() || cells < 1 || x < 0.0f || x >= static_cast<float>(getWidth()))
		return -1;
	return juce::jmin(cells - 1, static_cast<int>(x * static_cast<float>(cells) / static_cast<float>(getWidth())));
}

void TrackGlance::hover(int step)
{
	const bool writes = step >= 0 && !sheet.framing;
	setTooltip(writes ? "Click: the note is there. Double-click: remove it. The rest is on the open track." : playsSteps() ? "" : "Its notes are written on the open track, or in its roll");
	setMouseCursor(writes ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
	const int now = writes ? step : -1;
	if (const int before = std::exchange(hovered, now); before != now)
		repaint();
}

void TrackGlance::mouseMove(const juce::MouseEvent &e) { hover(stepAt(e.position.x)); }

void TrackGlance::mouseDown(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu())
		return;
	if (onChoose)
		onChoose();
	read(); // the pattern may just have changed
	const int step = stepAt(e.position.x), before = std::exchange(pressed, step);
	if (step < 0 || sheet.framing)
		return;
	if (!data.steps(module)[static_cast<std::size_t>(step)].gate.load())
		return write(step);
	const bool again = e.getNumberOfClicks() > 1 && before == step;
	if (again && !placed) // or a double click on an empty place would write nothing
		pen.remove(*this, step, [this] { read(); });
	if (!again)
		placed = false;
}

void TrackGlance::write(int step)
{
	ui.processor.edits().beginSequence();
	pen.place(data.steps(module)[static_cast<std::size_t>(step)]);
	ui.processor.edits().endSequence();
	placed = true;
	pen.hear(step);
	read();
	if (onWrite)
		onWrite(step);
}

// Written or not, its steps are there, as on the open track. Where they would be too thin, its beats.
void TrackGlance::paintCells(juce::Graphics &g) const
{
	const auto &p = ui::palette();
	const bool phrase = data.phrases.enabled(data.shown(module)), thin = !phrase && static_cast<float>(getWidth()) < LEAST_CELL * static_cast<float>(cells);
	const int each = thin ? juce::jmax(1, grid.division()) : 1;
	for (int i = 0; i < cells; i += each)
	{
		const auto box = cell(i, each);
		if (!g.clipRegionIntersects(box.getSmallestIntegerContainer()))
			continue;
		const bool strong = (phrase || thin ? i / each : grid.groupOf(i)) % 2 == 0;
		g.setColour(juce::Colour(strong ? p.darkGrey : p.charcoalLight).withAlpha(0.75f));
		g.fillRoundedRectangle(box, 3.0f);
		if (phrase || box.getWidth() < LEAST_DOT || std::as_const(data).steps(module)[static_cast<std::size_t>(i)].gate.load())
			continue;
		g.setColour(juce::Colour(p.coolGrey).withAlpha(0.7f));
		g.fillEllipse(juce::Rectangle<float>(DOT, DOT).withCentre(box.getCentre()));
	}
	if (hovered < 0 || hovered >= cells)
		return;
	const auto under = cell(hovered);
	g.setColour(ui::moduleColour(module).withAlpha(0.45f));
	g.fillRoundedRectangle(under.withSizeKeepingCentre(juce::jmax(LEAST_HOVER, under.getWidth()), under.getHeight()), 3.0f);
}

// A step says there what its circle says on the open track: StepHand reads both.
void TrackGlance::paintMark(juce::Graphics &g, const GlanceMark &mark, juce::Colour ink) const
{
	const auto area = getLocalBounds().toFloat().reduced(0.0f, EDGE);
	const float thick = mark.struck ? LINE : NOTE, x = area.getX() + mark.from * area.getWidth() + BETWEEN;
	const auto level = [&](float height) { return area.getBottom() - 0.5f * thick - height * (area.getHeight() - thick); };
	const float step = mark.to > mark.from ? (mark.to - mark.from) * area.getWidth() - 2.0f * BETWEEN : LINE;
	const float length = juce::jmax(thick, mark.struck ? step * (SOFTEST + (1.0f - SOFTEST) * mark.strength) : step);
	g.setColour(mark.struck ? ink.interpolatedWith(juce::Colour(ui::palette().obsidian), 0.6f * (1.0f - juce::jlimit(0.0f, 1.0f, mark.hardness))) : ink.withMultipliedAlpha(0.45f + 0.55f * mark.strength));
	g.fillRoundedRectangle(x, level(mark.height) - 0.5f * thick, length, thick, 0.5f * thick);
	if (mark.until > mark.from)
		g.drawLine(x + length - 0.5f * thick, level(mark.height), area.getX() + mark.until * area.getWidth(), level(mark.arrives), TAIL);
}

void TrackGlance::paintAdded(juce::Graphics &g) const
{
	const auto area = getLocalBounds().toFloat().reduced(0.0f, EDGE);
	for (const auto &mark : added)
	{
		const float step = (mark.to - mark.from) * area.getWidth(), radius = juce::jmin(SEED, SEED_SHARE * step);
		LiveMark::paint(g, {area.getX() + mark.from * area.getWidth() + BETWEEN + radius, area.getBottom() - radius - mark.height * (area.getHeight() - 2.0f * radius)}, radius, mark.strength);
	}
}

void TrackGlance::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	paintCells(g);
	const auto area = getLocalBounds().toFloat().reduced(0.0f, EDGE);
	const float width = area.getWidth();
	g.setColour(juce::Colour(p.mediumGrey).withAlpha(0.3f));
	for (int bar = 0; bar < bars; ++bar)
		g.fillRect(area.getX() + width * static_cast<float>(bar / bars), area.getY(), 1.0f, area.getHeight());
	const auto ink = ui::moduleColour(module).withMultipliedAlpha(heard ? 1.0f : QUIET);
	for (const auto &mark : marks)
		paintMark(g, mark, ink);
	paintAdded(g);
	if (at >= 0.0f)
	{
		g.setColour(juce::Colour(p.warmWhite).withAlpha(0.85f));
		g.fillRect(juce::Rectangle<float>(HEAD, static_cast<float>(getHeight())).withCentre({at * width, 0.5f * static_cast<float>(getHeight())}));
	}
}
