// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/SongPage.h"
#include "PluginProcessor.h"
#include "models/window/ui.hpp"

using instrument::NOTE_LANE;
using instrument::Phrase;
using instrument::SongText;
using Touched = PhraseSheet::Touched;

namespace
{
	constexpr int GAP = 6, BUTTON = 26, PEN = 70, BAR = 6, LIST_LEAST = 90; // px
}

SongPage::SongPage(UiContext &context, PhraseSheet &phraseSheet) : ui(context), sheet(phraseSheet)
{
	setName("Words");
	const auto &p = ui::palette();
	window.setViewedComponent(&page, false);
	window.setScrollBarsShown(true, false);
	window.setScrollBarThickness(BAR);
	window.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
	addAndMakeVisible(window);
	addChildComponent(field);
	field.onWrite = [this](const juce::StringArray &typed) { keep(typed); };
	field.onAway = [this] { away(); };
	pen.setName("Write the song");
	pen.setMouseClickGrabsKeyboardFocus(false);
	pen.setColour(juce::TextButton::buttonOnColourId, juce::Colour(p.goldLight));
	pen.setColour(juce::TextButton::textColourOnId, juce::Colour(p.obsidian));
	pen.setTooltip("Writes the whole song, a line for each bar, or takes one that is pasted");
	pen.onClick = [this] { isWriting() ? field.finish() : write(); };
	addAndMakeVisible(pen);
}

void SongPage::setModule(int wanted)
{
	if (std::exchange(module, wanted) == wanted)
		return;
	lines.clear();
	told = nullptr;
	keys = std::make_unique<SongKeys>(ui, module);
	resized();
}

bool SongPage::fits() const { return getHeight() >= LIST_LEAST + BUTTON + SongKeys::HEIGHT + 2 * GAP; }

void SongPage::rebuild()
{
	text = SongText(sheet.drawn(), bar());
	const auto count = static_cast<std::size_t>(text.lines());
	while (lines.size() > count)
		lines.pop_back();
	while (lines.size() < count)
	{
		const int line = static_cast<int>(lines.size());
		auto one = std::make_unique<SongLine>(line, ui::moduleColour(module));
		one->onChoose = [this](int place) { choose(place); };
		one->onWrite = [this, line] { write(line); };
		page.addAndMakeVisible(*one);
		lines.push_back(std::move(one));
	}
	std::vector<std::vector<SongLine::Piece>> pieces(count);
	int place = 0;
	for (const auto &one : text.written())
		pieces[static_cast<std::size_t>(one.line)].push_back({one.word.text, one.word.joins, one.word.holds, one.note == SongText::WAITS, one.word.holds ? -1 : place++});
	for (std::size_t i = 0; i < count; ++i)
		lines[i]->show(std::move(pieces[i]));
	lit = coming = -2; // to be lit again
	this->place();
}

void SongPage::place()
{
	const int width = window.getWidth() - BAR;
	int y = 0;
	for (auto &line : lines)
	{
		const int height = line->heightFor(width);
		line->setBounds(0, y, width, height);
		y += height;
	}
	if (keys != nullptr && !fits())
	{
		keys->setBounds(0, y + GAP, width, SongKeys::HEIGHT);
		y += GAP + SongKeys::HEIGHT;
	}
	page.setSize(juce::jmax(1, width), y);
}

void SongPage::advance(bool playing)
{
	const bool locked = sheet.isLocked(NOTE_LANE);
	const auto now = sheet.data().phrases.get(sheet.getPattern());
	const bool elsewhere = std::exchange(shown, sheet.getPattern()) != sheet.getPattern();
	if (isWriting() && (elsewhere || locked)) // what was being written belongs to another pattern
		away();
	if (elsewhere || std::exchange(told, now) != now)
		rebuild();
	pen.setEnabled(!locked);
	pen.setToggleState(isWriting(), juce::dontSendNotification);
	pen.setButtonText(isWriting() ? "Done" : "Write");
	const auto *note = playing ? sheet.drawn().noteAt(sheet.playhead()) : nullptr;
	keys->refresh();
	const auto &played = ui.processor.keyTexts();
	const int held = played.now(module), sung = held >= 0 ? held : note != nullptr ? text.syllableOf(static_cast<int>(note - sheet.drawn().notes.data())) : -1;
	const int next = keys->sing() ? played.next(module) : -1;
	if ((std::exchange(lit, sung) == sung) & (std::exchange(coming, next) == next))
		return;
	const int seen = sung >= 0 ? sung : next;
	for (auto &line : lines)
	{
		line->light(sung, next);
		if (ui.view.mouthFollows.load() && line->holds(seen) && !window.getViewArea().contains(line->getBounds()))
			window.setViewPosition(0, juce::jmax(0, line->getY() - window.getHeight() / 3));
	}
}

void SongPage::choose(int place)
{
	ui.processor.keyTexts().go(module, place);
	const auto &all = text.all();
	if (place < static_cast<int>(all.size()) && all[static_cast<std::size_t>(place)].note != SongText::WAITS && onNote)
		onNote(static_cast<std::size_t>(all[static_cast<std::size_t>(place)].note));
}

void SongPage::write(int line)
{
	if (sheet.isLocked(NOTE_LANE) || isWriting())
		return;
	juce::StringArray typed;
	int last = 0;
	for (int i = 0; i < text.lines(); ++i)
	{
		typed.add(text.text(i));
		if (typed[i].isNotEmpty())
			last = i;
	}
	typed.removeRange(juce::jmax(line, last) + 1, typed.size());
	field.setVisible(true);
	window.setVisible(false);
	field.begin(typed, line);
	field.grabKeyboardFocus();
}

void SongPage::away()
{
	const bool held = field.hasKeyboardFocus(true);
	field.setVisible(false);
	window.setVisible(true);
	if (held && getParentComponent() != nullptr)
		getParentComponent()->grabKeyboardFocus();
}

void SongPage::keep(const juce::StringArray &typed)
{
	auto wanted = sheet.phrase();
	SongText::setPage(wanted, bar(), typed);
	if (!(wanted == sheet.phrase()))
		sheet.edit(Touched::Notes, [&](Phrase &phrase) { SongText::setPage(phrase, bar(), typed); });
	away();
}

void SongPage::resized()
{
	auto area = getLocalBounds();
	if (keys != nullptr)
	{
		(fits() ? static_cast<juce::Component &>(*this) : page).addAndMakeVisible(*keys);
		if (fits())
		{
			keys->setBounds(area.removeFromBottom(SongKeys::HEIGHT));
			area.removeFromBottom(GAP);
		}
	}
	auto foot = area.removeFromBottom(BUTTON);
	area.removeFromBottom(GAP);
	pen.setBounds(foot.removeFromLeft(PEN));
	hint = foot.withTrimmedLeft(GAP + 2);
	window.setBounds(area);
	field.setBounds(area);
	place();
}

void SongPage::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.sm));
	g.drawText(isWriting() ? "A line for each bar. Ctrl + Enter: done" : "Double-click a line, or paste a song", hint, juce::Justification::centredLeft, true);
}
