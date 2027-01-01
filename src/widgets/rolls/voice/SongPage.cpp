// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/SongPage.h"
#include "PluginProcessor.h"
#include "models/window/ui.hpp"

using instrument::NOTE_LANE;
using instrument::Phrase;
using instrument::SongDice;
using instrument::SongDicer;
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
	spelling.setTooltip("How typed words become sounds: letter by letter, or as French or English is spoken. Sounds set by hand stay");
	spelling.onChoose = [this](int one) { read(static_cast<instrument::Spelling>(one)); };
	addAndMakeVisible(spelling);
}

void SongPage::setModule(int wanted)
{
	if (std::exchange(module, wanted) == wanted)
		return;
	lines.clear();
	told = nullptr;
	spelling.setLit(ui::moduleColour(module), juce::Colour(ui::palette().obsidian));
	keys = std::make_unique<SongKeys>(ui, module);
	dice = std::make_unique<SongDicePanel>(ui::moduleColour(module));
	dice->onVerse = [this] { settled ? more(false) : roll(false, SongDicer::EVERY); };
	dice->onTongue = [this] { settled ? more(true, [](SongDice &d) { d.bols = false; }) : roll(true, SongDicer::EVERY, [](SongDice &d) { d.bols = false; }); };
	dice->onBols = [this] { settled ? more(false, [](SongDice &d) { d.bols = true; }) : roll(false, SongDicer::EVERY, [](SongDice &d) { d.bols = true; }); };
	dice->onMore = [this] { more(false); };
	dice->onScheme = [this](instrument::RhymeScheme scheme) { choose([scheme](SongDice &d) { d.scheme = scheme; }, sheet.drawn().dice.speaks()); };
	dice->onRenew = [this](bool on) { choose([on](SongDice &d) { d.renews = on; }, on && !sheet.drawn().dice.speaks()); };
	resized();
}

bool SongPage::fits() const { return getHeight() >= LIST_LEAST + 2 * BUTTON + SongDicePanel::HEIGHT + SongKeys::HEIGHT + 4 * GAP; }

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
		one->onDice = [this, line] { roll(false, line); };
		one->onKeep = [this, line] { choose([line](SongDice &d) { if (d.kept.erase(line) == 0) d.kept.insert(line); }, false); };
		page.addAndMakeVisible(*one);
		lines.push_back(std::move(one));
	}
	std::vector<std::vector<SongLine::Piece>> pieces(count);
	int place = 0;
	for (const auto &one : text.written())
		pieces[static_cast<std::size_t>(one.line)].push_back({one.word.text, one.word.joins, one.word.holds, one.note == SongText::WAITS, one.word.holds ? -1 : place++});
	const bool locked = sheet.isLocked(NOTE_LANE);
	spelling.choose(static_cast<int>(sheet.drawn().spelling), false);
	for (std::size_t i = 0; i < count; ++i)
	{
		lines[i]->show(std::move(pieces[i]));
		lines[i]->keep(sheet.drawn().dice.kept.count(static_cast<int>(i)) != 0, locked);
	}
	const auto &kept = sheet.drawn().dice.kept;
	settled = count > 0;
	for (std::size_t i = 0; i < count; ++i)
		settled &= kept.count(static_cast<int>(i)) != 0;
	const bool room = SongDicer::hasRoom(sheet.drawn(), time());
	using Shut = SongDicePanel::Shut;
	dice->show(sheet.drawn().dice, locked ? Shut::Notes : !settled ? Shut::Open : room ? Shut::Lines : Shut::Full, room);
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
		dice->setBounds(0, y + GAP, width, SongDicePanel::HEIGHT);
		y += GAP + SongDicePanel::HEIGHT;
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
	spelling.setEnabled(!locked && !isWriting());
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

void SongPage::read(instrument::Spelling as)
{
	if (!sheet.isLocked(NOTE_LANE) && !isWriting() && as != sheet.drawn().spelling)
		sheet.edit(Touched::Notes, [&](Phrase &phrase) { SongText::spell(phrase, bar(), as); });
}

std::shared_ptr<const instrument::Tongue> SongPage::nearestTongue() const
{
	const auto own = sheet.getPattern();
	std::shared_ptr<const instrument::Tongue> found;
	for (int i = 0; i < instrument::PatternId::COUNT; ++i)
	{
		const auto id = instrument::PatternId::at(i);
		if (id.track != own.track || (found != nullptr && id.scene != own.scene))
			continue;
		if (const auto other = sheet.data().phrases.get(id); other != nullptr && other->dice.tongue != nullptr)
			found = other->dice.tongue;
	}
	return found;
}

void SongPage::roll(bool newTongue, int line, const std::function<void(SongDice &)> &before)
{
	if (sheet.isLocked(NOTE_LANE) || isWriting())
		return;
	auto &random = juce::Random::getSystemRandom();
	const auto tongue = static_cast<std::uint32_t>(random.nextInt()), verse = static_cast<std::uint32_t>(random.nextInt());
	sheet.edit(Touched::Notes, [&](Phrase &phrase)
	{
		if (before)
			before(phrase.dice);
		if (!newTongue && !phrase.dice.speaks())
			phrase.dice.tongue = nearestTongue(); // the verses of a song speak the same one
		if (newTongue)
			SongDicer::tongue(phrase, tongue);
		SongDicer::roll(phrase, time(), verse, line);
	});
}

SongDicer::Time SongPage::time() const { return {sheet.grid(), juce::jmax(1.0, static_cast<double>(sheet.data().bpm.load())) / 60.0}; }

void SongPage::more(bool newTongue, const std::function<void(SongDice &)> &before)
{
	if (sheet.isLocked(NOTE_LANE) || isWriting() || !SongDicer::hasRoom(sheet.drawn(), time()))
		return;
	auto &random = juce::Random::getSystemRandom();
	const auto tongue = static_cast<std::uint32_t>(random.nextInt()), verse = static_cast<std::uint32_t>(random.nextInt());
	int first = 0;
	sheet.edit(Touched::Notes, [&](Phrase &phrase)
	{
		if (before)
			before(phrase.dice);
		if (!newTongue && !phrase.dice.speaks())
			phrase.dice.tongue = nearestTongue();
		if (newTongue)
			SongDicer::tongue(phrase, tongue);
		first = SongDicer::more(phrase, time(), verse);
	});
	rebuild();
	if (first < static_cast<int>(lines.size())) // where they are seen
		window.setViewPosition(0, juce::jmax(0, lines[juce::jmin(lines.size() - 1, static_cast<std::size_t>(first + SongDicer::STANZA - 1))]->getBottom() - window.getHeight()));
}

void SongPage::choose(const std::function<void(SongDice &)> &change, bool thrown)
{
	if (thrown)
		roll(false, SongDicer::EVERY, change);
	else if (!sheet.isLocked(NOTE_LANE))
		sheet.edit(Touched::Notes, [&](Phrase &phrase) { change(phrase.dice); });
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
	const auto write = [&](Phrase &phrase)
	{
		const SongText before(phrase, bar());
		SongText::setPage(phrase, bar(), typed);
		const SongText after(phrase, bar());
		if (phrase.dice.renews) // what a hand writes is not for the dice to take away
			for (int line = 0; line < after.lines(); ++line)
				if (after.text(line).isNotEmpty() && (line >= before.lines() || after.text(line) != before.text(line)))
					phrase.dice.kept.insert(line);
	};
	auto wanted = sheet.phrase();
	write(wanted);
	if (!(wanted == sheet.phrase()))
		sheet.edit(Touched::Notes, write);
	away();
}

void SongPage::resized()
{
	auto area = getLocalBounds();
	if (keys != nullptr)
	{
		for (auto *part : {static_cast<juce::Component *>(dice.get()), static_cast<juce::Component *>(keys.get())})
			(fits() ? static_cast<juce::Component &>(*this) : page).addAndMakeVisible(part);
		if (fits())
		{
			keys->setBounds(area.removeFromBottom(SongKeys::HEIGHT));
			area.removeFromBottom(GAP);
			dice->setBounds(area.removeFromBottom(SongDicePanel::HEIGHT));
			area.removeFromBottom(GAP);
		}
	}
	auto foot = area.removeFromBottom(BUTTON);
	area.removeFromBottom(GAP);
	pen.setBounds(foot.removeFromLeft(PEN));
	hint = foot.withTrimmedLeft(GAP + 2);
	spelling.setBounds(area.removeFromBottom(BUTTON));
	area.removeFromBottom(GAP);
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
