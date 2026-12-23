// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "StepPages.h"
#include "../PluginProcessor.h"
#include "../core/PatternPages.h"
#include "../style/MenuPlace.h"

namespace
{
	constexpr int CELL = 30, GAP = 4, FOLLOW = 32, CAPTION = 54;
	constexpr float CORNER = 9.0f, RIM = 1.5f;
	enum Item { Repeat = 1, Empty, Remove };
}

StepPages::StepPages(UiContext &context)
	: ui(context), data(context.processor.getSequencerData()), follow(ui::IconId::crosshair, "The pages follow the playhead", IconButton::Behaviour::toggle)
{
	setName("Step pages");
	follow.setName("Pages follow");
	follow.setToggleState(ui.view.pagesFollow.load(), juce::dontSendNotification);
	follow.onClick = [this] { ui.view.pagesFollow.store(follow.getToggleState()); };
	addChildComponent(follow);
	grid = data.grid();
	ui.frames.add(this);
}

StepPages::~StepPages() { ui.frames.remove(this); }

int StepPages::count() const
{
	int pages = 0;
	for (int start = 0; start < grid.count(); start = grid.pageEnd(start))
		++pages;
	return pages;
}

int StepPages::startOf(int page) const
{
	int start = 0;
	while (page-- > 0)
		start = grid.pageEnd(start);
	return start;
}

int StepPages::pageOf(int step) const
{
	int page = 0;
	for (int start = 0; grid.pageEnd(start) <= step && grid.pageEnd(start) < grid.count(); start = grid.pageEnd(start))
		++page;
	return page;
}

int StepPages::width() const { return CAPTION + (count() + 1) * (CELL + GAP) - GAP + (count() > 1 ? GAP + FOLLOW : 0); }

juce::Rectangle<float> StepPages::cells() const { return getLocalBounds().withTrimmedLeft(CAPTION + (follow.isVisible() ? FOLLOW + GAP : 0)).toFloat(); }

juce::Rectangle<float> StepPages::pageBounds(int page) const
{
	const auto area = cells();
	const float each = (area.getWidth() + GAP) / static_cast<float>(count() + 1);
	return {area.getX() + static_cast<float>(page) * each, area.getY(), each - GAP, area.getHeight()};
}

int StepPages::pageAt(juce::Point<float> position) const
{
	for (int page = 0; page <= count(); ++page)
		if (pageBounds(page).contains(position))
			return page;
	return -1;
}

void StepPages::showStep(int step)
{
	firstStep = startOf(pageOf(juce::jlimit(0, grid.count() - 1, step)));
	follow.setVisible(count() > 1);
	resized();
	repaint();
	if (onChange)
		onChange();
}

void StepPages::frame(double)
{
	const auto now = data.grid();
	const int edited = data.editedPattern.load();
	if (const bool another = std::exchange(pattern, edited) != edited; another || now.meter != grid.meter || now.triplets != grid.triplets || now.bars != grid.bars)
	{
		grid = now;
		showStep(another ? 0 : firstStep);
	}
	const int step = data.playingPattern.load() == edited ? data.currentStep.load() : -1;
	const int page = step >= 0 && step < grid.count() ? pageOf(step) : -1;
	if (std::exchange(playing, page) == page)
		return;
	repaint();
	if (page >= 0 && ui.view.pagesFollow.load() && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown() && startOf(page) != firstStep)
		showStep(step);
}

void StepPages::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(p.mediumGrey));
	g.drawText("Pages", getLocalBounds().withWidth(CAPTION - GAP), juce::Justification::centredRight);
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	const int shown = pageOf(firstStep), pages = count();
	for (int page = 0; page <= pages; ++page)
	{
		const auto cell = pageBounds(page);
		const bool adds = page == pages;
		if (adds && !instrument::PatternPages::canAdd(data))
			break;
		g.setColour(juce::Colour(page == shown ? p.gold : p.charcoalDark));
		g.fillRoundedRectangle(cell, CORNER);
		if (page == playing)
		{
			g.setColour(juce::Colour(p.goldLight));
			g.drawRoundedRectangle(cell.reduced(RIM * 0.5f), CORNER, RIM);
		}
		g.setColour(juce::Colour(page == shown ? p.obsidian : adds ? p.mediumGrey : p.warmWhite));
		g.drawText(adds ? juce::String("+") : juce::String(page + 1), cell, juce::Justification::centred);
	}
}

void StepPages::resized() { follow.setBounds(getLocalBounds().withTrimmedLeft(CAPTION).withWidth(FOLLOW)); }

void StepPages::mouseMove(const juce::MouseEvent &e)
{
	const int page = pageAt(e.position);
	setTooltip(page < 0 ? juce::String() : page == count() ? (instrument::PatternPages::canAdd(data) ? "One more page of steps for this pattern" : juce::String())
		: "Page " + juce::String(page + 1) + " of the pattern. Right-click to repeat or remove it.");
}

void StepPages::edit(const std::function<int()> &change)
{
	ui.processor.edits().beginSequence();
	const int bar = change();
	ui.processor.edits().endSequence();
	grid = data.grid();
	showStep(bar * grid.barSteps());
}

void StepPages::mouseDown(const juce::MouseEvent &e)
{
	const int page = pageAt(e.position);
	if (page < 0)
		return;
	if (page == count())
	{
		if (instrument::PatternPages::canAdd(data))
			edit([this] { return instrument::PatternPages::add(data); });
	}
	else if (e.mods.isPopupMenu())
		showMenu(page);
	else
		showStep(startOf(page));
}

void StepPages::showMenu(int page)
{
	using instrument::PatternPages;
	juce::PopupMenu menu;
	menu.addSectionHeader("Page " + juce::String(page + 1));
	menu.addItem(Repeat, "Repeat it after itself", PatternPages::canAdd(data));
	menu.addItem(Empty, "Add an empty page at the end", PatternPages::canAdd(data));
	menu.addSeparator();
	menu.addItem(Remove, "Remove", PatternPages::canRemove(data));
	const int bar = grid.barOf(startOf(page));
	menu.showMenuAsync(ui::menuOptions(*this).withTargetScreenArea(localAreaToGlobal(pageBounds(page).toNearestInt())), [self = juce::Component::SafePointer<StepPages>(this), bar](int result)
	{
		if (self == nullptr || result == 0)
			return;
		auto &sequence = self->data;
		self->edit([&]
		{
			if (result == Repeat)
				return PatternPages::repeat(sequence, bar);
			if (result == Empty)
				return PatternPages::add(sequence);
			PatternPages::remove(sequence, bar);
			return juce::jmax(0, bar - 1);
		});
	});
}
