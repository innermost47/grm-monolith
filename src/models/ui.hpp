// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <BinaryData.h>
#include <iterator>
#include "../core/CoreConstants.hpp"

namespace ui {
	inline constexpr int PANEL_KNOB_HEIGHT = 34;

	enum class IconId
	{
		play,
		stop,
		arrowsClockwise,
		exportFile,
		strum,
		arpeggio,
		eraser,
		arrowCounterClockwise,
		arrowClockwise,
		musicNotes,
		filePlus,
		copySimple,
		copy,
		clipboard,
		trash,
		plus,
		minus,
		ghost,
		crosshair,
		speakerSlash,
		headphones,
		caretUp,
		caretDown,
		caretLeft,
		caretRight,
		floppyDisk,
		enterFullscreen,
		leaveFullscreen,
		stepsClone,
		stepsVary,
		stepsDice,
		loop,
		cornersOut,
		phrase,
		pencil,
		record,
		settings,
		count
	};

	inline constexpr std::size_t ICON_COUNT = static_cast<std::size_t>(IconId::count);
	inline constexpr int HEADER_BUTTON_SIZE = 26;

	// Between the two parts of a label ("Body · Membrane"), UTF-8.
	inline constexpr const char *LABEL_SEPARATOR = " \xc2\xb7 ";

	struct Palette
	{
		std::uint32_t obsidian = 0xff15110D;
		std::uint32_t charcoalDark = 0xff1A1510;
		std::uint32_t charcoal = 0xff241D17;
		std::uint32_t charcoalLight = 0xff352C24;
		std::uint32_t warmWhite = 0xffEDE8E0;
		std::uint32_t mediumGrey = 0xffB0A79B;
		std::uint32_t darkGrey = 0xff5A4F45;
		std::uint32_t steelGrey = 0xffA89E92;
		std::uint32_t coolGrey = 0xff8E8980;
		std::uint32_t terracotta = 0xffC96F4F;
		std::uint32_t terracottaLight = 0xffD98767;
		std::uint32_t terracottaPale = 0xffE39A7C;
		std::uint32_t terracottaDark = 0xff8F4C35;
		std::uint32_t sageGreen = 0xff8DB283;
		std::uint32_t amber = 0xffE0A860;
		std::uint32_t amberWarm = 0xffDFA35E;
		std::uint32_t gold = 0xffD9A54E;
		std::uint32_t goldLight = 0xffF0D08A; // the playing pattern's fill, bordered in gold
		std::uint32_t mauve = 0xff9C86B8;
		std::uint32_t teal = 0xff79A9AA;
		std::uint32_t cyan = 0xff8FBFC0;
		std::uint32_t emerald = 0xff8DB283;
		std::uint32_t slateBlue = 0xff7F8F98;
		std::uint32_t indigo = 0xff7C7AA6;
		std::uint32_t rose = 0xffC98298;
		std::uint32_t lime = 0xffA3B56A;
		std::uint32_t mutedSteel = 0xff857C71;
		std::uint32_t mossGreen = 0xff8A8A5E;
		std::uint32_t deepSlate = 0xff3A332B;
	};

	struct Opacity
	{
		float alpha01 = 0.1f;
		float alpha02 = 0.2f;
		float alpha03 = 0.3f;
		float alpha04 = 0.4f;
		float alpha06 = 0.6f;
		float alpha08 = 0.8f;
		float alpha09 = 0.9f;
	};

	struct Borders
	{
		float xs = 0.5f;
		float sm = 0.6f;
		float base = 1.0f;
		float xl = 1.2f;
		int corner = 8;
		float halfCorner = 0.5f;
		float listPanelCorner = 8.0f;
		float modalCorner = 18.0f;
	};

	struct Spacing
	{
		int xxs = 1;
		int xs = 2;
		int sm = 3;
		int base = 4;
		int md = 6;
		int lg = 8;
		int xl = 12;
		int padding = 6;
	};

	struct Typography
	{
		float xxs = 8.0f;
		float xs = 10.0f;
		float sm = 11.0f;
		float small = 12.0f;
		float info = 13.0f;
		float regular = 14.0f;
		float subtitle = 16.0f;
		float title = 16.0f;
		float xl = 18.0f;
		float xxl = 22.0f;
		float splash = 26.0f;
		float mixerKnobLabel = 9.0f;
		float sendKnobLabel = 12.0f;
		float mixerLabelName = 13.0f;
	};

	struct Dimensions
	{
		int iconButtonPadding = 5;
		int buttonHeight = 26;
		int modalWidth = 620;
		int modalSide = 170;
		int modalPadding = 24;
		int modalTitle = 34;
		int modalRow = 28;
		int modalButtonWidth = 110;
		int modalMinHeight = 240;
		int modalMaxHeight = 500;
		int meendValueWidth = 80;
		int sitarTabs = 36;
		int drumWidth = 760, drumHeight = 484, drumHint = 44;
		int sitarDiagram = 156;
		int tarabWidth = 862;
		int tarabHeight = 700;
		int tarabChoiceWidth = 174;
		int tarabIndexWidth = 44;
		int tarabControlWidth = 144;
		int notePickerPadding = 6;
		int stepEditorMinWidth = 320;
		float stepLaneAspect = 0.09f; // height of a curve against the width of its window
	};

	struct FontFamily
	{
		juce::Typeface::Ptr notoBold;
		juce::Typeface::Ptr notoItalic;
		juce::Typeface::Ptr notoRegular;
		juce::Typeface::Ptr title;

		static FontFamily load()
		{
			return FontFamily{
				juce::Typeface::createSystemTypefaceFor(BinaryData::notobold_ttf, BinaryData::notobold_ttfSize),
				juce::Typeface::createSystemTypefaceFor(BinaryData::notoitalic_ttf, BinaryData::notoitalic_ttfSize),
				juce::Typeface::createSystemTypefaceFor(BinaryData::notoregular_ttf, BinaryData::notoregular_ttfSize),
				juce::Typeface::createSystemTypefaceFor(BinaryData::title_ttf, BinaryData::title_ttfSize) };
		}

		static void applyFontSize(juce::Label& label, float newSize)
		{
			label.setFont(label.getFont().withHeight(newSize));
		}
	};

	struct IconFile
	{
		IconId id;
		const char* file;
	};

	struct Icon
	{
		juce::Path outline;
		juce::Rectangle<float> canvas;
	};

	inline constexpr std::array<IconFile, ICON_COUNT> ICON_FILES = { {
		{IconId::play, "play.svg"},
		{IconId::stop, "stop.svg"},
		{IconId::arrowsClockwise, "arrows-clockwise.svg"},
		{IconId::exportFile, "export.svg"},
		{IconId::strum, "strum.svg"},
		{IconId::arpeggio, "arpeggio.svg"},
		{IconId::eraser, "eraser.svg"},
		{IconId::arrowCounterClockwise, "arrow-counter-clockwise.svg"},
		{IconId::arrowClockwise, "arrow-clockwise.svg"},
		{IconId::musicNotes, "music-notes.svg"},
		{IconId::filePlus, "file-plus.svg"},
		{IconId::copySimple, "copy-simple.svg"},
		{IconId::copy, "copy.svg"},
		{IconId::clipboard, "clipboard.svg"},
		{IconId::trash, "trash.svg"},
		{IconId::plus, "plus.svg"},
		{IconId::minus, "minus.svg"},
		{IconId::ghost, "ghost.svg"},
		{IconId::crosshair, "crosshair.svg"},
		{IconId::speakerSlash, "speaker-slash.svg"},
		{IconId::headphones, "headphones.svg"},
		{IconId::caretUp, "caret-up.svg"},
		{IconId::caretDown, "caret-down.svg"},
		{IconId::caretLeft, "caret-left.svg"},
		{IconId::caretRight, "caret-right.svg"},
		{IconId::floppyDisk, "floppy-disk.svg"},
		{IconId::enterFullscreen, "enter-fullscreen.svg"},
		{IconId::leaveFullscreen, "leave-fullscreen.svg"},
		{IconId::stepsClone, "steps-clone.svg"},
		{IconId::stepsVary, "steps-vary.svg"},
		{IconId::stepsDice, "steps-dice.svg"},
		{IconId::loop, "loop.svg"},
		{IconId::cornersOut, "corners-out.svg"},
		{IconId::phrase, "phrase-curve.svg"},
		{IconId::pencil, "phrase-pencil.svg"},
		{IconId::settings, "settings.svg"},
		{IconId::record, "phrase-record.svg"},
		}
	};

	inline juce::String formatCompactSliderValue(double value, const juce::String& unit)
	{
		const auto trimmedUnit = unit.trim();

		if (trimmedUnit == "L/R")
		{
			int percent = static_cast<int>(std::round(value * 100.0));
			if (std::abs(percent) < 2)
				return "C";
			if (percent < 0)
				return juce::String(-percent) + "% L";
			return juce::String(percent) + "% R";
		}

		const double absVal = std::abs(value);
		juce::String numStr;

		if (absVal == 0.0)
		{
			numStr = "0";
		}
		else if (absVal >= 1.0e9)
		{
			numStr = juce::String(value / 1.0e9, 2) + "G";
		}
		else if (absVal >= 1.0e6)
		{
			numStr = juce::String(value / 1.0e6, 2) + "M";
		}
		else if (absVal >= 1.0e3)
		{
			numStr = juce::String(value / 1.0e3, (absVal >= 10.0e3 ? 0 : 1)) + "k";
		}
		else if (absVal >= 1.0e8)
		{
			char buf[32];
			std::snprintf(buf, sizeof(buf), "%.1e", value);
			numStr = juce::String(buf);
		}
		else if (absVal < 0.001)
		{
			numStr = "0";
		}
		else if (absVal < 0.01)
		{
			numStr = juce::String(value, 4);
		}
		else if (absVal < 10.0)
		{
			numStr = juce::String(value, 2);
		}
		else if (absVal < 100.0)
		{
			numStr = juce::String(value, 1);
		}
		else
		{
			numStr = juce::String(std::round(value));
		}

		return trimmedUnit.isEmpty() ? numStr : (numStr + " " + trimmedUnit);
	}

	inline std::uint32_t getColumnKnobColour(size_t colIndex, const ui::Palette& pal)
	{
		switch (colIndex)
		{
		case 0: return pal.amber;
		case 1: return pal.terracotta;
		case 2: return pal.teal;
		case 3: return pal.emerald;
		case 4: return pal.mauve;
		default: return pal.gold;
		}
	}

	constexpr int SEGMENTS = 20;
	constexpr float FLOOR_DB = -60.0f;
	constexpr float ORANGE_FROM = 0.67f, RED_FROM = 0.90f;
	constexpr float CLIP_FROM = 0.95f;
	constexpr float RELEASE = 0.92f;
	constexpr int PEAK_HOLD_FRAMES = 45;
	constexpr float PEAK_FALL = 0.9f;
	constexpr float UNLIT_ALPHA = 0.1f;

	inline constexpr Palette defaultPalette{};

	inline const juce::Colour VU_GREEN{ juce::Colour(defaultPalette.sageGreen) };
	inline const juce::Colour VU_ORANGE{ juce::Colour(defaultPalette.amber) };
	inline const juce::Colour VU_RED{ juce::Colour(defaultPalette.terracotta) };
	inline const juce::Colour VU_PEAK{ juce::Colour(defaultPalette.warmWhite) };
	inline const juce::Colour VU_CASE{ juce::Colour(defaultPalette.obsidian) };
	inline const juce::Colour GRID{ juce::Colour(defaultPalette.charcoalLight) };
}
namespace ui
{
	inline constexpr float PANEL_CORNER = 18.0f;
	inline constexpr float CONTROL_CORNER = 11.0f;

	// The panel every zone of the window shares: a dark cloth with soft corners (see Textures).
	void drawPanelFrame(juce::Graphics &g, juce::Rectangle<float> bounds);

	// The colour of a module, and the lighter one its words are written in.
	inline juce::Colour moduleColour(int module)
	{
		// More of them than modules today: a module added later has its own.
		const std::uint32_t colours[] = {defaultPalette.terracotta, defaultPalette.teal, defaultPalette.emerald, defaultPalette.mauve,
										 0xffC98AA0, 0xffB7A85E, 0xff7E93C4, 0xffB58A6A};
		static_assert(std::size(colours) >= instrument::NUM_MODULES);
		return juce::Colour(colours[static_cast<std::size_t>(module) % std::size(colours)]);
	}
	inline juce::Colour moduleInk(int module) { return moduleColour(module).interpolatedWith(juce::Colour(defaultPalette.warmWhite), 0.35f); }
	// The dark ground its body is drawn on.
	inline juce::Colour moduleWell(int module) { return juce::Colour(defaultPalette.obsidian).interpolatedWith(moduleColour(module), 0.13f); }
}
