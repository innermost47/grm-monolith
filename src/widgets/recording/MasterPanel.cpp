// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/MasterPanel.h"
#include "PluginProcessor.h"
#include "style/MenuPlace.h"
#include "widgets/recording/TakeClock.h"
#include "widgets/recording/TakeDeletion.h"

namespace
{
	constexpr int PAD = 12, HEAD = 34, GAP = 12, SIDE = 150, ROUND = 64, PILL = 30, PLACE = 170, WAVE = 140, SAID = 34; // px
	juce::Font titleFont() { return juce::FontOptions(17.0f, juce::Font::bold); }
}

MasterPanel::MasterPanel(UiContext &context) : ui(context), alone(context.processor.standalone())
{
	setName("Master panel");
	record.onClick = [this] { turn(); };
	film.onClick = [this] { turnFilm(); };
	filmed.onClick = [this] { alone->film.last().revealToUser(); };
	format.onClick = [this] { chooseFormat(); };
	folder.onClick = [this] { chooseFolder(); };
	order.onClick = [this] { chooseOrder(); };
	order.moreTip = [this] { return alone != nullptr ? ": " + juce::String(instrument::TAKE_ORDERS[static_cast<int>(alone->recorder.order())]) : juce::String(); };
	takes.onPlay = [this](const juce::File &take)
	{
		say({}); // what was said was about another gesture
		alone->editing.listen(take);
	};
	takes.onOpen = [this](const juce::File &take) { open(take); };
	takes.onDelete = [this](const juce::File &take) { remove(take); };
	takes.onMenu = [this](const juce::File &take) { takeMenu(take); };
	takes.onName = [this](const juce::File &take, const juce::String &name) { rename(take, name); };
	told.setJustificationType(juce::Justification::centredLeft);
	told.setMinimumHorizontalScale(0.95f); // on two lines rather than squeezed
	told.setInterceptsMouseClicks(false, false);
	for (auto *one : std::initializer_list<juce::Component *>{&record, &film, &format, &folder, &told})
		addAndMakeVisible(one);
	addChildComponent(order);
	addChildComponent(takes);
	addChildComponent(wave);
	addChildComponent(filmed);
	record.setEnabled(alone != nullptr);
	film.setVisible(alone != nullptr);
	format.setVisible(alone != nullptr); // a host has its own
	folder.setVisible(alone != nullptr);
	ui.frames.add(this);
	refresh();
}

MasterPanel::~MasterPanel() { ui.frames.remove(this); }

juce::String MasterPanel::project() const { return alone->project.name(); }

void MasterPanel::visibilityChanged()
{
	if (alone == nullptr)
		return;
	if (isVisible())
		look();
	else
		library.rest();
}

void MasterPanel::look() { library.look(alone->recorder.folder(), alone->recorder.file()); }

void MasterPanel::frame(double)
{
	if (!isShowing() || alone == nullptr)
		return;
	auto &recorder = alone->recorder;
	if (running != recorder.isRecording() || ended != recorder.finished())
	{
		running = recorder.isRecording();
		if (std::exchange(ended, recorder.finished()) >= 0)
			trouble = recorder.problem();
		look();
		refresh();
	}
	if (seen != library.version() || shown != project())
		refresh();
	if (const auto &now = alone->editing.file(); std::exchange(opened, now) != now && now != juce::File())
		takes.choose(now); // the list and the editor show the same one, whatever its name becomes
	if (std::exchange(listed, alone->editing.files()) != alone->editing.files())
		look();
	const auto heard = alone->takes.playing();
	takes.playing(heard);
	if (std::exchange(listening, heard != juce::File()) != listening)
		refresh();
	if (follow())
		refresh();
	auto &exporter = alone->exporter;
	if (const int now = exporter.isBusy() ? juce::roundToInt(100.0 * exporter.progress()) : -1; std::exchange(exported, now) != now)
	{
		if (now < 0) // it ended: when the editor shows it, that is enough
		{
			const bool seenThere = exporter.take() == alone->editing.file();
			trouble = seenThere ? juce::String() : exporter.problem();
			news = !seenThere && exporter.isMade() ? "Exported: " + exporter.target().getFullPathName() : juce::String();
		}
		refresh();
	}
	if (running)
		wave.show(recorder.peaks());
	if (const auto now = ui::takeClock(running ? recorder.seconds() : alone->film.seconds(), true); std::exchange(time, now) != now)
		repaint(clock);
	if (const auto now = freeTime(); std::exchange(space, now) != now)
		repaint(free);
}

juce::String MasterPanel::freeTime() const
{
	const auto bytes = library.bytesFree();
	if (bytes < 0)
		return {};
	const double minutes = alone->recorder.secondsFree(bytes) / 60.0;
	return minutes >= 120.0 ? juce::String(static_cast<juce::int64>(minutes / 60.0)) + " h free" : juce::String(static_cast<int>(minutes)) + " min free";
}

void MasterPanel::refresh()
{
	const auto &p = ui::palette();
	juce::String words;
	if (alone == nullptr)
		words = "The host records here: its own track takes what is heard.";
	else
	{
		auto &recorder = alone->recorder;
		seen = library.version();
		shown = project();
		record.show(running);
		film.show(alone->film.state());
		const bool atWork = running || alone->film.state() != instrument::FilmRecorder::State::Idle;
		format.setChoice(instrument::lookOf(recorder.format()).name);
		format.setEnabled(!running);
		folder.setEnabled(!atWork);
		folder.setChoice(recorder.folder().getFileName());
		folder.setTooltip(recorder.folder().getFullPathName());
		auto found = library.takes();
		instrument::TakeLibrary::sort(found, recorder.order());
		takes.show(std::move(found), shown);
		takes.setVisible(!running && takes.count() > 0);
		order.setVisible(takes.isVisible());
		wave.setVisible(running);
		words = running ? recorder.file().getFileName() + "\nSaved as it is played" + (filmWords().isEmpty() ? juce::String() : ". " + filmWords().upToFirstOccurrenceOf("\n", false, false))
				: filmWords().isNotEmpty() ? filmWords()
				: trouble.isNotEmpty() ? trouble
				: !library.isThere() && !recorder.usualFolder() ? "The folder of the recordings is not there: " + recorder.folder().getFullPathName()
				: exported >= 0 && alone->exporter.take() != alone->editing.file() ? "Exporting " + alone->exporter.target().getFileName() + ", " + juce::String(exported) + " %"
				: listening && !alone->editing.is(instrument::TakeAct::Alone) ? juce::String("The take is heard over what is played: the two add up.")
				: news.isNotEmpty() ? news
				: takes.count() == 0 ? juce::String(film.isEnabled() ? "What is heard is recorded here, in stereo. The camera films this window with it." : "What is heard is recorded here, in stereo.")
									 : juce::String();
	}
	const bool bad = !running && words.isNotEmpty() && alone != nullptr && (trouble.isNotEmpty() || (!library.isThere() && !alone->recorder.usualFolder()));
	told.setColour(juce::Label::textColourId, juce::Colour(bad ? p.terracottaLight : p.mediumGrey).brighter(bad ? 0.0f : 0.3f));
	told.setText(words, juce::dontSendNotification);
	filmed.setVisible(words.isNotEmpty() && words == news && alone->film.last().existsAsFile());
	resized();
	repaint();
}

void MasterPanel::say(const juce::String &text)
{
	trouble = text;
	news = {};
	refresh();
}

void MasterPanel::turn()
{
	auto &recorder = alone->recorder;
	trouble = {};
	if (recorder.isRecording())
		recorder.stop();
	else if (!recorder.start(project()))
		trouble = recorder.problem();
	refresh();
}

void MasterPanel::turnFilm()
{
	auto &films = alone->film;
	trouble = {};
	news = {};
	if (films.state() == instrument::FilmRecorder::State::Filming)
		films.stop();
	else if (auto *peer = getPeer(); peer != nullptr && !films.start(project(), peer->getNativeHandle()))
		trouble = films.problem();
	refresh();
}

bool MasterPanel::follow()
{
	const auto &films = alone->film;
	if (std::exchange(filming, films.changes()) == films.changes())
		return false;
	if (films.state() == instrument::FilmRecorder::State::Idle)
	{
		trouble = films.problem();
		news = films.last() != juce::File() ? "Filmed: " + films.last().getFileName() : juce::String();
	}
	return true;
}

juce::String MasterPanel::filmWords() const
{
	const auto &films = alone->film;
	switch (films.state())
	{
	case instrument::FilmRecorder::State::Filming: return "Filming this window\n" + films.file().getFileName();
	case instrument::FilmRecorder::State::Ending: return "Finishing the film\n" + films.file().getFileName();
	case instrument::FilmRecorder::State::Idle: break;
	}
	return {};
}

void MasterPanel::open(const juce::File &take)
{
	if (!alone->editing.open(take))
		return say("\"" + take.getFileNameWithoutExtension() + "\" cannot be read.");
	ui.view.phraseWhole.store(false); // it stands where the view would show
}

void MasterPanel::rename(const juce::File &take, const juce::String &name)
{
	juce::File renamed;
	const auto problem = alone->editing.rename(take, name, renamed);
	const juce::Component::SafePointer<MasterPanel> safe(this);
	juce::MessageManager::callAsync([safe, renamed, problem] // the row is still in its own editor
	{
		if (safe == nullptr)
			return;
		safe->takes.choose(renamed);
		safe->say(problem);
		safe->look();
	});
}

void MasterPanel::remove(const juce::File &take)
{
	const juce::Component::SafePointer<MasterPanel> safe(this);
	TakeDeletion::ask(ui, *this, take, [safe](const juce::String &problem)
	{
		if (safe != nullptr)
			safe->say(problem);
	});
}

void MasterPanel::takeMenu(const juce::File &take)
{
	juce::PopupMenu menu;
	menu.addItem("Edit", [this, take] { open(take); });
	menu.addItem("Rename", [this, take] { takes.rename(take); });
	menu.addItem("Show in its folder", [take] { take.revealToUser(); });
	menu.addSeparator();
	menu.addItem("Delete", [this, take] { remove(take); });
	menu.showMenuAsync(juce::PopupMenu::Options().withDeletionCheck(*this).withMousePosition());
}

void MasterPanel::chooseFormat()
{
	juce::PopupMenu menu;
	const auto now = alone->recorder.format();
	for (int i = 0; i < static_cast<int>(instrument::TakeFormat::Count); ++i)
	{
		const auto one = static_cast<instrument::TakeFormat>(i);
		menu.addItem(instrument::lookOf(one).name, true, one == now, [this, one]
		{
			alone->recorder.choose(one);
			refresh();
		});
	}
	menu.showMenuAsync(ui::choiceOptions(format, menu).withDeletionCheck(*this));
}

void MasterPanel::chooseOrder()
{
	juce::PopupMenu menu;
	const auto now = alone->recorder.order();
	for (int i = 0; i < static_cast<int>(instrument::TakeOrder::Count); ++i)
	{
		const auto one = static_cast<instrument::TakeOrder>(i);
		menu.addItem(instrument::TAKE_ORDERS[i], true, one == now, [this, one]
		{
			alone->recorder.choose(one);
			refresh();
		});
	}
	menu.showMenuAsync(ui::menuOptions(order).withDeletionCheck(*this));
}

void MasterPanel::chooseFolder()
{
	juce::PopupMenu menu;
	auto &recorder = alone->recorder;
	const auto go = [this](const juce::File &to)
	{
		alone->recorder.choose(to);
		say({});
		look();
	};
	menu.addSectionHeader(recorder.folder().getFullPathName());
	menu.addItem("Open the folder", [this]
	{
		const auto place = alone->recorder.folder();
		if (place.isDirectory() || (alone->recorder.usualFolder() && place.createDirectory()))
			place.startAsProcess();
	});
	menu.addItem("Choose another folder...", [this, go] { files.ask(FileQuestion::For::Folder, "Where the takes go", alone->recorder.folder(), {}, go); });
	menu.addItem("Back to the usual folder", !recorder.usualFolder(), false, [go] { go({}); });
	menu.showMenuAsync(ui::choiceOptions(folder, menu).withDeletionCheck(*this));
}

void MasterPanel::resized()
{
	auto area = getLocalBounds().reduced(PAD, 6);
	auto head = area.removeFromTop(HEAD);
	const bool narrow = area.getWidth() < 520;
	if (low())
	{
		record.setBounds(head.removeFromLeft(HEAD).reduced(1));
		head.removeFromLeft(4);
		film.setBounds(head.removeFromLeft(HEAD).reduced(1));
		clock = head.removeFromLeft(96).withTrimmedLeft(8);
		free = head.removeFromLeft(narrow ? 0 : 86);
	}
	else
	{
		head.removeFromLeft(166); // its title
		auto side = area.removeFromLeft(SIDE);
		side = side.withSizeKeepingCentre(SIDE, juce::jmin(side.getHeight(), 156));
		free = side.removeFromBottom(20);
		clock = side.removeFromBottom(34);
		const int round = juce::jmin(alone == nullptr ? 84 : ROUND, side.getHeight() - 6);
		auto both = side.withSizeKeepingCentre(alone == nullptr ? round : 2 * round + GAP, round);
		record.setBounds(both.removeFromLeft(round));
		film.setBounds(both.removeFromRight(round));
		area.removeFromLeft(GAP);
	}
	const auto sorts = head.removeFromRight(PILL + 2);
	order.setBounds(sorts.withSizeKeepingCentre(PILL, PILL));
	head.removeFromRight(6);
	const int each = juce::jmin(PLACE, (head.getWidth() - 8) / 2);
	folder.setBounds(head.removeFromRight(each).withSizeKeepingCentre(each, PILL));
	head.removeFromRight(8);
	format.setBounds(head.removeFromRight(each).withSizeKeepingCentre(each, PILL));
	area.removeFromTop(4);
	if (told.getText().isNotEmpty())
	{
		const bool only = !takes.isVisible() && !wave.isVisible();
		if (low() && !only)
			told.setBounds(area.removeFromRight(area.getWidth() / 2));
		else
			told.setBounds(only ? area : area.removeFromBottom(SAID));
		if (filmed.isVisible())
		{
			auto line = told.getBounds();
			filmed.setBounds(line.removeFromLeft(PILL).withSizeKeepingCentre(PILL, PILL));
			told.setBounds(line.withTrimmedLeft(4));
		}
	}
	else
		told.setBounds({});
	takes.setBounds(area);
	wave.setBounds(area.withSizeKeepingCentre(area.getWidth(), juce::jmin(WAVE, area.getHeight())));
}

void MasterPanel::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.charcoalDark));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 12.0f);
	if (!low())
	{
		auto title = getLocalBounds().reduced(PAD, 6).removeFromTop(HEAD);
		g.setFont(titleFont());
		g.setColour(juce::Colour(p.gold));
		g.drawText("Master", title.removeFromLeft(66), juce::Justification::centredLeft);
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
		g.setColour(juce::Colour(p.warmWhite));
		g.drawText("Recording", title.removeFromLeft(100), juce::Justification::centredLeft);
	}
	const auto place = low() ? juce::Justification::centredLeft : juce::Justification::centred;
	g.setColour(juce::Colour(alone == nullptr ? p.mediumGrey : p.warmWhite));
	g.setFont(juce::FontOptions(low() ? 17.0f : 25.0f, juce::Font::bold));
	g.drawText(time.isEmpty() ? juce::String("0:00.0") : time, clock, place);
	g.setColour(juce::Colour(p.mediumGrey).brighter(0.3f));
	g.setFont(juce::FontOptions(ui::Typography{}.info));
	g.drawText(space, free, place);
}
