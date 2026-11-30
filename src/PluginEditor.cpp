// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "models/parameters.hpp"
#include "widgets/ParamPanel.hpp"

GrmMonolithPluginEditor::GrmMonolithPluginEditor(GrmMonolithAudioProcessor& p)
	: AudioProcessorEditor(&p),
	processor(p),
	keyboard(p.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard),
	sequencerComponent(p.getSequencerData()),
	vblankAttachment(this, [this](double timestampSec) {
	updateMidiLabels();
	updateLfoAnimations(timestampSec);
		})
{
	buildColumnLayout();

	keyboard.setAvailableRange(21, 108);
	keyboard.setScrollButtonsVisible(false);
	keyboard.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour(palette.warmWhite));
	keyboard.setColour(juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour(palette.obsidian));
	keyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour(palette.amber));
	keyboard.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour(palette.emerald).withAlpha(0.25f));
	addAndMakeVisible(keyboard);

	addAndMakeVisible(sequencerComponent);

	juce::LookAndFeel::setDefaultLookAndFeel(&grm::CustomLookAndFeel::getInstance());

	setSize(1380, 840);
	setResizable(true, true);
	setResizeLimits(1200, 750, 2560, 1440);
}

GrmMonolithPluginEditor::~GrmMonolithPluginEditor()
{
	setLookAndFeel(nullptr);
}

void GrmMonolithPluginEditor::buildColumnLayout()
{
	auto& apvts = processor.getAPVTS();

	struct ColSetup {
		juce::String prefix;
		juce::String title;
		std::uint32_t colour;
		bool hasLfo;
	};

	std::vector<ColSetup> colSetups = {
		{"exc_", "EXCITER", palette.amber, false},
		{"m1_", "MODULE 1", palette.terracotta, true},
		{"m2_", "MODULE 2", palette.teal, true},
		{"m3_", "MODULE 3", palette.emerald, true},
		{"m4_", "MODULE 4", palette.mauve, true},
		{"coup_", "COUPLING & ROOM", palette.gold, false}
	};

	for (const auto& cs : colSetups)
	{
		auto col = std::make_unique<Column>();
		col->title = cs.title;

		auto panel = std::make_unique<ParamPanel>(apvts, cs.prefix, cs.title, juce::Colour(cs.colour), cs.hasLfo);
		col->panel = std::move(panel);

		col->container.addAndMakeVisible(*col->panel);
		col->container.setSize(220, 760);

		col->viewport.setViewedComponent(&col->container, false);
		col->viewport.setScrollBarsShown(false, false);
		addAndMakeVisible(col->viewport);
		columns.push_back(std::move(col));
	}
}

void GrmMonolithPluginEditor::mouseDown(const juce::MouseEvent& e)
{
	if (e.mods.isPopupMenu())
	{
		for (auto& col : columns)
		{
			if (col->panel)
			{
				for (auto& ctrl : col->panel->getControls())
				{
					if (ctrl->control->contains(ctrl->control->getLocalPoint(e.eventComponent, e.position)) ||
						ctrl->label->contains(ctrl->label->getLocalPoint(e.eventComponent, e.position)))
					{
						int idx = 0;
						const auto& defs = instrument::get_model_parameters();
						for (size_t d = 0; d < defs.size(); ++d) {
							if (defs[d].id == ctrl->paramId) { idx = static_cast<int>(d); break; }
						}
						showMidiLearnMenu(idx, ctrl->control.get());
						return;
					}
				}
			}
		}
	}
}

void GrmMonolithPluginEditor::showMidiLearnMenu(int paramIndex, juce::Component* target)
{
	auto& ml = processor.getMidiLearnManager();
	const auto& defs = instrument::get_model_parameters();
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
			auto& mLearn = processor.getMidiLearnManager();
			if (result == 1)
			{
				if (mLearn.isLearning(paramIndex)) mLearn.cancelLearn();
				else mLearn.startLearn(paramIndex);
			}
			else if (result == 2) mLearn.clearMapping(paramIndex);
			else if (result == 3) mLearn.clearAll();
			updateMidiLabels();
		});
}

void GrmMonolithPluginEditor::updateLfoAnimations(double timestampSec)
{
	auto& apvts = processor.getAPVTS();

	for (auto& col : columns)
	{
		if (!col->panel) continue;
		for (auto& ctrl : col->panel->getControls())
		{
			if (auto* slider = dynamic_cast<juce::Slider*>(ctrl->control.get()))
			{
				bool isModulated = false;
				float modVal = 0.0f;

				for (int i = 1; i <= 4; ++i)
				{
					juce::String prefix = "m" + juce::String(i) + "_";
					auto* rateParam = apvts.getRawParameterValue(prefix + "lfo_rate");
					auto* depthParam = apvts.getRawParameterValue(prefix + "lfo_depth");
					auto* targetParam = apvts.getRawParameterValue(prefix + "lfo_target");
					auto* waveParam = apvts.getRawParameterValue(prefix + "lfo_wave");

					float rate = rateParam ? rateParam->load() : 2.0f;
					float depth = depthParam ? depthParam->load() : 0.0f;
					int target = targetParam ? static_cast<int>(targetParam->load()) : 0;
					int wave = waveParam ? static_cast<int>(waveParam->load()) : 0;

					if (target == 0 || depth < 0.001f) continue;

					juce::String targetParamId = "";
					if (target == 1) targetParamId = prefix + "tension";
					else if (target == 2) targetParamId = prefix + "loss";
					else if (target == 3) targetParamId = prefix + "shape_z";
					else if (target == 4) targetParamId = prefix + "pickup";

					if (ctrl->paramId == targetParamId)
					{
						isModulated = true;
						double phase = std::fmod(timestampSec * rate, 1.0);
						double val = 0.0;

						if (wave == 0)      val = std::sin(phase * 2.0 * 3.141592653589793);
						else if (wave == 1) val = 2.0 * std::abs(2.0 * phase - 1.0) - 1.0;
						else if (wave == 2) val = 2.0 * (phase - 0.5);
						else if (wave == 3) val = (phase < 0.5) ? 1.0 : -1.0;
						else                val = std::sin(phase * 13.0) * std::cos(phase * 19.0);

						modVal = static_cast<float>(val * depth * 0.35);
						break;
					}
				}

				bool oldMod = static_cast<bool>(slider->getProperties().getWithDefault(grm::CustomLookAndFeel::getInstance().getModActivePropertyId(), false));
				slider->getProperties().set(grm::CustomLookAndFeel::getInstance().getModActivePropertyId(), isModulated);
				slider->getProperties().set(grm::CustomLookAndFeel::getInstance().getModAmountPropertyId(), modVal);

				if (isModulated || oldMod)
					slider->repaint();
			}
		}
	}
}

void GrmMonolithPluginEditor::updateMidiLabels()
{
	auto& ml = processor.getMidiLearnManager();
	static bool blink = false;
	blink = !blink;

	const auto& defs = instrument::get_model_parameters();

	for (auto& col : columns)
	{
		if (!col->panel) continue;
		for (auto& ctrl : col->panel->getControls())
		{
			int idx = 0;
			for (size_t d = 0; d < defs.size(); ++d) {
				if (defs[d].id == ctrl->paramId) { idx = static_cast<int>(d); break; }
			}

			if (ml.isLearning(idx))
			{
				ctrl->label->setText(blink ? "[ LEARN CC... ]" : "", juce::dontSendNotification);
				ctrl->label->setColour(juce::Label::textColourId, juce::Colour(palette.amber));
			}
			else
			{
				int cc = ml.getMappedCC(idx);
				if (cc >= 0)
				{
					ctrl->label->setText(ctrl->baseName + " [CC " + juce::String(cc) + "]", juce::dontSendNotification);
					ctrl->label->setColour(juce::Label::textColourId, juce::Colour(palette.cyan));
				}
				else
				{
					ctrl->label->setText(ctrl->baseName, juce::dontSendNotification);
					ctrl->label->setColour(juce::Label::textColourId, juce::Colour(210, 215, 220));
				}
			}
		}
	}
}

void GrmMonolithPluginEditor::paint(juce::Graphics& g)
{
	g.fillAll(juce::Colour(palette.obsidian));
}

void GrmMonolithPluginEditor::resized()
{
	auto bounds = getLocalBounds();
	layoutBottomPanels(bounds);

	juce::FlexBox columnsRow;
	columnsRow.flexDirection = juce::FlexBox::Direction::row;
	columnsRow.alignItems = juce::FlexBox::AlignItems::stretch;

	for (auto& col : columns)
	{
		juce::FlexItem item(col->viewport);
		item.flexGrow = 1.0f;
		item.flexShrink = 1.0f;
		item.flexBasis = 0.0f;
		item.margin = juce::FlexItem::Margin(2.0f);
		columnsRow.items.add(item);
	}

	columnsRow.performLayout(bounds);

	for (auto& col : columns)
	{
		const int viewWidth = col->viewport.getWidth();
		col->container.setSize(viewWidth, bounds.getHeight());
		if (col->panel)
			col->panel->setBounds(col->container.getLocalBounds());
	}
}

void GrmMonolithPluginEditor::layoutBottomPanels(juce::Rectangle<int>& bounds)
{
	auto keyboardArea = bounds.removeFromBottom(70);
	keyboard.setBounds(keyboardArea);
	const int numWhiteKeys = 52;
	keyboard.setKeyWidth(static_cast<float>(keyboardArea.getWidth()) / static_cast<float>(numWhiteKeys));

	auto sequencerArea = bounds.removeFromBottom(185);
	sequencerComponent.setBounds(sequencerArea);
}