// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"

class ParamPanel : public juce::Component, public juce::AudioProcessorValueTreeState::Listener
{
public:
	ParamPanel(juce::AudioProcessorValueTreeState &apvts,
			   const juce::String &prefix,
			   const juce::String &title,
			   juce::Colour accentColour,
			   std::function<void(const juce::String &, juce::Component *)> rightClickCb = {},
			   const std::vector<std::pair<juce::String, juce::String>> &extraCouplings = {})
		: apvtsRef(apvts), modPrefix(prefix), onRightClick(rightClickCb)
	{
		moduleTitle = title;
		headerColour = accentColour;

		const auto &defs = instrument::ParameterRegistry::definitions();

		for (const auto &def : defs)
		{
			juce::String idStr(def.id);
			if (idStr.startsWith(prefix))
			{
				if (idStr.contains("lfo_") || idStr.endsWith("_out_mix") || idStr.endsWith("_pan") || idStr == "coup_level")
					continue;

				if (prefix == "coup_" && (idStr.startsWith("coup_1_") || idStr.startsWith("coup_2_") || idStr.startsWith("coup_3_")))
					continue;

				addControl(apvts, def, def.name, accentColour);
			}
		}

		for (const auto &[paramId, customLabel] : extraCouplings)
		{
			for (const auto &def : defs)
			{
				if (def.id == paramId)
				{
					ui::Palette pal;
					addControl(apvts, def, customLabel, juce::Colour(pal.gold));
					break;
				}
			}
		}

		auto it = std::find_if(controls.begin(), controls.end(), [](const auto &c)
							   { return c->paramId.endsWith("_geom"); });
		if (it != controls.end())
		{
			auto geomCtrl = std::move(*it);
			controls.erase(it);
			controls.push_back(std::move(geomCtrl));
		}

		if (apvts.getParameter(prefix + "geom") != nullptr)
		{
			apvts.addParameterListener(prefix + "geom", this);
		}
		updateEnabledStates();
	}

	~ParamPanel() override
	{
		if (apvtsRef.getParameter(modPrefix + "geom") != nullptr)
		{
			apvtsRef.removeParameterListener(modPrefix + "geom", this);
		}
	}

	void parameterChanged(const juce::String &, float) override
	{
		juce::MessageManager::callAsync([this]()
										{ updateEnabledStates(); });
	}

	void updateEnabledStates()
	{
		auto *param = apvtsRef.getRawParameterValue(modPrefix + "geom");
		int geom = param ? static_cast<int>(std::lround(param->load())) : 1;
		bool isOff = (geom == 0);

		bool usesTension = (geom == 1 || geom == 3 || geom == 6);

		for (auto &ctrl : controls)
		{
			if (ctrl->paramId.endsWith("_geom"))
			{
				ctrl->control->setEnabled(true);
				if (ctrl->label)
					ctrl->label->setEnabled(true);
			}
			else if (ctrl->paramId.endsWith("_tension"))
			{
				bool enabled = !isOff && usesTension;
				ctrl->control->setEnabled(enabled);
				if (ctrl->label)
					ctrl->label->setEnabled(enabled);
			}
			else
			{
				ctrl->control->setEnabled(!isOff);
				if (ctrl->label)
					ctrl->label->setEnabled(!isOff);
			}
		}
		repaint();
	}

	void paint(juce::Graphics &g) override
	{
		auto bounds = getLocalBounds().toFloat();
		ui::Palette palette;

		g.setColour(juce::Colour(palette.charcoal));
		g.fillRoundedRectangle(bounds, 4.0f);

		g.setColour(juce::Colour(palette.darkGrey).withAlpha(0.7f));
		g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

		auto headerArea = bounds.removeFromTop(28.0f);
		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(headerArea.reduced(1.0f), 4.0f);

		g.setColour(headerColour);
		g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
		g.drawText(moduleTitle, headerArea, juce::Justification::centred);
	}

	void resized() override
	{
		auto bounds = getLocalBounds().reduced(6, 6);
		bounds.removeFromTop(30.0f);

		int y = bounds.getY();
		const int x = bounds.getX();
		const int w = bounds.getWidth();

		ParamControl *geomCtrl = nullptr;
		ParamControl *bodyCtrl = nullptr;
		std::vector<ParamControl *> couplingCtrls;

		for (auto &ctrl : controls)
		{
			if (ctrl->paramId.endsWith("_geom"))
				geomCtrl = ctrl.get();
			else if (ctrl->paramId.endsWith("_body"))
				bodyCtrl = ctrl.get();
			else if (modPrefix != "coup_" && ctrl->paramId.startsWith("coup_"))
				couplingCtrls.push_back(ctrl.get());
		}

		int bottomY = bounds.getBottom();
		for (size_t i = couplingCtrls.size(); i > 0; --i)
		{
			ParamControl *ctrlR = couplingCtrls[i - 1];
			ParamControl *ctrlL = nullptr;

			if (i >= 2)
			{
				ctrlL = couplingCtrls[i - 2];
				i--;
			}

			if (ctrlL != nullptr)
			{
				const float halfW = (w - 4.0f) * 0.5f;
				const int leftW = static_cast<int>(halfW);
				const int rightX = static_cast<int>(x + halfW + 4.0f);
				const int rightW = static_cast<int>(halfW);

				const int rowTop = bottomY - 50;
				ctrlL->label->setBounds(x, rowTop, leftW, 13);
				ctrlL->control->setBounds(x, rowTop + 14, leftW, 36);

				ctrlR->label->setBounds(rightX, rowTop, rightW, 13);
				ctrlR->control->setBounds(rightX, rowTop + 14, rightW, 36);

				bottomY = rowTop - 4;
			}
			else
			{
				const int rowTop = bottomY - 50;
				ctrlR->label->setBounds(x, rowTop, w, 13);
				ctrlR->control->setBounds(x, rowTop + 14, w, 36);
				bottomY = rowTop - 4;
			}
		}

		if (geomCtrl != nullptr && bodyCtrl != nullptr)
		{
			const float halfW = (w - 4.0f) * 0.5f;
			const int leftW = static_cast<int>(halfW);
			const int rightX = static_cast<int>(x + halfW + 4.0f);
			const int rightW = static_cast<int>(halfW);

			geomCtrl->label->setBounds(x, y, leftW, 13);
			geomCtrl->control->setBounds(x, y + 14, leftW, 22);

			bodyCtrl->label->setBounds(rightX, y, rightW, 13);
			bodyCtrl->control->setBounds(rightX, y + 14, rightW, 22);

			y += 40;
		}
		else if (geomCtrl != nullptr)
		{
			geomCtrl->label->setBounds(x, y, w, 13);
			y += 14;
			geomCtrl->control->setBounds(x, y, w, 22);
			y += 24;
		}
		else if (bodyCtrl != nullptr)
		{
			bodyCtrl->label->setBounds(x, y, w, 13);
			y += 14;
			bodyCtrl->control->setBounds(x, y, w, 22);
			y += 24;
		}

		auto isExcluded = [&](const ParamControl *candidate)
		{
			if (candidate == geomCtrl || candidate == bodyCtrl)
				return true;
			return std::find(couplingCtrls.begin(), couplingCtrls.end(), candidate) != couplingCtrls.end();
		};

		for (size_t i = 0; i < controls.size(); ++i)
		{
			auto &ctrl = controls[i];
			if (isExcluded(ctrl.get()))
				continue;

			bool isCombo = (dynamic_cast<juce::ComboBox *>(ctrl->control.get()) != nullptr);
			bool isSlider = (dynamic_cast<juce::Slider *>(ctrl->control.get()) != nullptr);

			if (isCombo)
			{
				if (i + 1 < controls.size() && !isExcluded(controls[i + 1].get()) && dynamic_cast<juce::ComboBox *>(controls[i + 1]->control.get()) != nullptr)
				{
					float halfW = (w - 4.0f) * 0.5f;

					ctrl->label->setBounds(x, y, static_cast<int>(halfW), 13);
					ctrl->control->setBounds(x, y + 14, static_cast<int>(halfW), 22);

					auto &ctrlR = controls[i + 1];
					int xR = static_cast<int>(x + halfW + 4.0f);
					ctrlR->label->setBounds(xR, y, static_cast<int>(halfW), 13);
					ctrlR->control->setBounds(xR, y + 14, static_cast<int>(halfW), 22);

					y += 40;
					i++;
				}
				else
				{
					ctrl->label->setBounds(x, y, w, 13);
					y += 14;
					ctrl->control->setBounds(x, y, w, 22);
					y += 24;
				}
			}
			else if (isSlider)
			{
				if (i + 1 < controls.size() && !isExcluded(controls[i + 1].get()) && dynamic_cast<juce::Slider *>(controls[i + 1]->control.get()) != nullptr)
				{
					float halfW = (w - 4.0f) * 0.5f;

					ctrl->label->setBounds(x, y, static_cast<int>(halfW), 13);
					ctrl->control->setBounds(x, y + 14, static_cast<int>(halfW), 36);

					auto &ctrlR = controls[i + 1];
					int xR = static_cast<int>(x + halfW + 4.0f);
					ctrlR->label->setBounds(xR, y, static_cast<int>(halfW), 13);
					ctrlR->control->setBounds(xR, y + 14, static_cast<int>(halfW), 36);

					y += 52;
					i++;
				}
				else
				{
					ctrl->label->setBounds(x, y, w, 13);
					y += 14;
					ctrl->control->setBounds(x, y, w, 36);
					y += 42;
				}
			}
			else
			{
				ctrl->label->setBounds(x, y, w, 13);
				y += 14;
				ctrl->control->setBounds(x, y, w, 24);
				y += 26;
			}
		}
	}

	void mouseDown(const juce::MouseEvent &e) override
	{
		if (e.mods.isPopupMenu())
		{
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
	}

	int getRequiredHeight() const
	{
		int h = 30 + 8;
		for (size_t i = 0; i < controls.size(); ++i)
		{
			auto &ctrl = controls[i];
			if (dynamic_cast<juce::ComboBox *>(ctrl->control.get()) != nullptr)
			{
				if (i + 1 < controls.size() && dynamic_cast<juce::ComboBox *>(controls[i + 1]->control.get()) != nullptr)
				{
					h += 36 + 3;
					i++;
				}
				else
				{
					h += 36 + 3;
				}
			}
			else if (dynamic_cast<juce::Slider *>(ctrl->control.get()) != nullptr)
			{
				if (i + 1 < controls.size() && dynamic_cast<juce::Slider *>(controls[i + 1]->control.get()) != nullptr)
				{
					h += 50 + 3;
					i++;
				}
				else
				{
					h += 50 + 3;
				}
			}
			else
			{
				h += 38 + 3;
			}
		}
		return h;
	}

	struct ParamControl
	{
		juce::String paramId;
		juce::String baseName;
		std::unique_ptr<juce::Label> label;
		std::unique_ptr<juce::Component> control;
		std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttach;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttach;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttach;
	};

	const std::vector<std::unique_ptr<ParamControl>> &getControls() const { return controls; }

private:
	void addControl(juce::AudioProcessorValueTreeState &apvts, const instrument::ParamDef &def, const juce::String &displayName, juce::Colour knobColour)
	{
		auto ctrl = std::make_unique<ParamControl>();
		ctrl->paramId = def.id;
		ctrl->baseName = displayName;

		ctrl->label = std::make_unique<juce::Label>("", displayName);
		ctrl->label->setFont(juce::FontOptions(11.0f, juce::Font::bold));
		ctrl->label->setJustificationType(juce::Justification::centred);
		ctrl->label->setColour(juce::Label::textColourId, juce::Colour(210, 215, 220));
		ctrl->label->addMouseListener(this, true);
		addAndMakeVisible(*ctrl->label);

		if (def.type == instrument::ParamType::Choice)
		{
			auto combo = std::make_unique<juce::ComboBox>();
			for (int i = 0; i < static_cast<int>(def.choices.size()); ++i)
				combo->addItem(def.choices[i], i + 1);
			ctrl->comboAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, def.id, *combo);
			combo->addMouseListener(this, true);
			addAndMakeVisible(*combo);
			ctrl->control = std::move(combo);
		}
		else if (def.type == instrument::ParamType::Bool)
		{
			auto btn = std::make_unique<juce::ToggleButton>(displayName);
			ctrl->buttonAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, def.id, *btn);
			btn->addMouseListener(this, true);
			addAndMakeVisible(*btn);
			ctrl->control = std::move(btn);
		}
		else
		{
			auto slider = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
			slider->setColour(juce::Slider::rotarySliderFillColourId, knobColour);
			const juce::String unitCopy = def.unit;
			slider->textFromValueFunction = [unitCopy](double v)
			{
				return ui::formatCompactSliderValue(v, unitCopy);
			};
			slider->updateText();
			ctrl->sliderAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, def.id, *slider);
			slider->addMouseListener(this, true);
			addAndMakeVisible(*slider);
			ctrl->control = std::move(slider);
		}

		controls.push_back(std::move(ctrl));
	}

	juce::AudioProcessorValueTreeState &apvtsRef;
	juce::String modPrefix;
	std::vector<std::unique_ptr<ParamControl>> controls;
	juce::String moduleTitle;
	juce::Colour headerColour;
	std::function<void(const juce::String &, juce::Component *)> onRightClick;
};