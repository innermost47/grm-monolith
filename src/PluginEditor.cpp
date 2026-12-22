// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "StandaloneDisplay.hpp"
#include "core/ModuleControls.h"
#include "core/ModulePower.hpp"
#include "core/ParameterRegistry.h"
#include "core/StepCurves.h"
#include "models/LfoParams.hpp"
#include "widgets/StringCourseMenu.h"
#include "widgets/DrumEditor.h"
#include "widgets/FluteMenu.h"
#include "widgets/KeyboardOptions.h"
#include "widgets/JingleMenu.h"
#include "widgets/MeendControl.h"
#include "widgets/KeyTimingControl.h"
#include "widgets/RoomKeyRow.h"
#include "widgets/ShakeDialog.hpp"
#include "widgets/SitarEditor.h"
#include "widgets/VoiceDialog.hpp"
#include "core/player/BreathConstants.hpp"
#include "widgets/PluckDialog.hpp"

GrmMonolithPluginEditor::GrmMonolithPluginEditor(GrmMonolithAudioProcessor &p, juce::File sizeFile)
	: AudioProcessorEditor(&p),
	  processor(p),
	  sizePreference(std::move(sizeFile)),
	  sequencerComponent(p.getSequencerData(), p.edits(), p.getPhraseRecorder(), p.isHostDriven(), makeExciterAccess(p.getAPVTS()),
						 p.getAPVTS().getRawParameterValue(instrument::SEQ_MIDI_MODE_ID)),
	  patternSelector(p.getSequencerData(), p.edits(), p.getAPVTS()),
	  presetBar(p.getPresetManager(), p.edits(), !p.isHostDriven(), [this](std::unique_ptr<Modal> shown)
				{ presentDialog(std::move(shown)); }),
	  vblankAttachment(this, [this](double timestampSec)
					   {
	if (fullScreenButton.isVisible())
		if (auto *window = findParentComponentOfClass<juce::DocumentWindow>())
			syncFullScreenButton(window->isFullScreen());
	updateMidiLabels();
	updateLfoAnimations(timestampSec);
	refreshDialog(); })
{
	buildColumnLayout();
	contentRoot.setName("Monolith content");
	addAndMakeVisible(contentRoot);
	contentRoot.addAndMakeVisible(presetBar);
	contentRoot.addAndMakeVisible(logo);
	contentRoot.addAndMakeVisible(sequencerComponent);
	sequencerComponent.setHeaderCentre(patternSelector);
	sequencerComponent.onTallChange = [this](bool tall)
	{
		if (tall == tallSequencer)
			return;
		tallSequencer = tall;
		if (tall)
			sequencerComponent.toFront(false);
		resized();
	};
	patternSelector.onPatternsChanged = [this]
	{
		processor.syncPatternSound();
		sequencerComponent.repaint();
	};

	juce::LookAndFeel::setDefaultLookAndFeel(&grm::CustomLookAndFeel::getInstance());

	setSize(DEFAULT_EDITOR_WIDTH, MIN_EDITOR_HEIGHT);
	setResizable(true, true);
	setResizeLimits(MIN_WINDOW_WIDTH, MIN_WINDOW_HEIGHT, MAX_WINDOW_SIZE, MAX_WINDOW_SIZE);
	if (!processor.isHostDriven())
	{
		contentRoot.addAndMakeVisible(fullScreenButton);
		fullScreenButton.onClick = [this] { toggleFullScreen(); };
		if (const auto *display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
		{
			const float fit = std::min({1.0f, (display->userArea.getWidth() - static_cast<float>(DISPLAY_MARGIN_X)) / DEFAULT_EDITOR_WIDTH,
				(display->userArea.getHeight() - static_cast<float>(DISPLAY_MARGIN_Y)) / MIN_EDITOR_HEIGHT});
			setSize(juce::roundToInt(DEFAULT_EDITOR_WIDTH * fit), juce::roundToInt(MIN_EDITOR_HEIGHT * fit));
		}
	}
	else if (sizePreference.existsAsFile())
	{
		if (auto xml = juce::XmlDocument::parse(sizePreference))
		{
			const int w = xml->getIntAttribute("width"), h = xml->getIntAttribute("height");
			if (xml->hasTagName("EditorSize") && w >= MIN_WINDOW_WIDTH && h >= MIN_WINDOW_HEIGHT
				&& w <= MAX_WINDOW_SIZE && h <= MAX_WINDOW_SIZE)
				setSize(w, h);
		}
	}
	initialSize = getLocalBounds();
	setWantsKeyboardFocus(true);
}

bool GrmMonolithPluginEditor::keyPressed(const juce::KeyPress &key)
{
	if (!processor.isHostDriven())
	{
		auto *window = findParentComponentOfClass<juce::DocumentWindow>();
		if (key == juce::KeyPress::F11Key || (key == juce::KeyPress::escapeKey && window && window->isFullScreen()))
		{
			toggleFullScreen();
			return true;
		}
	}
	const auto command = juce::ModifierKeys::commandModifier;
	const bool save = key == juce::KeyPress('S', command, 0);
	if (save && processor.isHostDriven())
		return false;
	if (dialog && !dialog->isDismissed())
		return true;
	if (save)
	{
		presetBar.saveShortcut();
		return true;
	}
	const bool redo = key == juce::KeyPress('Y', command, 0) ||
		key == juce::KeyPress('Z', command | juce::ModifierKeys::shiftModifier, 0);
	if (redo || key == juce::KeyPress('Z', command, 0))
	{
		if (processor.edits().move(redo))
		{
			patternSelector.showSelectedBank();
			sequencerComponent.repaint();
			updateMidiLabels();
		}
		return true;
	}
	return !processor.isHostDriven() && key == juce::KeyPress::spaceKey && sequencerComponent.togglePlay();
}

void GrmMonolithPluginEditor::syncFullScreenButton(bool fullScreen)
{
	if (fullScreenButton.getToggleState() == fullScreen)
		return;
	fullScreenButton.setToggleState(fullScreen, juce::dontSendNotification);
	const auto *tip = fullScreen ? "Return to window (Esc or F11)" : enterFullScreenTip;
	fullScreenButton.setTooltip(tip);
	fullScreenButton.setTitle(tip);
}

void GrmMonolithPluginEditor::toggleFullScreen()
{
	if (processor.isHostDriven())
		return;
	if (auto *window = findParentComponentOfClass<juce::DocumentWindow>())
	{
		standaloneDisplay::toggle(*window);
		syncFullScreenButton(window->isFullScreen());
	}
}

void GrmMonolithPluginEditor::parentHierarchyChanged()
{
	AudioProcessorEditor::parentHierarchyChanged();
	if (!processor.isHostDriven() && isShowing() && !hasKeyboardFocus(true))
		grabKeyboardFocus();
}

StepSequencerComponent::ExciterAccess GrmMonolithPluginEditor::makeExciterAccess(juce::AudioProcessorValueTreeState &apvts)
{
	auto exciterId = [](int track)
	{ return juce::String(instrument::ParameterRegistry::modulePrefix(track) + "exciter"); };

	StepSequencerComponent::ExciterAccess access;
	access.exciterOf = [&apvts, exciterId](int track)
	{
		return static_cast<int>(std::lround(apvts.getRawParameterValue(exciterId(track))->load()));
	};
	access.cycleExciter = [&apvts, exciterId, read = access.exciterOf](int track)
	{
		if (auto *param = apvts.getParameter(exciterId(track)))
		{
			param->beginChangeGesture();
			param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>((read(track) + 1) % instrument::EXCITER_TYPE_COUNT)));
			param->endChangeGesture();
		}
	};
	auto controlView = [&apvts](int track, const std::string &suffix)
	{
		const juce::String prefix(instrument::ParameterRegistry::modulePrefix(track));
		const auto read = [&apvts, &prefix](const char *parameter, float fallback)
		{
			if (const auto *value = apvts.getRawParameterValue(prefix + parameter))
				return value->load();
			return fallback;
		};
		const int geom = instrument::power::soundingBody(read(instrument::power::ID, 1.0f), static_cast<int>(std::lround(read("geom", 0.0f))));
		const int exciter = static_cast<int>(std::lround(read("exciter", 0.0f)));
		const bool keytrack = read("keytrack", 1.0f) >= 0.5f;
		const int style = static_cast<int>(std::lround(read(instrument::vocal::STYLE_ID, 0.0f)));
		return instrument::ModuleControls::view(suffix, {geom, exciter, keytrack, style});
	};
	const auto controlLabel = [controlView](int track, const char *suffix) { return juce::String(controlView(track, suffix).label); };
	access.controlOf = [controlView](int track, int target) { return controlView(track, instrument::StepCurves::suffix(target)); };
	access.strikePointLabelOf = [controlLabel](int track) { return controlLabel(track, "pos"); };
	access.hardnessLabelOf = [controlLabel](int track) { return controlLabel(track, "hardness"); };
	access.strikePositionOf = [&apvts](int track)
	{
		const juce::String id(instrument::ParameterRegistry::modulePrefix(track) + "pos");
		const auto *value = apvts.getRawParameterValue(id);
		const float position = value != nullptr ? value->load() : 0.15f;
		return juce::jlimit(0.0f, 1.0f, (position - static_cast<float>(instrument::PARAM_POSITION_MIN)) /
			(static_cast<float>(instrument::PARAM_POSITION_MAX) - static_cast<float>(instrument::PARAM_POSITION_MIN)));
	};
	return access;
}

GrmMonolithPluginEditor::~GrmMonolithPluginEditor()
{
	if (sizePreference != juce::File{} && getLocalBounds() != initialSize
		&& getWidth() >= MIN_WINDOW_WIDTH && getHeight() >= MIN_WINDOW_HEIGHT)
	{
		juce::XmlElement size("EditorSize");
		size.setAttribute("width", getWidth());
		size.setAttribute("height", getHeight());
		if (sizePreference.getParentDirectory().createDirectory().wasOk())
			size.writeTo(sizePreference);
	}
	processor.edits().endSequence();
	setLookAndFeel(nullptr);
}

void GrmMonolithPluginEditor::buildColumnLayout()
{
	auto &apvts = processor.getAPVTS();

	auto rightClickCb = [this](const juce::String &paramId, juce::Component *target)
	{
		int idx = 0;
		const auto &defs = instrument::ParameterRegistry::definitions();
		for (size_t d = 0; d < defs.size(); ++d)
		{
			if (defs[d].id == paramId)
			{
				idx = static_cast<int>(d);
				break;
			}
		}
		showMidiLearnMenu(idx, target);
	};

	{
		auto colLfo = std::make_unique<Column>();
		colLfo->title = "LFO MODULATORS";

		colLfo->lfoPanels.push_back(std::make_unique<LfoBank>(apvts, 0, "LFO ALPHA", juce::Colour(palette.terracotta), rightClickCb));
		colLfo->lfoPanels.push_back(std::make_unique<LfoBank>(apvts, 1, "LFO BETA", juce::Colour(palette.teal), rightClickCb));
		colLfo->lfoPanels.push_back(std::make_unique<LfoBank>(apvts, 2, "LFO GAMMA", juce::Colour(palette.emerald), rightClickCb));
		colLfo->lfoPanels.push_back(std::make_unique<LfoBank>(apvts, 3, "LFO DELTA", juce::Colour(palette.mauve), rightClickCb));

		for (auto &lfo : colLfo->lfoPanels)
			colLfo->container.addAndMakeVisible(*lfo);

		contentRoot.addAndMakeVisible(colLfo->container);
		columns.push_back(std::move(colLfo));
	}

	struct ModSetup
	{
		juce::String prefix;
		juce::String title;
		std::uint32_t colour;
		int module;
	};

	const auto &names = instrument::MODULE_NAMES;
	const auto title = [&names](int module)
	{ return juce::String(names[module]).toUpperCase(); };

	const std::vector<ModSetup> modSetups = {
		{"m1_", title(0), palette.terracotta, 0},
		{"m2_", title(1), palette.teal, 1},
		{"m3_", title(2), palette.emerald, 2},
		{"m4_", title(3), palette.mauve, 3}};

	for (const auto &ms : modSetups)
	{
		auto col = std::make_unique<Column>();
		col->title = ms.title;

		col->panels.push_back(std::make_unique<ParamPanel>(apvts, ms.prefix, ms.title, juce::Colour(ms.colour),
														   ParamPanel::moduleSections(ms.prefix), rightClickCb));
		col->panels.back()->setSourceAction([this, ms]
		{
			auto &state = processor.getAPVTS();
			const int exciter = juce::roundToInt(state.getRawParameterValue(ms.prefix + "exciter")->load());
			if (exciter == instrument::ExciterPluck)
				presentDialog(std::make_unique<PluckDialog>(state, ms.prefix, ms.title));
			else if (exciter == instrument::ExciterShake)
				presentDialog(std::make_unique<ShakeDialog>(state, ms.prefix, ms.title));
			else
				presentDialog(std::make_unique<VoiceDialog>(state, ms.prefix, ms.title));
		});
		col->panels.back()->setBodyAction([this, ms]
		{
			auto &state = processor.getAPVTS();
			if (state.getRawParameterValue(ms.prefix + "geom")->load() == instrument::GEOM_MEMBRANE)
			{
				auto drum = std::make_unique<Modal>(ms.title + " / Drum");
				const ui::Dimensions sizes;
				drum->setContent(std::make_unique<DrumEditor>(state, ms.prefix, [this, module = ms.module] { return processor.takeStrokes(module); }), sizes.drumWidth, sizes.drumHeight);
				drum->addButton("Done");
				presentDialog(std::move(drum));
				return;
			}
			const bool strings = state.getRawParameterValue(ms.prefix + "geom")->load() == instrument::GEOM_STRING;
			auto shown = std::make_unique<Modal>(ms.title + (strings ? " / Strings" : " / Keyboard"));
			if (!strings)
			{
				shown->setMessage("Mono plays the last held key. Legato connects overlapping keys. Per-string modes require a string set and otherwise play polyphonically.");
				const int geom = juce::roundToInt(state.getRawParameterValue(ms.prefix + "geom")->load());
				if (geom == instrument::GEOM_BELL)
					shown->addControl(std::make_unique<JingleMenu>(state, ms.prefix));
				// A tube the lips blow is a didgeridoo or a horn, not a flute.
				const bool lips = state.getRawParameterValue(ms.prefix + "exciter")->load() == instrument::ExciterLips;
				if (!lips && (geom == instrument::GEOM_OPEN_TUBE || geom == instrument::GEOM_CLOSED_TUBE))
					shown->addControl(std::make_unique<FluteMenu>(state, ms.prefix));
				shown->addParameterMenu(state, ms.prefix + "voicing");
				const int exciter = juce::roundToInt(state.getRawParameterValue(ms.prefix + "exciter")->load());
				if (exciter == instrument::ExciterLips || exciter == instrument::ExciterReed || exciter == instrument::ExciterBlow)
					shown->addParameterMenu(state, ms.prefix + instrument::breath::PARAMETER)
						.setTooltip("Whether the player's lungs empty while a note lasts. Circular: the cheeks blow while they breathe in through the nose, in time, the more often the harder they blow. An organ pipe has bellows.");
				shown->addControl(std::make_unique<KeyboardOptions>(state, ms.prefix));
				shown->addControl(std::make_unique<KeyTimingControl>(state, ms.prefix));
				shown->addButton("Done");
				presentDialog(std::move(shown));
				return;
			}
			const bool strike = state.getRawParameterValue(ms.prefix + "exciter")->load() == instrument::ExciterStrike;
			shown->setMessage(strike ? "Strings count from the bass. Piano above zero takes over the strings and bridge. Lid and solo apply only to Piano."
				: "Strings count from the bass. For sitar, overlap keys in per-string legato to pull a stopped string within its reach.");
			shown->addParameterMenu(state, ms.prefix + "string_set");
			shown->addControl(std::make_unique<StringCourseMenu>(state, ms.prefix));
			shown->addParameterMenu(state, ms.prefix + "string_bridge");
			shown->addParameterMenu(state, ms.prefix + instrument::bridge::THREAD_ID);
			shown->addParameterMenu(state, ms.prefix + "voicing");
			shown->addControl(std::make_unique<KeyboardOptions>(state, ms.prefix));
			shown->addControl(std::make_unique<KeyTimingControl>(state, ms.prefix));
			shown->addControl(std::make_unique<MeendControl>(state, ms.prefix));
			auto &drone = shown->addParameterSwitch(state, ms.prefix + instrument::AUTO_TANPURA_ID, "Auto tanpura  /  Play with transport");
			shown->enableForChoice(drone, *state.getParameter(ms.prefix + "string_set"), instrument::Tanpura);
			if (strike)
			{
				shown->addParameterSwitch(state, ms.prefix + "lid_closed", "Close piano lid");
				shown->addParameterSwitch(state, ms.prefix + "player_side", "Listen from the player side");
				shown->addParameterSwitch(state, ms.prefix + "board_solo", "Solo soundboard (below 2.5 kHz)");
			}
			shown->addButton("Done");
			auto showStrings = [this, ms](bool rhythm)
			{
				auto panel = std::make_unique<Modal>(ms.title + " / Open strings");
				const ui::Dimensions sizes;
				panel->setContent(std::make_unique<SitarEditor>(processor.getAPVTS(), ms.prefix, rhythm),
					sizes.tarabWidth + sizes.modalSide, sizes.tarabHeight + sizes.sitarTabs + 2 * sizes.modalRow);
				panel->addButton("Done");
				presentDialog(std::move(panel));
			};
			auto &chikariButton = shown->addButton("Chikari...", [showStrings] { showStrings(true); });
			shown->enableForChoices(chikariButton, *state.getParameter(ms.prefix + "string_set"), {instrument::Sitar, instrument::Sarod});
			shown->addButton("Tarab...", [showStrings] { showStrings(false); });
			presentDialog(std::move(shown));
		});

		contentRoot.addAndMakeVisible(col->container);
		columns.push_back(std::move(col));
	}

	{
		auto colRight = std::make_unique<Column>();
		colRight->title = "ROOM ACOUSTICS";

		colRight->panels.push_back(std::make_unique<ParamPanel>(apvts, "coup_", "SYMPATHY", juce::Colour(palette.gold),
																ParamPanel::sympathySections(), rightClickCb));
		colRight->panels.push_back(std::make_unique<ParamPanel>(
			apvts, "coup_", "ROOM ACOUSTICS", juce::Colour(palette.gold),
			ParamPanel::roomSections(), rightClickCb));
		colRight->panels.back()->setRoomAction([this]
		{
			auto shown = std::make_unique<Modal>("Room / Key Distance");
			shown->setMessage("Each module comes near for its own keys. The phase moves its zone along the keyboard.");
			for (int i = 0; i < instrument::NUM_MODULES; ++i)
				shown->addControl(std::make_unique<RoomKeyRow>(processor.getAPVTS(), instrument::ParameterRegistry::modulePrefix(i),
					instrument::MODULE_NAMES[i], juce::Colour(ui::getColumnKnobColour(static_cast<size_t>(i + 1), palette))));
			shown->addButton("Done");
			presentDialog(std::move(shown));
		});
		colRight->mixerPanel = std::make_unique<MixerPanel>(apvts, processor);
		colRight->container.addAndMakeVisible(*colRight->mixerPanel);

		contentRoot.addAndMakeVisible(colRight->container);
		columns.push_back(std::move(colRight));
	}

	for (auto &col : columns)
		for (auto &panel : col->panels)
			col->container.addAndMakeVisible(*panel);

	temperament = std::make_unique<TemperamentStrip>(apvts, rightClickCb);
	contentRoot.addAndMakeVisible(*temperament);
}

void GrmMonolithPluginEditor::showMidiLearnMenu(int paramIndex, juce::Component *target)
{
	auto &ml = processor.getMidiLearnManager();
	const auto &defs = instrument::ParameterRegistry::definitions();
	if (paramIndex < 0 || paramIndex >= static_cast<int>(defs.size()))
		return;

	juce::PopupMenu menu;
	menu.addSectionHeader(defs[paramIndex].name);

	if (ml.isLearning(paramIndex))
		menu.addItem(1, "Cancel MIDI Learn");
	else
		menu.addItem(1, "MIDI Learn");

	int currentCC = ml.getMappedCC(paramIndex);
	if (currentCC >= 0)
		menu.addItem(2, "Unmap CC " + juce::String(currentCC));

	menu.addSeparator();
	menu.addItem(3, "Clear All MIDI Mappings");

	menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target),
					   [this, paramIndex](int result)
					   {
						   auto &mLearn = processor.getMidiLearnManager();
						   if (result == 1)
						   {
							   if (mLearn.isLearning(paramIndex))
								   mLearn.cancelLearn();
							   else
								   mLearn.startLearn(paramIndex);
						   }
						   else if (result == 2)
							   mLearn.clearMapping(paramIndex);
						   else if (result == 3)
							   mLearn.clearAll();
						   processor.edits().captureMappings();
						   updateMidiLabels();
					   });
}

void GrmMonolithPluginEditor::updateLfoAnimations(double timestampSec)
{
	const double elapsed = lastLfoFrame > 0.0 ? juce::jmax(0.0, timestampSec - lastLfoFrame) : 0.0;
	lastLfoFrame = timestampSec;
	std::map<juce::String, double> amounts;
	for (auto &col : columns)
		for (auto &bank : col->lfoPanels)
			bank->animate(elapsed, processor.getSequencerData().displayedTempo(), amounts, processor.getSequencerData().grid().barQuarters());
	const auto showModulation = [&amounts](const juce::String &paramId, juce::Slider &slider)
	{
		const auto it = amounts.find(paramId);
		std::optional<float> swing;
		if (slider.isEnabled() && it != amounts.end())
			swing = 0.35f * static_cast<float>(std::clamp(it->second, -1.0, 1.0));
		grm::CustomLookAndFeel::setModulation(slider, swing);
	};
	for (auto &col : columns)
	{
		if (col->mixerPanel)
		{
			col->mixerPanel->updateMeters();
			for (const auto &[paramId, slider] : col->mixerPanel->modulatableSliders())
				showModulation(paramId, *slider);
		}
		for (auto &panel : col->panels)
		{
			panel->updateRoomNotes(processor);
			for (auto &ctrl : panel->getControls())
				if (auto *slider = dynamic_cast<juce::Slider *>(ctrl->control.get()))
					showModulation(ctrl->paramId, *slider);
		}
	}
}

void GrmMonolithPluginEditor::updateMidiLabels()
{
	auto &ml = processor.getMidiLearnManager();
	const double nowMs = juce::Time::getMillisecondCounterHiRes();
	const bool learning = ml.getLearningParamIndex() >= 0;
	if (learning)
	{
		if (!midiLearnActive)
		{
			midiLearnBlinkOn = true;
			midiLearnBlinkChangedAtMs = nowMs;
		}
		else if (nowMs - midiLearnBlinkChangedAtMs >= MIDI_LEARN_BLINK_INTERVAL_MS)
		{
			midiLearnBlinkOn = !midiLearnBlinkOn;
			midiLearnBlinkChangedAtMs = nowMs;
		}
	}
	else
	{
		midiLearnBlinkOn = true;
	}
	midiLearnActive = learning;

	const auto &defs = instrument::ParameterRegistry::definitions();

	for (auto &col : columns)
	{
		for (auto &panel : col->panels)
		for (auto &ctrl : panel->getControls())
		{
			int idx = 0;
			for (size_t d = 0; d < defs.size(); ++d)
			{
				if (defs[d].id == ctrl->paramId)
				{
					idx = static_cast<int>(d);
					break;
				}
			}

			if (ml.isLearning(idx))
			{
				ctrl->label->setText(midiLearnBlinkOn ? "[ LEARN CC... ]" : "", juce::dontSendNotification);
				ctrl->label->setColour(juce::Label::textColourId, juce::Colour(palette.amber));
			}
			else
			{
				int cc = ml.getMappedCC(idx);
				if (cc >= 0)
				{
					ctrl->label->setText(ctrl->displayName() + " [CC " + juce::String(cc) + "]", juce::dontSendNotification);
					ctrl->label->setColour(juce::Label::textColourId, juce::Colour(palette.cyan));
				}
				else
				{
					ctrl->label->setText(ctrl->displayName(), juce::dontSendNotification);
					ctrl->label->setColour(juce::Label::textColourId, juce::Colour(210, 215, 220));
				}
			}
		}
	}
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
	auto shown = std::make_unique<Modal>("A new GRM Monolith is out");
	shown->setMessage("GRM Monolith " + version + " is available (this one is " + juce::String(UpdateChecker::currentVersion()) +
					  "). Its release page tells what is new and has the downloads for every system.");
	shown->addLink("Get GRM Monolith " + version, juce::URL(release.url));
	auto &again = shown->addCheckbox("Don't ask me again for this version");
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
	presetBar.requestClose([this, finish = std::move(finish)]
	{
		processor.syncPatternSound();
		finish();
	});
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
	g.fillAll(juce::Colour(palette.obsidian));
	juce::Graphics::ScopedSaveState saved(g);
	g.addTransform(contentRoot.getTransform());
	ui::drawPanelFrame(g, contentRoot.getLocalBounds().removeFromTop(PRESET_BAR_HEIGHT)
		.reduced(TOP_BAR_MARGIN, 0).toFloat());
}

void GrmMonolithPluginEditor::resized()
{
	// In full screen, give extra width to the flex layout, keeping controls uniformly scaled.
	const float scale = std::max(0.01f, std::min(getWidth() / static_cast<float>(DEFAULT_EDITOR_WIDTH),
		getHeight() / static_cast<float>(MIN_EDITOR_HEIGHT)));
	const auto *window = fullScreenButton.isVisible() ? findParentComponentOfClass<juce::DocumentWindow>() : nullptr;
	const bool fullScreen = window && window->isFullScreen();
	syncFullScreenButton(fullScreen);
	const int canvasWidth = fullScreen ? juce::roundToInt(getWidth() / scale) : DEFAULT_EDITOR_WIDTH;
	const float x = fullScreen ? 0.0f : 0.5f * (getWidth() - canvasWidth * scale);
	contentRoot.setBounds(0, 0, canvasWidth, MIN_EDITOR_HEIGHT);
	contentRoot.setTransform(juce::AffineTransform::scale(scale).translated(x, 0.0f));
	auto bounds = contentRoot.getLocalBounds();

	if (dialog != nullptr)
		dialog->setBounds(bounds);

	auto topBar = bounds.removeFromTop(PRESET_BAR_HEIGHT).reduced(TOP_BAR_MARGIN, 0);
	logo.setBounds(topBar.removeFromLeft(LOGO_WIDTH));
	if (fullScreenButton.isVisible())
		fullScreenButton.setBounds(topBar.removeFromRight(ui::HEADER_BUTTON_SIZE)
			.withSizeKeepingCentre(ui::HEADER_BUTTON_SIZE, ui::HEADER_BUTTON_SIZE));
	presetBar.setBounds(topBar);
	bounds.removeFromTop(4);

	auto sequencerArea = bounds.removeFromBottom(SEQUENCER_HEIGHT);
	sequencerComponent.setBounds(tallSequencer ? sequencerArea.withTop(sequencerArea.getBottom() - TALL_SEQUENCER_HEIGHT) : sequencerArea);

	bounds.removeFromBottom(4);

	temperament->setBounds(bounds.removeFromRight(TemperamentStrip::WIDTH + TOP_BAR_MARGIN).withTrimmedRight(TOP_BAR_MARGIN));

	juce::FlexBox columnsRow;
	columnsRow.flexDirection = juce::FlexBox::Direction::row;
	columnsRow.alignItems = juce::FlexBox::AlignItems::stretch;

	for (auto &col : columns)
	{
		juce::FlexItem item(col->container);
		item.flexGrow = col->lfoPanels.empty() ? 1.0f : 1.28f;
		item.flexShrink = 1.0f;
		item.flexBasis = 0.0f;
		item.margin = juce::FlexItem::Margin(0.0f, 1.5f, 0.0f, 1.5f);
		columnsRow.items.add(item);
	}

	columnsRow.performLayout(bounds);

	const float uniformGap = 4.0f;

	for (size_t colIdx = 0; colIdx < columns.size(); ++colIdx)
	{
		auto &col = columns[colIdx];
		auto colBounds = col->container.getLocalBounds();

		juce::FlexBox colBox;
		colBox.flexDirection = juce::FlexBox::Direction::column;
		colBox.alignItems = juce::FlexBox::AlignItems::stretch;

		if (colIdx == 0 && !col->lfoPanels.empty())
		{
			for (size_t i = 0; i < col->lfoPanels.size(); ++i)
			{
				juce::FlexItem lfoItem(*col->lfoPanels[i]);
				lfoItem.flexGrow = 1.0f;
				lfoItem.flexShrink = 1.0f;
				lfoItem.flexBasis = 0.0f;
				if (i + 1 < col->lfoPanels.size())
					lfoItem.margin = juce::FlexItem::Margin(0.0f, 0.0f, uniformGap, 0.0f);
				colBox.items.add(lfoItem);
			}
		}
		else
		{
			// each panel first gets the height of its content, then the panels share what the mixer leaves
			for (size_t i = 0; i < col->panels.size(); ++i)
			{
				juce::FlexItem panelItem(*col->panels[i]);
				panelItem.flexGrow = 1.0f;
				panelItem.flexShrink = col->mixerPanel ? 0.0f : 1.0f;
				panelItem.flexBasis = static_cast<float>(col->panels[i]->contentHeight());
				panelItem.minHeight = 80.0f;
				if (i + 1 < col->panels.size() || col->mixerPanel)
					panelItem.margin = juce::FlexItem::Margin(0.0f, 0.0f, uniformGap, 0.0f);
				colBox.items.add(panelItem);
			}

			if (col->mixerPanel)
			{
				juce::FlexItem mixItem(*col->mixerPanel);
				mixItem.flexGrow = 0.0f;
				mixItem.flexShrink = 1.0f;
				mixItem.flexBasis = MIXER_HEIGHT;
				colBox.items.add(mixItem);
			}
		}

		colBox.performLayout(colBounds);
	}
}
