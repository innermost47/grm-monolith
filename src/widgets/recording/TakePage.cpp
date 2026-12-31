// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakePage.h"
#include "PluginProcessor.h"
#include "widgets/recording/TakeClock.h"
#include "widgets/recording/TakeDeletion.h"

namespace
{
	constexpr int GAP = 10, PAD = 14, HEAD = 32, OVERVIEW = 46, SPACE = 8, FOOT = 38, NAME = 290; // px
	constexpr int LOW = 330;																				   // px: under that, the overview leaves its place to the take
	constexpr double STEP = 0.01;																			   // of what is in sight
}

using instrument::TakeAct;

TakePage::TakePage(UiContext &context, instrument::TakeSession &session) : ui(context), take(session), letters(context.letters, "The take", [this] { return isShowing(); }), overview(session), canvas(session), tools(session), finish(session)
{
	setName("Take editor");
	setTitle("Take editor");
	setWantsKeyboardFocus(true);
	const auto &p = ui::palette();
	name.setName("Name of the take");
	name.setTooltip("Rename this take (F2)");
	name.setEditable(true, true, true); // a click opens it, a click elsewhere drops what was written
	name.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	name.setMinimumHorizontalScale(0.8f);
	name.onEditorShow = [this] { name.getCurrentTextEditor()->selectAll(); };
	name.onEditorHide = [this] { grabKeyboardFocus(); };
	name.onTextChange = [this] { rename(name.getText()); };
	length.setName("Length of the take");
	length.setColour(juce::Label::textColourId, juce::Colour(p.mediumGrey).brighter(0.3f));
	length.setInterceptsMouseClicks(false, false);
	folder.onClick = [this] { take.file().revealToUser(); };
	bin.onClick = [this] { remove(); };
	cross.onClick = [this] { onClose(); };
	tools.onAct = finish.onAct = [this] { grabKeyboardFocus(); };
	for (auto *one : std::initializer_list<juce::Component *>{&name, &length, &folder, &bin, &cross, &overview, &canvas, &tools, &finish})
		addAndMakeVisible(one);
	refresh();
	ui.frames.add(this);
}

TakePage::~TakePage() { ui.frames.remove(this); }

void TakePage::frame(double)
{
	take.tick(canvas.isHeld());
	if (!take.isOpen())
		return; // the desk is about to take this page away
	if (!ready && isShowing())
	{
		ready = true;
		if (dynamic_cast<juce::TextEditor *>(getCurrentlyFocusedComponent()) == nullptr) // a name is being written, in the list
			grabKeyboardFocus();
	}
	if (shown != take.version())
		refresh();
	finish.follow();
	canvas.follow();
	overview.follow();
}

void TakePage::refresh()
{
	shown = take.version();
	if (!name.isBeingEdited())
		name.setText(take.file().getFileNameWithoutExtension(), juce::dontSendNotification);
	length.setText(ui::takeClock(take.seconds(take.heard()), true), juce::dontSendNotification);
	for (auto *one : std::initializer_list<juce::Component *>{&name, &bin, &folder})
		one->setEnabled(take.isThere());
	tools.refresh();
	finish.refresh();
	canvas.refresh();
	overview.repaint();
}

void TakePage::rename(const juce::String &wanted)
{
	juce::File renamed;
	const auto problem = take.rename(take.file(), wanted, renamed);
	if (problem.isNotEmpty())
		take.say(problem);
}

void TakePage::remove()
{
	const juce::Component::SafePointer<TakePage> safe(this);
	TakeDeletion::ask(ui, *this, take.file(), [safe](const juce::String &problem)
	{
		if (safe != nullptr && problem.isNotEmpty())
			safe->take.say(problem);
	});
}

std::optional<TakeAct> TakePage::actOf(const juce::KeyPress &key)
{
	using juce::KeyPress;
	const auto command = juce::ModifierKeys::commandModifier, shift = juce::ModifierKeys::shiftModifier;
	const std::pair<KeyPress, TakeAct> known[] = {
		{KeyPress('Z', command, 0), TakeAct::Undo}, {KeyPress('Y', command, 0), TakeAct::Redo}, {KeyPress('Z', command | shift, 0), TakeAct::Redo},
		{KeyPress('X', command, 0), TakeAct::Cut}, {KeyPress('C', command, 0), TakeAct::Copy}, {KeyPress('V', command, 0), TakeAct::Paste},
		{KeyPress('A', command, 0), TakeAct::All}, {KeyPress('0', command, 0), TakeAct::Fit}, {KeyPress(KeyPress::numberPad0, command, 0), TakeAct::Fit},
		{KeyPress(KeyPress::deleteKey), TakeAct::CutOut}, {KeyPress(KeyPress::backspaceKey), TakeAct::CutOut}, {KeyPress(KeyPress::spaceKey), TakeAct::Play},
		{KeyPress(KeyPress::homeKey), TakeAct::Start}, {KeyPress(KeyPress::endKey), TakeAct::End}, {KeyPress('L'), TakeAct::Loop}};
	for (const auto &[press, act] : known)
		if (key == press)
			return act;
	// Where they are on the keyboard changes with the country: what is written counts, with Ctrl or without.
	const auto written = key.getTextCharacter();
	if (written == '+' || key.isKeyCode('+') || key.isKeyCode('=') || key.isKeyCode(KeyPress::numberPadAdd))
		return TakeAct::Closer;
	if (written == '-' || key.isKeyCode('-') || key.isKeyCode(KeyPress::numberPadSubtract))
		return TakeAct::Farther;
	return {};
}

bool TakePage::keyPressed(const juce::KeyPress &key)
{
	if (key == juce::KeyPress::escapeKey)
	{
		if (auto &learn = ui.processor.getMidiLearnManager(); learn.buttons().learned() >= 0 || learn.getLearningParamIndex() >= 0)
			return false; // it is for the window: nothing is learned any more
		if (canvas.isHeld())
			canvas.cancel();
		else if (!take.act(TakeAct::None))
			onClose();
		return true;
	}
	if (key == juce::KeyPress::F2Key)
	{
		if (take.isThere())
			name.showEditor();
		return true;
	}
	if (key.isKeyCode(juce::KeyPress::leftKey) || key.isKeyCode(juce::KeyPress::rightKey))
	{
		step(key.isKeyCode(juce::KeyPress::leftKey) ? -1 : 1, key.getModifiers().isShiftDown());
		return true;
	}
	const auto act = actOf(key);
	if (!act)
		return false;
	if (!canvas.isHeld())
		take.act(*act); // even when it cannot: Ctrl+Z never undoes the project from here
	return true;
}

void TakePage::step(int way, bool choosing)
{
	const auto &sight = take.sight();
	const auto by = way * juce::jmax<std::int64_t>(1, static_cast<std::int64_t>(STEP * static_cast<double>(sight.span())));
	if (!choosing)
		return take.stand(take.playhead() + by);
	const auto from = sight.chosen ? sight.chosen->first : take.playhead(), to = (sight.chosen ? sight.chosen->second : take.playhead()) + by;
	take.choose({from, juce::jmax(from, to)});
	take.chosen();
}

juce::Rectangle<int> TakePage::waveCard() const { return getLocalBounds().withTrimmedRight(finish.getWidth() + GAP); }

void TakePage::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, waveCard().toFloat());
	g.setColour(juce::Colour(ui::palette().charcoalDark));
	g.fillRoundedRectangle(name.getBounds().toFloat(), 8.0f);
	g.setColour(juce::Colour(ui::palette().gold));
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawText("Take", waveCard().reduced(PAD, 10).removeFromTop(HEAD), juce::Justification::centredLeft);
}

void TakePage::resized()
{
	finish.setBounds(getLocalBounds().removeFromRight(TakeFinish::widthFor(getHeight())));
	auto area = waveCard().reduced(PAD, 10);
	auto head = area.removeFromTop(HEAD);
	head.removeFromLeft(50);
	name.setBounds(head.removeFromLeft(NAME).withSizeKeepingCentre(NAME, 28));
	head.removeFromLeft(GAP);
	length.setBounds(head.removeFromLeft(80));
	cross.setBounds(head.removeFromRight(30).withSizeKeepingCentre(30, 30));
	head.removeFromRight(SPACE);
	bin.setBounds(head.removeFromRight(30).withSizeKeepingCentre(30, 30));
	head.removeFromRight(SPACE);
	folder.setBounds(head.removeFromRight(116).withSizeKeepingCentre(116, 28));
	area.removeFromTop(SPACE);
	tools.setBounds(area.removeFromBottom(FOOT));
	area.removeFromBottom(SPACE);
	const bool all = getHeight() >= LOW;
	overview.setVisible(all);
	if (all)
	{
		overview.setBounds(area.removeFromTop(OVERVIEW));
		area.removeFromTop(SPACE);
	}
	canvas.setBounds(area);
}
