// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/TransportBar.h"
#include "widgets/mapping/MappingNames.h"
#include "PluginProcessor.h"
#include "widgets/keys/MidiButtonMenu.h"

namespace
{
	constexpr int BUTTON = 40, GAP = 8, LINK_WIDTH = 62, KEYS = 134, WORDS = 172; // px
	juce::String signature(int id) { return juce::String(id / 100) + "/" + juce::String(id % 100); }
}

TransportBar::TransportBar(UiContext &context)
	: ui(context), data(context.processor.getSequencerData()), host(context.processor.isHostDriven()),
	  undo(ui::IconId::arrowCounterClockwise, "Undo (Ctrl+Z)"), redo(ui::IconId::arrowClockwise, "Redo (Ctrl+Y)"),
	  play(ui::IconId::play, host ? "The host plays and stops" : "Play / stop (space bar).", IconButton::Behaviour::momentary, ui::IconId::stop),
	  record(ui::IconId::record, "Record: while the sequencer plays, the knobs the artist moves are written as curves, on the four modules. The keys played go in the armed tracks or, when none is, in the chosen one: in its roll, or on its steps.", IconButton::Behaviour::momentary),
	  recordMenu(context), metronome(context), place(context), keys("Keys play", {"Notes", "Scenes"}), load(context),
	  keysLink(*context.state.getParameter(instrument::SEQ_MIDI_MODE_ID), [this](float value)
	  {
		  keys.choose(juce::roundToInt(value), false);
		  played.setText(keys.getChosen() == instrument::SEQ_MIDI_MODE_SCENES ? "MIDI keys launch the scenes:\nC1 is scene A1, C#1 is A2..." : "MIDI keys play the notes\nof the instruments", juce::dontSendNotification);
	  })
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
	if (host)
		ui.spots.add(keys, MappingNames::knob(instrument::SEQ_MIDI_MODE_ID));
	if (!host)
		MidiButtonMenu::attach(ui, play, instrument::midibutton::Play);
	MidiButtonMenu::attach(ui, record, instrument::midibutton::Record);
	record.setName("Record");
	record.setColour(juce::TextButton::buttonOnColourId, juce::Colour(ui::palette().terracotta));
	record.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().warmWhite));
	record.onClick = [this]
	{
		auto &take = ui.processor.take();
		take.isOn() ? take.finish() : take.start();
		refresh();
	};

	if (auto *alone = ui.processor.standalone(); !host && alone && alone->link)
	{
		link = std::make_unique<juce::TextButton>("Link");
		link->setName("Link");
		link->setTooltip("Ableton Link. Share tempo and phase on the local network. Start Stop Sync is in Home / Sync.");
		link->setClickingTogglesState(true);
		link->onClick = [this, alone]
		{
			alone->enableLink(link->getToggleState());
			followLink();
			refresh();
		};
		addAndMakeVisible(*link);
		followLink();
	}

	tempo.setName("Tempo");
	tempo.setSliderStyle(juce::Slider::LinearBarVertical);
	tempo.setRange(instrument::SEQ_MIN_BPM, instrument::SEQ_MAX_BPM, 0.1);
	tempo.setTextValueSuffix(" BPM");
	tempo.setNumDecimalPlacesToDisplay(1);
	tempo.setMouseDragSensitivity(600);
	tempo.setScrollWheelEnabled(!host);
	tempo.setEnabled(!host);
	tempo.setTooltip(host ? "The host's tempo" : "A drag or the wheel changes it; a double-click types it");
	tempo.setColour(juce::Slider::trackColourId, juce::Colours::transparentBlack);
	tempo.setColour(juce::Slider::backgroundColourId, juce::Colours::transparentBlack);
	tempo.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
	tempo.setColour(juce::Slider::textBoxTextColourId, juce::Colour(ui::palette().gold));
	tempo.onValueChange = [this]
	{
		if (link && ui.processor.standalone()->link->enabled())
		{
			auto &clock = *ui.processor.standalone()->link;
			clock.setTempo(tempo.getValue());
			ui.processor.standalone()->refreshTempo();
			if (clock.peers() > 0)
				return;
		}
		setTiming([this](auto &t) { t.tempo = static_cast<float>(tempo.getValue()); });
	};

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

	keys.setTooltip("What the MIDI keys play: notes, or scenes. Right-click: MIDI Learn.");
	keys.button(instrument::SEQ_MIDI_MODE_NOTES).setTooltip("The MIDI keys play the instruments, as any keyboard does. Right-click: MIDI Learn.");
	keys.button(instrument::SEQ_MIDI_MODE_SCENES).setTooltip("The MIDI keys launch the scenes and play no note: C1 launches scene A1, C#1 scene A2, and so on through the 64. Right-click: MIDI Learn.");
	played.setName("What the keys play");
	played.setFont(juce::FontOptions(ui::Typography{}.small));
	played.setColour(juce::Label::textColourId, juce::Colour(ui::palette().mediumGrey));
	played.setInterceptsMouseClicks(false, false);
	played.setMinimumHorizontalScale(1.0f);
	keys.setLit(juce::Colour(ui::palette().gold), juce::Colour(ui::palette().obsidian));
	keys.onChoose = [this](int index) { keysLink.setValueAsCompleteGesture(static_cast<float>(index)); };
	keys.addMouseListener(this, true);
	keysLink.sendInitialUpdate();
	for (auto *part : std::initializer_list<juce::Component *>{&undo, &redo, &play, &record, &recordMenu, &metronome, &place, &tempo, &meter, &triplets, &load})
		addAndMakeVisible(part);
	for (auto *part : std::initializer_list<juce::Component *>{&keys, &played})
		addChildComponent(part);
	keys.setVisible(host);
	refresh();
	ui.frames.add(this);
}

TransportBar::~TransportBar() { ui.frames.remove(this); }

void TransportBar::setTiming(const std::function<void(instrument::SceneTiming &)> &change)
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
	shownRecording = ui.processor.take().isOn();
	record.setToggleState(shownRecording, juce::dontSendNotification);
	triplets.setToggleState(shownTriplets, juce::dontSendNotification);
	meter.changeItemText(1, "Auto " + signature(grid.meter));
	meter.setSelectedId(shownMeter == 0 ? 1 : shownMeter, juce::dontSendNotification);
}

void TransportBar::followLink()
{
	if (!link)
		return;
	auto &alone = *ui.processor.standalone();
	auto &clock = *alone.link;
	const bool enabled = clock.enabled();
	const int count = enabled ? clock.peers() : -1;
	if (count != shownPeers)
	{
		shownPeers = count;
		link->setToggleState(enabled, juce::dontSendNotification);
		link->setButtonText(enabled ? "Link " + juce::String(count) : juce::String("Link"));
	}
	if (enabled)
		alone.refreshTempo();
	play.setWaiting(enabled && clock.waiting.load(), ui.beat.lit());
}

void TransportBar::frame(double)
{
	followLink();
	const auto timing = data.timing();
	if ((!tempo.isMouseButtonDown() && data.displayedTempo() != shownTempo)
		|| (host ? data.hostPlaying.load() : data.isPlaying.load()) != shownPlaying || timing.triplets != shownTriplets ||
		timing.meter != shownMeter || ui.processor.take().isOn() != shownRecording || data.hostMeter.load() != shownHostMeter)
		refresh();
	if (tempo.isMouseButtonDown())
		shownTempo = -1.f; // reread the clock on release, even if it changed during the drag
}

void TransportBar::mouseDown(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu() && keys.isParentOf(e.eventComponent) && ui.learn)
		ui.learn(instrument::SEQ_MIDI_MODE_ID, &keys);
}

void TransportBar::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, (link ? link->getBounds() : place.getBounds()).getUnion(triplets.getBounds()).expanded(8, 2).toFloat());
}

int TransportBar::preferredWidth() const
{
	return (host ? 850 + WORDS : 850 - KEYS) + (link ? LINK_WIDTH + GAP : 0) + LoadView::width();
}

void TransportBar::resized()
{
	auto area = getLocalBounds();
	const auto take = [&area](int width, int height) { return area.removeFromLeft(width).withSizeKeepingCentre(width, height); };
	undo.setBounds(take(34, 34));
	area.removeFromLeft(4);
	redo.setBounds(take(34, 34));
	area.removeFromLeft(GAP + 2);
	play.setBounds(take(BUTTON + 6, BUTTON + 6));
	area.removeFromLeft(GAP);
	record.setBounds(take(36, 36));
	area.removeFromLeft(GAP / 2);
	recordMenu.setBounds(take(30, 30));
	area.removeFromLeft(GAP);
	metronome.setBounds(take(MetronomeView::WIDTH, 40));
	area.removeFromLeft(GAP + 4);
	if (link)
	{
		link->setBounds(take(LINK_WIDTH, 34));
		area.removeFromLeft(GAP);
	}
	place.setBounds(take(SongPlaceView::WIDTH, 36));
	tempo.setBounds(take(86, 36));
	area.removeFromLeft(GAP);
	meter.setBounds(take(96, 34));
	area.removeFromLeft(GAP);
	triplets.setBounds(take(34, 34));
	const int width = LoadView::width();
	load.setBounds(area.removeFromRight(width + GAP).withTrimmedRight(GAP).withSizeKeepingCentre(width, 40));
	area.removeFromLeft(GAP + 4);
	if (!host)
		return;
	keys.setBounds(take(KEYS, 40));
	played.setVisible(area.getWidth() >= WORDS);
	played.setBounds(take(WORDS, 40));
}
