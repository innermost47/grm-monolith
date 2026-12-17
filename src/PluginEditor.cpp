// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/ModuleControls.h"
#include "core/ParameterRegistry.h"
#include "models/LfoParams.hpp"

GrmMonolithPluginEditor::GrmMonolithPluginEditor(GrmMonolithAudioProcessor &p)
	: AudioProcessorEditor(&p),
	  processor(p),
	  sequencerComponent(p.getSequencerData(), p.edits(), p.isHostDriven(), makeExciterAccess(p.getAPVTS()),
						 p.getAPVTS().getRawParameterValue(instrument::SEQ_MIDI_MODE_ID)),
	  patternSelector(p.getSequencerData(), p.edits(), p.getAPVTS()),
	  presetBar(p.getPresetManager(), p.edits(), [this](std::unique_ptr<Modal> shown)
				{ presentDialog(std::move(shown)); }),
	  vblankAttachment(this, [this](double timestampSec)
					   {
	updateMidiLabels();
	updateLfoAnimations(timestampSec);
	refreshDialog(); })
{
	buildColumnLayout();
	addAndMakeVisible(presetBar);
	addAndMakeVisible(logo);
	addAndMakeVisible(sequencerComponent);
	sequencerComponent.setHeaderCentre(patternSelector);
	patternSelector.onPatternsChanged = [this]
	{
		processor.syncPatternSound();
		sequencerComponent.repaint();
	};

	juce::LookAndFeel::setDefaultLookAndFeel(&grm::CustomLookAndFeel::getInstance());

	setSize(1380, MIN_EDITOR_HEIGHT);
	setResizable(true, true);
	setResizeLimits(1200, MIN_EDITOR_HEIGHT, 2560, 1440);
	setWantsKeyboardFocus(true);
}

bool GrmMonolithPluginEditor::keyPressed(const juce::KeyPress &key)
{
	if (dialog && !dialog->isDismissed())
		return true;
	const auto command = juce::ModifierKeys::commandModifier;
	if (key == juce::KeyPress('S', command, 0))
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
	auto controlLabel = [&apvts](int track, const char *suffix)
	{
		const juce::String prefix(instrument::ParameterRegistry::modulePrefix(track));
		const auto read = [&apvts, &prefix](const char *parameter, float fallback)
		{
			if (const auto *value = apvts.getRawParameterValue(prefix + parameter))
				return value->load();
			return fallback;
		};
		const int geom = static_cast<int>(std::lround(read("geom", 0.0f)));
		const int exciter = static_cast<int>(std::lround(read("exciter", 0.0f)));
		const bool keytrack = read("keytrack", 1.0f) >= 0.5f;
		return juce::String(instrument::ModuleControls::view(suffix, geom, exciter, keytrack).label);
	};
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

		colLfo->lfoPanels.push_back(std::make_unique<LfoComponent>(apvts, "m1_", "LFO ALPHA", juce::Colour(palette.terracotta), rightClickCb));
		colLfo->lfoPanels.push_back(std::make_unique<LfoComponent>(apvts, "m2_", "LFO BETA", juce::Colour(palette.teal), rightClickCb));
		colLfo->lfoPanels.push_back(std::make_unique<LfoComponent>(apvts, "m3_", "LFO GAMMA", juce::Colour(palette.emerald), rightClickCb));
		colLfo->lfoPanels.push_back(std::make_unique<LfoComponent>(apvts, "m4_", "LFO DELTA", juce::Colour(palette.mauve), rightClickCb));

		for (auto &lfo : colLfo->lfoPanels)
			colLfo->container.addAndMakeVisible(*lfo);

		addAndMakeVisible(colLfo->container);
		columns.push_back(std::move(colLfo));
	}

	struct ModSetup
	{
		juce::String prefix;
		juce::String title;
		std::uint32_t colour;
	};

	const auto &names = instrument::MODULE_NAMES;
	const auto title = [&names](int module)
	{ return juce::String(names[module]).toUpperCase(); };

	const std::vector<ModSetup> modSetups = {
		{"m1_", title(0), palette.terracotta},
		{"m2_", title(1), palette.teal},
		{"m3_", title(2), palette.emerald},
		{"m4_", title(3), palette.mauve}};

	for (const auto &ms : modSetups)
	{
		auto col = std::make_unique<Column>();
		col->title = ms.title;

		col->panels.push_back(std::make_unique<ParamPanel>(apvts, ms.prefix, ms.title, juce::Colour(ms.colour),
														   ParamPanel::moduleSections(ms.prefix), rightClickCb));

		addAndMakeVisible(col->container);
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
		colRight->mixerPanel = std::make_unique<MixerPanel>(apvts, processor);
		colRight->container.addAndMakeVisible(*colRight->mixerPanel);

		addAndMakeVisible(colRight->container);
		columns.push_back(std::move(colRight));
	}

	for (auto &col : columns)
		for (auto &panel : col->panels)
			col->container.addAndMakeVisible(*panel);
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
	for (auto &col : columns)
	{
		if (col->mixerPanel)
		{
			col->mixerPanel->updateMeters();
			for (const auto &[paramId, slider] : col->mixerPanel->modulatableSliders())
				showModulation(paramId, *slider, timestampSec);
		}
		for (auto &panel : col->panels)
		{
			panel->updateRoomNotes(processor);
			for (auto &ctrl : panel->getControls())
				if (auto *slider = dynamic_cast<juce::Slider *>(ctrl->control.get()))
					showModulation(ctrl->paramId, *slider, timestampSec);
		}
	}
}

// The LFO's swing around a knob it modulates (any module's LFO may target it).
void GrmMonolithPluginEditor::showModulation(const juce::String &paramId, juce::Slider &slider, double timestampSec)
{
	auto &apvts = processor.getAPVTS();
	const int moduleCount = slider.isEnabled() ? instrument::NUM_MODULES : 0;
	for (int i = 1; i <= moduleCount; ++i)
	{
		juce::String prefix = "m" + juce::String(i) + "_";
		auto *rateParam = apvts.getRawParameterValue(prefix + "lfo_rate");
		auto *depthParam = apvts.getRawParameterValue(prefix + "lfo_depth");
		auto *targetParam = apvts.getRawParameterValue(prefix + "lfo_target");
		auto *waveParam = apvts.getRawParameterValue(prefix + "lfo_wave");
		auto *keyboardParam = apvts.getRawParameterValue(prefix + "keyboard");
		auto *syncParam = apvts.getRawParameterValue(prefix + "lfo_sync");
		auto *divisionParam = apvts.getRawParameterValue(prefix + "lfo_sync_division");

		float rate = rateParam ? rateParam->load() : 2.0f;
		const bool syncToBpm = syncParam && syncParam->load() >= 0.5f;
		if (syncToBpm)
		{
			const int division = divisionParam ? static_cast<int>(std::lround(divisionParam->load())) : 5;
			rate = static_cast<float>(instrument::lfoSyncRateHz(division, processor.getSequencerData().bpm.load()));
		}
		float depth = depthParam ? depthParam->load() : 0.0f;
		int target = targetParam ? static_cast<int>(targetParam->load()) : 0;
		int wave = waveParam ? static_cast<int>(waveParam->load()) : 0;

		const bool keyboardEnabled = keyboardParam == nullptr || keyboardParam->load() >= 0.5f;
		if (!keyboardEnabled || target == 0 || depth <= instrument::LFO_MIN_DEPTH)
			continue;

		const juce::String targetParamId = prefix + juce::String(instrument::ParameterRegistry::lfoTargetSuffix(target));

		if (paramId == targetParamId)
		{
			double phase = std::fmod(timestampSec * rate, 1.0);
			double val = 0.0;

			if (wave == 0)
				val = std::sin(phase * 2.0 * 3.141592653589793);
			else if (wave == 1)
				val = 2.0 * std::abs(2.0 * phase - 1.0) - 1.0;
			else if (wave == 2)
				val = 2.0 * (phase - 0.5);
			else if (wave == 3)
				val = (phase < 0.5) ? 1.0 : -1.0;
			else
				val = std::sin(phase * 13.0) * std::cos(phase * 19.0);

			grm::CustomLookAndFeel::setModulation(slider, static_cast<float>(val * depth * 0.35));
			return;
		}
	}

	grm::CustomLookAndFeel::setModulation(slider, std::nullopt);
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
	dialog->show(*this);
}

void GrmMonolithPluginEditor::paint(juce::Graphics &g)
{
	g.fillAll(juce::Colour(palette.obsidian));
	// the logo and the presets share one bar, framed like every panel
	ui::drawPanelFrame(g, getLocalBounds().removeFromTop(PRESET_BAR_HEIGHT).reduced(TOP_BAR_MARGIN, 0).toFloat());
}

void GrmMonolithPluginEditor::resized()
{
	auto bounds = getLocalBounds();

	if (dialog != nullptr)
		dialog->setBounds(bounds);

	auto topBar = bounds.removeFromTop(PRESET_BAR_HEIGHT).reduced(TOP_BAR_MARGIN, 0);
	logo.setBounds(topBar.removeFromLeft(LOGO_WIDTH));
	presetBar.setBounds(topBar);
	bounds.removeFromTop(4);

	auto sequencerArea = bounds.removeFromBottom(SEQUENCER_HEIGHT);
	sequencerComponent.setBounds(sequencerArea);

	bounds.removeFromBottom(4);

	juce::FlexBox columnsRow;
	columnsRow.flexDirection = juce::FlexBox::Direction::row;
	columnsRow.alignItems = juce::FlexBox::AlignItems::stretch;

	for (auto &col : columns)
	{
		juce::FlexItem item(col->container);
		item.flexGrow = 1.0f;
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
