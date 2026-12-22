// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "TransportBar.h"
#include "../PluginProcessor.h"

namespace
{
	constexpr int BUTTON = 40, GAP = 8;
	juce::String signature(int id) { return juce::String(id / 100) + "/" + juce::String(id % 100); }
}

TransportBar::TransportBar(UiContext &context)
	: ui(context), data(context.processor.getSequencerData()), host(context.processor.isHostDriven()),
	  undo(ui::IconId::arrowCounterClockwise, "Undo (Ctrl+Z)"), redo(ui::IconId::arrowClockwise, "Redo (Ctrl+Y)"),
	  play(ui::IconId::play, host ? "The host plays and stops" : "Play / stop (space bar)", IconButton::Behaviour::momentary, ui::IconId::stop),
	  metronome(context), place(context), keys("Keys play", {"Notes", "Patterns"}), load(context),
	  keysLink(*context.state.getParameter(instrument::SEQ_MIDI_MODE_ID), [this](float value) { keys.choose(juce::roundToInt(value), false); })
{
	undo.setName("Undo");
	redo.setName("Redo");
	play.setName("Play");
	const auto step = [this](bool forward)
	{
		if (ui.processor.edits().move(forward) && onUndone)
			onUndone();
	};
	undo.onClick = [step] { step(false); };
	redo.onClick = [step] { step(true); };
	play.onClick = [this] { togglePlay(); };
	play.setEnabled(!host);

	tempo.setName("Tempo");
	tempo.setSliderStyle(juce::Slider::LinearBarVertical);
	tempo.setRange(instrument::SEQ_MIN_BPM, instrument::SEQ_MAX_BPM, 0.1);
	tempo.setTextValueSuffix(" BPM");
	tempo.setNumDecimalPlacesToDisplay(1);
	tempo.setMouseDragSensitivity(600);
	tempo.setScrollWheelEnabled(!host);
	tempo.setEnabled(!host);
	tempo.setTooltip(host ? "The host's tempo" : "Drag or turn the wheel; double-click to type");
	tempo.setColour(juce::Slider::trackColourId, juce::Colours::transparentBlack);
	tempo.setColour(juce::Slider::backgroundColourId, juce::Colours::transparentBlack);
	tempo.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
	tempo.setColour(juce::Slider::textBoxTextColourId, juce::Colour(ui::palette().gold));
	tempo.onValueChange = [this] { setTiming([this](auto &t) { t.tempo = static_cast<float>(tempo.getValue()); }); };

	meter.setName("Bar signature");
	meter.setTooltip("Bar signature. Auto follows the DAW, or 4/4 without a host.");
	meter.addItem("Auto", 1);
	for (int d : {4, 8, 2, 16})
	{
		meter.addSeparator();
		for (int n = 1; n <= 16; ++n)
			if (const int id = instrument::SequencerGrid::signature(n, d); instrument::SequencerGrid::valid(id))
				meter.addItem(signature(id), id);
	}
	meter.onChange = [this] { setTiming([this](auto &t) { t.meter = static_cast<std::int16_t>(meter.getSelectedId() == 1 ? 0 : meter.getSelectedId()); }); };
	triplets.setTooltip("Triplets: divide each denominator unit into three steps");
	triplets.onClick = [this] { setTiming([](auto &t) { t.triplets = !t.triplets; }); };

	keys.setTooltip("What the MIDI keys play: notes, or patterns. Right-click for MIDI Learn.");
	keys.setLit(juce::Colour(ui::palette().gold), juce::Colour(ui::palette().obsidian));
	keys.onChoose = [this](int index) { keysLink.setValueAsCompleteGesture(static_cast<float>(index)); };
	keys.addMouseListener(this, true);
	keysLink.sendInitialUpdate();
	for (auto *part : std::initializer_list<juce::Component *>{&undo, &redo, &play, &metronome, &place, &tempo, &meter, &triplets, &keys, &load})
		addAndMakeVisible(part);
	refresh();
	ui.frames.add(this);
}

TransportBar::~TransportBar() { ui.frames.remove(this); }

void TransportBar::setTiming(const std::function<void(instrument::PatternTiming &)> &change)
{
	ui.processor.edits().beginSequence();
	auto timing = data.timing();
	change(timing);
	data.setTiming(timing);
	ui.processor.edits().endSequence();
	refresh();
}

bool TransportBar::togglePlay()
{
	if (host)
		return false;
	data.isPlaying.store(!data.isPlaying.load());
	refresh();
	return true;
}

void TransportBar::refresh()
{
	const auto timing = data.timing();
	const auto grid = data.grid();
	shownTempo = data.displayedTempo();
	shownPlaying = host ? data.hostPlaying.load() : data.isPlaying.load();
	shownTriplets = timing.triplets;
	shownMeter = timing.meter;
	shownHostMeter = data.hostMeter.load();
	if (!tempo.isMouseButtonDown())
		tempo.setValue(shownTempo, juce::dontSendNotification);
	play.setToggleState(shownPlaying, juce::dontSendNotification);
	triplets.setToggleState(shownTriplets, juce::dontSendNotification);
	meter.changeItemText(1, "Auto " + signature(grid.meter));
	meter.setSelectedId(shownMeter == 0 ? 1 : shownMeter, juce::dontSendNotification);
}

void TransportBar::frame(double)
{
	const auto timing = data.timing();
	if (data.displayedTempo() != shownTempo || (host ? data.hostPlaying.load() : data.isPlaying.load()) != shownPlaying || timing.triplets != shownTriplets ||
		timing.meter != shownMeter || data.hostMeter.load() != shownHostMeter)
		refresh();
}

void TransportBar::mouseDown(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu() && keys.isParentOf(e.eventComponent) && ui.learn)
		ui.learn(instrument::SEQ_MIDI_MODE_ID, &keys);
}

void TransportBar::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, place.getBounds().getUnion(triplets.getBounds()).expanded(8, 2).toFloat());
}

void TransportBar::resized()
{
	auto area = getLocalBounds();
	const auto take = [&area](int width, int height) { return area.removeFromLeft(width).withSizeKeepingCentre(width, height); };
	undo.setBounds(take(34, 34));
	area.removeFromLeft(4);
	redo.setBounds(take(34, 34));
	area.removeFromLeft(16);
	play.setBounds(take(BUTTON + 6, BUTTON + 6));
	area.removeFromLeft(GAP);
	metronome.setBounds(take(MetronomeView::WIDTH, 40));
	area.removeFromLeft(2 * GAP);
	place.setBounds(take(SongPlaceView::WIDTH, 36));
	tempo.setBounds(take(104, 36));
	area.removeFromLeft(GAP);
	meter.setBounds(take(112, 34));
	area.removeFromLeft(GAP);
	triplets.setBounds(take(34, 34));
	area.removeFromLeft(2 * GAP + 6);
	keys.setBounds(take(168, 40));
	load.setBounds(area.removeFromRight(LoadView::WIDTH + GAP).withTrimmedRight(GAP).withSizeKeepingCentre(LoadView::WIDTH, 40));
}
