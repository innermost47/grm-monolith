// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mix/StripDetail.h"
#include "PluginProcessor.h"
#include "core/gestures/KnobWriter.h"
#include "style/MenuPlace.h"
#include "core/bodies/BodyConstants.hpp"
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "core/mix/MixerConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/sympathetic/TarabConstants.hpp"
#include "models/window/ui.hpp"
#include "style/Theme.hpp"
#include "widgets/knobs/ControlCell.h"
#include "widgets/feel/InputSourceLine.h"
#include "widgets/knobs/KnobTexts.h"
#include "widgets/knobs/SwitchRow.h"

namespace
{
	constexpr int PAD = 12, HEAD = 34, NAME = 74, BUTTON = 116, GAP = 12, CELL = 96, TALLEST = 118, PICTURE = 210, PICTURE_FROM = 140; // px
	// What the instrument sends before its fader, and from where; then its strings that nobody plays.
	constexpr const char *SUFFIXES[] = {instrument::mixer::GAIN_ID, "distance", "pickup", instrument::body::LISTEN_ID, instrument::tarab::ENABLE_ID, instrument::tarab::LEVEL_ID,
										instrument::tarab::SOLO_ID, instrument::chikari::ENABLE_ID, "board_solo", "lid_closed"};
	juce::Font titleFont() { return juce::FontOptions(17.0f, juce::Font::bold); }
}

StripDetail::StripDetail(UiContext &context) : ui(context)
{
	setName("Strip detail");
	focus.setName("Strip in Focus");
	focus.setTooltip("Open this module in Focus, with all of its knobs");
	focus.onClick = [this] { ui.show(instrument::MainView::Focus, module); };
	addAndMakeVisible(focus);
	addChildComponent(source);
	addChildComponent(inputLabel);
	inputLabel.setFont(titleFont());
	inputLabel.setEditable(true, true);
	inputLabel.setTooltip("Click to rename this input. An empty name restores the original label.");
	inputLabel.onTextChange = [this]
	{
		if (!instrument::input::external(module))
			return;
		auto &names = ui.processor.inputNames();
		names.set(module, inputLabel.getText());
		inputLabel.setText(names.label(module), juce::dontSendNotification);
		ui.processor.updateHostDisplay(juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
	};
	addChildComponent(monitor);
	source.onClick = [this] { chooseSource(); };
	monitor.setClickingTogglesState(true);
	monitor.onClick = [this]
	{
		ui.processor.inputMonitor().choose(monitor.getToggleState());
		showSource();
	};
	ui.frames.add(this);
	carry(ui.view.mixPlace());
}

StripDetail::~StripDetail() { ui.frames.remove(this); }

void StripDetail::frame(double)
{
	if (!isShowing())
		return;
	if (module != ui.view.mixPlace())
		carry(ui.view.mixPlace());
	if (instrument::input::external(module))
		showSource();
}

void StripDetail::carry(int wanted)
{
	inputLabel.hideEditor(false);
	module = wanted;
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module));
	const bool in = instrument::input::external(module);
	focus.setVisible(!in);
	source.setVisible(in);
	inputLabel.setVisible(in);
	monitor.setVisible(in && ui.processor.standalone() != nullptr);
	if (in)
	{
		inputLabel.setColour(juce::Label::textColourId, ui::moduleInk(module));
		watcher.reset();
		name.reset();
		disc.reset();
		cells.clear();
		for (const auto *suffix : {instrument::mixer::GAIN_ID, "pan", "distance", instrument::input::COMPRESSION})
		{
			cells.push_back({suffix, makeCell(ui, prefix + suffix, ui::moduleColour(module))});
			addAndMakeVisible(*cells.back().control);
		}
		static_cast<ParamKnob *>(cells.back().control.get())->setText([](double v) { return juce::String(juce::roundToInt(v * 100.0)) + "%"; });
		showSource();
		resized();
		repaint();
		return;
	}
	watcher = std::make_unique<ModuleControlWatcher>(ui.state, prefix, [this] { refresh(); });
	name = std::make_unique<InstrumentName>(ui, module);
	disc = std::make_unique<ModuleDisc>(ui, module);
	disc->onClick = focus.onClick;
	addAndMakeVisible(*name);
	addAndMakeVisible(*disc);
	cells.clear();
	for (const char *suffix : SUFFIXES)
	{
		cells.push_back({suffix, makeCell(ui, prefix + suffix, ui::moduleColour(module))});
		if (auto *knob = dynamic_cast<ParamKnob *>(cells.back().control.get()))
			if (const auto text = knobTexts::of(suffix))
				knob->setText(text);
		addChildComponent(*cells.back().control);
	}
	refresh();
}

void StripDetail::showSource()
{
	if (!inputLabel.isBeingEdited())
		inputLabel.setText(ui.processor.inputNames().label(module), juce::dontSendNotification);
	const auto id = instrument::ParameterRegistry::modulePrefix(module) + instrument::input::SOURCE;
	auto *parameter = ui.state.getParameter(id);
	const int code = juce::roundToInt(parameter->convertFrom0to1(parameter->getValue()));
	const int c = instrument::input::channel(code);
	juce::String text = "Source off";
	if (ui.processor.standalone())
	{
		const auto &listening = ui.processor.inputMonitor();
		monitor.setEnabled(listening.available());
		monitor.setToggleState(listening.enabled(), juce::dontSendNotification);
		monitor.setButtonText(!listening.available() ? "No inputs" : listening.pending() ? "Confirm inputs" : "Monitor inputs");
		monitor.setTooltip(!listening.available() ? "Choose an input device in Home > Audio." : listening.pending()
			? "The audio device or channels have changed. Check all sources before enabling this route."
			: "Monitor the inputs. This project remembers the current interface and channels. Use headphones with a microphone.");
		if (code)
			text = parameter->getCurrentValueAsText() + (c + instrument::input::stereo(code) < ui.processor.getTotalNumInputChannels() ? "" : " (offline)");
	}
	else if (code)
	{
		const auto *bus = c / 2 < ui.processor.getBusCount(true) ? ui.processor.getBus(true, c / 2) : nullptr;
		text = "Bus " + juce::String(c / 2 + 1) + (instrument::input::stereo(code) ? " stereo" : c % 2 ? " right" : " left");
		if (!bus || bus->getNumberOfChannels() <= c % 2 + instrument::input::stereo(code))
			text += " (offline)";
	}
	if (source.getChoice() != text)
		source.setChoice(text);
}

void StripDetail::chooseSource()
{
	namespace in = instrument::input;
	juce::PopupMenu menu;
	const auto prefix = instrument::ParameterRegistry::modulePrefix(module);
	const juce::Component::SafePointer<StripDetail> safe(this);
	const auto add = [&](int code, const juce::String &label)
	{
		const int current = juce::roundToInt(ui.state.getRawParameterValue(prefix + in::SOURCE)->load());
		juce::PopupMenu::Item item(label);
		item.setID(code + 1).setTicked(code == current);
		if (code != 0)
			item.customComponent = new InputSourceLine(ui.processor.inputLevels(), code, label, item.isTicked, ui::moduleColour(module));
		item.action = [safe, prefix, code]
		{
			if (safe != nullptr)
				instrument::KnobWriter(safe->ui.state, prefix).set(instrument::input::SOURCE, code);
		};
		menu.addItem(std::move(item));
	};
	add(0, "Off");
	if (auto *alone = ui.processor.standalone())
	{
		auto *device = alone->devices.getCurrentAudioDevice();
		juce::StringArray channels;
		if (device)
		{
			const auto names = device->getInputChannelNames();
			const auto active = device->getActiveInputChannels();
			for (int c = 0; c < names.size(); ++c)
				if (active[c])
					channels.add(names[c]);
		}
		const int count = juce::jmin(in::CHANNELS, ui.processor.getTotalNumInputChannels(), channels.size());
		menu.addSectionHeader(count ? "Mono" : "Enable inputs in Home > Audio");
		for (int c = 0; c < count; ++c)
			add(in::source(c, false), juce::String(c + 1) + "   " + channels[c]);
		if (count > 1)
			menu.addSectionHeader("Stereo pairs");
		for (int c = 0; c + 1 < count; ++c)
			add(in::source(c, true), juce::String(c + 1) + " + " + juce::String(c + 2) + "   " + channels[c]);
	}
	else
		for (int b = 0; b < ui.processor.getBusCount(true); ++b)
		{
			const auto *bus = ui.processor.getBus(true, b);
			menu.addSectionHeader(bus->getName() + (bus->isEnabled() ? "" : " (enable in DAW)"));
			add(in::source(2 * b, false), "Mono left");
			add(in::source(2 * b + 1, false), "Mono right");
			add(in::source(2 * b, true), "Stereo");
		}
	menu.showMenuAsync(ui::choiceOptions(source, menu));
}

bool StripDetail::belongs(const std::string &suffix) const
{
	namespace tarab = instrument::tarab;
	if (watcher->bodyOff())
		return false;
	if (suffix == tarab::ENABLE_ID || suffix == instrument::chikari::ENABLE_ID)
		return watcher->hasTarab();
	if (suffix == tarab::LEVEL_ID || suffix == tarab::SOLO_ID)
		return watcher->hasTarab() && ui.state.getRawParameterValue(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + tarab::ENABLE_ID)->load() >= 0.5f;
	if (suffix == instrument::body::LISTEN_ID)
		return watcher->hasBody();
	if (suffix == "board_solo" || suffix == "lid_closed")
		return watcher->isPiano() && !watcher->hasBody(); // of its own table
	return watcher->owns(suffix) && watcher->view(suffix).heard;
}

void StripDetail::refresh()
{
	for (auto &cell : cells)
	{
		cell.control->setView(watcher->view(cell.suffix));
		cell.control->setVisible(belongs(cell.suffix));
	}
	resized();
	repaint();
}

std::vector<ParamControl *> StripDetail::getShown() const
{
	std::vector<ParamControl *> shown;
	for (const auto &cell : cells)
		if (cell.control->isVisible())
			shown.push_back(cell.control.get());
	return shown;
}

void StripDetail::resized()
{
	auto area = getLocalBounds().reduced(PAD, 6);
	auto head = area.removeFromTop(HEAD);
	if (instrument::input::external(module))
	{
		inputLabel.setBounds(head.removeFromLeft(juce::jmin(180, head.getWidth() / 3)));
		if (monitor.isVisible())
			monitor.setBounds(head.removeFromRight(BUTTON).reduced(1, 3));
		source.setBounds(head.reduced(4, 1));
		const int width = juce::jmin(CELL + GAP, area.getWidth() / static_cast<int>(cells.size()));
		area = area.withSizeKeepingCentre(area.getWidth(), juce::jmin(TALLEST, area.getHeight()));
		for (auto &cell : cells)
			cell.control->setBounds(area.removeFromLeft(width));
		return;
	}
	focus.setBounds(head.removeFromRight(BUTTON).withSizeKeepingCentre(BUTTON, 28));
	name->setBounds(head.withTrimmedLeft(NAME).withTrimmedRight(GAP));
	disc->setVisible(area.getHeight() >= PICTURE_FROM);
	if (disc->isVisible())
	{
		const int side = juce::jmin(PICTURE, area.getHeight());
		disc->setBounds(area.removeFromLeft(side).withSizeKeepingCentre(side, side));
		area.removeFromLeft(GAP);
	}
	std::vector<ParamControl *> knobs;
	SwitchRow::Switches switches;
	for (auto *one : getShown())
	{
		one->setBounds({});
		if (auto *turned = dynamic_cast<ParamSwitch *>(one))
			switches.push_back(turned);
		else
			knobs.push_back(one);
	}
	if (knobs.empty())
		return;
	// The knobs side by side, the switches on a line under them when there is room.
	int line = SwitchRow::height(switches, area.getWidth());
	if (area.getHeight() - line < ParamKnob::MIN_HEIGHT)
	{
		switches.clear();
		line = 0;
	}
	const int count = static_cast<int>(knobs.size()), most = juce::jlimit(1, count, area.getWidth() / CELL);
	const int rows = juce::jlimit(1, (count + most - 1) / most, (area.getHeight() - line) / ParamKnob::MIN_HEIGHT), across = juce::jmin(most, (count + rows - 1) / rows), height = juce::jmin(TALLEST, (area.getHeight() - line) / rows);
	const int between = juce::jmin(GAP, area.getHeight() - rows * height - line);
	area = area.withSizeKeepingCentre(area.getWidth(), rows * height + between + line);
	for (int i = 0; i < juce::jmin(count, rows * across); ++i)
		knobs[static_cast<std::size_t>(i)]->setBounds(area.getX() + i % across * CELL, area.getY() + i / across * height, CELL, height);
	SwitchRow::lay(switches, area.removeFromBottom(line).withTrimmedLeft(GAP));
}

void StripDetail::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().charcoalDark));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 12.0f);
	if (instrument::input::external(module))
		return;
	g.setColour(ui::moduleInk(module));
	g.setFont(titleFont());
	g.drawText(instrument::input::name(module), getLocalBounds().reduced(PAD, 6).removeFromTop(HEAD).removeFromLeft(NAME + 24), juce::Justification::centredLeft);
}
