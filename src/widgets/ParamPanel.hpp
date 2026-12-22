// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/MouthConstants.hpp"
#include <limits>
#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>
#include "../core/ParameterRegistry.h"
#include "../core/StringBridgeConstants.hpp"
#include "../models/ui.hpp"
#include "../models/ExciterType.hpp"
#include "../core/VocalConstants.hpp"
#include "AnalogSwitch.h"
#include "IconButton.h"
#include "IconChoiceSelector.h"
#include "ModuleControlWatcher.h"
#include "ModulePowerSwitch.h"
#include "RoomModeWatcher.h"
#include "RoomKeyView.h"
#include "SectionDivider.h"
#include "TuneSlider.h"

// A module (or the room) as a front panel: sections titled like an analog synth, choices as rows of icons
// (the label names the selected one), switches, knobs in three columns. A module's knobs are named for its body
// and exciter, and greyed where turning them is not heard (ModuleControls).
class ParamPanel : public juce::Component
{
public:
	struct SectionSpec
	{
		juce::String title;
		std::vector<std::pair<juce::String, juce::String>> parameters; // id, label ("" = registry name)
	};

	ParamPanel(juce::AudioProcessorValueTreeState &apvts,
			   const juce::String &prefix,
			   const juce::String &title,
			   juce::Colour accentColour,
			   std::vector<SectionSpec> sectionSpecs,
			   std::function<void(const juce::String &, juce::Component *)> rightClickCb = {})
		: apvtsRef(apvts), modPrefix(prefix), moduleTitle(title), headerColour(accentColour), onRightClick(rightClickCb),
		  watcher(apvts, prefix, [this]
				  { updateEnabledStates(); })
	{
		for (const auto &spec : sectionSpecs)
		{
			Section section;
			section.title = spec.title;
			section.divider = std::make_unique<SectionDivider>(spec.title, accentColour);
			addAndMakeVisible(*section.divider);
			for (const auto &[id, label] : spec.parameters)
			{
				if (const auto *def = findDefinition(id))
				{
					addControl(apvts, *def, label.isEmpty() ? juce::String(def->name) : label, accentColour);
					section.members.push_back(controls.back().get());
				}
			}
			sections.push_back(std::move(section));
		}

		for (auto &c : controls)
			if (c->paramId == instrument::ROOM_KEY_DEPTH_ID)
			{
				roomView = std::make_unique<RoomKeyView>(apvts);
				addAndMakeVisible(*roomView);
				roomMode = std::make_unique<RoomModeWatcher>(apvts, [this](bool heard, bool keyed)
				{
					roomView->setEnabled(keyed);
					for (auto &item : controls)
					{
						const bool ofKeys = item->paramId == instrument::ROOM_KEY_DEPTH_ID || item->paramId == instrument::ROOM_KEY_PHASE_ID;
						item->control->setEnabled(ofKeys ? keyed : heard);
						item->label->setEnabled(ofKeys ? keyed : heard);
					}
				});
				power.setTooltip("Switch the room off: every module leaves dry.");
				power.setClickingTogglesState(true);
				power.setColour(juce::TextButton::buttonOnColourId, juce::Colour(ui::defaultPalette.gold));
				power.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::defaultPalette.obsidian));
				addAndMakeVisible(power);
				powerLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, instrument::ROOM_ON_ID, power);
			}
		bodyOptions.setName(prefix + "settings");
		addChildComponent(bodyOptions);
		if (watcher.isModule())
		{
			modulePower = std::make_unique<ModulePowerSwitch>(apvts, prefix, accentColour);
			modulePower->addMouseListener(this, true);
			addAndMakeVisible(*modulePower);
		}
		addChildComponent(sourceOptions);
		addChildComponent(page);
		page.onClick = [this]
		{
			showBodyRow = !showBodyRow;
			resized();
		};
		updateEnabledStates();
	}

	void updateRoomNotes(const GrmMonolithAudioProcessor &processor)
	{
		if (roomView)
			roomView->updateNotes(processor);
	}

	static std::vector<SectionSpec> roomSections()
	{
		return {{"", {{instrument::ROOM_KEY_ID, "Key Dist"}, {"coup_room", "Size"}, {"coup_walls", ""}, {"coup_floor", ""},
					  {"coup_ceiling", ""}, {"coup_furnish", "Furnish"}, {instrument::ROOM_KEY_PHASE_ID, ""},
					  {instrument::ROOM_KEY_DEPTH_ID, ""}}}};
	}

	// The standard sections of a module panel.
	static std::vector<SectionSpec> moduleSections(const juce::String &prefix)
	{
		auto ids = [&](const std::vector<std::string> &suffixes)
		{
			std::vector<std::pair<juce::String, juce::String>> list;
			for (const auto &s : suffixes)
				list.push_back({prefix + juce::String(s), ""});
			return list;
		};
		std::vector<std::string> organs;
		for (const auto &organ : instrument::mouth::ORGANS)
			organs.push_back(organ.id);
		std::vector<SectionSpec> specs = {
			{"BODY", {{prefix + "geom", ""}, {prefix + "material", ""}, {prefix + "keytrack", "KT"},
					  {prefix + "keyboard", "KB"}, {prefix + instrument::SEQ_ROUTE_ID, "SQ"}, {prefix + "pitch", ""}, {prefix + "size", ""},
					  {prefix + "thickness", ""}, {prefix + "tension", ""}, {prefix + "shape", ""},
					  {prefix + instrument::vocal::HARMONIC_ID, ""}}},
			{"RESONANCE", ids({"pos", "pickup", "loss", "tilt", "detune", "key_spread"})},
			{"EXCITATION", ids({"exciter", "force", "hardness", "release"})},
			{"LIPS", ids({"lip_toot", "lip_nose", "lip_vowel", instrument::LIPS_MOUTH_ID, "lip_amount", "lip_call", "lip_interval"})},
			{"STRING", ids({instrument::bridge::CURVE_ID})},
			{"MOUTH", ids(organs)},
			{"SNARES", ids(instrument::ParameterRegistry::snareUnitSuffixes())}};
		return specs;
	}

	// Every sympathy pair of modules, named after both ("Alpha · Beta").
	static std::vector<SectionSpec> sympathySections()
	{
		std::vector<std::pair<juce::String, juce::String>> pairs;
		for (int a = 0; a < instrument::NUM_MODULES; ++a)
			for (int b = a + 1; b < instrument::NUM_MODULES; ++b)
				pairs.push_back({instrument::ParameterRegistry::couplingId(a, b),
								 juce::String(instrument::MODULE_NAMES[a]) + juce::String(juce::CharPointer_UTF8(ui::LABEL_SEPARATOR)) +
									 instrument::MODULE_NAMES[b]});
		return {{BRIDGES_TITLE, pairs}};
	}

	void paint(juce::Graphics &g) override
	{
		auto bounds = getLocalBounds().toFloat();
		ui::Palette palette;

		ui::drawPanelFrame(g, bounds);

		auto headerArea = bounds.removeFromTop(HEADER_HEIGHT);
		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(headerArea.reduced(1.0f), 4.0f);
		g.setColour(headerColour);
		g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
		g.drawText(moduleTitle, headerArea, juce::Justification::centred);
	}

	void setSourceAction(std::function<void()> action)
	{
		sourceOptions.onClick = std::move(action);
	}

	void setRoomAction(std::function<void()> action)
	{
		if (roomView)
			roomView->onEdit = std::move(action);
	}

	void setBodyAction(std::function<void()> action)
	{
		bodyOptions.onClick = std::move(action);
	}

	void resized() override
	{
		// The switch on the left, everything that opens something on the right.
		const int headerButton = static_cast<int>(HEADER_HEIGHT) - 2 * GAP;
		if (modulePower)
			modulePower->setBounds(GAP, GAP + 1, SWITCH_WIDTH, headerButton - 2);
		bodyOptions.setBounds(getWidth() - headerButton - GAP, GAP, headerButton, headerButton);
		sourceOptions.setBounds(bodyOptions.getX() - GAP - LIP_SWITCH_WIDTH, GAP, LIP_SWITCH_WIDTH, headerButton);
		// Lips has no source editor. Use its header slot for the alternate body page.
		page.setBounds(sourceOptions.getBounds());
		power.setBounds(getWidth() - LIP_SWITCH_WIDTH - GAP, GAP, LIP_SWITCH_WIDTH, headerButton);
		layOut(true);
	}

	// The height the panel needs to show all its controls, measured by the same pass that places them.
	int contentHeight()
	{
		return layOut(false);
	}

	void mouseDown(const juce::MouseEvent &e) override
	{
		if (!e.mods.isPopupMenu())
			return;
		if (modulePower && e.eventComponent == modulePower.get())
		{
			if (onRightClick)
				onRightClick(modulePower->getName(), modulePower.get());
			return;
		}
		for (auto &ctrl : controls)
		{
			if (e.eventComponent == ctrl->label.get() || e.eventComponent == ctrl->control.get() ||
				ctrl->control->isParentOf(e.eventComponent) || ctrl->label->isParentOf(e.eventComponent))
			{
				if (onRightClick)
					onRightClick(ctrl->paramId, ctrl->control.get());
				return;
			}
		}
	}

	struct ParamControl
	{
		juce::String paramId;
		juce::String baseName, compactName;
		std::unique_ptr<juce::Label> label;
		std::unique_ptr<juce::Component> control;
		std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttach;
		IconChoiceSelector *selector = nullptr; // set for choice parameters, owned by `control`

		// The label's text: the name, followed by the selected choice for a choice parameter.
		juce::String displayName() const
		{
			if (compactName.isNotEmpty())
				return compactName;
			return selector != nullptr ? selector->caption(baseName) : baseName;
		}
		std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttach;
	};

	const std::vector<std::unique_ptr<ParamControl>> &getControls() const { return controls; }

private:
	// Places every section's controls from the top (when `apply`) and returns the height they take.
	int layOut(bool apply)
	{
		const int verticalPadding = sections.size() == 1 && sections.front().title == BRIDGES_TITLE ? BRIDGES_PADDING : PADDING;
		auto area = getLocalBounds().reduced(PADDING, verticalPadding).withHeight(std::numeric_limits<int>::max() / 2);
		const int top = getLocalBounds().getY();
		area.removeFromTop(static_cast<int>(HEADER_HEIGHT));
		const auto place = [apply](juce::Component &component, juce::Rectangle<int> bounds)
		{
			if (apply)
				component.setBounds(bounds);
		};

		// Share the bottom bay without changing panel height or hiding membrane controls.
		const bool lips = apply && watcher.usesLips();
		const bool strings = apply && watcher.hasStringOptions();
		const bool mouth = apply && watcher.hasMouth();
		const bool both = lips && (watcher.hasSnares() || strings || mouth);
		const juce::String bay = strings ? "STRING" : mouth ? "MOUTH" : "SNARES"; // under the module's own knobs
		if (apply)
		{
			showBodyRow &= both;
			page.setVisible(both);
			page.setButtonText(showBodyRow ? "Lips" : strings ? "String" : mouth ? "Mouth" : "Snares");
		}
		for (auto &section : sections)
		{
			if (section.title == "STRING" || section.title == "MOUTH" || section.title == "SNARES" || section.title == "LIPS")
			{
				const bool visible = section.title == (lips && !showBodyRow ? "LIPS" : bay);
				if (apply)
				{
					section.divider->setVisible(visible);
					for (auto *c : section.members)
					{
						c->label->setVisible(visible);
						c->control->setVisible(visible);
					}
				}
				if (!visible)
					continue;
			}
			if (section.title.isNotEmpty())
				place(*section.divider, area.removeFromTop(DIVIDER_HEIGHT));
			const bool lipRow = section.title == "LIPS";
			const int knobColumns = lipRow ? 5 : section.title == "MOUTH" ? instrument::mouth::COUNT : (roomView || section.title == "SNARES" ? 4 : KNOB_COLUMNS);
			const int columnWidth = (area.getWidth() - (knobColumns - 1) * GAP) / knobColumns;

			std::vector<ParamControl *> choices, switches, knobs;
			for (auto *c : section.members)
			{
				(c->selector != nullptr ? choices : (dynamic_cast<AnalogSwitch *>(c->control.get()) != nullptr ? switches : knobs)).push_back(c);
			}

			for (auto *choice : choices)
			{
				auto row = area.removeFromTop(LABEL_HEIGHT + CHOICE_HEIGHT);
				place(*choice->label, row.removeFromTop(LABEL_HEIGHT));
				place(*choice->control, row.withSizeKeepingCentre(juce::jmin(row.getWidth(), maxSelectorWidth(*choice->selector)), row.getHeight()));
				area.removeFromTop(ROW_GAP);
			}

			const int switchColumns = section.title == "BODY" ? 3 : 2;
			const int switchCell = (area.getWidth() - (switchColumns - 1) * GAP) / switchColumns;
			const int lever = lipRow ? LIP_SWITCH_WIDTH : switchColumns == 3 ? ROUTE_SWITCH_WIDTH : SWITCH_WIDTH;
			for (size_t i = 0; !roomView && i < switches.size(); i += switchColumns)
			{
				auto row = area.removeFromTop(SWITCH_HEIGHT);
				for (size_t j = i; j < std::min(i + switchColumns, switches.size()); ++j)
				{
					auto cell = row.removeFromLeft(switchCell);
					row.removeFromLeft(GAP);
					place(*switches[j]->label, cell.removeFromLeft(cell.getWidth() - lever));
					place(*switches[j]->control, cell.withWidth(juce::jmin(cell.getWidth(), SWITCH_WIDTH)));
				}
				area.removeFromTop(ROW_GAP);
			}

			if (lipRow)
				area.removeFromTop(GAP);

			for (size_t i = 0; i < knobs.size(); i += static_cast<size_t>(knobColumns))
			{
				auto row = area.removeFromTop(LABEL_HEIGHT + ui::PANEL_KNOB_HEIGHT);
				for (size_t j = i; j < std::min(i + static_cast<size_t>(knobColumns), knobs.size()); ++j)
				{
					auto cell = row.removeFromLeft(columnWidth);
					row.removeFromLeft(GAP);
					if (apply && lipRow)
					{
						auto &knob = *knobs[j];
						if (knob.paramId == modPrefix + instrument::LIPS_MOUTH_ID) knob.compactName = "Mouth";
						if (knob.paramId == modPrefix + "lip_amount") knob.compactName = "Amount";
						if (knob.paramId == modPrefix + "lip_interval") knob.compactName = "Pitch";
						knob.label->setMinimumHorizontalScale(0.75f);
						refreshLabel(knob);
						knob.label->setTooltip(knob.baseName);
					}
					place(*knobs[j]->label, cell.removeFromTop(LABEL_HEIGHT));
					place(*knobs[j]->control, cell);
				}
				area.removeFromTop(ROW_GAP);
			}
			if (roomView && !switches.empty())
			{
				auto row = area.removeFromTop(RoomKeyView::HEIGHT);
				place(*roomView, row.removeFromLeft((knobColumns - 1) * (columnWidth + GAP) - GAP));
				row.removeFromLeft(GAP);
				auto cell = row.removeFromLeft(columnWidth);
				place(*switches.front()->control, cell.removeFromTop(columnWidth < SWITCH_WIDTH ? COMPACT_SWITCH_HEIGHT : SWITCH_HEIGHT));
				place(*switches.front()->label, cell.removeFromTop(LABEL_HEIGHT));
			}
		}
		return area.getY() - top + verticalPadding;
	}

	struct Section
	{
		juce::String title;
		std::unique_ptr<SectionDivider> divider;
		std::vector<ParamControl *> members;
	};

	static constexpr int PADDING = 6;
	static constexpr const char *BRIDGES_TITLE = "BRIDGES";
	static constexpr int BRIDGES_PADDING = 3;
	static constexpr float HEADER_HEIGHT = 28.0f;
	static constexpr int DIVIDER_HEIGHT = 16;
	static constexpr int LABEL_HEIGHT = 13;
	static constexpr int CHOICE_HEIGHT = 24;
	static constexpr int MAX_CHOICE_CELL = 30; // icon cells stay square-ish when few choices share a wide row
	static constexpr int SWITCH_HEIGHT = 18;
	static constexpr int COMPACT_SWITCH_HEIGHT = 14;
	static constexpr int LIP_SWITCH_WIDTH = 48;
	static constexpr int ROUTE_SWITCH_WIDTH = 52;
	static constexpr int SWITCH_WIDTH = 64;
	static constexpr int KNOB_COLUMNS = 3;
	static constexpr int GAP = 4;
	static constexpr int ROW_GAP = 3;

	static int maxSelectorWidth(const IconChoiceSelector &selector)
	{
		const int count = selector.getNumChoices();
		return count * MAX_CHOICE_CELL + (count - 1) * GAP;
	}

	static void refreshLabel(ParamControl &c)
	{
		c.label->setText(c.displayName(), juce::dontSendNotification);
	}

	static const instrument::ParamDef *findDefinition(const juce::String &id)
	{
		for (const auto &def : instrument::ParameterRegistry::definitions())
		{
			if (id == juce::String(def.id))
				return &def;
		}
		return nullptr;
	}

	// Names and greys every knob of the module for its body, exciter and keytrack.
	void updateEnabledStates()
	{
		if (!watcher.isModule())
			return;
		bodyOptions.setVisible(watcher.hasStringOptions() || watcher.hasPlayOptions());
		const bool pick = watcher.exciter() == instrument::ExciterPluck;
		const bool shake = watcher.exciter() == instrument::ExciterShake;
		sourceOptions.setButtonText(pick ? "Pluck" : shake ? "Shake" : "Voice");
		sourceOptions.setVisible((pick || shake || watcher.exciter() == instrument::ExciterVoice) && !watcher.bodyOff());
		for (auto &c : controls)
		{
			if (!c->paramId.startsWith(modPrefix))
				continue;
			const auto view = watcher.view(c->paramId.substring(modPrefix.length()).toStdString());
			c->control->setEnabled(view.heard);
			c->label->setEnabled(view.heard);
			if (c->paramId == modPrefix + "keytrack")
				c->baseName = "KT";
			else if (c->paramId == modPrefix + "keyboard")
				c->baseName = "KB";
			else if (c->paramId == modPrefix + instrument::SEQ_ROUTE_ID)
				c->baseName = "SQ";
			else
				c->baseName = juce::String(view.label);
			refreshLabel(*c);
		}
		resized();
		repaint();
	}

	void addControl(juce::AudioProcessorValueTreeState &apvts, const instrument::ParamDef &def, const juce::String &displayName, juce::Colour knobColour)
	{
		auto ctrl = std::make_unique<ParamControl>();
		ctrl->paramId = def.id;
		ctrl->baseName = displayName;

		ctrl->label = std::make_unique<juce::Label>("", displayName);
		ctrl->label->setFont(juce::FontOptions(10.5f, juce::Font::bold));
		ctrl->label->setJustificationType(juce::Justification::centred);
		ctrl->label->setBorderSize({}); // the whole cell for the name: "KB" must not become "..."
		ctrl->label->setColour(juce::Label::textColourId, juce::Colour(210, 215, 220));
		if (displayName != juce::String(def.name))
			ctrl->label->setTooltip(juce::String(def.name));
		ctrl->label->addMouseListener(this, true);
		addAndMakeVisible(*ctrl->label);

		if (def.type == instrument::ParamType::Choice)
		{
			auto selector = std::make_unique<IconChoiceSelector>(apvts, def.id, knobColour);
			ctrl->selector = selector.get();
			selector->onChange = [c = ctrl.get()]
			{ refreshLabel(*c); };
			if (ctrl->paramId == modPrefix + "geom")
			{
				selector->setRange(instrument::GEOM_OFF + 1, selector->getNumChoices()); // the switch of the header says "off"
				selector->onPick = [this] { modulePower->switchOn(); };
			}
			selector->addMouseListener(this, true);
			addAndMakeVisible(*selector);
			ctrl->control = std::move(selector);
			refreshLabel(*ctrl);
		}
		else if (def.type == instrument::ParamType::Bool)
		{
			auto btn = std::make_unique<AnalogSwitch>(knobColour); // the label beside it names it
			btn->setName(def.id);
			if (ctrl->paramId == modPrefix + instrument::SEQ_ROUTE_ID || ctrl->paramId == modPrefix + "keyboard")
			{
				const juce::String tip = "KB plays keyboard notes. SQ plays sequencer steps. Both off leaves sympathetic resonance. Pattern keys launch patterns.";
				btn->setTooltip(tip);
				ctrl->label->setTooltip(tip);
			}
			ctrl->buttonAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, def.id, *btn);
			btn->addMouseListener(this, true);
			addAndMakeVisible(*btn);
			ctrl->control = std::move(btn);
		}
		else
		{
			std::unique_ptr<juce::Slider> slider;
			if (juce::String(def.id).endsWith("_pitch"))
				slider = std::make_unique<TuneSlider>();
			else
				slider = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
			slider->setColour(juce::Slider::rotarySliderFillColourId, knobColour);
			const juce::String unitCopy = def.unit;
			slider->textFromValueFunction = [unitCopy](double v)
			{ return ui::formatCompactSliderValue(v, unitCopy); };
			slider->updateText();
			ctrl->sliderAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, def.id, *slider);
			slider->addMouseListener(this, true);
			addAndMakeVisible(*slider);
			ctrl->control = std::move(slider);
		}

		controls.push_back(std::move(ctrl));
	}

	juce::AudioProcessorValueTreeState &apvtsRef;
	IconButton bodyOptions{ui::IconId::settings, "Settings of this module: its instrument, its keys, its timing"};
	juce::TextButton sourceOptions{"Voice"}, power{"Room"};
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerLink;
	juce::String modPrefix;
	juce::String moduleTitle;
	juce::Colour headerColour;
	std::function<void(const juce::String &, juce::Component *)> onRightClick;
	std::vector<std::unique_ptr<ParamControl>> controls;
	std::vector<Section> sections;
	juce::TextButton page;
	std::unique_ptr<ModulePowerSwitch> modulePower;
	bool showBodyRow = false;
	ModuleControlWatcher watcher;
	std::unique_ptr<RoomKeyView> roomView;
	std::unique_ptr<RoomModeWatcher> roomMode;
};
