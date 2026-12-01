// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "models/parameters.hpp"

GrmMonolithPluginEditor::GrmMonolithPluginEditor(GrmMonolithAudioProcessor& p)
	: AudioProcessorEditor(&p),
	processor(p),
	sequencerComponent(p.getSequencerData()),
	vblankAttachment(this, [this](double timestampSec) {
	updateMidiLabels();
	updateLfoAnimations(timestampSec);
		})
{
	buildColumnLayout();
	addAndMakeVisible(sequencerComponent);

	juce::LookAndFeel::setDefaultLookAndFeel(&grm::CustomLookAndFeel::getInstance());

	// Hauteur optimisée sans clavier (760 px de haut)
	setSize(1380, 760);
	setResizable(true, true);
	setResizeLimits(1200, 680, 2560, 1440);
}

GrmMonolithPluginEditor::~GrmMonolithPluginEditor()
{
	setLookAndFeel(nullptr);
}

void GrmMonolithPluginEditor::buildColumnLayout()
{
	auto& apvts = processor.getAPVTS();

	// Colonne 0 : LES 4 LFOS EMPILÉS (à la place d'Exciter et du SVG)
	{
		auto colLfo = std::make_unique<Column>();
		colLfo->title = "LFO MODULATORS";

		colLfo->lfoPanels.push_back(std::make_unique<LfoComponent>(apvts, "m1_", "LFO ALPHA", juce::Colour(palette.terracotta)));
		colLfo->lfoPanels.push_back(std::make_unique<LfoComponent>(apvts, "m2_", "LFO BETA", juce::Colour(palette.teal)));
		colLfo->lfoPanels.push_back(std::make_unique<LfoComponent>(apvts, "m3_", "LFO GAMMA", juce::Colour(palette.emerald)));
		colLfo->lfoPanels.push_back(std::make_unique<LfoComponent>(apvts, "m4_", "LFO DELTA", juce::Colour(palette.mauve)));

		for (auto& lfo : colLfo->lfoPanels)
			colLfo->container.addAndMakeVisible(*lfo);

		addAndMakeVisible(colLfo->container);
		columns.push_back(std::move(colLfo));
	}

	// Colonnes 1 à 4 : MODULES ALPHA, BETA, GAMMA, DELTA
	struct ModSetup {
		juce::String prefix;
		juce::String title;
		std::uint32_t colour;
	};

	std::vector<ModSetup> modSetups = {
		{"m1_", "ALPHA", palette.terracotta},
		{"m2_", "BETA", palette.teal},
		{"m3_", "GAMMA", palette.emerald},
		{"m4_", "DELTA", palette.mauve}
	};

	for (const auto& ms : modSetups)
	{
		auto col = std::make_unique<Column>();
		col->title = ms.title;

		auto mainPanel = std::make_unique<ParamPanel>(apvts, ms.prefix, ms.title, juce::Colour(ms.colour));
		col->mainPanel = std::move(mainPanel);
		col->container.addAndMakeVisible(*col->mainPanel);

		addAndMakeVisible(col->container);
		columns.push_back(std::move(col));
	}

	// Colonne 5 : COUPLING & ROOM + LOGO MONOLITH EN BAS
	{
		auto colCoup = std::make_unique<Column>();
		colCoup->title = "COUPLING & ROOM";

		auto coupPanel = std::make_unique<ParamPanel>(apvts, "coup_", "COUPLING & ROOM", juce::Colour(palette.gold));
		colCoup->mainPanel = std::move(coupPanel);
		colCoup->container.addAndMakeVisible(*colCoup->mainPanel);

		colCoup->logoPanel = std::make_unique<LogoPanel>("GRM Monolith");
		colCoup->container.addAndMakeVisible(*colCoup->logoPanel);

		addAndMakeVisible(colCoup->container);
		columns.push_back(std::move(colCoup));
	}
}

void GrmMonolithPluginEditor::mouseDown(const juce::MouseEvent& e)
{
	if (e.mods.isPopupMenu())
	{
		for (auto& col : columns)
		{
			if (col->mainPanel)
			{
				for (auto& ctrl : col->mainPanel->getControls())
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
		if (!col->mainPanel) continue;
		for (auto& ctrl : col->mainPanel->getControls())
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
		if (!col->mainPanel) continue;
		for (auto& ctrl : col->mainPanel->getControls())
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

	// Le séquenceur est collé directement tout en bas (plus de clavier)
	auto sequencerArea = bounds.removeFromBottom(185);
	sequencerComponent.setBounds(sequencerArea);

	bounds.removeFromBottom(4); // Marge uniforme au-dessus du séquenceur

	juce::FlexBox columnsRow;
	columnsRow.flexDirection = juce::FlexBox::Direction::row;
	columnsRow.alignItems = juce::FlexBox::AlignItems::stretch;

	for (auto& col : columns)
	{
		juce::FlexItem item(col->container);
		item.flexGrow = 1.0f;
		item.flexShrink = 1.0f;
		item.flexBasis = 0.0f;
		item.margin = juce::FlexItem::Margin(0.0f, 1.5f, 0.0f, 1.5f);
		columnsRow.items.add(item);
	}

	columnsRow.performLayout(bounds);

	for (size_t colIdx = 0; colIdx < columns.size(); ++colIdx)
	{
		auto& col = columns[colIdx];
		const int viewWidth = col->container.getWidth();
		int contentWidth = viewWidth;

		int y = 0;
		int gap = 4;

		// Colonne 0 : Placement des 4 LFOs empilés
		if (colIdx == 0 && !col->lfoPanels.empty())
		{
			int lfoCardHeight = (bounds.getHeight() - (3 * gap)) / 4;
			for (auto& lfo : col->lfoPanels)
			{
				lfo->setBounds(0, y, contentWidth, lfoCardHeight);
				y += lfoCardHeight + gap;
			}
		}
		else
		{
			if (col->mainPanel)
			{
				int mainH = bounds.getHeight();
				if (col->logoPanel)
					mainH = bounds.getHeight() - 140 - gap;

				col->mainPanel->setBounds(0, y, contentWidth, mainH);
				y += mainH + gap;
			}

			if (col->logoPanel)
			{
				int logoH = bounds.getHeight() - y;
				col->logoPanel->setBounds(0, y, contentWidth, logoH);
			}
		}
	}
}