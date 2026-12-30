// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <optional>
#include <BinaryData.h>
#include "style/BrushArc.h"
#include "style/BrushStroke.h"
#include "style/IconLibrary.h"
#include "style/Textures.h"
#include "style/MenuPlace.h"
#include "style/Skins.h"
#include <map>
#include <memory>
#include "widgets/shell/IconButton.h"
#include "models/window/ui.hpp"

using namespace ui;

namespace grm
{
	class CustomLookAndFeel : public juce::LookAndFeel_V4, public IconButton::LookAndFeelMethods
	{
	public:
		static CustomLookAndFeel &getInstance()
		{
			// One for each skin worn: its colours are those it was born with.
			static std::map<int, std::unique_ptr<CustomLookAndFeel>> worn;
			auto &instance = worn[Skins::id()];
			if (instance == nullptr)
				instance = std::make_unique<CustomLookAndFeel>();
			return *instance;
		}

		CustomLookAndFeel() : fontFamily(FontFamily::load())
		{
			setColour(juce::TextButton::buttonColourId, backgroundLight);
			setColour(juce::TextButton::buttonOnColourId, textPrimary);
			setColour(juce::TextButton::textColourOffId, textPrimary);
			setColour(juce::TextButton::textColourOnId, backgroundDeep);
			setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
			setColour(juce::ComboBox::textColourId, textPrimary);
			setColour(juce::ToggleButton::tickColourId, soften(buttonSuccess));
			setColour(juce::TextEditor::backgroundColourId, backgroundDark);
			setColour(juce::TextEditor::textColourId, textPrimary);
			setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
			setColour(juce::TextEditor::focusedOutlineColourId, buttonPrimary.withAlpha(0.6f));
			setColour(juce::TextEditor::highlightColourId, buttonPrimary.withAlpha(0.3f));
			setColour(juce::TextEditor::shadowColourId, juce::Colours::transparentBlack);
			getCurrentColourScheme().setUIColour(ColourScheme::widgetBackground, juce::Colour(palette.charcoalDark)); // the title bar of the standalone
			setColour(juce::ScrollBar::thumbColourId, scrollbarThumb);
			setColour(juce::ScrollBar::backgroundColourId, backgroundDeep);
			setColour(juce::ComboBox::backgroundColourId, backgroundDark);
			setColour(juce::PopupMenu::backgroundColourId, backgroundDark);
			setColour(juce::PopupMenu::textColourId, textPrimary);
			setColour(juce::PopupMenu::highlightedBackgroundColourId, buttonPrimary.withAlpha(0.4f));
			setColour(juce::PopupMenu::highlightedTextColourId, textPrimary);
			setColour(juce::TextEditor::focusedOutlineColourId, lightGrey);
			setColour(juce::TextEditor::highlightColourId, lightGrey.withAlpha(0.3f));
			setColour(juce::TextEditor::highlightedTextColourId, textPrimary);
			setColour(juce::CaretComponent::caretColourId, lightGrey);
			setColour(juce::BubbleComponent::backgroundColourId, juce::Colour(palette.obsidian));
			setColour(juce::BubbleComponent::outlineColourId, juce::Colour(palette.gold).withAlpha(0.35f));
			setColour(juce::TooltipWindow::textColourId, textPrimary); // the value in a bubble too
			setColour(juce::HyperlinkButton::textColourId, juce::Colour(palette.gold));
		}

		juce::Font getSliderPopupFont(juce::Slider &) { return juce::Font(juce::FontOptions(fontFamily.notoBold).withHeight(typography.regular)); }

		void drawBubble(juce::Graphics &g, juce::BubbleComponent &bubble, const juce::Point<float> &tip, const juce::Rectangle<float> &body)
		{
			juce::Path shape;
			shape.addBubble(body.reduced(0.75f), body.getUnion(juce::Rectangle<float>(tip.x, tip.y, 1.0f, 1.0f)), tip, 9.0f, juce::jmin(9.0f, body.getWidth() * 0.2f));
			g.setColour(bubble.findColour(juce::BubbleComponent::backgroundColourId));
			g.fillPath(shape);
			g.setColour(bubble.findColour(juce::BubbleComponent::outlineColourId));
			g.strokePath(shape, juce::PathStrokeType(1.0f));
		}

		juce::Typeface::Ptr getTypefaceForFont(const juce::Font &font)
		{
			const auto requestedName = font.getTypefaceName();

			if (fontFamily.title != nullptr && requestedName == fontFamily.title->getName())
			{
				return fontFamily.title;
			}

			if (font.isBold() && fontFamily.notoBold != nullptr)
			{
				return fontFamily.notoBold;
			}

			if (font.isItalic() && fontFamily.notoItalic != nullptr)
			{
				return fontFamily.notoItalic;
			}

			return fontFamily.notoRegular;
		}

		juce::Colour soften(const juce::Colour &colour)
		{
			return colour.withSaturation(colour.getSaturation() * 0.85f).brighter(0.05f);
		}

		juce::TextLayout layoutTooltipText(const juce::String &text, juce::Colour colour)
		{
			const int maxToolTipWidth = 460;

			juce::AttributedString s;
			s.setJustification(juce::Justification::centredLeft);

			s.append(text, juce::Font(juce::FontOptions(fontFamily.notoRegular).withHeight(typography.regular)), colour);

			juce::TextLayout tl;
			tl.createLayoutWithBalancedLineLengths(s, (float)maxToolTipWidth);
			return tl;
		}

		juce::Rectangle<int> getTooltipBounds(const juce::String &tipText, juce::Point<int> screenPos,
											  juce::Rectangle<int> parentArea)
		{
			const juce::TextLayout tl(layoutTooltipText(tipText, juce::Colour(warmWhite)));
			auto w = (int)(tl.getWidth() + 16.0f);
			auto h = (int)(tl.getHeight() + 10.0f);
			return juce::Rectangle<int>(screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
										screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6) : screenPos.y + 6, w, h)
				.constrainedWithin(parentArea);
		}

		void drawTooltip(juce::Graphics &graphics, const juce::String &text, int width, int height)
		{
			const float corner = static_cast<float>(borders.corner);
			juce::Rectangle<float> bounds(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);

			graphics.setColour(juce::Colour(palette.charcoalDark));
			graphics.fillRoundedRectangle(bounds, corner);

			graphics.setColour(juce::Colour(palette.mediumGrey).withAlpha(0.5f));
			graphics.drawRoundedRectangle(bounds, corner, borders.base);

			layoutTooltipText(text, juce::Colour(palette.warmWhite))
				.draw(graphics, bounds.reduced(static_cast<float>(spacing.lg), static_cast<float>(spacing.base)));
		}

		void drawButtonBackground(juce::Graphics &g, juce::Button &button,
								  const juce::Colour &backgroundColour, bool shouldDrawButtonAsHighlighted,
								  bool shouldDrawButtonAsDown)
		{
			const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
			auto fill = backgroundColour.withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.5f);
			if (shouldDrawButtonAsDown)
				fill = fill.darker(0.15f);
			else if (shouldDrawButtonAsHighlighted)
				fill = fill.brighter(0.14f);
			g.setColour(fill);
			g.fillRoundedRectangle(bounds, cornerOf(bounds));
		}

		// A light fill is written on in dark.
		void drawButtonText(juce::Graphics &g, juce::TextButton &button,
							bool /*shouldDrawButtonAsHighlighted*/, bool /*shouldDrawButtonAsDown*/)
		{
			auto textColour = button.findColour(button.getToggleState() ? juce::TextButton::textColourOnId
																		: juce::TextButton::textColourOffId);
			g.setColour(textColour.withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.5f));
			g.setFont(juce::Font(juce::FontOptions(fontFamily.notoBold).withHeight(typography.info)));
			g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(spacing.xs, 0), juce::Justification::centred, 1, 0.75f);
		}

		void drawToggleButton(juce::Graphics &g, juce::ToggleButton &button,
							  bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
		{
			const bool isChecked = button.getToggleState();
			const bool isEnabled = button.isEnabled();
			const float alpha = isEnabled ? 1.0f : 0.5f;

			auto bounds = button.getLocalBounds().toFloat();
			constexpr float boxSize = 16.0f;
			const float corner = static_cast<float>(borders.corner);

			auto boxBounds = juce::Rectangle<float>(boxSize, boxSize)
								 .withCentre({bounds.getX() + 6.0f + boxSize * 0.5f, bounds.getCentreY()});

			auto fillColour = isChecked
								  ? button.findColour(juce::ToggleButton::tickColourId)
								  : juce::Colour(palette.charcoal);

			if (shouldDrawButtonAsDown)
				fillColour = fillColour.darker(0.15f);
			else if (shouldDrawButtonAsHighlighted)
				fillColour = fillColour.brighter(0.12f);

			g.setColour(fillColour.withMultipliedAlpha(alpha));
			g.fillRoundedRectangle(boxBounds, corner);

			auto borderColour = isChecked
									? fillColour.brighter(0.25f)
									: juce::Colour(palette.steelGrey).withAlpha(shouldDrawButtonAsHighlighted ? 0.7f : 0.45f);
			g.setColour(borderColour.withMultipliedAlpha(alpha));
			g.drawRoundedRectangle(boxBounds, corner, borders.base);

			if (isChecked)
			{
				juce::Path checkPath;
				const float bx = boxBounds.getX();
				const float by = boxBounds.getY();
				checkPath.startNewSubPath(bx + boxSize * 0.24f, by + boxSize * 0.52f);
				checkPath.lineTo(bx + boxSize * 0.44f, by + boxSize * 0.72f);
				checkPath.lineTo(bx + boxSize * 0.78f, by + boxSize * 0.30f);

				auto tickColour = button.findColour(juce::ToggleButton::tickDisabledColourId);
				if (!button.isColourSpecified(juce::ToggleButton::tickDisabledColourId))
					tickColour = juce::Colour(palette.warmWhite);

				g.setColour(tickColour.withMultipliedAlpha(alpha));
				g.strokePath(checkPath, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
			}

			auto textBounds = bounds.withTrimmedLeft(static_cast<int>(boxBounds.getRight() + 8.0f));
			auto textColour = button.findColour(juce::ToggleButton::textColourId);
			if (!button.isColourSpecified(juce::ToggleButton::textColourId))
				textColour = juce::Colour(palette.warmWhite);

			g.setColour(textColour.withMultipliedAlpha(alpha));
			g.setFont(juce::Font(juce::FontOptions(fontFamily.notoRegular).withHeight(typography.regular)));
			g.drawFittedText(button.getButtonText(), textBounds.toNearestInt(), juce::Justification::centredLeft, 1, 0.85f);
		}

		void drawIconButton(juce::Graphics &g, IconButton &button, bool shouldDrawButtonAsHighlighted,
							bool shouldDrawButtonAsDown) override
		{
			const bool isOn = button.isLit();
			const float flash = button.flashLevel();
			auto fill = button.findColour(isOn ? juce::TextButton::buttonOnColourId : juce::TextButton::buttonColourId);
			auto ink = button.findColour(isOn ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId);
			if (flash > 0.0f)
			{
				const auto accent = button.isColourSpecified(juce::TextButton::buttonOnColourId)
					? button.findColour(juce::TextButton::buttonOnColourId) : juce::Colour(palette.gold);
				fill = fill.interpolatedWith(accent, flash);
				ink = ink.interpolatedWith(juce::Colour(palette.obsidian), flash);
			}
			drawButtonBackground(g, button,
								 fill,
								 shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);

			float alpha = (isOn || shouldDrawButtonAsHighlighted) ? 1.0f : button.isFaint() ? opacity.alpha06 : opacity.alpha08;
			if (!button.isEnabled())
				alpha = opacity.alpha03;

			constexpr float MOST_PADDING = 0.22f; // of a small button
			const float side = static_cast<float>(juce::jmin(button.getWidth(), button.getHeight()));
			const auto glyphArea = button.getLocalBounds().toFloat().reduced(juce::jmin(static_cast<float>(dimensions.iconButtonPadding), MOST_PADDING * side));
			IconLibrary::getInstance().draw(g, button.getShownIcon(), glyphArea, ink.withAlpha(juce::jmax(alpha, flash)));
		}

		juce::AlertWindow *createAlertWindow(const juce::String &title, const juce::String &message,
											 const juce::String & /*button1*/,
											 const juce::String & /*button2*/,
											 const juce::String & /*button3*/,
											 juce::MessageBoxIconType iconType, int /*numButtons*/,
											 juce::Component *associatedComponent)
		{
			auto *aw = new juce::AlertWindow(title, message, iconType, associatedComponent);

			aw->setColour(juce::AlertWindow::backgroundColourId, juce::Colour(palette.charcoalDark));
			aw->setColour(juce::AlertWindow::textColourId, juce::Colour(palette.warmWhite));
			aw->setColour(juce::AlertWindow::outlineColourId, juce::Colour(palette.terracotta).withAlpha(0.6f));

			return aw;
		}

		void drawAlertBox(juce::Graphics &g, juce::AlertWindow &alert, const juce::Rectangle<int> &textArea,
						  juce::TextLayout &textLayout)
		{
			g.fillAll(juce::Colour(palette.charcoalDark));

			g.setColour(juce::Colour(palette.terracotta).withAlpha(0.5f));
			g.drawRoundedRectangle(alert.getLocalBounds().toFloat().reduced(1.0f), borders.corner, 1.5f);

			auto titleBar = alert.getLocalBounds().removeFromTop(42).toFloat();
			g.setColour(juce::Colour(palette.terracotta).withAlpha(0.2f));
			g.fillRect(titleBar);

			g.setColour(juce::Colour(palette.terracotta).withAlpha(0.5f));
			g.drawLine(titleBar.getBottomLeft().x, titleBar.getBottom(), titleBar.getBottomRight().x, titleBar.getBottom(),
					   1.0f);

			textLayout.draw(g, textArea.toFloat());
		}

		juce::Font getAlertWindowTitleFont()
		{
			return juce::Font(juce::FontOptions(fontFamily.title).withHeight(typography.subtitle));
		}

		juce::Font getAlertWindowMessageFont()
		{
			return juce::Font(juce::FontOptions(fontFamily.notoBold).withHeight(typography.regular));
		}

		juce::Font getAlertWindowFont()
		{
			return juce::Font(juce::FontOptions(fontFamily.notoRegular).withHeight(typography.regular));
		}

		void drawComboBox(juce::Graphics &g, int width, int height, bool isButtonDown, int buttonX,
						  int buttonY, int buttonW, int buttonH, juce::ComboBox &box)
		{
			const auto bounds = juce::Rectangle<float>(0.5f, 0.5f, (float)width - 1.0f, (float)height - 1.0f);
			const float corner = cornerOf(bounds);
			auto fill = juce::Colour(palette.charcoalLight).withMultipliedAlpha(box.isEnabled() ? 1.0f : 0.5f);
			if (isButtonDown || box.isMouseOver(true))
				fill = fill.brighter(0.1f);
			g.setColour(fill);
			g.fillRoundedRectangle(bounds, corner);
			if (box.hasKeyboardFocus(false))
			{
				g.setColour(juce::Colour(palette.gold).withAlpha(opacity.alpha06));
				g.drawRoundedRectangle(bounds, corner, borders.base);
			}

			auto arrowZone = juce::Rectangle<float>((float)buttonX, (float)buttonY, (float)buttonW, (float)buttonH);

			IconLibrary::getInstance().draw(g, IconId::caretDown, arrowZone.reduced(4.0f),
											juce::Colour(palette.warmWhite).withAlpha(opacity.alpha04));
		}

		juce::Font getComboBoxFont(juce::ComboBox & /*box*/)
		{
			auto fontSize = typography.regular;
			return juce::Font(juce::FontOptions(fontFamily.notoRegular).withHeight(fontSize));
		}

		void positionComboBoxText(juce::ComboBox &box, juce::Label &label)
		{
			auto buttonWidth = juce::jmin(box.getHeight(), 24);

			label.setBounds(0, 0, box.getWidth() - buttonWidth, box.getHeight());

			label.setFont(getComboBoxFont(box));
			label.setJustificationType(juce::Justification::left);
			label.setColour(juce::Label::textColourId, juce::Colour(palette.warmWhite));
			label.setBorderSize({1, 10, 1, 5});
		}

		juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(juce::ComboBox &box, juce::Label &label)
		{
			return juce::PopupMenu::Options()
				.withTargetComponent(&box)
				.withParentComponent(ui::popupParent(box))
				.withItemThatMustBeVisible(box.getSelectedId())
				.withInitiallySelectedItem(box.getSelectedId())
				.withMinimumWidth(box.getWidth())
				.withMaximumNumColumns(1)
				.withStandardItemHeight(juce::jmax(24, label.getHeight()));
		}

		// How far a label's text may narrow to fit: its own setting, or not at all (cut with an ellipsis) when it has none.
		static float minimumHorizontalScale(const juce::Label &label)
		{
			return label.getMinimumHorizontalScale() > 0.0f ? label.getMinimumHorizontalScale() : 1.0f;
		}

		void drawLabel(juce::Graphics &g, juce::Label &label)
		{
			bool isSliderTextBox = (dynamic_cast<juce::Slider *>(label.getParentComponent()) != nullptr);

			float currentSize = label.getFont().getHeight();
			auto currentFont = label.getFont();
			auto fontName = currentFont.getTypefaceName();

			if (fontName == fontFamily.title->getName())
			{
				g.setFont(juce::FontOptions(fontFamily.title).withHeight(currentSize));
			}
			else
			{
				if (label.getFont().isBold())
				{
					g.setFont(juce::FontOptions(fontFamily.notoBold).withHeight(currentSize));
				}
				else if (label.getFont().isItalic())
				{
					g.setFont(juce::FontOptions(fontFamily.notoItalic).withHeight(currentSize));
				}
				else
				{
					g.setFont(juce::FontOptions(fontFamily.notoRegular).withHeight(currentSize));
				}
			}

			if (isSliderTextBox)
			{
				auto bounds = label.getLocalBounds().toFloat();
				g.setColour(juce::Colour(palette.charcoalDark));
				g.fillRoundedRectangle(bounds, borders.corner);
				g.setColour(juce::Colour(palette.steelGrey).withAlpha(0.4f));
				g.drawRoundedRectangle(bounds.reduced(0.5f), borders.corner, 0.8f);

				if (!label.isBeingEdited())
				{
					auto alpha = label.isEnabled() ? 1.0f : 0.5f;
					g.setColour(label.findColour(juce::Label::textColourId).withMultipliedAlpha(alpha));
					auto textArea = getLabelBorderSize(label).subtractedFrom(label.getLocalBounds());
					g.drawFittedText(label.getText(), textArea, label.getJustificationType(),
									 juce::jmax(1, (int)((float)textArea.getHeight() / label.getFont().getHeight())), minimumHorizontalScale(label));
				}
				return;
			}

			g.fillAll(label.findColour(juce::Label::backgroundColourId));
			if (!label.isBeingEdited())
			{
				auto alpha = label.isEnabled() ? 1.0f : 0.5f;
				auto textColour = label.findColour(juce::Label::textColourId).withMultipliedAlpha(alpha);
				g.setColour(textColour);
				auto textArea = getLabelBorderSize(label).subtractedFrom(label.getLocalBounds());

				float fontHeight = label.getFont().getHeight();
				if (textArea.isEmpty() || fontHeight <= 0.0f)
					return;

				g.drawFittedText(label.getText(), textArea, label.getJustificationType(),
								 juce::jmax(1, (int)((float)textArea.getHeight() / fontHeight)), minimumHorizontalScale(label));
			}
			else if (label.isEnabled())
			{
				g.setColour(label.findColour(juce::Label::outlineColourId));
			}
		}

		juce::BorderSize<int> getLabelBorderSize(juce::Label &label)
		{
			return label.getBorderSize();
		}

		const juce::Identifier &getDrawTicksPropertyId()
		{
			static const juce::Identifier id("drawTicks");
			return id;
		}

		const juce::Identifier &getDrawTicksSmallPropertyId()
		{
			static const juce::Identifier id("drawTicksSmall");
			return id;
		}

		void drawLinearSlider(juce::Graphics &g, int x, int y, int width, int height, float sliderPos,
							  float /*minSliderPos*/, float /*maxSliderPos*/,
							  const juce::Slider::SliderStyle style, juce::Slider &slider)
		{
			auto accentColour = slider.isColourSpecified(juce::Slider::thumbColourId)
									? slider.findColour(juce::Slider::thumbColourId)
									: juce::Colour(palette.terracotta);

			if (style == juce::Slider::LinearVertical || style == juce::Slider::LinearHorizontal)
			{
				const bool isVertical = (style == juce::Slider::LinearVertical);
				auto trackWidth = juce::jmin(5.0f, (float)(isVertical ? width : height) * 0.20f);

				juce::Point<float> startPoint, endPoint;
				if (isVertical)
				{
					auto cx = (float)x + (float)width * 0.5f;
					startPoint = {cx, (float)y};
					endPoint = {cx, (float)(y + height)};
				}
				else
				{
					auto cy = (float)y + (float)height * 0.5f;
					startPoint = {(float)x, cy};
					endPoint = {(float)(x + width), cy};
				}

				auto trackRect = juce::Rectangle<float>(startPoint, endPoint).expanded(trackWidth * 0.5f);

				const auto &props = slider.getProperties();
				int numTicks = props[getDrawTicksPropertyId()];
				if (numTicks >= 2)
				{
					const bool small = (bool)props[getDrawTicksSmallPropertyId()];
					drawGraduationTicks(g, trackRect, numTicks, isVertical, small);
				}

				g.setColour(juce::Colour(palette.charcoal));
				g.fillRoundedRectangle(trackRect, trackWidth * 0.5f);

				if (isVertical)
				{
					float thumbY = sliderPos;
					float bottomY = (float)(y + height);
					float cx = (float)x + (float)width * 0.5f;

					auto fillRect = juce::Rectangle<float>(cx - trackWidth * 0.5f, thumbY, trackWidth, bottomY - thumbY);

					if (fillRect.getHeight() > 0.5f)
					{
						g.setColour(accentColour.withAlpha(0.5f));
						g.fillRoundedRectangle(fillRect, trackWidth * 0.5f);
					}
				}

				g.setColour(juce::Colour(palette.charcoalLight).withAlpha(0.5f));
				g.drawRoundedRectangle(trackRect, trackWidth * 0.5f, 0.6f);

				// the same capsule both ways, across the track
				const float capsuleW = isVertical ? 20.0f : 12.0f, capsuleH = isVertical ? 12.0f : 20.0f;
				const float capsuleR = borders.corner * 2;

				juce::Rectangle<float> capsule;
				if (isVertical)
					capsule =
						juce::Rectangle<float>(capsuleW, capsuleH).withCentre({(float)x + (float)width * 0.5f, sliderPos});
				else
					capsule =
						juce::Rectangle<float>(capsuleW, capsuleH).withCentre({sliderPos, (float)y + (float)height * 0.5f});

				g.setColour(juce::Colours::black.withAlpha(0.5f));
				g.fillRoundedRectangle(capsule.translated(0, 2.0f), capsuleR);
				g.setColour(juce::Colours::black.withAlpha(0.3f));
				g.fillRoundedRectangle(capsule.translated(0, 1.0f), capsuleR);

				juce::ColourGradient bodyGradient(juce::Colour(palette.charcoalLight).brighter(0.15f), capsule.getX(),
												  capsule.getY(), juce::Colour(palette.charcoal).darker(0.2f), capsule.getX(),
												  capsule.getBottom(), false);
				bodyGradient.addColour(0.5, juce::Colour(palette.charcoalLight).darker(0.05f));
				g.setGradientFill(bodyGradient);
				g.fillRoundedRectangle(capsule, capsuleR);

				g.setColour(juce::Colours::white.withAlpha(0.10f));
				g.fillRoundedRectangle(capsule.withHeight(capsule.getHeight() * 0.45f), capsuleR);

				bool isActive = slider.isMouseOverOrDragging();
				g.setColour(isActive ? juce::Colour(palette.charcoalLight).withAlpha(0.95f)
									 : juce::Colour(palette.charcoalLight).withAlpha(0.55f));
				g.drawRoundedRectangle(capsule.reduced(0.5f), capsuleR, 0.8f);

				if (isVertical)
				{
					const float lineThick = 2.0f;
					float lx = capsule.getCentreX() - lineThick * 0.5f;
					float ly = capsule.getY() + 2.0f;
					float lh = capsule.getHeight() - 4.0f;
					if (lh > 1.0f)
					{
						g.setColour(accentColour.withAlpha(isActive ? 1.0f : 0.85f));
						g.fillRoundedRectangle(lx, ly, lineThick, lh, lineThick * 0.5f);
					}
				}
				else
				{
					const float lineThick = 2.0f;
					float lx = capsule.getCentreX() - lineThick * 0.5f;
					float ly = capsule.getY() + 2.0f;
					float lh = capsule.getHeight() - 4.0f;
					if (lh > 1.0f)
					{
						g.setColour(accentColour.withAlpha(isActive ? 1.0f : 0.85f));
						g.fillRoundedRectangle(lx, ly, lineThick, lh, lineThick * 0.5f);
					}
				}
			}
		}

		void drawGraduationTicks(juce::Graphics &g, juce::Rectangle<float> trackRect, int numTicks,
								 bool isVertical, bool small)
		{
			const float majorLen = small ? 5.0f : 9.0f;
			const float minorLen = small ? 3.0f : 5.0f;
			const float majorThick = small ? 1.0f : 1.5f;
			const float minorThick = small ? 0.8f : 1.0f;
			const float majorAlpha = 0.65f;
			const float centreAlpha = 0.85f;
			const float minorAlpha = 0.32f;
			const float gap = small ? 2.0f : 3.0f;

			const int lastIdx = numTicks - 1;
			const int midIdx = lastIdx / 2;

			auto colour = juce::Colour(palette.warmWhite);

			for (int i = 0; i < numTicks; ++i)
			{
				const float t = (float)i / (float)lastIdx;

				const bool isEdge = (i == 0 || i == lastIdx);
				const bool isMid = (i == midIdx && (numTicks % 2) == 1);
				const bool isMajor = (isEdge || isMid);

				const float len = isMajor ? majorLen : minorLen;
				const float thick = isMajor ? majorThick : minorThick;
				float alpha = minorAlpha;
				if (isMid)
					alpha = centreAlpha;
				else if (isEdge)
					alpha = majorAlpha;

				g.setColour(colour.withAlpha(alpha));

				if (isVertical)
				{
					const float ty = trackRect.getY() + t * trackRect.getHeight();
					g.fillRect(juce::Rectangle<float>(trackRect.getX() - gap - len, ty - thick * 0.5f, len, thick));
					g.fillRect(juce::Rectangle<float>(trackRect.getRight() + gap, ty - thick * 0.5f, len, thick));
				}
				else
				{
					const float tx = trackRect.getX() + t * trackRect.getWidth();
					g.fillRect(juce::Rectangle<float>(tx - thick * 0.5f, trackRect.getY() - gap - len, thick, len));
					g.fillRect(juce::Rectangle<float>(tx - thick * 0.5f, trackRect.getBottom() + gap, thick, len));
				}
			}
		}

		void drawRotarySlider(juce::Graphics &g, int x, int y, int width, int height,
							  float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
							  juce::Slider &slider)
		{
			auto accentColour = slider.isColourSpecified(juce::Slider::rotarySliderFillColourId)
									? slider.findColour(juce::Slider::rotarySliderFillColourId)
									: juce::Colour(palette.terracotta);

			if (!slider.isEnabled())
			{
				accentColour = juce::Colour(palette.darkGrey);
			}

			const bool hasOctaveStops = (bool)slider.getProperties().getWithDefault(getOctaveTunePropertyId(), false);
			const bool hasLfoSyncStops = (bool)slider.getProperties().getWithDefault(getLfoSyncRatePropertyId(), false);
			auto bounds = juce::Rectangle<float>((float)x, (float)y, (float)width, (float)height)
							  .reduced(hasOctaveStops ? 8.5f : 5.0f);
			auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
			const float lineW = radius * 0.18f;
			auto arcRadius = radius - lineW * 0.5f;

			juce::Path backgroundArc;
			backgroundArc.addCentredArc(bounds.getCentreX(), bounds.getCentreY(), arcRadius, arcRadius, 0.0f, rotaryStartAngle,
										rotaryEndAngle, true);

			g.setColour(juce::Colour(palette.darkGrey).withAlpha(slider.isEnabled() ? 0.75f : 0.4f));
			g.strokePath(backgroundArc,
						 juce::PathStrokeType(juce::jmax(1.2f, radius * 0.09f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

			if (hasOctaveStops)
			{
				const float minimum = static_cast<float>(slider.getMinimum());
				const float maximum = static_cast<float>(slider.getMaximum());
				if (maximum > minimum)
				{
					const float firstOctave = std::ceil(minimum / 12.0f) * 12.0f;
					const auto previousFont = g.getCurrentFont();
					g.setFont(juce::FontOptions(8.0f, juce::Font::bold));
					for (float semitones = firstOctave; semitones <= maximum; semitones += 12.0f)
					{
						const float proportion = (semitones - minimum) / (maximum - minimum);
						const float angle = rotaryStartAngle + proportion * (rotaryEndAngle - rotaryStartAngle);
						const float directionX = std::sin(angle), directionY = -std::cos(angle);
						const float innerRadius = radius + lineW * 0.15f;
						const bool referenceOctave = std::abs(semitones) < 0.001f;
						const float outerRadius = radius + lineW * (referenceOctave ? 1.7f : 1.35f);
						g.setColour(accentColour.withAlpha(referenceOctave ? 1.0f : 0.8f));
						g.drawLine(bounds.getCentreX() + directionX * innerRadius,
								   bounds.getCentreY() + directionY * innerRadius,
								   bounds.getCentreX() + directionX * outerRadius,
								   bounds.getCentreY() + directionY * outerRadius,
								   referenceOctave ? 1.25f : 1.0f);

						const int octave = static_cast<int>(std::lround(semitones / 12.0f));
						const juce::String label = octave > 0 ? juce::String("+") + juce::String(octave) : juce::String(octave);
						const float labelRadius = radius + 6.0f;
						const auto labelBounds = juce::Rectangle<float>(20.0f, 12.0f).withCentre(juce::Point<float>(bounds.getCentreX() + directionX * labelRadius, bounds.getCentreY() + directionY * labelRadius));
						g.setColour(accentColour.withAlpha(referenceOctave ? 1.0f : 0.85f));
						g.drawText(label, labelBounds, juce::Justification::centred);
					}
					g.setFont(previousFont);
				}
			}
			else if (hasLfoSyncStops)
			{
				constexpr int SYNC_DIVISIONS = 9;
				for (int tick = 0; tick < SYNC_DIVISIONS; ++tick)
				{
					const float proportion = static_cast<float>(tick) / static_cast<float>(SYNC_DIVISIONS - 1);
					const float angle = rotaryStartAngle + proportion * (rotaryEndAngle - rotaryStartAngle);
					const float directionX = std::sin(angle), directionY = -std::cos(angle);
					const bool selectedTick = std::abs(proportion - sliderPosProportional) < 0.001f;
					const float innerRadius = radius + lineW * 0.15f;
					const float outerRadius = radius + lineW * (selectedTick ? 1.45f : 1.0f);
					g.setColour(accentColour.withAlpha(selectedTick ? 1.0f : 0.72f));
					g.drawLine(bounds.getCentreX() + directionX * innerRadius,
						bounds.getCentreY() + directionY * innerRadius,
						bounds.getCentreX() + directionX * outerRadius,
						bounds.getCentreY() + directionY * outerRadius,
						selectedTick ? 1.1f : 0.8f);
				}
			}

			const BrushArc brush{bounds.getCentre(), radius, arcRadius, rotaryStartAngle, rotaryEndAngle};
			g.setColour(accentColour);
			g.fillPath(brush.stroke(sliderPosProportional, isSigned(slider) ? 0.5f : 0.0f));

			// The sequencer holds a curve for it: a touch of amber between the ends of the dial.
			if (isCurved(slider))
			{
				const auto foot = bounds.getCentre().translated(0.0f, arcRadius);
				g.setColour(juce::Colour(palette.amber));
				g.fillPath(BrushStroke::line(foot.translated(-0.26f * radius, 0.0f), foot.translated(0.26f * radius, 0.0f), juce::jmax(2.5f, 0.16f * radius)));
			}

			// What moves the knob: a curve of the sequencer in amber, a gesture in white.
			const auto light = [&](float at, float size, juce::Colour colour)
			{
				const float dot = juce::jmax(2.0f, radius * size);
				const auto place = juce::Rectangle<float>(2.0f * dot, 2.0f * dot).withCentre(brush.at(juce::jlimit(0.0f, 1.0f, at)));
				g.setColour(juce::Colour(palette.obsidian));
				g.fillEllipse(place.expanded(1.5f));
				g.setColour(colour);
				g.fillEllipse(place);
			};
			if (const auto played = modulation(slider, Mover::Sequence))
				light(*played, 0.17f, juce::Colour(palette.amber));
			if (const auto amount = modulation(slider, Mover::Gesture))
				light(sliderPosProportional + *amount, 0.13f, juce::Colour(palette.warmWhite));
			if (const auto felt = modulation(slider, Mover::Feel))
			{
				// Inside the dial, clear of the gesture and score markers.
				const float inner = arcRadius * 0.68f;
				const BrushArc path{bounds.getCentre(), inner, inner, rotaryStartAngle, rotaryEndAngle};
				const auto to = path.at(*felt);
				const float dot = juce::jmax(1.7f, radius * 0.11f);
				const auto ink = juce::Colour(palette.cyan);
				g.setColour(ink.withAlpha(0.65f));
				g.fillPath(path.stroke(*felt, sliderPosProportional));
				g.setColour(ink);
				g.fillEllipse(juce::Rectangle<float>(dot * 2, dot * 2).withCentre(to));
			}
		}

		void drawScrollbar(juce::Graphics &g, juce::ScrollBar &scrollbar, int x, int y, int width,
						   int height, bool isScrollbarVertical, int thumbStartPosition, int thumbSize,
						   bool isMouseOver, bool isMouseDown)
		{
			juce::Rectangle<float> thumbBounds;

			if (isScrollbarVertical)
				thumbBounds = juce::Rectangle<float>((float)x, (float)thumbStartPosition, (float)width, (float)thumbSize);
			else
				thumbBounds = juce::Rectangle<float>((float)thumbStartPosition, (float)y, (float)thumbSize, (float)height);

			auto thumbColour = scrollbar.findColour(juce::ScrollBar::thumbColourId);

			if (isMouseDown)
				thumbColour = thumbColour.brighter(0.2f);
			else if (isMouseOver)
				thumbColour = thumbColour.brighter(0.1f);

			g.setColour(thumbColour);
			// A thread on the edge, wider under the pointer; the whole width answers.
			const float slack = (isScrollbarVertical ? thumbBounds.getWidth() : thumbBounds.getHeight()) * (isMouseOver || isMouseDown ? 0.2f : 0.32f);
			thumbBounds = isScrollbarVertical ? thumbBounds.reduced(slack, 2.0f) : thumbBounds.reduced(2.0f, slack);
			g.fillRoundedRectangle(thumbBounds, 0.5f * juce::jmin(thumbBounds.getWidth(), thumbBounds.getHeight()));
		}

		void drawPopupMenuBackground(juce::Graphics &g, int width, int height)
		{
			g.fillAll(juce::Colour(palette.charcoalDark));
			Textures::lay(g, Textures::getInstance().cloth());
			g.setColour(juce::Colour(palette.darkGrey));
			g.drawRect(0, 0, width, height, 1);
		}

		void drawPopupMenuItem(juce::Graphics &g, const juce::Rectangle<int> &area, bool isSeparator,
							   bool isActive, bool isHighlighted, bool isTicked, bool hasSubMenu,
							   const juce::String &text, const juce::String & /*shortcutKeyText*/,
							   const juce::Drawable *icon, const juce::Colour *textColourToUse)
		{
			if (isSeparator)
			{
				auto separatorBounds = area.reduced(5, 0);
				g.setColour(juce::Colour(palette.charcoalLight).withAlpha(0.5f));
				g.drawLine(static_cast<float>(separatorBounds.getX()), static_cast<float>(separatorBounds.getCentreY()),
						   static_cast<float>(separatorBounds.getRight()), static_cast<float>(separatorBounds.getCentreY()), 0.5f);
				return;
			}

			if (isHighlighted && isActive)
			{
				g.setColour(juce::Colour(palette.gold).withAlpha(0.22f));
				g.fillRoundedRectangle(area.toFloat().reduced(3.0f, 1.0f), static_cast<float>(borders.corner));
			}

			auto textColour = (textColourToUse != nullptr) ? *textColourToUse : juce::Colour(palette.warmWhite);
			if (!isActive)
				textColour = textColour.withAlpha(0.4f);

			g.setFont(juce::Font(juce::FontOptions(fontFamily.notoRegular).withHeight(typography.regular)));

			auto itemBounds = area.reduced(10, 0);
			if (isTicked)
			{
				auto tickArea = itemBounds.removeFromLeft(15).toFloat();
				g.setColour(juce::Colour(palette.gold));
				g.fillEllipse(tickArea.withSizeKeepingCentre(6.0f, 6.0f));
			}
			if (icon != nullptr)
			{
				const auto iconArea = itemBounds.removeFromLeft(area.getHeight()).toFloat().reduced(4.0f);
				icon->drawWithin(g, iconArea, juce::RectanglePlacement::centred, isActive ? 1.0f : 0.4f);
				itemBounds.removeFromLeft(4);
			}

			if (hasSubMenu)
			{
				auto subMenuArea = itemBounds.removeFromRight(14).toFloat().translated(2.0f, 0.0f);
				IconLibrary::getInstance().draw(g, IconId::caretRight, subMenuArea.reduced(5.0f),
												juce::Colour(palette.warmWhite)
													.withAlpha(isActive ? opacity.alpha04 : opacity.alpha04 * 0.4f));
			}

			g.setColour(textColour);
			g.drawText(text, itemBounds, juce::Justification::centredLeft, true);
		}

		void fillTextEditorBackground(juce::Graphics &g, int width, int height, juce::TextEditor &textEditor)
		{
			auto bounds = juce::Rectangle<float>(0.5f, 0.5f, (float)width - 1.0f, (float)height - 1.0f);
			const float corner = borders.corner;

			if (!textEditor.isEnabled())
			{
				g.setColour(juce::Colour(palette.charcoal).withAlpha(0.5f));
				g.fillRoundedRectangle(bounds, corner);
				return;
			}

			g.setColour(juce::Colours::black.withAlpha(0.25f));
			g.fillRoundedRectangle(bounds.translated(0, 1.0f), corner);

			g.setColour(juce::Colour(palette.charcoal));
			g.fillRoundedRectangle(bounds, corner);
		}

		void drawTextEditorOutline(juce::Graphics &g, int width, int height, juce::TextEditor &textEditor)
		{
			if (!textEditor.isEnabled())
				return;

			auto bounds = juce::Rectangle<float>(0.5f, 0.5f, (float)width - 1.0f, (float)height - 1.0f);
			const float corner = borders.corner;

			if (textEditor.hasKeyboardFocus(true))
			{
				g.setColour(juce::Colour(palette.steelGrey).withAlpha(0.15f));
				g.drawRoundedRectangle(bounds.expanded(1.5f), corner + 1.5f, 1.5f);

				g.setColour(juce::Colour(palette.steelGrey));
				g.drawRoundedRectangle(bounds, corner, 1.5f);
			}
			else if (textEditor.isMouseOver(true))
			{
				g.setColour(juce::Colour(palette.steelGrey).withAlpha(0.5f));
				g.drawRoundedRectangle(bounds, corner, 1.0f);
			}
			else
			{
				g.setColour(juce::Colour(palette.steelGrey).withAlpha(0.4f));
				g.drawRoundedRectangle(bounds, corner, 0.8f);
			}
		}

		void drawProgressBar(juce::Graphics &g, juce::ProgressBar &bar, int width, int height,
							 double progress, const juce::String &textToShow)
		{
			const auto background = bar.findColour(juce::ProgressBar::backgroundColourId);
			const auto foreground = bar.findColour(juce::ProgressBar::foregroundColourId);

			auto bounds = juce::Rectangle<float>(0.5f, 0.5f, (float)width - 1.0f, (float)height - 1.0f);
			const float corner = borders.corner;

			g.setColour(juce::Colours::black.withAlpha(0.25f));
			g.fillRoundedRectangle(bounds.translated(0, 1.0f), corner);

			g.setColour(background);
			g.fillRoundedRectangle(bounds, corner);

			juce::Rectangle<float> filled;

			if (progress >= 0.0)
				filled = bounds.withWidth(bounds.getWidth() * (float)juce::jlimit(0.0, 1.0, progress));
			else
			{
				const float phase = (float)(juce::Time::getMillisecondCounter() % 2000) / 2000.0f;
				const float t = phase < 0.5f ? phase * 2.0f : (1.0f - phase) * 2.0f;
				const float segW = bounds.getWidth() * 0.3f;
				filled = bounds.withWidth(segW).withX(bounds.getX() + t * (bounds.getWidth() - segW));
			}

			if (filled.getWidth() > 1.0f)
			{
				g.setColour(foreground);
				g.fillRoundedRectangle(filled, corner);

				g.setColour(juce::Colours::white.withAlpha(0.06f));
				g.fillRoundedRectangle(filled.withHeight(filled.getHeight() * 0.45f), corner);
			}

			g.setColour(foreground.brighter(0.2f).withAlpha(0.4f));
			g.drawRoundedRectangle(bounds, corner, borders.sm);

			if (textToShow.isNotEmpty() && progress >= 0.0)
			{
				g.setFont(juce::Font(juce::FontOptions(fontFamily.notoBold).withHeight(typography.regular)));

				const auto textArea = juce::Rectangle<int>(0, 0, width, height);
				const auto filledInt = filled.getSmallestIntegerContainer();

				{
					juce::Graphics::ScopedSaveState save(g);
					g.excludeClipRegion(filledInt);
					g.setColour(juce::Colour(palette.warmWhite).withAlpha(0.9f));
					g.drawText(textToShow, textArea, juce::Justification::centred);
				}

				{
					juce::Graphics::ScopedSaveState save(g);
					g.reduceClipRegion(filledInt);
					g.setColour(background.darker(0.2f));
					g.drawText(textToShow, textArea, juce::Justification::centred);
				}
			}
		}

		juce::CaretComponent *createCaretComponent(juce::Component *keyFocusOwner)
		{
			auto *caret = new juce::CaretComponent(keyFocusOwner);
			caret->setColour(juce::CaretComponent::caretColourId, juce::Colour(palette.steelGrey));
			return caret;
		}

		// What moves a knob besides the hand: a gesture, by how much; a curve of the sequencer, to where. Shares of its travel.
		enum class Mover { Gesture, Sequence, Feel };
		static void setModulation(juce::Slider &slider, Mover mover, std::optional<float> amount)
		{
			auto &props = slider.getProperties();
			const auto &id = moverId(mover);
			const bool changed = amount && slider.isEnabled() ? props.set(id, *amount) : props.remove(id);
			if (changed)
				slider.repaint();
		}

		// A knob that goes both ways from its middle.
		static void setSigned(juce::Slider &slider) { slider.getProperties().set("signedKnob", true); }
		static bool isSigned(const juce::Slider &slider) { return slider.getProperties().contains("signedKnob"); }

		// Whether the sequencer has a curve for this knob, playing or not.
		static void setCurved(juce::Slider &slider, bool curved)
		{
			static const juce::Identifier id("sequenceCurve");
			auto &props = slider.getProperties();
			if (curved ? props.set(id, true) : props.remove(id))
				slider.repaint();
		}
		static bool isCurved(const juce::Slider &slider) { return slider.getProperties().contains("sequenceCurve"); }

		static std::optional<float> modulation(const juce::Slider &slider, Mover mover)
		{
			// A control or its parent may be disabled between the last VBlank and this paint.
			if (slider.isEnabled())
				if (const auto *value = slider.getProperties().getVarPointer(moverId(mover)))
					return static_cast<float>(*value);
			return std::nullopt;
		}

		static const juce::Identifier &moverId(Mover mover)
		{
			static const juce::Identifier gesture("modAmount"), sequence("sequencePosition"), feel("feelPosition");
			return mover == Mover::Feel ? feel : mover == Mover::Gesture ? gesture : sequence;
		}

		const juce::Identifier &getOctaveTunePropertyId()
		{
			static const juce::Identifier id("octaveTune");
			return id;
		}

		const juce::Identifier &getLfoSyncRatePropertyId()
		{
			static const juce::Identifier id("lfoSyncRate");
			return id;
		}

	private:
		// Small controls are pills, larger ones only soft.
		static float cornerOf(juce::Rectangle<float> bounds) { return juce::jmin(ui::CONTROL_CORNER, 0.5f * juce::jmin(bounds.getWidth(), bounds.getHeight())); }

		const ui::Palette &palette = ui::palette();
		const Borders borders{};
		const Dimensions dimensions{};
		const Typography typography{};
		const Opacity opacity{};
		const Spacing spacing{};

		FontFamily fontFamily;

		const juce::Colour backgroundDeep{palette.obsidian};
		const juce::Colour backgroundDark{palette.charcoalDark};
		const juce::Colour backgroundLight{palette.charcoalLight};
		const juce::Colour textPrimary{palette.warmWhite};
		const juce::Colour lightGrey{palette.mediumGrey};
		const juce::Colour buttonPrimary{palette.cyan};
		const juce::Colour buttonSuccess{palette.sageGreen};
		const juce::Colour scrollbarThumb{palette.coolGrey};
		const juce::Colour warmWhite{palette.warmWhite};
	};
} // namespace grm
