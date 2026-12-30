// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakeFinish.h"
#include "core/recording/TakeSession.h"
#include "models/window/ui.hpp"
#include "style/MenuPlace.h"

namespace
{
	constexpr int PAD = 14, HEAD = 30, KNOB_HEIGHT = 88, NAME = 20, LINE = 30, READING = 20, BUTTON = 36, SAID = 36, GAP = 6; // px
	constexpr double LONGEST = 20.0, HALFWAY = 3.0; // s: under half of the turn, the short ones
	juce::NormalisableRange<double> range()
	{
		juce::NormalisableRange<double> made(0.0, LONGEST, 0.1);
		made.setSkewForCentre(HALFWAY);
		return made;
	}
	juce::String told(double seconds) { return juce::String(seconds, 1) + " s"; }
	juce::String share(double part) { return juce::String(juce::roundToInt(100.0 * part)) + " %"; }
	juce::String dB(double value) { return juce::String(std::abs(value) < 0.05 ? 0.0 : value, 1); }
}

using instrument::TakeLevels;
using instrument::TakeLoudness;

TakeFinish::TakeFinish(instrument::TakeSession &session)
	: take(session), fadeIn("Fade in", range(), 0.0, told), fadeOut("Fade out", range(), 0.0, told), compress("Compress", {0.0, 1.0, 0.01}, 0.0, share), choice(session.exports())
{
	setName("Finish");
	const auto fade = [this](bool in)
	{
		return [this, in](double seconds)
		{
			auto fades = take.edit().fades();
			(in ? fades.in : fades.out) = static_cast<std::int64_t>(seconds * take.rate());
			take.fade(fades);
		};
	};
	wire(fadeIn, fade(true));
	wire(fadeOut, fade(false));
	wire(compress, [this](double part) { take.polish({part, take.edit().polish().loudness}); });
	fadeIn.setHelp("How long the take takes to come. On the picture: its handle, at the top left");
	fadeOut.setHelp("How long the take takes to go. On the picture: its handle, at the top right");
	compress.setHelp("Brings what is strong and what is soft closer to each other. The take stays as loud as it was");
	loudness.setTooltip("How loud the whole take is. Its peaks are held under -1 dB");
	loudness.onClick = [this]
	{
		auto menu = loudnessMenu();
		menu.showMenuAsync(ui::choiceOptions(loudness, menu).withDeletionCheck(*this));
	};
	make.onClick = [this] { turnExport(); };
	show.setTooltip("Open the folder where it is");
	show.onClick = [this] { take.exports().target().revealToUser(); };
	back.setTooltip("Everything is heard again as it was played. It can be undone");
	back.onClick = [this]
	{
		take.act(instrument::TakeAct::StartOver);
		if (onAct)
			onAct();
	};
	const auto grey = juce::Colour(ui::palette().mediumGrey).brighter(0.3f);
	reading.setName("Loudness of the take");
	peak.setName("Peak of the take");
	peak.setJustificationType(juce::Justification::centredRight);
	peak.setColour(juce::Label::textColourId, grey);
	said.setName("About the export");
	said.setJustificationType(juce::Justification::centred);
	said.setMinimumHorizontalScale(0.9f);
	for (auto *one : {&reading, &peak, &said})
	{
		one->setInterceptsMouseClicks(false, false);
		one->setFont(juce::FontOptions(ui::Typography{}.info));
		one->setBorderSize({});
	}
	for (auto *one : std::initializer_list<juce::Component *>{&fadeIn, &fadeOut, &compress, &loudness, &reading, &peak, &choice, &make, &back, &said})
		addAndMakeVisible(one);
	addChildComponent(show);
	refresh();
}

void TakeFinish::wire(ValueKnob &knob, std::function<void(double)> turn)
{
	knob.onGrab = [this]
	{
		held = true;
		take.grab();
	};
	knob.onTurn = [this, turn = std::move(turn)](double value)
	{
		if (!held) // a key: a gesture of its own
			take.grab();
		turn(value);
		if (!held)
			take.release();
	};
	knob.onRelease = [this]
	{
		held = false;
		take.release();
	};
}

juce::PopupMenu TakeFinish::loudnessMenu()
{
	juce::PopupMenu menu;
	const auto now = take.edit().polish().loudness;
	for (int i = 0; i < static_cast<int>(TakeLoudness::Count); ++i)
	{
		const auto one = static_cast<TakeLoudness>(i);
		menu.addItem(goalOf(one).name, true, one == now, [this, one]
		{
			take.aim(one);
			if (onAct)
				onAct();
		});
	}
	return menu;
}

void TakeFinish::turnExport()
{
	auto &exporter = take.exports();
	if (exporter.isBusy())
		return exporter.stop();
	const auto first = exporter.suggestion(take.file());
	if (first.getParentDirectory() == instrument::TakeExporter::usualFolder())
		first.getParentDirectory().createDirectory();
	const auto extension = first.getFileExtension();
	files.ask(FileQuestion::For::Saving, "Export the take", first, "*" + extension, [this, extension](const juce::File &chosen)
	{
		// The system asked about the name that was written: one that it did not see never replaces a file.
		const auto target = chosen.hasFileExtension(extension) ? chosen : chosen.getSiblingFile(chosen.getFileName() + extension).getNonexistentSibling();
		take.exportTo(target);
		refresh();
	});
}

void TakeFinish::showReading()
{
	const auto &p = ui::palette();
	const auto &levels = take.levels();
	const bool polished = !take.edit().polish().isNone(), silent = levels.before <= TakeLevels::SILENCE;
	reading.setText(!levels.known ? "Measuring..." : silent ? "Nothing is heard" : polished ? dB(levels.before) + " to " + dB(levels.after) + " LUFS" : dB(levels.before) + " LUFS", juce::dontSendNotification);
	reading.setColour(juce::Label::textColourId, juce::Colour(levels.known && polished ? p.gold : p.warmWhite));
	peak.setText(!levels.known || silent ? juce::String() : "peak " + dB(levels.peak) + " dB", juce::dontSendNotification);
}

void TakeFinish::refresh()
{
	const auto &fades = take.edit().fades();
	const auto &polish = take.edit().polish();
	fadeIn.show(take.seconds(fades.in));
	fadeOut.show(take.seconds(fades.out));
	compress.show(polish.compress);
	loudness.setChoice(goalOf(polish.loudness).name);
	for (auto *one : std::initializer_list<juce::Component *>{&fadeIn, &fadeOut, &compress, &loudness})
		one->setEnabled(take.isThere());
	back.setEnabled(take.can(instrument::TakeAct::StartOver));
	showReading();
	choice.refresh(take.rate());

	const auto &p = ui::palette();
	const auto &exporter = take.exports();
	const bool mine = exporter.take() == take.file(), done = exporter.isMade() && mine;
	const auto wrong = take.problem().isNotEmpty() ? take.problem() : mine && !exporter.isBusy() ? exporter.problem() : juce::String();
	said.setColour(juce::Label::textColourId, wrong.isNotEmpty() ? juce::Colour(p.terracottaLight) : juce::Colour(p.mediumGrey).brighter(0.3f));
	said.setText(wrong.isNotEmpty() ? wrong : exporter.isBusy() ? "To " + exporter.target().getFileName() : juce::String("The take stays as it was played."), juce::dontSendNotification);
	show.setVisible(done && wrong.isEmpty());
	said.setVisible(!show.isVisible());
	follow();
}

void TakeFinish::follow()
{
	const auto &exporter = take.exports();
	const bool now = exporter.isBusy(), there = exporter.isMade();
	make.show(now, exporter.progress());
	make.setEnabled(now || (take.isThere() && take.edit().heard() > 0));
	if (std::exchange(busy, now) != now || std::exchange(ended, there) != there)
		refresh();
}

void TakeFinish::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	g.setColour(juce::Colour(p.gold));
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawText("Finish", getLocalBounds().reduced(PAD, 8).removeFromTop(HEAD), juce::Justification::centredLeft);
	g.setColour(juce::Colour(p.mediumGrey).brighter(0.3f));
	g.setFont(juce::FontOptions(ui::Typography{}.info));
	g.drawText("Loudness", loudnessName, juce::Justification::centredLeft);
	g.drawText("Export as", exportName, juce::Justification::centredLeft);
}

void TakeFinish::place(juce::Rectangle<int> sound, juce::Rectangle<int> file)
{
	auto knobs = sound.removeFromTop(KNOB_HEIGHT);
	const int each = knobs.getWidth() / 3;
	for (auto *knob : {&fadeIn, &fadeOut, &compress})
		knob->setBounds(knobs.removeFromLeft(each));
	sound.removeFromTop(GAP);
	loudnessName = sound.removeFromTop(NAME);
	loudness.setBounds(sound.removeFromTop(LINE));
	sound.removeFromTop(2);
	auto line = sound.removeFromTop(READING);
	peak.setBounds(line.removeFromRight(80));
	reading.setBounds(line);

	exportName = file.removeFromTop(NAME);
	choice.setBounds(file.removeFromTop(2 * ExportChoice::LINE + ExportChoice::GAP));
	file.removeFromTop(GAP + 2);
	make.setBounds(file.removeFromTop(BUTTON));
	file.removeFromTop(4);
	said.setBounds(file.removeFromTop(SAID));
	show.setBounds(said.getBounds().withSizeKeepingCentre(130, 28));
}

void TakeFinish::resized()
{
	auto area = getLocalBounds().reduced(PAD, 8);
	back.setBounds(area.removeFromTop(HEAD).removeFromRight(146).withSizeKeepingCentre(146, 26));
	area.removeFromTop(4);
	if (getHeight() < TALL)
	{
		const auto left = area.removeFromLeft((area.getWidth() - PAD) / 2);
		area.removeFromLeft(PAD);
		return place(left, area);
	}
	auto sound = area.removeFromTop(KNOB_HEIGHT + GAP + NAME + LINE + 2 + READING);
	area.removeFromTop(GAP);
	place(sound, area);
}
