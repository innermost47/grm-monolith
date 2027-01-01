// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "core/projects/Identity.hpp"
#include "models/sequencer/SongPlace.hpp"
#include "PluginProcessor.h"
#include "StandaloneDisplay.hpp"
#include "core/modules/ParameterRegistry.h"
#include "widgets/sequencer/steps/StepEditor.h"
#include "widgets/shell/Deletion.h"

GrmMonolithPluginEditor::GrmMonolithPluginEditor(GrmMonolithAudioProcessor &p, juce::File sizeFile)
	: AudioProcessorEditor(&p), processor(p), sizePreference(std::move(sizeFile)), gestures(p.getAPVTS()), sequence(p.getAPVTS(), p.getSequencerData()), modules(p.getAPVTS(), p.instrumentNames()),
	  context{p, p.getAPVTS(), p.viewState(), gestures, sequence, modules, frames, light,
			  [this](const juce::String &id, juce::Component *target) { showMidiLearnMenu(id, target); },
			  [this](std::unique_ptr<Modal> shown) { presentDialog(std::move(shown)); },
			  [this](instrument::MainView view, int module) { desk->show(view, module); },
			  [this](const juce::String &id) { desk->touched(id); },
			  [this] { showHome(); },
			  [this](juce::Component &target, juce::Rectangle<int> area) { learnMark.put(target, area); }},
	  vblankAttachment(this, [this](double timestampSec) { frame(timestampSec); })
{
	light.rest(*processor.readBodies(true));
	context.tips = processor.preferences().showsTips();
	contentRoot.setName(ui::CONTENT_NAME);
	addAndMakeVisible(contentRoot);
	contentRoot.addChildComponent(learnMark);
	tips.setInterceptsMouseClicks(false, false);
	tips.setAlwaysOnTop(true);
	tooltipWindow.setOpaque(false); // its corners are round
	addAndMakeVisible(tips);
	addMouseListener(this, true);
	if (auto *alone = processor.standalone())
	{
		project = std::make_unique<ProjectFlow>(alone->project, [this](std::unique_ptr<Modal> shown) { presentDialog(std::move(shown)); });
		project->onChange = [this] { sessionChanged(); };
		alone->computer.isDown = [](int code) { return juce::KeyPress::isKeyCurrentlyDown(code); };
	}
	buildDesk();
	setSize(Desk::WIDTH, Desk::HEIGHT);
	setResizable(true, true);
	setResizeLimits(MIN_WINDOW_WIDTH, MIN_WINDOW_HEIGHT, MAX_WINDOW_SIZE, MAX_WINDOW_SIZE);
	readSizePreference();
	initialSize = getLocalBounds();
	setWantsKeyboardFocus(true);
}

GrmMonolithPluginEditor::~GrmMonolithPluginEditor()
{
	if (auto *alone = processor.standalone())
		alone->computer.silence();
	StepEditor::close(*this);
	dress();
	if (sizePreference != juce::File{} && getLocalBounds() != initialSize && getWidth() >= MIN_WINDOW_WIDTH && getHeight() >= MIN_WINDOW_HEIGHT)
	{
		juce::XmlElement size("EditorSize");
		size.setAttribute("width", getWidth());
		size.setAttribute("height", getHeight());
		if (sizePreference.getParentDirectory().createDirectory().wasOk())
			size.writeTo(sizePreference);
	}
	processor.edits().endSequence();
	removeMouseListener(this);
	dialog.reset();
	retiredDialog.reset();
	home.reset();
	visit.reset();
	retiredVisit.reset();
	retiredHome.reset();
	desk.reset();
	contentRoot.setLookAndFeel(nullptr);
}

void GrmMonolithPluginEditor::readSizePreference()
{
	if (!processor.isHostDriven())
	{
		if (const auto *display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
		{
			const float fit = std::min({1.0f, (display->userArea.getWidth() - static_cast<float>(DISPLAY_MARGIN_X)) / Desk::WIDTH,
										(display->userArea.getHeight() - static_cast<float>(DISPLAY_MARGIN_Y)) / Desk::HEIGHT});
			setSize(juce::roundToInt(Desk::WIDTH * fit), juce::roundToInt(Desk::HEIGHT * fit));
		}
		return;
	}
	if (!sizePreference.existsAsFile())
		return;
	if (const auto xml = juce::XmlDocument::parse(sizePreference))
	{
		const int w = xml->getIntAttribute("width"), h = xml->getIntAttribute("height");
		if (xml->hasTagName("EditorSize") && w >= MIN_WINDOW_WIDTH && h >= MIN_WINDOW_HEIGHT && w <= MAX_WINDOW_SIZE && h <= MAX_WINDOW_SIZE)
			setSize(w, h);
	}
}

void GrmMonolithPluginEditor::dress() { Skins::wear(look); }

void GrmMonolithPluginEditor::buildDesk()
{
	look = processor.viewState().look.read();
	dress();
	auto &style = grm::CustomLookAndFeel::getInstance();
	juce::LookAndFeel::setDefaultLookAndFeel(&style); // of the menus and the tooltips, which are windows of their own
	contentRoot.setLookAndFeel(&style);
	dialog.reset(); // it may hold something of the desk
	desk.reset();
	desk = std::make_unique<Desk>(context, project.get(), [this] { toggleFullScreen(); });
	contentRoot.addAndMakeVisible(*desk, 0);
	resized();
	dressWindow();
}

void GrmMonolithPluginEditor::dressWindow()
{
	if (auto *window = processor.isHostDriven() ? nullptr : findParentComponentOfClass<juce::DocumentWindow>())
	{
		window->setLookAndFeel(&contentRoot.getLookAndFeel());
		window->setBackgroundColour(juce::Colour(ui::palette().obsidian));
	}
}

void GrmMonolithPluginEditor::frame(double timestampSec)
{
	dress();
	const double elapsed = lastFrame > 0.0 ? juce::jlimit(0.0, 0.5, timestampSec - lastFrame) : 0.0;
	lastFrame = timestampSec;
	refreshDialog();
	retiredHome.reset();
	retiredVisit.reset();
	if (visit == nullptr)
		if (auto *alone = std::exchange(welcomed, true) ? nullptr : processor.standalone(); alone != nullptr && alone->showsHome())
			showHome(true);
	auto &view = processor.viewState();
	if (std::exchange(projectChanged, false) || view.look.read() != look)
		buildDesk();
	else
		desk->followSession();
	syncFullScreen();
	processor.followRolls(); // before anybody draws them
	followLetters();
	const auto &data = processor.getSequencerData();
	gestures.advance(elapsed, data.displayedTempo(), data.grid().barQuarters());
	processor.followTake();
	sequence.advance();
	light.take(processor.readLight(), elapsed);
	if (const auto *bodies = processor.readBodies())
		light.rest(*bodies);
	context.beat.advance(elapsed, data.songPlace.load(), 60.0 / juce::jmax(1.0, static_cast<double>(data.displayedTempo())) * instrument::SongPlace::beatQuarters(data.grid()));
	blinkAge += elapsed;
	if (blinkAge >= MIDI_LEARN_BLINK_SECONDS)
	{
		blinkAge = 0.0;
		context.blink = !context.blink;
	}
	desk->follow(elapsed);
	frames.tell(elapsed);
	learnMark.follow(processor.getMidiLearnManager().buttons().learned() >= 0, context.blink);
}

bool GrmMonolithPluginEditor::keyPressed(const juce::KeyPress &key)
{
	const bool host = processor.isHostDriven();
	if (auto &learn = processor.getMidiLearnManager(); key == juce::KeyPress::escapeKey && (learn.buttons().learned() >= 0 || learn.getLearningParamIndex() >= 0))
	{
		learn.buttons().cancel();
		learn.cancelLearn();
		return true;
	}
	if (key == juce::KeyPress::escapeKey && desk->giveUp())
		return true;
	if (!host && key == juce::KeyPress::F11Key)
	{
		toggleFullScreen();
		return true;
	}
	const auto command = juce::ModifierKeys::commandModifier;
	const bool save = key == juce::KeyPress('S', command, 0);
	if (save && host)
		return false;
	if (dialog && !dialog->isDismissed())
		return true;
	if (save)
	{
		if (project)
			project->save();
		return true;
	}
	if (playLetter(key))
		return true;
	if (home)
		return home->keyPressed(key);
	const bool redo = key == juce::KeyPress('Y', command, 0) || key == juce::KeyPress('Z', command | juce::ModifierKeys::shiftModifier, 0);
	if (redo || key == juce::KeyPress('Z', command, 0))
	{
		if (processor.edits().move(redo))
			desk->undone();
		return true;
	}
	if (visit && visit->keyPressed(key))
		return true;
	return !host && key == juce::KeyPress::spaceKey && desk->togglePlay();
}

// The views had it first: only a letter nobody wanted comes here.
bool GrmMonolithPluginEditor::playLetter(const juce::KeyPress &key)
{
	auto *alone = processor.standalone();
	const auto mods = key.getModifiers();
	return alone != nullptr && !mods.isCommandDown() && !mods.isCtrlDown() && !mods.isAltDown() && context.letters.taken() == nullptr && alone->computer.press(key.getKeyCode());
}

bool GrmMonolithPluginEditor::keyStateChanged(bool)
{
	followLetters();
	return false;
}

// A key that comes up while another window has the keyboard is told to nobody: each frame looks.
void GrmMonolithPluginEditor::followLetters()
{
	auto *alone = processor.standalone();
	if (alone == nullptr)
		return;
	auto &routes = processor.midiRoutes();
	if (std::exchange(knownRoutes, routes.version()) != routes.version()) // a session comes with the controllers its modules listen to
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			if (routes.devicesOf(m).contains(instrument::ComputerKeys::device()))
				alone->computer.turn(true);
	if (context.letters.taken() != nullptr || (dialog && !dialog->isDismissed()))
		alone->computer.silence();
	else
		alone->computer.follow();
}

bool GrmMonolithPluginEditor::isFullScreen() const
{
	const auto *window = processor.isHostDriven() ? nullptr : findParentComponentOfClass<juce::DocumentWindow>();
	return window != nullptr && window->isFullScreen();
}

void GrmMonolithPluginEditor::toggleFullScreen()
{
	if (processor.isHostDriven())
		return;
	if (auto *window = findParentComponentOfClass<juce::DocumentWindow>())
	{
		standaloneDisplay::toggle(*window);
		syncFullScreen();
	}
}

WindowSize GrmMonolithPluginEditor::windowSize()
{
	WindowSize size;
	size.scale = [this] { return scale(); };
	size.setScale = [this](float wanted)
	{
		if (isFullScreen())
			toggleFullScreen();
		setSize(juce::roundToInt(Desk::WIDTH * wanted), juce::roundToInt(Desk::HEIGHT * wanted));
		if (auto *window = processor.isHostDriven() ? nullptr : findParentComponentOfClass<juce::DocumentWindow>())
			standaloneDisplay::fitWorkArea(*window);
	};
	size.largest = [this]
	{
		const auto *display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds());
		return display == nullptr ? 1.0f : std::min(display->userArea.getWidth() / static_cast<float>(Desk::WIDTH), display->userArea.getHeight() / static_cast<float>(Desk::HEIGHT));
	};
	if (!processor.isHostDriven())
	{
		size.isFullScreen = [this] { return isFullScreen(); };
		size.toggleFullScreen = [this] { toggleFullScreen(); };
	}
	return size;
}

void GrmMonolithPluginEditor::showHome(bool welcome)
{
	closeHome();
	home = std::make_unique<HomePanel>(context, project.get(), windowSize(), welcome);
	home->onClose = [this] { closeHome(); };
	home->onSession = [this] { sessionChanged(); };
	home->onVisit = [this] { showVisit(); };
	contentRoot.addAndMakeVisible(*home);
	home->setBounds(contentRoot.getLocalBounds());
	home->grabKeyboardFocus();
}

void GrmMonolithPluginEditor::sessionChanged()
{
	projectChanged = true;
	closeHome();
	closeVisit(false);
}

void GrmMonolithPluginEditor::showVisit()
{
	closeHome();
	visit = std::make_unique<Visit>(context, contentRoot, SongStart(context, project.get(), [this] { sessionChanged(); }));
	visit->onClose = [this] { closeVisit(true); };
	contentRoot.addAndMakeVisible(*visit);
	visit->setBounds(contentRoot.getLocalBounds());
	visit->grabKeyboardFocus();
}

void GrmMonolithPluginEditor::closeVisit(bool giveBack)
{
	if (visit == nullptr)
		return;
	if (giveBack)
	{
		visit->giveBack();
		desk->refreshPlaces();
	}
	processor.preferences().setVisited();
	if (!giveBack || project == nullptr || !project->getProject().isModified()) // else the home tells what became of the last session
		welcomed = true;
	visit->setVisible(false);
	retiredVisit = std::move(visit);
	grabKeyboardFocus();
}

void GrmMonolithPluginEditor::closeHome()
{
	if (home == nullptr)
		return;
	home->setVisible(false);
	retiredHome = std::move(home); // its own button may still be running
	grabKeyboardFocus();
}

void GrmMonolithPluginEditor::syncFullScreen()
{
	// Windows sizes the content before it calls the window full: the width that is left is taken now.
	if (desk->setFullScreen(isFullScreen()))
		resized();
}

void GrmMonolithPluginEditor::parentHierarchyChanged()
{
	AudioProcessorEditor::parentHierarchyChanged();
	dressWindow();
	if (!processor.isHostDriven() && isShowing() && !hasKeyboardFocus(true))
		grabKeyboardFocus();
}

void GrmMonolithPluginEditor::showMidiLearnMenu(const juce::String &parameterId, juce::Component *target)
{
	const auto &defs = instrument::ParameterRegistry::definitions();
	const auto found = std::find_if(defs.begin(), defs.end(), [&](const auto &def) { return parameterId == juce::String(def.id); });
	if (found == defs.end())
		return;
	const int index = static_cast<int>(found - defs.begin());
	auto &ml = processor.getMidiLearnManager();
	enum { LEARN = 1, CLEAR, UNMAP_ALL, SHOW, UNMAP }; // then one for each control it has
	const auto controls = ml.mappingsOf(index);
	juce::PopupMenu menu;
	menu.addSectionHeader(found->name);
	menu.addItem(LEARN, ml.isLearning(index) ? "Cancel MIDI Learn" : controls.empty() ? "MIDI Learn: play a note or move a control" : "Learn another: play a note or move a control");
	for (std::size_t i = 0; i < controls.size(); ++i)
		menu.addItem(UNMAP + static_cast<int>(i), "Unmap " + ml.label(controls[i], true));
	if (controls.size() > 1)
		menu.addItem(UNMAP_ALL, "Unmap these " + juce::String(controls.size()));
	menu.addSeparator();
	menu.addItem(SHOW, "Every mapping, its range and its way", true, processor.viewState().mapping.load());
	menu.addItem(CLEAR, "Clear All MIDI Mappings");
	menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target), [safe = juce::Component::SafePointer<GrmMonolithPluginEditor>(this), index, controls](int result)
	{
		if (safe == nullptr)
			return;
		auto &learn = safe->processor.getMidiLearnManager();
		if (result == LEARN)
			learn.isLearning(index) ? learn.cancelLearn() : learn.startLearn(index);
		else if (result == SHOW)
			safe->processor.viewState().mapping.store(!safe->processor.viewState().mapping.load());
		else if (result > LEARN)
		{
			const bool all = result == CLEAR;
			const int one = result >= UNMAP ? controls[static_cast<std::size_t>(result - UNMAP)] : -1;
			const auto question = all ? juce::String("Forget all MIDI mappings?") : "Unmap " + (one >= 0 ? learn.label(one, true) : "these " + juce::String(controls.size()) + " controls") + " from this knob only?";
			Deletion::ask(safe->context, *safe, "MIDI Learn", question + Deletion::UNDO, [safe, index, all, one]
			{
				auto &mappings = safe->processor.getMidiLearnManager();
				if (all)
					mappings.clearAll();
				else if (one >= 0)
					mappings.clearMapping(index, one);
				else
					mappings.clearMapping(index);
				safe->processor.edits().captureMappings();
			}, "Forget");
		}
		safe->processor.edits().captureMappings();
	});
}

// At every frame: a closed dialog is freed (never from its own button, still running), a newer release shown once.
void GrmMonolithPluginEditor::refreshDialog()
{
	retiredDialog.reset();
	if (dialog != nullptr && dialog->isDismissed())
		retiredDialog = std::move(dialog);
	if (dialog == nullptr)
		if (const auto release = updates->take())
			showUpdate(*release);
}

void GrmMonolithPluginEditor::showUpdate(const instrument::Release &release)
{
	const juce::String version(release.version);
	auto shown = std::make_unique<Modal>(juce::String("A new ") + instrument::identity::NAME + " is out");
	shown->setMessage(juce::String(instrument::identity::NAME) + " " + version + " is available (this one is " + juce::String(UpdateChecker::currentVersion()) +
					  "). Its release page tells what is new and has the downloads for every system.");
	shown->addLink(juce::String("Get ") + instrument::identity::NAME + " " + version, juce::URL(release.url));
	auto &again = shown->addCheckbox("Do not ask the artist again for this version");
	shown->addButton("Close");
	shown->onDismiss = [this, &again, version]
	{
		if (again.getToggleState())
			updates->skip(version.toStdString());
	};
	presentDialog(std::move(shown));
}

void GrmMonolithPluginEditor::requestStandaloneClose(std::function<void()> finish)
{
	if (project == nullptr)
		return finish();
	project->close([this, finish = std::move(finish)]
	{
		project->getProject().keep();
		finish();
	});
}

void GrmMonolithPluginEditor::openProject(const juce::File &file)
{
	if (project == nullptr)
		return;
	welcomed = true; // straight to it
	project->open(file);
}

void GrmMonolithPluginEditor::presentDialog(std::unique_ptr<Modal> shown)
{
	if (dialog != nullptr)
	{
		dialog->dismiss();
		retiredDialog = std::move(dialog);
	}
	dialog = std::move(shown);
	dialog->show(contentRoot);
}

void GrmMonolithPluginEditor::paint(juce::Graphics &g)
{
	dress();
	g.fillAll(juce::Colour(ui::palette().obsidian));
}

void GrmMonolithPluginEditor::resized()
{
	// The window scales what it shows; in full screen the desk also takes the width that is left.
	const float drawn = std::max(0.01f, scale());
	const int width = isFullScreen() ? juce::jmax(Desk::WIDTH, juce::roundToInt(getWidth() / drawn)) : Desk::WIDTH;
	contentRoot.setBounds(0, 0, width, Desk::HEIGHT);
	contentRoot.setTransform(juce::AffineTransform::scale(drawn).translated(std::max(0.0f, 0.5f * (getWidth() - width * drawn)), 0.0f));
	const float read = std::max(1.0f, drawn);
	tips.setBounds(0, 0, juce::roundToInt(getWidth() / read), juce::roundToInt(getHeight() / read));
	tips.setTransform(juce::AffineTransform::scale(read));
	if (desk)
	{
		desk->setFullScreen(isFullScreen());
		desk->setBounds(contentRoot.getLocalBounds());
	}
	for (auto *over : std::initializer_list<juce::Component *>{home.get(), visit.get(), dialog.get()})
		if (over != nullptr)
			over->setBounds(contentRoot.getLocalBounds());
}
