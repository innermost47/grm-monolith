// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <BinaryData.h>
#include <iterator>
#include "core/engine/CoreConstants.hpp"
#include "models/light/Palette.hpp"

namespace ui {
	// A tab can move when the available space or the host changes.
	inline int tabKey(const juce::String &name) { return name.hashCode() & 0x7fffffff; }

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
		rollChord,
		rollSlide,
		quantize,
		speakerSlash,
		speakerHigh,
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
		player,
		stepsDice,
		diceJoin,
		keepStrokes,
		loop,
		cornersOut,
		fitWidth,
		pencil,
		selectArea,
		scissors,
		duplicate,
		velocity,
		lockOpen,
		lockClosed,
		record,
		overdub,
		rewrite,
		viewOverview,
		viewFocus,
		viewRoom,
		viewLook,
		home,
		moduleSounds,
		viewGestures,
		settings,
		metronome,
		frameModules,
		cross,
		roll,
		drone,
		routeSteps,
		routePitch,
		hand,
		feel,
		diceRules,
		dockSequencer,
		dockMixer,
		mapping,
		oneTrack,
		foldCard,
		foldTracks,
		unfoldTracks,
		playOne,
		playLegato,
		playChord,
		playByString,
		playStringLegato,
		breathEndless,
		breathRunsOut,
		breathCircular,
		breathFind,
		keysNotes,
		keysPads,
		keysHoles,
		keysPipes,
		keysHarmonics,
		keysMouth,
		keysWords,
		trackAlpha, trackBeta, trackGamma, trackDelta,
		sort,
		count
	};

	inline constexpr std::size_t ICON_COUNT = static_cast<std::size_t>(IconId::count);
	inline constexpr int HEADER_BUTTON_SIZE = 26;

	// Between the two parts of a label ("Body · Membrane"), UTF-8.
	inline constexpr const char *LABEL_SEPARATOR = " \xc2\xb7 ";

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
		{IconId::rollChord, "roll-chord.svg"},
		{IconId::rollSlide, "roll-slide.svg"},
		{IconId::quantize, "phrase-quantize.svg"},
		{IconId::speakerSlash, "speaker-slash.svg"},
		{IconId::speakerHigh, "speaker-high.svg"},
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
		{IconId::player, "player.svg"},
		{IconId::stepsDice, "steps-dice.svg"},
		{IconId::diceJoin, "dice-join.svg"},
		{IconId::keepStrokes, "keep-strokes.svg"},
		{IconId::loop, "loop.svg"},
		{IconId::cornersOut, "corners-out.svg"},
		{IconId::fitWidth, "fit-width.svg"},
		{IconId::sort, "sort.svg"},
		{IconId::pencil, "phrase-pencil.svg"},
		{IconId::selectArea, "select-area.svg"},
		{IconId::scissors, "scissors.svg"},
		{IconId::duplicate, "duplicate.svg"},
		{IconId::velocity, "target-velocity.svg"},
		{IconId::lockOpen, "lock-open.svg"},
		{IconId::lockClosed, "lock-closed.svg"},
		{IconId::settings, "settings.svg"},
		{IconId::metronome, "metronome.svg"},
		{IconId::record, "phrase-record.svg"},
		{IconId::overdub, "record-overdub.svg"},
		{IconId::rewrite, "record-rewrite.svg"},
		{IconId::viewOverview, "view-overview.svg"},
		{IconId::viewFocus, "view-focus.svg"},
		{IconId::viewRoom, "view-room.svg"},
		{IconId::viewLook, "view-look.svg"},
		{IconId::home, "home.svg"},
		{IconId::moduleSounds, "module-sounds.svg"},
		{IconId::viewGestures, "wave-sine.svg"},
		{IconId::frameModules, "frame-modules.svg"},
		{IconId::cross, "x.svg"},
		{IconId::roll, "piano-keys.svg"},
		{IconId::drone, "drone.svg"},
		{IconId::routeSteps, "route-steps.svg"},
		{IconId::routePitch, "route-pitch.svg"},
		{IconId::hand, "play-hand.svg"},
		{IconId::feel, "feel.svg"},
		{IconId::diceRules, "dice-rules.svg"},
		{IconId::dockSequencer, "dock-sequencer.svg"},
		{IconId::dockMixer, "dock-mixer.svg"},
		{IconId::mapping, "mapping.svg"},
		{IconId::oneTrack, "one-track.svg"},
		{IconId::foldCard, "fold-card.svg"},
		{IconId::foldTracks, "fold-tracks.svg"},
		{IconId::unfoldTracks, "unfold-tracks.svg"},
		{IconId::playOne, "play-one.svg"},
		{IconId::playLegato, "play-legato.svg"},
		{IconId::playChord, "play-chord.svg"},
		{IconId::playByString, "play-by-string.svg"},
		{IconId::playStringLegato, "play-string-legato.svg"},
		{IconId::breathEndless, "breath-endless.svg"},
		{IconId::breathRunsOut, "breath-runs-out.svg"},
		{IconId::breathCircular, "breath-circular.svg"},
		{IconId::breathFind, "breath-find.svg"},
		{IconId::keysNotes, "keys-notes.svg"},
		{IconId::keysPads, "keys-pads.svg"},
		{IconId::keysHoles, "keys-holes.svg"},
		{IconId::keysPipes, "keys-pipes.svg"},
		{IconId::keysHarmonics, "keys-harmonics.svg"},
		{IconId::keysMouth, "keys-mouth.svg"},
		{IconId::keysWords, "keys-words.svg"},
		{IconId::trackAlpha, "track-alpha.svg"},
		{IconId::trackBeta, "track-beta.svg"},
		{IconId::trackGamma, "track-gamma.svg"},
		{IconId::trackDelta, "track-delta.svg"},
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
		if (trimmedUnit == "m" && absVal > 0.0 && absVal < 0.01) // a head is a fraction of a millimetre thick
			return juce::String(1000.0 * value, absVal < 0.001 ? 2 : 1) + " mm";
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
		else if (absVal < 0.00005)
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

	constexpr int SEGMENTS = 20;
	constexpr float FLOOR_DB = -60.0f;
	constexpr float ORANGE_FROM = 0.67f, RED_FROM = 0.90f;
	constexpr float CLIP_FROM = 0.95f;
	constexpr float RELEASE = 0.92f;
	constexpr int PEAK_HOLD_FRAMES = 45;
	constexpr float PEAK_FALL = 0.9f;
	constexpr float UNLIT_ALPHA = 0.1f;

	const Palette &palette(); // of the skin worn (Skins)

	inline juce::Colour VU_GREEN() { return juce::Colour(palette().sageGreen); }
	inline juce::Colour VU_ORANGE() { return juce::Colour(palette().amber); }
	inline juce::Colour VU_RED() { return juce::Colour(palette().terracotta); }
	inline juce::Colour VU_PEAK() { return juce::Colour(palette().warmWhite); }
	inline juce::Colour VU_CASE() { return juce::Colour(palette().obsidian); }
	inline juce::Colour GRID() { return juce::Colour(palette().charcoalLight); }
}
namespace ui
{
	inline constexpr float PANEL_CORNER = 18.0f;
	inline constexpr float CONTROL_CORNER = 11.0f;

	// The panel every zone of the window shares: a dark cloth with soft corners (see Textures).
	void drawPanelFrame(juce::Graphics &g, juce::Rectangle<float> bounds);
	// The same, in the skin of a module.
	void drawModuleFrame(juce::Graphics &g, juce::Rectangle<float> bounds, int module);

	// The colour of a module, and the lighter one its words are written in.
	juce::Colour moduleColour(int module);
	const Palette &modulePalette(int module); // of the skin this module wears

	inline juce::Colour moduleInk(int module) { return moduleColour(module).interpolatedWith(juce::Colour(modulePalette(module).warmWhite), 0.35f); }
	// The dark ground its body is drawn on.
	inline juce::Colour moduleWell(int module) { return juce::Colour(modulePalette(module).obsidian).interpolatedWith(moduleColour(module), 0.13f); }
}
