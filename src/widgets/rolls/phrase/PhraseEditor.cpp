// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/rolls/RollChoice.h"
#include "widgets/sequencer/tracks/TrackOff.h"
#include "widgets/shell/Deletion.h"
#include "PluginProcessor.h"
#include "core/rolls/PhraseEdit.h"
#include "core/winds/Flutes.h"
#include "style/MenuPlace.h"

using instrument::Phrase;
using instrument::PhraseEdit;
using instrument::RollKind;
using Touched = PhraseSheet::Touched;

namespace
{
	constexpr int PATTERNS = 132, ROOMY = 1180; // px: the patterns, from that width
	constexpr int TOOLBAR = 34, SCROLL = 9, BUTTON = 28, GAP = 5, LEFT = CurveRack::HEAD, KEYS = 64;
	constexpr int SYLLABLES = 46, SYLLABLES_FROM = 260, MOUTH_FROM = 860; // px: the sounds of the words, the height that has room for them, the width that has room for the mouth
	constexpr int AIR_LINE = 22, AIR_LEAST = 52, AIR_MOST = 72, AIR_ROOM = 330; // folded, open, and the height from which it is open by itself

	struct Snap
	{
		const char *name;
		double quarters; // 0: free, negative: a bar
	};
	constexpr Snap SNAPS[] = {{"Free", 0.0}, {"Bar", -1.0}, {"1/2", 2.0}, {"1/4", 1.0}, {"1/4 T", 2.0 / 3.0}, {"1/8", 0.5}, {"1/8 T", 1.0 / 3.0}, {"1/16", 0.25}, {"1/16 T", 1.0 / 6.0}, {"1/32", 0.125}};
	constexpr int DEFAULT_SNAP = 7;
}

PhraseEditor::PhraseEditor(UiContext &context, TrackKnobs::ControlOf controls, instrument::SequenceClipboard &clipboard)
	: ui(context), data(context.processor.getSequencerData()), trackKnobs(context, std::move(controls)), sheet(data, context.processor.edits(), clipboard), roll(context, sheet), keys(context, roll, sheet), rack(context, sheet, trackKnobs), tools(trackKnobs, sheet, roll),
	  instrument(context, 0), patterns(context, 0, clipboard), strings(context), air(sheet), airHead(context), syllables(sheet), voice(context, sheet), quantize(sheet),
	  lock(ui::IconId::lockOpen, "Lock the notes: they can be looked at and copied, nothing changes them", IconButton::Behaviour::toggle, ui::IconId::lockClosed),
	  chords(ui::IconId::rollSlide, "Notes that overlap ring together, as under the hands: the strings of the module say which ones can. Off, they slide into each other.", IconButton::Behaviour::toggle, ui::IconId::rollChord),
	  loop(ui::IconId::loop, "Loop the gold range of the ruler", IconButton::Behaviour::toggle),
	  ghosts(ui::IconId::ghost, "Show the curves behind the notes", IconButton::Behaviour::toggle),
	  fit(ui::IconId::fitWidth, "Show the whole phrase"), whole(ui::IconId::caretUp, "Take the room of the view, or give it back. The edge above can be pulled too.", IconButton::Behaviour::toggle, ui::IconId::caretDown)
{
	setName("Phrase editor");
	const auto grey = juce::Colour(ui::palette().mediumGrey);
	name.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
	name.setBorderSize({});
	readout.setFont(juce::FontOptions(ui::Typography{}.regular));
	readout.setJustificationType(juce::Justification::centredRight);
	readout.setColour(juce::Label::textColourId, grey);
	readout.setMinimumHorizontalScale(0.7f);
	lengthLabel.setText("Bars", juce::dontSendNotification);
	lengthLabel.setFont(juce::FontOptions(ui::Typography{}.regular));
	lengthLabel.setColour(juce::Label::textColourId, grey);
	length.setTooltip("Length of the phrase in bars, as long as wanted. Pulled up or down, or typed after a double-click.");
	length.onPull = [this](int bars, bool done) { pullLength(bars, done); };
	length.onType = [this](const juce::String &text)
	{
		if (const double bars = text.replaceCharacter(',', '.').getDoubleValue(); bars > 0.0)
			setLength(bars * sheet.grid().barQuarters());
		refresh();
	};

	kind.setTooltip("What plays the track: its steps, notes on a piano, free or scale-locked strokes, or its own strings. Nothing written is lost.");
	kind.onClick = [this] { asking ? close() : chooseRoll(!rolls.isVisible()); };
	rolls.onPick = [this](instrument::RollKind picked) { takeRoll(picked); };
	roll.control = [this](int target) { return trackKnobs.control(target); };
	rack.onHeight = [this] { placeBoards(); };
	tools.onAppear = [this] { resized(); };
	snap.setName("Phrase snap");
	snap.setTooltip("Magnetic grid. Ctrl held ignores it for one gesture.");
	for (int i = 0; i < static_cast<int>(std::size(SNAPS)); ++i)
		snap.addItem(SNAPS[i].name, i + 1);
	snap.onChange = [this]
	{
		if (!sheet.drawn().paint)
			return refresh();
		const auto index = std::max(0, snap.getSelectedId() - 1);
		sheet.edit(Touched::Curves, [index](Phrase &p) { p.paintStep = SNAPS[index > 0 ? index : DEFAULT_SNAP].quarters; });
	};
	snap.setSelectedId(DEFAULT_SNAP + 1, juce::dontSendNotification);

	close_.setTooltip("Back to the four tracks. Everything is kept.");
	close_.onClick = [this] { close(); };
	lock.setName("Lock notes");
	lock.onClick = [this] { sheet.lock(instrument::NOTE_LANE, lock.getToggleState()); };
	chords.setName("Chords");
	chords.onClick = [this] { sheet.edit(Touched::Curves, [this](Phrase &p) { p.chords = chords.getToggleState(); }); };
	loop.onClick = [this] { sheet.edit(Touched::Curves, [this](Phrase &p) { p.loop = loop.getToggleState(); }); };
	ghosts.setToggleState(true, juce::dontSendNotification);
	ghosts.onClick = [this]
	{
		sheet.ghosts = ghosts.getToggleState();
		roll.repaint();
	};
	fit.setName("Whole phrase");
	fit.onClick = [this]
	{
		sheet.fit();
		roll.fitPitch();
	};
	whole.setName("Whole height");
	whole.onClick = [this]
	{
		ui.view.phraseWhole.store(!ui.view.phraseWhole.load());
		if (onResize)
			onResize();
	};
	scroll.setAutoHide(false);
	scroll.setColour(juce::ScrollBar::thumbColourId, juce::Colour(ui::palette().darkGrey));
	scroll.addListener(this);

	const auto tell = [this](const juce::String &text) { readout.setText(text, juce::dontSendNotification); };
	sheet.onChange = [this] { refresh(); };
	sheet.confirm = Deletion::asking(ui, *this);
	roll.onReadout = rack.onReadout = air.onReadout = syllables.onReadout = tell;
	airHead.onFold = [this] { foldAir(!airFolded()); };
	airHead.onLock = [this](bool on) { sheet.lock(instrument::AIR_LANE, on); };
	airHead.onFind = [this] { findBreaths(); };
	roll.onMouth = [this] { placeBoards(); };
	voice.mouth().onChange = [this](const instrument::SungWord &word, bool done) { roll.reword(word, done); };
	syllables.onChoose = [this](const instrument::SungSound &sound)
	{
		roll.chooseNote(sound.note);
		sing();
		ui.view.wordsShown.store(false); // its sounds are on the other page
		voice.mouth().choosePlace({sound.part, sound.place});
	};
	voice.words().onNote = [this](std::size_t note) { roll.chooseNote(note); };
	syllables.onStretch = [this](const instrument::SungSound &sound, bool drawn) { stretch(sound, drawn); };
	syllableName.setText("Sounds", juce::dontSendNotification);
	syllableName.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	syllableName.setColour(juce::Label::textColourId, juce::Colour(ui::palette().warmWhite));
	syllableName.setJustificationType(juce::Justification::topLeft);
	roll.onBreath = [this] { rack.add(instrument::BREATH_LANE); };
	roll.onPitchChange = [this] { remember(); keys.repaint(); roll.repaint(); };
	for (auto *child : std::initializer_list<juce::Component *>{&name, &instrument, &patterns, &kind, &lock, &chords, &snap, &quantize, &loop, &lengthLabel, &length, &ghosts, &fit, &tools, &readout, &whole, &close_, &keys, &roll, &rack, &scroll})
		addAndMakeVisible(child);
	addChildComponent(strings);
	addChildComponent(air);
	addChildComponent(airHead);
	addChildComponent(syllables);
	addChildComponent(syllableName);
	addChildComponent(voice);
	addChildComponent(rolls);
	setVisible(false);
	ui.frames.add(this);
}

PhraseEditor::~PhraseEditor()
{
	ui.frames.remove(this);
}

void PhraseEditor::open(int newTrack, int curve)
{
	remember();
	track = newTrack;
	trackKnobs.setTrack(track);
	name.setText(juce::String(instrument::MODULE_NAMES[track]), juce::dontSendNotification);
	name.setColour(juce::Label::textColourId, ui::moduleInk(track));
	instrument.setModule(track);
	patterns.setModule(track);
	tools.setTrack(track);
	setVisible(true);
	playing = RollChoice::of(ui, track);
	asking = playing == RollKind::Steps && curve == instrument::NOTE_LANE;
	chooseRoll(asking);
	begin(curve);
}

void PhraseEditor::begin(int curve)
{
	pattern = {};
	offered = false;
	playing = RollChoice::of(ui, track);
	const bool first = !asking && playing != RollKind::Strings && load(data.shown(track));
	showKind();
	if (onResize)
		onResize();
	if (first)
		roll.fitPitch(); // its height is known now
	if (curve != instrument::NOTE_LANE)
		showCurve(curve);
	if (!asking)
		roll.grabKeyboardFocus();
}

void PhraseEditor::chooseRoll(bool choosing)
{
	const auto &info = instrument::rollInfo(RollChoice::of(ui, track));
	kind.setChoice(info.name, info.icon);
	if (choosing)
		rolls.open(ui, track);
	else
		rolls.setVisible(false);
}

void PhraseEditor::takeRoll(RollKind wanted)
{
	const bool already = RollChoice::of(ui, track) == wanted;
	RollChoice::take(ui, track, wanted);
	chooseRoll(false);
	if (wanted == RollKind::Steps && !already) // they are in the lane
		return close();
	if (std::exchange(asking, false))
		return begin();
	sheet.refresh();
	showKind();
}

void PhraseEditor::showKind()
{
	const auto now = RollChoice::of(ui, track);
	if (asking && now != RollKind::Steps) // another pattern was chosen meanwhile, which has its own
	{
		asking = false;
		chooseRoll(false);
	}
	const bool alone = now == RollKind::Strings, bare = alone || asking, changed = std::exchange(playing, now) != now;
	if (changed && !bare && data.shown(track) != pattern)
		load(data.shown(track));
	kind.setChoice(instrument::rollInfo(now).name, instrument::rollInfo(now).icon);
	if (alone != strings.isVisible() || bare == roll.isVisible())
	{
		for (auto *part : std::initializer_list<juce::Component *>{&lock, &snap, &loop, &lengthLabel, &length, &ghosts, &fit, &keys, &roll, &rack, &scroll})
			part->setVisible(!bare);
		if (bare)
		{
			tools.setVisible(false);
			airy = false;
			air.setVisible(false);
			airHead.setVisible(false);
			words = false;
			for (auto *part : std::initializer_list<juce::Component *>{&syllables, &syllableName, &voice})
				part->setVisible(false);
		}
		readout.setText({}, juce::dontSendNotification);
		strings.setVisible(alone);
		resized();
	}
	const bool written = !bare && now != RollKind::Drone && now != RollKind::Paint, rings = written && now != RollKind::Voice; // a drone is one line, a voice too
	if (written != quantize.isVisible() || rings != chords.isVisible())
	{
		chords.setVisible(rings);
		quantize.setVisible(written);
		resized();
	}
	if (alone && (changed || strings.getModule() != track))
	{
		strings.show(track);
		readout.setText("A stroke is pulled along its string, up or down for its force. The gold line sets the pace.", juce::dontSendNotification);
	}
	if (now == RollKind::Drone && !offered && trackKnobs.control(instrument::LfoForce).heard)
	{
		rack.add(instrument::LfoForce); // what a drone lives by; taken off, it stays off
		offered = true;
	}
	if ((now == RollKind::Flute || now == RollKind::Voice) && !offered)
	{
		if (now == RollKind::Flute)
			rack.add(instrument::LIPS_LANE);
		rack.add(instrument::BREATH_LANE);
		offered = true;
	}
}

void PhraseEditor::remember()
{
	if (!pattern.valid() || !isVisible() || asking || playing == RollKind::Strings || pattern != sheet.getPattern())
		return;
	const std::lock_guard<std::mutex> lock(ui.view.rollMutex);
	if (restored == ui.view.restored.load())
		ui.view.rollViews[pattern] = sheet.view();
}

bool PhraseEditor::load(instrument::PatternId id)
{
	pattern = id;
	const auto grid = data.trackGrid(pattern);
	if (data.phrases.get(pattern) == nullptr)
	{
		// The track goes on with its steps until a note is touched. Looking at them writes nothing.
		auto phrase = PhraseEdit::fromSteps(std::as_const(data).steps(pattern), grid);
		phrase.enabled = false;
		phrase.automates = true;
		data.phrases.lend(pattern, std::move(phrase));
	}
	instrument::PhraseView view;
	view.end = data.phrases.get(pattern)->length;
	{
		const std::lock_guard<std::mutex> lock(ui.view.rollMutex);
		restored = ui.view.restored.load();
		if (const auto found = ui.view.rollViews.find(pattern); found != ui.view.rollViews.end())
			view = found->second;
	}
	rack.open();
	roll.reopen();
	sheet.open(pattern, view, ui::moduleColour(track));
	return view.rowHeight <= 0.0f;
}

void PhraseEditor::close()
{
	remember();
	asking = false;
	setVisible(false);
	if (onClose)
		onClose();
}

void PhraseEditor::followSteps()
{
	const auto &phrase = sheet.drawn();
	if (phrase.enabled)
		return;
	const auto &steps = data.steps(pattern);
	const auto grid = sheet.grid();
	const bool shorter = !phrase.hasCurves() && phrase.length < grid.sceneQuarters(); // bars were added
	if (!shorter && PhraseEdit::tells(steps, phrase, grid))
		return;
	auto now = sheet.phrase();
	if (shorter)
		PhraseEdit::resize(now, grid.sceneQuarters());
	PhraseEdit::takeSteps(now, PhraseEdit::notesOf(steps, grid, now.length));
	phrase.lent ? data.phrases.lend(pattern, std::move(now)) : data.phrases.set(pattern, std::move(now));
}

void PhraseEditor::frame(double elapsed)
{
	if (!isShowing())
		return;
	showKind();
	if (playing == RollKind::Strings || asking)
		return;
	if (ui.view.oneTrack.load() && data.shown(track) == pattern && (RollChoice::isDue(ui, track) || TrackOff::isDue(ui, track)))
		return close(); // the choice of this roll was undone: its lane shows the cards again
	if (const auto shown = data.shown(track); restored != ui.view.restored.load() || shown != pattern || data.phrases.get(shown) == nullptr)
	{
		remember();
		load(shown);
	}
	followSteps();
	sheet.setVoice(trackKnobs.voice());
	sheet.refresh();
	breathe();
	const auto &blown = ui.processor.bodies().modules[track];
	roll.setFlute(playing == RollKind::Flute, instrument::Flutes::fingers(blown), blown.blow.vibratoRate);
	sing();
	if (words)
		voice.advance(elapsed, sheet.playhead() >= 0.0, sungNow());
	tools.refresh();
	sheet.recording = ui.processor.take().isOn();
	if (ui.view.pagesFollow.load())
		sheet.followPlayhead();
	keys.advance(elapsed);
	roll.movePlayhead();
	if (airy)
		air.movePlayhead();
	if (words)
		syllables.movePlayhead();
	rack.advance();
}

void PhraseEditor::act(instrument::ClipAct wanted)
{
	if (playing == RollKind::Strings || asking)
		return;
	if (sheet.hand == instrument::AIR_LANE && airy && !airFolded())
		return air.act(wanted);
	if (sheet.hand == instrument::NOTE_LANE || !rack.act(sheet.hand, wanted))
		roll.act(wanted);
}

void PhraseEditor::showCurve(int target)
{
	if (!asking)
		rack.bring(target);
}

bool PhraseEditor::airFolded() const
{
	using Board = instrument::ViewState::AirBoard;
	const auto chosen = static_cast<Board>(ui.view.airBoards[static_cast<std::size_t>(track)].load());
	return chosen == Board::Usual ? (playing != RollKind::Flute && playing != RollKind::Voice) || getHeight() < AIR_ROOM : chosen == Board::Folded;
}

void PhraseEditor::foldAir(bool on)
{
	using Board = instrument::ViewState::AirBoard;
	ui.view.airBoards[static_cast<std::size_t>(track)].store(static_cast<int>(on ? Board::Folded : Board::Open));
	placeBoards();
	breathe();
}

void PhraseEditor::findBreaths()
{
	const int written = air.findBreaths();
	readout.setText(written == 0 ? juce::String("The air lasts to the end: there is no breath to write") : juce::String(written) + (written == 1 ? " breath written" : " breaths written"), juce::dontSendNotification);
}

void PhraseEditor::breathe()
{
	const bool blows = ui.modules.of(track).blows(), there = blows || !sheet.drawn().breaths.empty(), folded = airFolded();
	if (std::exchange(airy, there) != there || airHead.isFolded() != folded)
	{
		air.setVisible(there);
		airHead.setVisible(there);
		air.setFlat(folded);
		placeBoards();
	}
	if (!there)
		return;
	const auto &bodies = ui.processor.bodies();
	air.foresee(bodies.modules[track], std::exchange(solved, bodies.rank) != bodies.rank, blows);
	airHead.show(track, folded, sheet.isLocked(instrument::AIR_LANE), air.isForeseen());
}

bool PhraseEditor::showsMouth() const { return words && ui.view.mouthShown.load() && getWidth() >= MOUTH_FROM && getHeight() - TOOLBAR >= VoicePanel::LEAST_HEIGHT; }

const instrument::SungWord *PhraseEditor::sungNow() const
{
	const double now = sheet.playhead();
	const auto *note = now < 0.0 ? nullptr : sheet.drawn().noteAt(now);
	return note != nullptr ? &note->word : nullptr;
}

void PhraseEditor::sing()
{
	const auto &module = ui.modules.of(track);
	const bool there = playing == RollKind::Voice && !asking;
	roll.setVoice(there, module.saysWords(), sheet.getVoice().secondsPerQuarter);
	if (std::exchange(words, there) != there)
		placeBoards();
	if (!there)
		return;
	voice.setModule(track);
	syllables.follow();
	roll.setSounds(syllables.sounds());
	const auto at = roll.chosenNote();
	voice.mouth().choose(at ? &sheet.drawn().notes[*at].word : nullptr, sheet.isLocked(instrument::NOTE_LANE));
	syllables.light(at ? std::make_optional(instrument::SungSound{*at, voice.mouth().place().part, voice.mouth().place().index}) : std::nullopt);
}

void PhraseEditor::stretch(const instrument::SungSound &sound, bool drawn)
{
	if (sound.note >= sheet.drawn().notes.size())
		return;
	auto word = sheet.drawn().notes[sound.note].word;
	SoundChips::group(word.sounds, sound.part)[static_cast<std::size_t>(sound.place)].drawn = drawn;
	word.chosen = true;
	roll.chooseNote(sound.note);
	roll.reword(word, true);
}

void PhraseEditor::placeBoards()
{
	auto area = getLocalBounds().withTrimmedTop(TOOLBAR).withTrimmedBottom(SCROLL);
	const bool mouth = showsMouth(), sounds = words && area.getHeight() >= SYLLABLES_FROM;
	voice.setVisible(mouth);
	if (mouth)
	{
		voice.setBounds(area.removeFromRight(VoicePanel::WIDTH).withTrimmedLeft(GAP).withTrimmedRight(4));
		scroll.setBounds(getLocalBounds().removeFromBottom(SCROLL).withTrimmedLeft(LEFT).withTrimmedRight(VoicePanel::WIDTH));
	}
	else
		scroll.setBounds(getLocalBounds().removeFromBottom(SCROLL).withTrimmedLeft(LEFT));
	syllables.setVisible(sounds);
	syllableName.setVisible(sounds);
	if (airy)
	{
		const int height = airFolded() ? AIR_LINE : juce::jlimit(AIR_LEAST, AIR_MOST, area.getHeight() / 6);
		auto over = area.removeFromTop(height);
		area.removeFromTop(2);
		airHead.setBounds(over.removeFromLeft(LEFT));
		air.setBounds(over);
	}
	rack.setBounds(area.removeFromBottom(rack.heightIn(area.getHeight())));
	area.removeFromBottom(GAP);
	if (sounds)
	{
		auto line = area.removeFromBottom(SYLLABLES);
		area.removeFromBottom(GAP);
		syllableName.setBounds(line.removeFromLeft(LEFT));
		syllables.setBounds(line);
	}
	keys.setBounds(area.removeFromLeft(LEFT).removeFromRight(KEYS));
	roll.setBounds(area);
}

void PhraseEditor::refresh()
{
	const auto &phrase = sheet.drawn();
	const double bar = sheet.grid().barQuarters();
	snap.setItemEnabled(1, !phrase.paint);
	if (phrase.paint)
		for (int i = 1; i < static_cast<int>(std::size(SNAPS)); ++i)
			if (SNAPS[i].quarters == phrase.paintStep)
				snap.setSelectedId(i + 1, juce::dontSendNotification);
	const auto &chosen = SNAPS[std::max(0, snap.getSelectedId() - 1)];
	sheet.snap = phrase.paint ? phrase.paintGrid(bar) : chosen.quarters < 0.0 ? bar : chosen.quarters;
	loop.setToggleState(phrase.loop, juce::dontSendNotification);
	lock.setToggleState(sheet.isLocked(instrument::NOTE_LANE), juce::dontSendNotification);
	chords.setToggleState(phrase.chords, juce::dontSendNotification);
	quantize.refresh();
	length.show(juce::String(phrase.length / bar, 3).trimCharactersAtEnd("0").trimCharactersAtEnd("."));
	const auto &view = sheet.view();
	scroll.setRangeLimits(0.0, std::max(view.end, phrase.length * 1.05), juce::dontSendNotification);
	scroll.setCurrentRange(view.start, view.end - view.start, juce::dontSendNotification);
	roll.follow();
	air.follow();
	if (words)
		syllables.follow();
	rack.follow();
	remember();
	keys.repaint();
}

Phrase PhraseEditor::resized(Phrase phrase, double quarters) const
{
	PhraseEdit::resize(phrase, juce::jlimit(instrument::PHRASE_MIN_QUARTERS, instrument::PHRASE_MAX_QUARTERS, quarters));
	if (!phrase.enabled)
		PhraseEdit::takeSteps(phrase, PhraseEdit::notesOf(data.steps(pattern), sheet.grid(), phrase.length));
	return phrase;
}

void PhraseEditor::setLength(double quarters)
{
	sheet.edit(Touched::Curves, [&](Phrase &p) { p = resized(std::move(p), quarters); });
	sheet.fit();
}

void PhraseEditor::pullLength(int bars, bool done)
{
	const double bar = sheet.grid().barQuarters();
	if (!pulled)
	{
		pulled = sheet.phrase();
		sheet.begin();
	}
	const double wanted = juce::jmax(pulled->length + bars * bar, juce::jmin(pulled->length, bar));
	sheet.publish(resized(*pulled, wanted), Touched::Curves);
	sheet.fit();
	if (!done)
		return;
	pulled.reset();
	sheet.end();
}

void PhraseEditor::scrollBarMoved(juce::ScrollBar *, double start) { sheet.setView(start, start + sheet.view().end - sheet.view().start); }

void PhraseEditor::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().charcoal));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 10.0f);
}

void PhraseEditor::resized()
{
	auto bar = getLocalBounds().removeFromTop(TOOLBAR).reduced(6, 3);
	const auto left = [&](juce::Component &c, int width, int gap = GAP)
	{
		c.setBounds(bar.removeFromLeft(width));
		bar.removeFromLeft(gap);
	};
	const auto right = [&](juce::Component &c, int width)
	{
		c.setBounds(bar.removeFromRight(width));
		bar.removeFromRight(GAP);
	};
	auto names = bar.removeFromLeft(LEFT - 38).expanded(0, 2).withTrimmedLeft(6);
	name.setBounds(names.removeFromTop(names.getHeight() / 2));
	instrument.setBounds(names);
	bar.removeFromLeft(GAP);
	patterns.setVisible(playing != RollKind::Strings && getWidth() >= ROOMY);
	if (patterns.isVisible())
		left(patterns, PATTERNS, 3 * GAP);
	left(kind, 142, 3 * GAP);
	left(lock, BUTTON);
	if (chords.isVisible())
		left(chords, BUTTON);
	left(snap, 86, quantize.isVisible() ? GAP : 3 * GAP);
	if (quantize.isVisible())
		left(quantize, 132, 3 * GAP);
	left(loop, BUTTON);
	left(lengthLabel, 40, 0);
	left(length, 48, 3 * GAP);
	left(ghosts, BUTTON);
	left(fit, BUTTON);
	right(close_, 64);
	right(whole, BUTTON);
	whole.setToggleState(ui.view.phraseWhole.load(), juce::dontSendNotification);
	if (tools.isVisible())
		left(tools, tools.width(), 0);
	readout.setBounds(bar);
	rolls.setBounds(getLocalBounds().withTrimmedTop(TOOLBAR));
	strings.setBounds(rolls.getBounds());
	placeBoards();
}
