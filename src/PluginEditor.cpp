// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "models/parameters.hpp"

GrmMonolithPluginEditor::GrmMonolithPluginEditor(GrmMonolithAudioProcessor& p)
	: AudioProcessorEditor(&p),
	processor(p),
	keyboard(p.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard),
	sequencerComponent(p.getSequencerData())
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

	startTimerHz(15);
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
	const auto& defs = instrument::get_model_parameters();

	const std::vector<std::pair<juce::String, juce::String>> colDefs = {
		{"exc_", "EXCITER"},
		{"m1_", "MODULE 1"},
		{"m2_", "MODULE 2"},
		{"m3_", "MODULE 3"},
		{"m4_", "MODULE 4"},
		{"coup_", "COUPLING & ROOM"}
	};

	for (const auto& cDef : colDefs)
	{
		auto col = std::make_unique<Column>();
		col->title = cDef.second;
		col->viewport.setViewedComponent(&col->container, false);
		col->viewport.setScrollBarsShown(true, false);
		addAndMakeVisible(col->viewport);
		columns.push_back(std::move(col));
	}

	auto& apvts = processor.getAPVTS();

	int globalParamIdx = 0;

	for (const auto& def : defs)
	{
		int targetCol = 5;
		if (def.id.rfind("exc_", 0) == 0)
			targetCol = 0;
		else if (def.id.rfind("m1_", 0) == 0)
			targetCol = 1;
		else if (def.id.rfind("m2_", 0) == 0)
			targetCol = 2;
		else if (def.id.rfind("m3_", 0) == 0)
			targetCol = 3;
		else if (def.id.rfind("m4_", 0) == 0)
			targetCol = 4;

		auto& col = columns[static_cast<size_t>(targetCol)];

		auto pCtrl = std::make_unique<ParamControl>();
		pCtrl->paramIndex = globalParamIdx++;
		pCtrl->baseName = def.name;

		pCtrl->label = std::make_unique<juce::Label>("", def.name);
		pCtrl->label->setFont(juce::FontOptions(12.0f, juce::Font::bold));
		pCtrl->label->setJustificationType(juce::Justification::centred);
		pCtrl->label->setColour(juce::Label::textColourId, juce::Colour(210, 215, 220));
		pCtrl->label->addMouseListener(this, true);
		col->container.addAndMakeVisible(*pCtrl->label);

		if (def.type == grm::ParamType::Choice)
		{
			auto combo = std::make_unique<juce::ComboBox>();
			for (int i = 0; i < static_cast<int>(def.choices.size()); ++i)
			{
				combo->addItem(def.choices[i], i + 1);
			}
			pCtrl->comboAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, def.id, *combo);
			col->container.addAndMakeVisible(*combo);
			pCtrl->control = std::move(combo);
		}
		else if (def.type == grm::ParamType::Bool)
		{
			auto btn = std::make_unique<juce::ToggleButton>(def.name);
			pCtrl->buttonAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, def.id, *btn);
			col->container.addAndMakeVisible(*btn);
			pCtrl->control = std::move(btn);
		}
		else
		{
			const auto knobColour = juce::Colour(getColumnKnobColour(static_cast<size_t>(targetCol), palette));
			const juce::String unitCopy = def.unit;

			auto slider = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
			slider->setColour(juce::Slider::rotarySliderFillColourId, knobColour);
			slider->textFromValueFunction = [unitCopy](double v)
				{
					return formatCompactSliderValue(v, unitCopy);
				};
			slider->updateText();

			pCtrl->sliderAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, def.id, *slider);
			col->container.addAndMakeVisible(*slider);
			pCtrl->control = std::move(slider);
		}

		pCtrl->control->addMouseListener(this, true);
		col->controls.push_back(std::move(pCtrl));
	}
}

void GrmMonolithPluginEditor::mouseDown(const juce::MouseEvent& e)
{
	if (e.mods.isPopupMenu())
	{
		for (auto& col : columns)
		{
			for (auto& ctrl : col->controls)
			{
				if (ctrl->control->contains(ctrl->control->getLocalPoint(e.eventComponent, e.position)) ||
					ctrl->label->contains(ctrl->label->getLocalPoint(e.eventComponent, e.position)))
				{
					showMidiLearnMenu(ctrl->paramIndex, ctrl->control.get());
					return;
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
	{
		menu.addItem(1, "Cancel MIDI Learn");
	}
	else
	{
		menu.addItem(1, "MIDI Learn");
	}

	int currentCC = ml.getMappedCC(paramIndex);
	if (currentCC >= 0)
	{
		menu.addItem(2, "Unmap CC " + juce::String(currentCC));
	}

	menu.addSeparator();
	menu.addItem(3, "Clear All MIDI Mappings");

	menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target),
		[this, paramIndex](int result)
		{
			auto& mLearn = processor.getMidiLearnManager();
			if (result == 1)
			{
				if (mLearn.isLearning(paramIndex))
					mLearn.cancelLearn();
				else
					mLearn.startLearn(paramIndex);
			}
			else if (result == 2)
			{
				mLearn.clearMapping(paramIndex);
			}
			else if (result == 3)
			{
				mLearn.clearAll();
			}
			updateMidiLabels();
		});
}

void GrmMonolithPluginEditor::timerCallback()
{
	updateMidiLabels();
}

void GrmMonolithPluginEditor::updateMidiLabels()
{
	auto& ml = processor.getMidiLearnManager();
	static bool blink = false;
	blink = !blink;

	for (auto& col : columns)
	{
		for (auto& ctrl : col->controls)
		{
			int idx = ctrl->paramIndex;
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

	auto bounds = getLocalBounds();
	bounds.removeFromBottom(285);
	const int colWidth = bounds.getWidth() / static_cast<int>(columns.size());
	constexpr int headerHeight = 30;

	for (int i = 0; i < static_cast<int>(columns.size()); ++i)
	{
		auto fullColArea = juce::Rectangle<int>(i * colWidth, 0, colWidth, bounds.getHeight());
		auto headerArea = fullColArea.removeFromTop(headerHeight);

		g.setColour(juce::Colour(palette.charcoal));
		g.fillRect(headerArea);
		g.setColour(juce::Colour(palette.darkGrey));
		g.drawRect(headerArea);

		g.setColour(juce::Colour(palette.warmWhite));
		g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
		g.drawText(columns[static_cast<size_t>(i)]->title, headerArea, juce::Justification::centred);

		g.setColour(juce::Colour(palette.charcoalLight));
		g.drawRect(fullColArea.toFloat(), 1.0f);
	}
}

void GrmMonolithPluginEditor::resized()
{
	auto bounds = getLocalBounds();

	auto keyboardArea = bounds.removeFromBottom(80);
	keyboard.setBounds(keyboardArea);
	const int numWhiteKeys = 52;
	keyboard.setKeyWidth(static_cast<float>(keyboardArea.getWidth()) / static_cast<float>(numWhiteKeys));

	auto sequencerArea = bounds.removeFromBottom(190);
	sequencerComponent.setBounds(sequencerArea);

	constexpr int headerHeight = 30;
	bounds.removeFromTop(headerHeight);

	constexpr int columnPadding = 8;
	constexpr int rowGap = 6;
	constexpr int colGap = 6;
	constexpr int boolHeight = 28;
	constexpr int sliderHeight = 64;
	constexpr int comboHeight = 26;
	constexpr int labelHeight = 18;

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
		const int contentWidth = juce::jmax(0, viewWidth - columnPadding * 2);

		enum class BlockKind
		{
			ComboFull,
			BoolPair,
			SliderPair
		};

		struct LayoutBlock
		{
			BlockKind kind = BlockKind::ComboFull;
			int height = 0;
			ParamControl* first = nullptr;
			ParamControl* second = nullptr;
		};

		std::vector<LayoutBlock> blocks;
		std::vector<ParamControl*> pendingBools;
		std::vector<ParamControl*> pendingSliders;

		auto flushBools = [&]()
			{
				for (size_t idx = 0; idx < pendingBools.size(); idx += 2)
				{
					LayoutBlock block;
					block.kind = BlockKind::BoolPair;
					block.height = boolHeight;
					block.first = pendingBools[idx];
					block.second = (idx + 1 < pendingBools.size()) ? pendingBools[idx + 1] : nullptr;
					blocks.push_back(block);
				}
				pendingBools.clear();
			};

		auto flushSliders = [&]()
			{
				for (size_t idx = 0; idx < pendingSliders.size(); idx += 2)
				{
					LayoutBlock block;
					block.kind = BlockKind::SliderPair;
					block.height = labelHeight + 2 + sliderHeight;
					block.first = pendingSliders[idx];
					block.second = (idx + 1 < pendingSliders.size()) ? pendingSliders[idx + 1] : nullptr;
					blocks.push_back(block);
				}
				pendingSliders.clear();
			};

		for (auto& ctrlPtr : col->controls)
		{
			auto* ctrl = ctrlPtr.get();
			if (dynamic_cast<juce::ToggleButton*>(ctrl->control.get()) != nullptr)
			{
				flushSliders();
				pendingBools.push_back(ctrl);
			}
			else if (dynamic_cast<juce::Slider*>(ctrl->control.get()) != nullptr)
			{
				flushBools();
				pendingSliders.push_back(ctrl);
			}
			else
			{
				flushBools();
				flushSliders();

				LayoutBlock block;
				block.kind = BlockKind::ComboFull;
				block.height = labelHeight + 2 + comboHeight;
				block.first = ctrl;
				blocks.push_back(block);
			}
		}
		flushBools();
		flushSliders();

		juce::FlexBox columnBox;
		columnBox.flexDirection = juce::FlexBox::Direction::column;
		columnBox.alignItems = juce::FlexBox::AlignItems::stretch;

		int totalHeight = columnPadding * 2;
		for (size_t i = 0; i < blocks.size(); ++i)
		{
			totalHeight += blocks[i].height;
			if (i + 1 < blocks.size())
				totalHeight += rowGap;
		}
		totalHeight += 16;

		col->container.setSize(viewWidth, juce::jmax(col->viewport.getHeight(), totalHeight));

		juce::OwnedArray<juce::Component> rowHolders;
		for (size_t i = 0; i < blocks.size(); ++i)
		{
			auto* holder = new juce::Component();
			holder->setSize(contentWidth, blocks[i].height);
			rowHolders.add(holder);

			juce::FlexItem rowItem(*holder);
			rowItem.height = static_cast<float>(blocks[i].height);
			if (i + 1 < blocks.size())
				rowItem.margin = juce::FlexItem::Margin(0.0f, 0.0f, static_cast<float>(rowGap), 0.0f);
			columnBox.items.add(rowItem);
		}

		auto innerBounds = col->container.getLocalBounds().reduced(columnPadding, columnPadding);
		columnBox.performLayout(innerBounds);

		const float halfWidth = static_cast<float>(juce::jmax(0, contentWidth - colGap)) * 0.5f;

		for (size_t i = 0; i < blocks.size(); ++i)
		{
			const auto& block = blocks[i];
			const auto blockArea = rowHolders[static_cast<int>(i)]->getBounds();

			if (block.kind == BlockKind::BoolPair)
			{
				juce::FlexBox boolRow;
				boolRow.flexDirection = juce::FlexBox::Direction::row;
				boolRow.alignItems = juce::FlexBox::AlignItems::stretch;

				juce::FlexItem leftItem(*block.first->control);
				leftItem.width = halfWidth;
				leftItem.margin = juce::FlexItem::Margin(0.0f, static_cast<float>(colGap), 0.0f, 0.0f);
				boolRow.items.add(leftItem);

				if (block.second != nullptr)
				{
					juce::FlexItem rightItem(*block.second->control);
					rightItem.width = halfWidth;
					boolRow.items.add(rightItem);
				}
				else
				{
					juce::FlexItem spacer;
					spacer.width = halfWidth;
					boolRow.items.add(spacer);
				}

				boolRow.performLayout(blockArea);
			}
			else if (block.kind == BlockKind::SliderPair)
			{
				juce::FlexBox sliderRow;
				sliderRow.flexDirection = juce::FlexBox::Direction::row;
				sliderRow.alignItems = juce::FlexBox::AlignItems::stretch;

				auto buildCell = [&](ParamControl* pCtrl, float rightMargin)
					{
						auto* cell = new juce::Component();
						cell->setSize(static_cast<int>(halfWidth), block.height);
						rowHolders.add(cell);

						juce::FlexBox cellBox;
						cellBox.flexDirection = juce::FlexBox::Direction::column;
						cellBox.alignItems = juce::FlexBox::AlignItems::stretch;

						juce::FlexItem lblItem(*pCtrl->label);
						lblItem.height = static_cast<float>(labelHeight);
						lblItem.margin = juce::FlexItem::Margin(0.0f, 0.0f, 2.0f, 0.0f);
						cellBox.items.add(lblItem);

						juce::FlexItem sldItem(*pCtrl->control);
						sldItem.height = static_cast<float>(sliderHeight);
						cellBox.items.add(sldItem);

						juce::FlexItem item(*cell);
						item.width = halfWidth;
						item.margin = juce::FlexItem::Margin(0.0f, rightMargin, 0.0f, 0.0f);
						sliderRow.items.add(item);

						return std::make_pair(cell, cellBox);
					};

				auto leftCell = buildCell(block.first, static_cast<float>(colGap));
				if (block.second != nullptr)
				{
					auto rightCell = buildCell(block.second, 0.0f);
					sliderRow.performLayout(blockArea);
					leftCell.second.performLayout(leftCell.first->getBounds());
					rightCell.second.performLayout(rightCell.first->getBounds());
				}
				else
				{
					juce::FlexItem spacer;
					spacer.width = halfWidth;
					sliderRow.items.add(spacer);
					sliderRow.performLayout(blockArea);
					leftCell.second.performLayout(leftCell.first->getBounds());
				}
			}
			else
			{
				juce::FlexBox singleFieldBox;
				singleFieldBox.flexDirection = juce::FlexBox::Direction::column;
				singleFieldBox.alignItems = juce::FlexBox::AlignItems::stretch;

				juce::FlexItem labelItem(*block.first->label);
				labelItem.height = static_cast<float>(labelHeight);
				labelItem.margin = juce::FlexItem::Margin(0.0f, 0.0f, 2.0f, 0.0f);
				singleFieldBox.items.add(labelItem);

				juce::FlexItem ctrlItem(*block.first->control);
				ctrlItem.height = static_cast<float>(comboHeight);
				singleFieldBox.items.add(ctrlItem);

				singleFieldBox.performLayout(blockArea);
			}
		}
	}
}