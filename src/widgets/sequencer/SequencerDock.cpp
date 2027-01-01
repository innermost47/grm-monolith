// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/SequencerDock.h"
#include "widgets/sequencer/ClipKeys.h"
#include "widgets/shell/Deletion.h"
#include "widgets/keys/MidiButtonMenu.h"
#include "widgets/dice/RandomNotes.h"
#include "widgets/rolls/RollChoice.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/gestures/PhraseLane.h"

namespace
{
	constexpr int HEADER = 48, GAP = 8, LANE = 112, TIGHT_LANE = 88, LEAST_LANE = 66, LINE = 34, LEAST_LINE = 26, PHRASE_HEIGHT = 430, TIGHT_PHRASE = 330, LEAST_PHRASE = 240, DETAIL = 350, TIGHT_DETAIL = 290, LEAST_DETAIL = 230, FOLLOW = 78, FOLD = 26, FOLD_GAP = 3, TITLE = 70, TABS = 120;
	constexpr int ROOMY_VIEW = 480; // px: with less, a view makes itself small and so do the lanes
	int tracksHeight(int open, int lane, int line) { return HEADER + TrackStack::heightFor(open, lane, line) + GAP; }
}

SequencerDock::SequencerDock(UiContext &context)
	: DockedPanel("Sequencer dock", context.view.sequencer), ui(context), data(context.processor.getSequencerData()), scenes(context),
	  unfoldAll(ui::IconId::unfoldTracks, "Open every track"), foldAll(ui::IconId::foldTracks, "Fold every track on a line"),
	  dice(ui::IconId::stepsDice, "Random notes on every track that follows these dice and plays its steps, or has a blank roll, in one key."),
	  tabs(context, ModuleTabs::Size::Row, ModuleTabs::Of::Sequencer),
	  alone(ui::IconId::oneTrack, "One track alone: its roll, or its steps in detail. Again, and every track is back.", IconButton::Behaviour::toggle),
	  eraser(ui::IconId::eraser, "Clear every track"),
	  heard(ui::IconId::speakerSlash, "Hear the notes as they are written: in the steps, in every roll, in the cycle of a tanpura. Off, they are written in silence.", IconButton::Behaviour::toggle, ui::IconId::speakerHigh),
	  steps(data, context.processor.edits()), tracks(context, steps), phraseEditor(context, [this](int track, int target) { return lane(track).control(target); }, steps.clipboard)
{
	addAndMakeVisible(scenes);
	scenes.onScenesChanged = [this]
	{
		ui.processor.syncSceneSound();
		repaint();
	};
	const auto change = [this](const std::function<void()> &act)
	{
		ui.processor.edits().beginSequence();
		act();
		ui.processor.edits().endSequence();
		repaint();
	};
	unfoldAll.setName("Unfold tracks");
	foldAll.setName("Fold tracks");
	unfoldAll.onClick = [this] { tracks.foldAll(false); };
	foldAll.onClick = [this] { tracks.foldAll(true); };
	addChildComponent(unfoldAll);
	addChildComponent(foldAll);
	eraser.setName("clear_all");
	dice.setName("random_all");
	dice.setColour(juce::TextButton::buttonOnColourId, juce::Colour(ui::palette().gold));
	dice.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
	dice.onClick = [this] { RandomNotes::rollAll(ui, *this); };
	MidiButtonMenu::attach(ui, dice, instrument::midibutton::DiceAll);
	eraser.onClick = [this, change] { Deletion::ask(ui, *this, "Clear every track", "Clear the steps of every track, in the patterns that are shown?" + juce::String(Deletion::UNDO), [this, change] { change([this] { data.clearAll(); }); }, "Clear"); };
	alone.setName("One track");
	alone.onClick = [this] { showOne(!showsOne()); };
	addAndMakeVisible(alone);
	tabs.setName("Track tabs");
	addChildComponent(tabs);
	heard.setName("Hear notes");
	heard.setToggleState(ui.view.notesHeard.load(), juce::dontSendNotification);
	heard.onClick = [this] { ui.view.notesHeard.store(heard.getToggleState()); };
	addAndMakeVisible(heard);
	follow.setName("Lanes follow");
	follow.setTooltip("The bars, the phrases and the roll go where the playhead is. Off, they stay where they are left.");
	follow.setClickingTogglesState(true);
	follow.setToggleState(ui.view.pagesFollow.load(), juce::dontSendNotification);
	follow.onClick = [this] { ui.view.pagesFollow.store(follow.getToggleState()); };
	addAndMakeVisible(follow);
	steps.confirm = Deletion::asking(ui, *this);
	steps.onChange = [this] { tracks.repaint(); };
	clips.onAct = [this](instrument::ClipAct wanted) { act(wanted); };
	clips.onFrame = [this](bool on)
	{
		steps.framing = on;
		phraseEditor.setFraming(on);
		tracks.setFraming(on);
	};
	addAndMakeVisible(clips);
	addAndMakeVisible(dice);
	addAndMakeVisible(eraser);
	tracks.onPhrase = [this](int module, int target)
	{
		ui.view.chooseTrack(module);
		phraseEditor.open(module, target);
	};
	tracks.onFold = [this]
	{
		refreshFolds();
		if (onHeightChange)
			onHeightChange();
	};
	addAndMakeVisible(tracks);
	addChildComponent(phraseEditor);
	phraseEditor.onClose = phraseEditor.onResize = [this]
	{
		if (!phraseEditor.isOpen())
			rollReturns = false;
		if (!phraseEditor.isOpen() && !following && hasRoll(phraseEditor.openedTrack()))
			ui.view.oneTrack.store(false); // it would come back at once
		if (onHeightChange)
			onHeightChange();
		// Equal dock heights leave the bounds unchanged, so JUCE skips resized().
		if (tracks.isVisible() == phraseEditor.isOpen())
			resized();
	};
	// A curve that needs more than the notes can give pulls the edge of the panel with its own.
	phraseEditor.getCurves().onTake = [this] { if (getEdge().onTake) getEdge().onTake(); };
	phraseEditor.getCurves().onRoom = [this](int px) { if (getEdge().onPull) getEdge().onPull(px); };
	ui.frames.add(this);
}

SequencerDock::~SequencerDock() { ui.frames.remove(this); }

int SequencerDock::wantedTrack() const { return ui.view.oneTrack.load() ? ui.view.track.load() : -1; }

// One whose module is off shows that, until something is written there.
bool SequencerDock::hasRoll(int track) const { return RollChoice::of(ui, track) != instrument::RollKind::Steps && !TrackOff::isDue(ui, track); }

void SequencerDock::showOne(bool one)
{
	ui.view.oneTrack.store(one);
	if (!one && phraseEditor.isOpen())
		phraseEditor.close();
}

void SequencerDock::pairWithModule()
{
	const int now = ui.view.module.load();
	const bool opened = std::exchange(restored, ui.view.restored.load()) != ui.view.restored.load(); // a session has both
	if (ui.visiting)
		return;
	if (const int before = std::exchange(lastModule, now); before >= 0 && before != now && !opened && !inFocus())
		ui.view.track.store(now);
}

void SequencerDock::act(instrument::ClipAct wanted) { phraseEditor.isOpen() ? phraseEditor.act(wanted) : tracks.act(wanted); }

bool SequencerDock::keyPressed(const juce::KeyPress &key)
{
	if (const auto wanted = clipActOf(key))
	{
		act(*wanted);
		return true;
	}
	if (key.isKeyCode(juce::KeyPress::escapeKey) && phraseEditor.isAsking())
	{
		phraseEditor.close();
		return true;
	}
	if (!key.isKeyCode(juce::KeyPress::escapeKey) || phraseEditor.isOpen() || !steps.hasSelection())
		return false;
	steps.clear();
	return true;
}

void SequencerDock::refreshFolds()
{
	const int open = tracks.openCount();
	unfoldAll.setEnabled(open < TrackStack::COUNT);
	foldAll.setEnabled(open > 0);
}

// The roll is that of the track that is worked on, wherever it was chosen. One that plays its steps shows them, and the roll comes
// back with the next one that has it.
void SequencerDock::followTrack()
{
	if (ui.visiting)
		return;
	const int now = ui.view.track.load();
	if (phraseEditor.isOpen() ? phraseEditor.openedTrack() == now : !rollReturns && !ui.view.oneTrack.load())
		return;
	const juce::ScopedValueSetter<bool> follows(following, true);
	if (hasRoll(now))
	{
		rollReturns = false;
		phraseEditor.open(now);
	}
	else if (phraseEditor.isOpen())
	{
		phraseEditor.close();
		rollReturns = true;
	}
}

void SequencerDock::frame(double)
{
	pairWithModule();
	followTrack();
	if (alone.getToggleState() != showsOne())
		alone.setToggleState(showsOne(), juce::dontSendNotification);
	if (const bool turning = ui.processor.dicePads().isTurning(instrument::midibutton::DiceAll); dice.getToggleState() != turning) // a pad throws them at every loop
		dice.setToggleState(turning, juce::dontSendNotification);
	const bool another = tracks.follow();
	const int worked = phraseEditor.isOpen() ? phraseEditor.openedTrack() : ui.view.track.load();
	clips.showTrack(worked);
	clips.allow(RollChoice::of(ui, worked) != instrument::RollKind::Strings, phraseEditor.isOpen() ? steps.clipboard.holdsPhrase() : lane(worked).canPaste());
	const int before = detailed;
	if (!another && wantedTrack() == before && tabs.isVisible() == showsOne())
		return;
	resized();
	if (onHeightChange && (another || (before >= 0) != (detailed >= 0)))
		onHeightChange();
	tracks.reveal(ui.view.track.load());
}

int SequencerDock::preferredHeight(bool tight) const
{
	if (holdsPhrase())
		return tight ? TIGHT_PHRASE : PHRASE_HEIGHT;
	if (wantedTrack() >= 0)
		return tight ? TIGHT_DETAIL : DETAIL;
	return tracksHeight(tracks.openCount(), tight ? TIGHT_LANE : LANE, LINE);
}

int SequencerDock::usualHeight(int shared, int) const { return preferredHeight(shared - preferredHeight(false) < ROOMY_VIEW); }

int SequencerDock::leastHeight() const { return holdsPhrase() ? LEAST_PHRASE : wantedTrack() >= 0 ? LEAST_DETAIL : tracksHeight(juce::jmin(1, tracks.openCount()), LEAST_LANE, LEAST_LINE); } // more of them scroll

std::atomic<int> &SequencerDock::chosenHeight() const { return holdsPhrase() ? ui.view.phraseHeight : wantedTrack() >= 0 ? ui.view.detailHeight : tracks.openCount() == 0 ? ui.view.linesHeight : ui.view.stepsHeight; }

void SequencerDock::touched(const juce::String &parameterId)
{
	if (!phraseEditor.isOpen())
		return;
	const auto prefix = juce::String(instrument::ParameterRegistry::modulePrefix(phraseEditor.openedTrack()));
	if (!parameterId.startsWith(prefix))
		return;
	for (int t = instrument::LfoNone + 1; t < instrument::PHRASE_LANES; ++t)
		if (parameterId == prefix + juce::String(instrument::PhraseLane::id(t)))
			return phraseEditor.showCurve(t);
}

void SequencerDock::sceneChanged()
{
	scenes.showSelectedBank();
	repaint();
}

void SequencerDock::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	g.setColour(juce::Colour(ui::palette().gold));
	g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
	g.drawText("Scenes", scenes.getX() - TITLE, 0, TITLE, HEADER, juce::Justification::centredLeft);
}

void SequencerDock::resized()
{
	detailed = wantedTrack();
	auto area = getLocalBounds().reduced(12, 0);
	auto header = area.removeFromTop(HEADER).reduced(0, 7);
	const bool all = !phraseEditor.isOpen() && detailed < 0;
	for (auto *button : {&unfoldAll, &foldAll})
	{
		button->setVisible(all);
		if (all)
			button->setBounds(header.removeFromLeft(FOLD).withSizeKeepingCentre(FOLD, FOLD));
		header.removeFromLeft(all ? FOLD_GAP : 0);
	}
	refreshFolds();
	tabs.setVisible(!all);
	if (!all)
		tabs.setBounds(header.removeFromLeft(TABS));
	header.removeFromLeft(TITLE + (all ? GAP : 2 * GAP));
	const auto right = [&header](juce::Component &button, int width)
	{
		if (!button.isVisible())
			return;
		button.setBounds(header.removeFromRight(width));
		header.removeFromRight(6);
	};
	right(eraser, header.getHeight());
	right(dice, header.getHeight());
	right(alone, header.getHeight());
	right(follow, FOLLOW);
	right(heard, header.getHeight());
	right(clips, ClipTools::widthFor(header.getHeight()));
	header.removeFromRight(4);
	scenes.setBounds(header);
	area.removeFromBottom(GAP);
	phraseEditor.setBounds(area);
	tracks.setVisible(!phraseEditor.isOpen());
	tracks.setDetailed(detailed);
	tracks.setBounds(area);
	tracks.arrange();
	repaint();
}
