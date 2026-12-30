// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/ExportChoice.h"
#include "core/recording/finish/TakeExporter.h"
#include "style/MenuPlace.h"

using instrument::ExportFormat;
using instrument::ExportKind;

ExportChoice::ExportChoice(instrument::TakeExporter &its) : exporter(its)
{
	kind.onClick = [this] { ask(kind, kinds()); };
	quality.onClick = [this] { ask(quality, qualities()); };
	rate.onClick = [this] { ask(rate, rates()); };
	for (auto *one : {&kind, &quality, &rate})
		addAndMakeVisible(one);
}

juce::String ExportChoice::told(double hertz)
{
	const double kilo = hertz / 1000.0;
	return juce::String(kilo, kilo == std::floor(kilo) ? 0 : 1) + " kHz";
}

void ExportChoice::refresh(double its)
{
	recorded = its;
	const auto now = exporter.format();
	const auto &look = lookOf(now.kind);
	kind.setChoice(look.name);
	quality.setChoice(now.its().name);
	rate.setChoice(told(now.rateFor(recorded)));
	kind.setTooltip(now.kind == ExportKind::Mp3 ? "Made by LAME (lame.sourceforge.io)" : "What kind of file");
	quality.setTooltip(now.its().rate > 0 ? "The more there is, the closer to the take, and the larger the file" : now.its().bits == 16 ? "As on a CD. A faint even noise takes the place of what is rounded" : "How fine each sample is");
	rate.setTooltip(now.rate > 0.0 ? "Samples a second" : now.rateFor(recorded) == recorded ? "Samples a second: as it was recorded" : "Samples a second: the most that this format holds");
	for (auto *one : {&kind, &quality, &rate})
		one->setEnabled(!exporter.isBusy());
}

void ExportChoice::choose(const ExportFormat &format)
{
	exporter.choose(format);
	refresh(recorded);
}

void ExportChoice::ask(MenuPill &button, juce::PopupMenu menu) { menu.showMenuAsync(ui::choiceOptions(button, menu).withDeletionCheck(*this)); }

juce::PopupMenu ExportChoice::kinds()
{
	juce::PopupMenu menu;
	const auto now = exporter.format();
	for (int i = 0; i < static_cast<int>(ExportKind::Count); ++i)
	{
		const auto one = static_cast<ExportKind>(i);
		menu.addItem(lookOf(one).name, true, one == now.kind, [this, one, now]
		{
			auto chosen = now;
			chosen.kind = one;
			chosen.quality = exporter.qualityOf(one);
			if (chosen.rate > 0.0 && !ExportFormat::holds(one, chosen.rate))
				chosen.rate = 0.0;
			choose(chosen);
		});
	}
	return menu;
}

juce::PopupMenu ExportChoice::qualities()
{
	juce::PopupMenu menu;
	const auto now = exporter.format();
	const auto &all = lookOf(now.kind).qualities;
	for (int i = 0; i < static_cast<int>(all.size()); ++i)
		menu.addItem(all[static_cast<std::size_t>(i)].name, true, i == now.quality, [this, i, now]
		{
			auto chosen = now;
			chosen.quality = i;
			choose(chosen);
		});
	return menu;
}

juce::PopupMenu ExportChoice::rates()
{
	juce::PopupMenu menu;
	const auto now = exporter.format();
	const auto add = [&](const juce::String &name, double hertz)
	{
		menu.addItem(name, true, hertz == now.rate, [this, hertz, now]
		{
			auto chosen = now;
			chosen.rate = hertz;
			choose(chosen);
		});
	};
	add(ExportFormat::holds(now.kind, recorded) ? "As recorded, " + told(recorded) : "The most it holds, " + told(ExportFormat{now.kind, now.quality, 0.0}.rateFor(recorded)), 0.0);
	menu.addSeparator();
	for (const double one : ExportFormat::RATES)
		if (ExportFormat::holds(now.kind, one))
			add(told(one), one);
	return menu;
}

void ExportChoice::resized()
{
	auto area = getLocalBounds();
	kind.setBounds(area.removeFromTop(LINE));
	area.removeFromTop(GAP);
	auto line = area.removeFromTop(LINE);
	quality.setBounds(line.removeFromLeft((line.getWidth() - GAP) / 2));
	line.removeFromLeft(GAP);
	rate.setBounds(line);
}
