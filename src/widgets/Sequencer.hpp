// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <functional>
#include <tuple>
#include "../core/ParameterRegistry.h"
#include "../core/EditHistory.h"
#include "../core/Tuning.h"
#include "../models/ChoiceIconSet.hpp"
#include "../models/ExciterType.hpp"
#include "../models/SequencerData.h"
#include "../models/ui.hpp"
#include "../style/Theme.hpp"
#include "../style/IconLibrary.h"
#include "../core/PhraseEdit.h"
#include "StepEditor.h"
#include "PhraseEditor.h"
#include "PhrasePainter.h"

class StepSequencerComponent : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
	// Each track plays its module with that module's exciter: `exciterOf(track)` reads it, `cycleExciter(track)`
	// moves the module to its next exciter.
	struct ExciterAccess
	{
		std::function<int(int)> exciterOf;
		std::function<void(int)> cycleExciter;
		std::function<float(int)> strikePositionOf; // normalized 0 (centre) .. 1 (edge)
		std::function<juce::String(int)> strikePointLabelOf;
		std::function<juce::String(int)> hardnessLabelOf;
		PhraseEditor::ControlOf controlOf; // a knob's name and sense on a track, for the phrase and step curves
	};

	// `hostDriven`: inside a DAW the host transport is the master; play and tempo are not editable here.
	StepSequencerComponent(instrument::SequencerData& data, instrument::EditHistory& history, instrument::PhraseRecorder& recorder, bool hostDriven, ExciterAccess exciters,
		const std::atomic<float>* midiModeParameter)
		: seqData(data), edits(history), followsHost(hostDriven), exciterAccess(std::move(exciters)), midiMode(midiModeParameter), phraseEditor(data, history, recorder, exciterAccess.controlOf)
	{
		meter.setName("Bar signature");
		meter.setTooltip("Bar signature. Auto follows the DAW, or 4/4 without a host.");
		meter.addItem("Auto", 1);
		for (int d : {4, 8, 2, 16})
		{
			meter.addSeparator();
			for (int n = 1; n <= 16; ++n)
			{
				const int id = instrument::SequencerGrid::signature(n, d);
				if (instrument::SequencerGrid::valid(id))
					meter.addItem(meterText(id), id);
			}
		}
		meter.onChange = [this]
		{
			edits.beginSequence();
			auto value = seqData.timing();
			value.meter = static_cast<std::int16_t>(meter.getSelectedId() == 1 ? 0 : meter.getSelectedId());
			seqData.setTiming(value);
			edits.endSequence();
			refreshGrid();
		};
		triplets.setTooltip("Triplets: divide each denominator unit into three steps");
		triplets.onClick = [this]
		{
			edits.beginSequence();
			auto value = seqData.timing();
			value.triplets = !value.triplets;
			seqData.setTiming(value);
			edits.endSequence();
			refreshGrid();
		};
		page.onClick = [this]
		{
			first = last() == grid.count() ? 0 : last();
			refreshGrid();
		};
		page.setTooltip("Next page of this bar");
		addAndMakeVisible(meter);
		addAndMakeVisible(triplets);
		addAndMakeVisible(page);
		addChildComponent(phraseEditor);
		phraseEditor.onClose = [this] { repaint(); };
		phraseEditor.onResize = [this](bool tall)
		{
			if (onTallChange)
				onTallChange(tall);
		};
		refreshGrid();
		vblankAttachment = juce::VBlankAttachment(this, [this](double) {
			const float tempo = seqData.displayedTempo();
			bool changed = tempo != drawnTempo;
			drawnTempo = tempo;
			const auto current = seqData.grid();
			if (lastDrawnPattern != seqData.editedPattern.load() && first != 0)
			{
				first = 0;
				refreshGrid();
			}
			if (current.meter != grid.meter || current.triplets != grid.triplets || automatic != (seqData.timing().meter == 0))
				refreshGrid();
			const bool playheadVisible = shouldShowPlayhead();
			const int step = playheadVisible ? seqData.currentStep.load() : -1;
			const int pattern = seqData.editedPattern.load();
			const bool hostPlaying = seqData.hostPlaying.load();
			const bool open = phraseEditor.isOpen();
			if (step != lastDrawnStep)
			{
				if (!open)
					for (const int moved : {lastDrawnStep, step})
						repaintStep(moved);
				lastDrawnStep = step;
			}
			if (pattern != lastDrawnPattern)
			{
				lastDrawnPattern = pattern;
				changed = true;
			}
			if (hostPlaying != lastDrawnHostPlaying)
			{
				lastDrawnHostPlaying = hostPlaying;
				changed = true;
			}
			if (playheadVisible != lastDrawnPlayheadVisible)
			{
				lastDrawnPlayheadVisible = playheadVisible;
				changed = true;
			}
			for (int t = 0; t < instrument::SEQ_TRACKS; ++t)
			{
				const bool running = seqData.tracks[t].running.load();
				changed |= drawnRunning[t] != running;
				drawnRunning[t] = running;
				const int exciter = exciterAccess.exciterOf(t);
				changed |= exciter != drawnExciter[t];
				drawnExciter[t] = exciter;
				const float strikePosition = exciterAccess.strikePositionOf ? exciterAccess.strikePositionOf(t) : 0.14f;
				changed |= std::abs(strikePosition - drawnStrikePosition[t]) > 1.0e-4f;
				drawnStrikePosition[t] = strikePosition;
				const auto phrase = seqData.phrases.get(pattern, t);
				const double position = phrase != nullptr && phrase->enabled ? phrasePosition(t) : -1.0;
				changed |= phrase != drawnPhrase[t];
				if (position != drawnPosition[t] && phrase != nullptr && !open)
					for (const double moved : {drawnPosition[t], position})
						if (moved >= 0.0)
							repaint(PhrasePainter::previewPlayhead(stepArea(trackAreas()[t]), *phrase, moved));
				drawnPhrase[t] = phrase;
				drawnPosition[t] = position;
			}
			if (changed && open)
				repaint(getLocalBounds().removeFromTop(static_cast<int>(HEADER_HEIGHT)));
			else if (changed)
				repaint();
			});
	}

	~StepSequencerComponent() override = default;

	// Starts or stops the internal clock (the play button, the space bar); false inside a DAW, whose transport
	// is the master.
	bool togglePlay()
	{
		if (followsHost)
			return false;
		seqData.isPlaying.store(!seqData.isPlaying.load());
		repaint();
		return true;
	}

	// Places `component` in the header, between the tempo and the dice / eraser buttons (the pattern bank).
	void setHeaderCentre(juce::Component &component)
	{
		headerCentre = &component;
		addAndMakeVisible(component);
		resized();
	}

	// The phrase editor asks for more height, or gives it back.
	std::function<void(bool)> onTallChange;

	void resized() override
	{
		phraseEditor.setBounds(getLocalBounds().withTrimmedTop(static_cast<int>(HEADER_HEIGHT) + 1).reduced(3, 2));
		auto controls = headerLayout(getLocalBounds().toFloat().removeFromTop(HEADER_HEIGHT)).controls.toNearestInt();
		meter.setBounds(controls.removeFromLeft(96).reduced(2));
		triplets.setBounds(controls.removeFromLeft(30).reduced(2));
		page.setBounds(controls.reduced(2));
		if (headerCentre != nullptr)
			headerCentre->setBounds(headerLayout(getLocalBounds().toFloat().removeFromTop(HEADER_HEIGHT)).centre.toNearestInt());
	}

	void paint(juce::Graphics& g) override
	{
		auto bounds = getLocalBounds().toFloat();
		ui::drawPanelFrame(g, bounds);
		drawHeader(g, bounds.removeFromTop(HEADER_HEIGHT));

		if (phraseEditor.isOpen())
			return;
		const auto areas = trackAreas();
		for (int t = 0; t < instrument::NUM_MODULES; ++t)
			if (g.clipRegionIntersects(areas[t].getSmallestIntegerContainer()))
				drawTrack(g, t, juce::String(instrument::MODULE_NAMES[t]).toUpperCase(), trackColour(t), areas[t]);
	}

	void mouseDown(const juce::MouseEvent& e) override
	{
		edits.beginSequence();
		handleMouse(e, true);
	}

	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (isDraggingBpm)
		{
			float delta = dragStartY - e.position.y;
			setBpm(dragStartBpm + delta * 0.4f);
			return;
		}

		handleMouse(e, false);
	}

	void mouseUp(const juce::MouseEvent&) override
	{
		holdingAction = 0;
		holdCounter = 0;
		stopTimer();
		isDraggingBpm = false;
		edits.endSequence();
	}


	void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
	{
		edits.beginSequence();
		const juce::ScopeGuard finish{[this] { edits.endSequence(); }};
		if (getLocalBounds().toFloat().removeFromTop(HEADER_HEIGHT).contains(e.position))
		{
			if (!followsHost)
			{
				float delta = (wheel.deltaY > 0.0f) ? 1.0f : ((wheel.deltaY < 0.0f) ? -1.0f : 0.0f);
				setBpm(seqData.displayedTempo() + delta);
			}
			return;
		}

		auto [t, stepIdx, zone, targetArea] = hitTestStep(e.position);
		if (t >= 0 && stepIdx >= 0 && zone == ClickZone::Note)
		{
			int delta = (wheel.deltaY > 0.0f) ? 1 : ((wheel.deltaY < 0.0f) ? -1 : 0);
			int cur = seqData.steps(t)[stepIdx].note.load();
			seqData.steps(t)[stepIdx].note.store(juce::jlimit(instrument::SEQ_NOTE_MIN, instrument::SEQ_NOTE_MAX, cur + delta));
			repaint();
		}
	}

	void mouseMove(const juce::MouseEvent &e) override
	{
		if (phraseEditor.isOpen())
		{
			setTooltip({});
			return;
		}
		for (int t = 0; t < instrument::NUM_MODULES; ++t)
			if (trackHeaderLayout(trackAreas()[t]).phrase.contains(e.position) || (playsPhrase(t) && stepArea(trackAreas()[t]).contains(e.position)))
			{
				setTooltip("Phrase: held notes and gesture curves of any length, instead of the steps");
				return;
			}
		for (auto area : trackAreas())
			if (trackHeaderLayout(area).launch.contains(e.position))
			{
				setTooltip("Play / stop at the next bar. Click again to cancel a pending change.");
				return;
			}
		const auto hit = hitTestStep(e.position);
		const int track = std::get<0>(hit);
		switch (std::get<2>(hit))
		{
		case ClickZone::Gate:
			setTooltip("Click to cycle note / slide / off. Shift-click to hold until the next attack or stop.");
			break;
		case ClickZone::Note:
			setTooltip("Click for the note and the curves of the steps. The wheel moves the note.");
			break;
		case ClickZone::Velocity:
			setTooltip(articulationName(track, 0));
			break;
		case ClickZone::StrikeZone:
			setTooltip(articulationName(track, 1) + ": right-click to use module setting");
			break;
		case ClickZone::Hardness:
			setTooltip(articulationName(track, 2) + ": right-click for velocity response; module control sets maximum");
			break;
		default:
			setTooltip({});
			break;
		}
	}

	void mouseExit(const juce::MouseEvent &) override { setTooltip({}); }

private:
	juce::ComboBox meter;
	juce::TextButton triplets{"T"}, page;
	instrument::SequencerGrid grid{};
	bool automatic = true, drawnRunning[instrument::SEQ_TRACKS]{};
	float drawnTempo = 0.f;
	int first = 0;
	int last() const { return grid.pageEnd(first); }
	static juce::String meterText(int id) { return juce::String(id / 100) + "/" + juce::String(id % 100); }
	void refreshGrid()
	{
		const auto current = seqData.grid();
		if (current.meter != grid.meter || current.triplets != grid.triplets)
			first = 0;
		grid = current;
		automatic = seqData.timing().meter == 0;
		meter.changeItemText(1, "Auto " + meterText(grid.meter));
		meter.setSelectedId(automatic ? 1 : grid.meter, juce::dontSendNotification);
		triplets.setToggleState(grid.triplets, juce::dontSendNotification);
		page.setVisible(grid.count() > instrument::SEQ_STEPS);
		int number = 1, total = 0;
		for (int start = 0; start < grid.count(); start = grid.pageEnd(start))
		{
			++total;
			if (start == first)
				number = total;
		}
		page.setButtonText(juce::String(number) + "/" + juce::String(total));
		repaint();
	}
	enum class ClickZone { None, Gate, Note, Velocity, StrikeZone, Hardness };

	static constexpr float HEADER_HEIGHT = 32.0f;
	static constexpr float GRID_GAP = 6.0f;
	static constexpr float TRACK_HEADER_WIDTH = 98.0f;
	static constexpr float STEP_NUMBER_HEIGHT = 16.0f;
	static constexpr float NOTE_CHOICE_HEIGHT = 17.0f;
	static constexpr float HEADER_BUTTON_WIDTH = 34.0f;
	static constexpr float ICON_PADDING = 4.0f;
	static constexpr float SLIDE_TIE_HEIGHT = 3.0f; // the tie under the gates of a slide and its next step
	static constexpr float HEADER_CENTRE_MARGIN = 14.0f;
	static constexpr float ARTICULATION_LANE_GAP = 1.0f;
	static constexpr float ARTICULATION_LABEL_HEIGHT = 6.0f;

	juce::String articulationName(int track, int lane) const
	{
		if (lane == 0)
			return "Velocity";
		const auto &nameOf = lane == 1 ? exciterAccess.strikePointLabelOf : exciterAccess.hardnessLabelOf;
		if (nameOf)
			return nameOf(track);
		return lane == 1 ? "Strike Point" : "Hardness";
	}

	juce::String articulationLabel(int track, int lane) const
	{
		const auto name = articulationName(track, lane).trim();
		return name.substring(0, 1).toUpperCase();
	}

	static std::array<juce::Rectangle<float>, 3> articulationLanes(juce::Rectangle<float> area)
	{
		const float width = (area.getWidth() - 2.0f * ARTICULATION_LANE_GAP) / 3.0f;
		auto velocity = area.removeFromLeft(width);
		area.removeFromLeft(ARTICULATION_LANE_GAP);
		auto strikeZone = area.removeFromLeft(width);
		area.removeFromLeft(ARTICULATION_LANE_GAP);
		auto hardness = area.removeFromLeft(width);
		return {velocity, strikeZone, hardness};
	}

	static juce::Colour articulationColour(int lane)
	{
		constexpr std::uint32_t colours[3] = {0xffB4B4B7, 0xffD0D0D2, 0xffECECEE};
		return juce::Colour(colours[juce::jlimit(0, 2, lane)]);
	}

	void setArticulationValue(int track, int stepIndex, ClickZone zone, juce::Point<float> position,
		juce::Rectangle<float> laneArea)
	{
		auto &step = seqData.steps(track)[static_cast<size_t>(stepIndex)];
		const float normalized = juce::jlimit(0.0f, 1.0f, (laneArea.getBottom() - position.y) / juce::jmax(1.0f, laneArea.getHeight()));
		step.gate.store(true);
		switch (zone)
		{
		case ClickZone::Velocity:
			// The two lanes vary independently from here. Right-clicking Hardness links them again.
			instrument::SequencerData::setVelocity(step, normalized);
			break;
		case ClickZone::StrikeZone:
			step.strikeZone.store(normalized);
			break;
		case ClickZone::Hardness:
			step.hardness.store(normalized);
			break;
		default:
			return;
		}
	}

	juce::Colour trackColour(int trackIdx) const
	{
		const std::uint32_t colours[instrument::NUM_MODULES] = {palette.terracotta, palette.teal, palette.emerald, palette.mauve};
		return juce::Colour(colours[trackIdx]);
	}

	struct HeaderLayout
	{
		juce::Rectangle<float> title, controls, transport, bpmBox, minus, plus, random, clear, centre;
	};

	struct TrackHeaderLayout
	{
		juce::Rectangle<float> name, launch, solo, mute, exciter, phrase, random, clear, transposeDown, transposeUp;
	};

	// The four tracks' areas, Alpha and Beta on the left, Gamma and Delta on the right.
	std::array<juce::Rectangle<float>, instrument::NUM_MODULES> trackAreas() const
	{
		auto grid = getLocalBounds().toFloat().withTrimmedTop(HEADER_HEIGHT).reduced(GRID_GAP);
		const float w = (grid.getWidth() - GRID_GAP) * 0.5f, h = (grid.getHeight() - GRID_GAP) * 0.5f;
		const float left = grid.getX(), right = grid.getX() + w + GRID_GAP, top = grid.getY(), bottom = grid.getY() + h + GRID_GAP;
		return {juce::Rectangle<float>(left, top, w, h), juce::Rectangle<float>(left, bottom, w, h),
				juce::Rectangle<float>(right, top, w, h), juce::Rectangle<float>(right, bottom, w, h)};
	}

	// Single source of a track's header geometry, shared by painting and hit-testing.
	static TrackHeaderLayout trackHeaderLayout(juce::Rectangle<float> trackArea)
	{
		TrackHeaderLayout l;
		auto header = trackArea.reduced(4.0f).removeFromLeft(TRACK_HEADER_WIDTH);
		auto topRow = header.removeFromTop(19.0f);
		l.mute = topRow.removeFromRight(20.0f).reduced(1.0f);
		l.solo = topRow.removeFromRight(20.0f).reduced(1.0f);
		l.launch = topRow.removeFromRight(20.0f).reduced(1.0f);
		l.name = topRow;
		l.exciter = header.removeFromTop(23.0f).reduced(0.0f, 2.0f);
		l.phrase = l.exciter.removeFromRight(20.0f).reduced(1.0f, 0.0f);
		l.exciter.removeFromRight(2.0f);
		auto buttons = header.removeFromTop(18.0f);
		const float buttonWidth = buttons.getWidth() / 4.0f;
		l.random = buttons.removeFromLeft(buttonWidth).reduced(1.0f);
		l.clear = buttons.removeFromLeft(buttonWidth).reduced(1.0f);
		l.transposeDown = buttons.removeFromLeft(buttonWidth).reduced(1.0f);
		l.transposeUp = buttons.reduced(1.0f);
		return l;
	}

	// A button drawn as an icon on its own background.
	static void drawIconBox(juce::Graphics &g, juce::Rectangle<float> box, ui::IconId icon, juce::Colour fill, juce::Colour iconColour)
	{
		g.setColour(fill);
		g.fillRoundedRectangle(box, 3.0f);
		const float side = std::min(box.getWidth(), box.getHeight()) - ICON_PADDING;
		IconLibrary::getInstance().draw(g, icon, box.withSizeKeepingCentre(side, side), iconColour);
	}

	// Single source of the header geometry, shared by painting and hit-testing.
	HeaderLayout headerLayout(juce::Rectangle<float> area) const
	{
		HeaderLayout h;
		auto r = area.reduced(8.0f, 3.0f);
		h.title = r.removeFromLeft(92.0f);
		h.controls = r.removeFromLeft(178.0f);
		h.transport = r.removeFromLeft(followsHost ? 120.0f : HEADER_BUTTON_WIDTH).reduced(2.0f);
		r.removeFromLeft(10.0f);
		h.bpmBox = r.removeFromLeft(125.0f).reduced(1.0f);
		auto inner = h.bpmBox;
		h.minus = inner.removeFromLeft(22.0f);
		h.plus = inner.removeFromRight(22.0f);
		h.clear = r.removeFromRight(HEADER_BUTTON_WIDTH).reduced(2.0f);
		r.removeFromRight(6.0f);
		h.random = r.removeFromRight(HEADER_BUTTON_WIDTH).reduced(2.0f);
		h.centre = r.reduced(HEADER_CENTRE_MARGIN, 2.0f);
		return h;
	}

	static juce::String exciterName(int exciterType)
	{
		for (const auto &def : instrument::ParameterRegistry::definitions())
		{
			if (def.id == "m1_exciter")
				return juce::String(def.choices[static_cast<size_t>(exciterType)]);
		}
		return {};
	}

	void setBpm(float value)
	{
		auto timing = seqData.timing();
		timing.tempo = juce::jlimit(instrument::SEQ_MIN_BPM, instrument::SEQ_MAX_BPM, value);
		seqData.setTiming(timing);
		repaint();
	}

	instrument::SequencerData& seqData;
	instrument::EditHistory& edits;
	const bool followsHost;
	ExciterAccess exciterAccess;
	const std::atomic<float>* midiMode;
	int drawnExciter[instrument::SEQ_TRACKS] = {-1, -1, -1, -1};
	float drawnStrikePosition[instrument::SEQ_TRACKS] = {-1.0f, -1.0f, -1.0f, -1.0f};
	ui::Palette palette{};
	int lastDrawnStep = -1;
	int lastDrawnPattern = -1;
	bool lastDrawnHostPlaying = false;
	bool lastDrawnPlayheadVisible = true;
	juce::Component *headerCentre = nullptr;
	PhraseEditor phraseEditor;
	instrument::PhraseBank::Shared drawnPhrase[instrument::SEQ_TRACKS];
	double drawnPosition[instrument::SEQ_TRACKS] = {-1.0, -1.0, -1.0, -1.0};
	juce::VBlankAttachment vblankAttachment;

	bool playsPhrase(int t) const { return seqData.phrases.enabled(seqData.editedPattern.load(), t); }
	double phrasePosition(int t) const
	{
		return seqData.phrasePattern.load() == seqData.editedPattern.load() ? seqData.phrasePositions[static_cast<size_t>(t)].load() : -1.0;
	}
	static juce::Rectangle<float> stepArea(juce::Rectangle<float> trackArea) { return trackArea.reduced(4.0f).withTrimmedLeft(TRACK_HEADER_WIDTH); }

	// The column of a step on every track: all that moves when the sequencer goes from one step to the next.
	void repaintStep(int step)
	{
		if (step < first || step >= last())
			return;
		for (const auto &track : trackAreas())
		{
			const auto area = stepArea(track);
			const float width = area.getWidth() / static_cast<float>(last() - first);
			repaint(area.withX(area.getX() + static_cast<float>(step - first) * width).withWidth(width).expanded(1.0f).getSmallestIntegerContainer());
		}
	}

	bool shouldShowPlayhead() const
	{
		const bool patternKeys = midiMode == nullptr ||
			static_cast<int>(std::lround(midiMode->load())) == instrument::SEQ_MIDI_MODE_PATTERNS;
		// Keep the cursor off a different pattern that is being edited during playback.
		return (patternKeys || seqData.hostPlaying.load() || seqData.isPlaying.load()) &&
			seqData.playingPattern.load() == seqData.editedPattern.load();
	}

	float dragStartBpm = 120.0f;
	float dragStartY = 0.0f;
	bool isDraggingBpm = false;
	int holdingAction = 0;
	int holdCounter = 0;

	void timerCallback() override
	{
		if (holdingAction != 0)
		{
			holdCounter++;
			if (holdCounter == 1)
			{
				startTimer(70);
			}

			float stepAmt = 1.0f;
			if (holdCounter > 10) stepAmt = 2.0f;
			if (holdCounter > 25) stepAmt = 5.0f;

			setBpm(seqData.displayedTempo() + (float)holdingAction * stepAmt);
		}
	}

	void drawHeader(juce::Graphics& g, juce::Rectangle<float> area)
	{
		g.setColour(juce::Colour(palette.charcoal));
		g.fillRect(area);
		g.setColour(juce::Colour(palette.charcoalLight));
		g.drawLine(area.getX(), area.getBottom(), area.getRight(), area.getBottom(), 1.0f);

		const auto h = headerLayout(area);

		g.setColour(juce::Colour(palette.warmWhite));
		g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
		g.drawText("SEQUENCER", h.title, juce::Justification::centredLeft);

		g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
		if (followsHost)
		{
			const bool hostPlaying = seqData.hostPlaying.load();
			g.setColour(hostPlaying ? juce::Colour(palette.sageGreen) : juce::Colour(palette.charcoalLight));
			g.fillRoundedRectangle(h.transport, 3.0f);
			g.setColour(juce::Colour(palette.warmWhite));
			g.drawText(hostPlaying ? "HOST PLAYING" : "FOLLOWS HOST", h.transport, juce::Justification::centred);
		}
		else
		{
			const bool playing = seqData.isPlaying.load();
			drawIconBox(g, h.transport, playing ? ui::IconId::stop : ui::IconId::play,
						playing ? juce::Colour(palette.sageGreen) : juce::Colour(palette.charcoalLight), juce::Colour(palette.warmWhite));
		}

		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(h.bpmBox, 3.0f);
		g.setColour(juce::Colour(palette.steelGrey).withAlpha(0.35f));
		g.drawRoundedRectangle(h.bpmBox, 3.0f, 0.8f);

		if (!followsHost)
		{
			for (auto [button, glyph] : {std::pair{h.minus, "-"}, std::pair{h.plus, "+"}})
			{
				g.setColour(juce::Colour(palette.charcoalLight));
				g.fillRoundedRectangle(button.reduced(1.5f), 2.0f);
				g.setColour(juce::Colour(palette.warmWhite));
				g.drawText(glyph, button, juce::Justification::centred);
			}
		}

		g.setColour(followsHost ? juce::Colour(palette.amber) : juce::Colour(palette.warmWhite));
		g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
		g.drawText(juce::String(seqData.displayedTempo(), 1) + " BPM", h.bpmBox, juce::Justification::centred);

		drawIconBox(g, h.clear, ui::IconId::eraser, juce::Colour(palette.charcoalLight), juce::Colour(palette.warmWhite));
		drawIconBox(g, h.random, ui::IconId::stepsDice, juce::Colour(palette.charcoalLight), juce::Colour(palette.gold));
	}

	void drawTrack(juce::Graphics& g, int trackIdx, const juce::String& name, juce::Colour accent, juce::Rectangle<float> area)
	{
		ui::drawPanelFrame(g, area);

		auto r = area.reduced(4.0f);
		r.removeFromLeft(TRACK_HEADER_WIDTH);
		const auto layout = trackHeaderLayout(area);

		const auto &track = seqData.tracks[trackIdx];
		const bool running = track.running.load(), requested = track.requested.load();
		const bool isMuted = !running || !seqData.isAudible(trackIdx);
		const bool solo = track.solo.load(), mute = track.mute.load();
		const juce::Colour off(palette.charcoalDark), unlit(palette.steelGrey);
		drawIconBox(g, layout.launch, requested ? ui::IconId::stop : ui::IconId::play,
			requested != running ? juce::Colour(palette.gold) : off,
			requested != running ? juce::Colour(palette.obsidian) : accent);
		drawIconBox(g, layout.solo, ui::IconId::headphones, solo ? juce::Colour(palette.gold) : off, solo ? juce::Colour(palette.obsidian) : unlit);
		drawIconBox(g, layout.mute, ui::IconId::speakerSlash, mute ? juce::Colour(palette.terracotta) : off, mute ? juce::Colour(palette.warmWhite) : unlit);

		g.setColour(isMuted ? juce::Colour(palette.darkGrey) : accent);
		g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
		g.drawText(name, layout.name, juce::Justification::centredLeft);

		auto exciterBox = layout.exciter;
		const int excType = juce::jlimit(0, instrument::EXCITER_TYPE_COUNT - 1, exciterAccess.exciterOf(trackIdx));
		const std::uint32_t exciterColours[instrument::EXCITER_TYPE_COUNT] = {
			palette.amber, palette.cyan, palette.rose, palette.teal, palette.terracotta, palette.mauve, palette.gold, palette.emerald};
		const juce::String excName = exciterName(excType).toUpperCase();
		const juce::Colour excColour(exciterColours[excType]);

		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(exciterBox, 3.0f);
		g.setColour(excColour.withAlpha(0.6f));
		g.drawRoundedRectangle(exciterBox, 3.0f, 1.0f);
		g.setColour(excColour);
		g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
		auto excContent = exciterBox.reduced(4.0f, 2.0f);
		if (const auto *icons = ui::findChoiceIconSet(instrument::ParameterRegistry::modulePrefix(trackIdx) + "exciter"))
			IconLibrary::getInstance().draw(g, icons->files[static_cast<size_t>(excType)], excContent.removeFromLeft(excContent.getHeight()), excColour);
		g.drawText(excName, excContent, juce::Justification::centred);

		const bool phrase = playsPhrase(trackIdx);
		drawIconBox(g, layout.phrase, ui::IconId::phrase, phrase ? accent : off, phrase ? juce::Colour(palette.obsidian) : unlit);
		drawIconBox(g, layout.random, ui::IconId::stepsDice, off, phrase ? unlit.withAlpha(0.3f) : unlit);
		drawIconBox(g, layout.clear, ui::IconId::eraser, off, unlit);
		drawIconBox(g, layout.transposeDown, ui::IconId::minus, off, unlit);
		drawIconBox(g, layout.transposeUp, ui::IconId::plus, off, unlit);

		if (phrase)
		{
			const int pattern = seqData.editedPattern.load();
			if (const auto shown = seqData.phrases.get(pattern, trackIdx))
				PhrasePainter::preview(g, r, *shown, seqData.grid(), phraseEditor.laneOf(pattern, trackIdx),
					isMuted ? juce::Colour(palette.darkGrey) : accent, phrasePosition(trackIdx));
			return;
		}

		int currentPlayingStep = shouldShowPlayhead() ? seqData.currentStep.load() : -1;
		float stepW = r.getWidth() / static_cast<float>(last() - first);
		const std::array<juce::String, 3> articulationLabels = {
			articulationLabel(trackIdx, 0), articulationLabel(trackIdx, 1), articulationLabel(trackIdx, 2)};
		const juce::Colour stepBackgrounds[2] = {
			juce::Colour(palette.charcoalDark),
			juce::Colour(palette.charcoalDark).interpolatedWith(juce::Colour(palette.charcoalLight), 0.6f)};
		const float inheritedZone = exciterAccess.strikePositionOf ? exciterAccess.strikePositionOf(trackIdx) : 0.14f;
		std::array<juce::Rectangle<float>, instrument::SEQ_CAPACITY> gateAreas;

		for (int i = first; i < last(); ++i)
		{
			auto stepBox = r.removeFromLeft(stepW).reduced(1.0f, 1.0f);
			if (grid.startsGroup(i))
				stepBox = stepBox.withTrimmedLeft(2.0f);

			bool gate = seqData.steps(trackIdx)[i].gate.load();
			const auto stepBackground = stepBackgrounds[(grid.groupOf(i)) % 2];
			float vel = seqData.steps(trackIdx)[i].velocity.load();
			int note = seqData.steps(trackIdx)[i].note.load();
			bool isCurrent = (currentPlayingStep == i);

			auto gateArea = stepBox.removeFromTop(STEP_NUMBER_HEIGHT);
			gateAreas[static_cast<size_t>(i)] = gateArea;
			if (gate)
			{
				g.setColour(isMuted ? juce::Colour(palette.darkGrey) : accent);
				g.fillRoundedRectangle(gateArea, 2.0f);
				g.setColour(juce::Colour(palette.obsidian));
			}
			else
			{
				g.setColour(stepBackground);
				g.fillRoundedRectangle(gateArea, 2.0f);
				g.setColour(juce::Colour(palette.steelGrey).withAlpha(0.6f));
			}
			g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
			g.drawText(juce::String(i + 1) + (seqData.steps(trackIdx)[i].hold.load() ? " H" : ""), gateArea, juce::Justification::centred);
			g.setColour(juce::Colour(palette.darkGrey));
			g.drawRoundedRectangle(gateArea.reduced(0.5f, 0.5f), 2.0f, 1.0f);

			stepBox.removeFromTop(2.0f);
			auto noteArea = stepBox.removeFromTop(NOTE_CHOICE_HEIGHT);
			g.setColour(stepBackground);
			g.fillRoundedRectangle(noteArea, 2.0f);
			g.setColour(juce::Colour(palette.darkGrey));
			g.drawRoundedRectangle(noteArea.reduced(0.5f, 0.5f), 2.0f, 1.0f);

			g.setColour(gate ? juce::Colour(palette.warmWhite) : juce::Colour(palette.steelGrey));
			g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
			g.drawText(juce::String(instrument::Tuning::noteName(note)), noteArea.reduced(2.0f, 0.0f), juce::Justification::centred);

			auto caretArea = noteArea.removeFromRight(6.0f).removeFromBottom(6.0f).translated(-1.0f, -1.0f);
			juce::Path caret;
			caret.startNewSubPath(caretArea.getX(), caretArea.getY());
			caret.lineTo(caretArea.getRight(), caretArea.getY());
			caret.lineTo(caretArea.getCentreX(), caretArea.getBottom());
			caret.closeSubPath();
			g.setColour(gate ? accent.withAlpha(0.85f) : juce::Colour(palette.darkGrey));
			g.fillPath(caret);

			stepBox.removeFromTop(2.0f);
			const auto articulationArea = stepBox;
			const auto laneLabels = articulationLanes(stepBox.removeFromBottom(ARTICULATION_LABEL_HEIGHT));
			const auto lanes = articulationLanes(stepBox);
			const auto &step = seqData.steps(trackIdx)[static_cast<size_t>(i)];
			const float zone = juce::jlimit(0.0f, 1.0f,
				step.strikeZone.load() >= 0.0f ? step.strikeZone.load() : inheritedZone);
			const float velocityHardness = static_cast<float>(std::pow(vel, instrument::MIDI_VELOCITY_HARDNESS_CURVE));
			const float hardness = juce::jlimit(0.0f, 1.0f,
				step.hardness.load() >= 0.0f ? step.hardness.load() : velocityHardness);
			const float values[3] = {vel, zone, hardness};
			for (int lane = 0; lane < 3; ++lane)
			{
				const auto laneArea = lanes[static_cast<size_t>(lane)];
				g.setColour(stepBackground);
				g.fillRoundedRectangle(laneArea, 1.0f);
				if (gate)
				{
					const auto fill = laneArea.withTop(laneArea.getBottom() - laneArea.getHeight() * values[lane]);
					g.setColour(articulationColour(lane).withAlpha(isMuted ? 0.45f : 1.0f));
					g.fillRoundedRectangle(fill, 1.0f);
				}
			}
			g.setFont(juce::FontOptions(6.5f, juce::Font::bold));
			for (int lane = 0; lane < 3; ++lane)
			{
				g.setColour(articulationColour(lane));
				g.drawText(articulationLabels[static_cast<size_t>(lane)], laneLabels[static_cast<size_t>(lane)], juce::Justification::centred);
			}
			g.setColour(juce::Colour(palette.darkGrey));
			g.drawRoundedRectangle(articulationArea.reduced(0.5f, 0.5f), 2.0f, 1.0f);

			if (isCurrent)
			{
				g.setColour(juce::Colour(palette.warmWhite));
				g.drawRoundedRectangle(gateArea.expanded(1.0f), 2.5f, 1.5f);
			}
		}

		drawSlideTies(g, trackIdx, gateAreas);
	}

	// A slid step is tied to the next one, as on a score: a bar from its gate's centre to the next gate's centre
	// (the last step's tie leaves to the right, towards the first step of the next bar).
	void drawSlideTies(juce::Graphics& g, int trackIdx, const std::array<juce::Rectangle<float>, instrument::SEQ_CAPACITY>& gateAreas)
	{
		g.setColour(juce::Colour(palette.warmWhite).withAlpha(0.85f));
		for (int i = first; i < last(); ++i)
		{
			const auto& step = seqData.steps(trackIdx)[static_cast<size_t>(i)];
			if (!step.gate.load() || !step.slide.load())
				continue;
			const auto& gate = gateAreas[static_cast<size_t>(i)];
			const float end = i + 1 < last() ? gateAreas[static_cast<size_t>(i + 1)].getCentreX() : gate.getRight() + 2.0f;
			const auto tie = juce::Rectangle<float>(gate.getCentreX(), gate.getBottom() - SLIDE_TIE_HEIGHT - 1.0f, end - gate.getCentreX(), SLIDE_TIE_HEIGHT);
			g.fillRoundedRectangle(tie, SLIDE_TIE_HEIGHT * 0.5f);
		}
	}

	std::tuple<int, int, ClickZone, juce::Rectangle<float>> hitTestStep(juce::Point<float> pos)
	{
		const auto rects = trackAreas();
		for (int t = 0; t < instrument::NUM_MODULES; ++t)
		{
			if (rects[t].contains(pos) && !playsPhrase(t))
			{
				auto r = rects[t].reduced(4.0f);
				r.removeFromLeft(TRACK_HEADER_WIDTH);
				float stepW = r.getWidth() / static_cast<float>(last() - first);
				int stepIdx = static_cast<int>(std::floor((pos.x - r.getX()) / stepW));

				if (stepIdx >= 0 && stepIdx < last() - first)
				{
					auto stepBox = juce::Rectangle<float>(r.getX() + stepIdx * stepW, r.getY(), stepW, r.getHeight()).reduced(1.0f, 1.0f);
					stepIdx += first;
					if (grid.startsGroup(stepIdx))
						stepBox = stepBox.withTrimmedLeft(2.0f);
					auto gateArea = stepBox.removeFromTop(STEP_NUMBER_HEIGHT);
					if (gateArea.contains(pos))
						return { t, stepIdx, ClickZone::Gate, gateArea };

					stepBox.removeFromTop(2.0f);
					auto noteArea = stepBox.removeFromTop(NOTE_CHOICE_HEIGHT);
					if (noteArea.contains(pos))
						return { t, stepIdx, ClickZone::Note, noteArea };

					stepBox.removeFromTop(2.0f);
					stepBox.removeFromBottom(ARTICULATION_LABEL_HEIGHT);
					const auto lanes = articulationLanes(stepBox);
					if (lanes[0].contains(pos))
						return { t, stepIdx, ClickZone::Velocity, lanes[0] };
					if (lanes[1].contains(pos))
						return { t, stepIdx, ClickZone::StrikeZone, lanes[1] };
					if (lanes[2].contains(pos))
						return { t, stepIdx, ClickZone::Hardness, lanes[2] };
				}
			}
		}
		return { -1, -1, ClickZone::None, {} };
	}

	void openNoteMenu(int trackIdx, int stepIdx, juce::Rectangle<float> targetArea)
	{
		auto& step = seqData.steps(trackIdx)[stepIdx];
		juce::Component::SafePointer<StepSequencerComponent> self(this);
		auto notes = std::make_unique<NoteGridPicker>(targetArea.getWidth(), step.note.load(), trackColour(trackIdx),
			[self, &step](int note)
			{
				if (self == nullptr)
					return;
				self->edits.beginSequence();
				step.note.store(note);
				step.gate.store(true);
				self->edits.endSequence();
				self->repaint();
			});
		auto curves = std::make_unique<StepCurveLanes>(seqData, edits, exciterAccess.controlOf, trackIdx, stepIdx,
			juce::Range<int>(first, last()), trackColour(trackIdx));
		StepEditor::show(*this, targetArea.toNearestInt(), std::make_unique<StepEditor>(std::move(notes), std::move(curves)));
	}

	template <class Change>
	void changePhrase(int trackIdx, Change change)
	{
		const int pattern = seqData.editedPattern.load();
		auto phrase = seqData.phrases.edit(pattern, trackIdx);
		change(phrase);
		seqData.phrases.set(pattern, trackIdx, std::move(phrase));
	}

	// Shift moves the melody by an octave.
	void transposeTrack(int trackIdx, int direction, const juce::ModifierKeys& mods)
	{
		if (playsPhrase(trackIdx))
		{
			changePhrase(trackIdx, [semitones = direction * (mods.isShiftDown() ? instrument::OCTAVE_SEMITONES : 1)](instrument::Phrase &p)
				{ instrument::PhraseEdit::shift(p, instrument::PhraseEdit::lane(instrument::NOTE_LANE), 0.0, p.length, 0.0, semitones, 0.0f); });
			return;
		}
		seqData.transposeTrack(trackIdx, direction * (mods.isShiftDown() ? instrument::OCTAVE_SEMITONES : 1));
	}

	void handleMouse(const juce::MouseEvent& e, bool isClick)
	{
		const auto headerArea = getLocalBounds().toFloat().removeFromTop(HEADER_HEIGHT);

		if (headerArea.contains(e.position))
		{
			if (!isClick) return;
			const auto h = headerLayout(headerArea);

			if (h.clear.contains(e.position))
			{
				seqData.clearAll();
				repaint();
				return;
			}
			if (h.random.contains(e.position))
			{
				seqData.randomizeAll();
				repaint();
				return;
			}
			if (followsHost)
				return;

			if (h.transport.contains(e.position))
				togglePlay();
			else if (h.minus.contains(e.position) || h.plus.contains(e.position))
			{
				holdingAction = h.minus.contains(e.position) ? -1 : 1;
				holdCounter = 0;
				setBpm(seqData.displayedTempo() + static_cast<float>(holdingAction));
				startTimer(400);
			}
			else if (h.bpmBox.contains(e.position))
			{
				isDraggingBpm = true;
				dragStartY = e.position.y;
				dragStartBpm = seqData.displayedTempo();
			}
			return;
		}

		const auto rects = trackAreas();
		for (int t = 0; t < instrument::NUM_MODULES && isClick; ++t)
		{
			if (!rects[t].contains(e.position))
				continue;
			const auto layout = trackHeaderLayout(rects[t]);
			auto &track = seqData.tracks[t];
			if (layout.launch.contains(e.position))
			{
				const bool requested = !track.requested.load();
				track.requested.store(requested);
				if (!(followsHost ? seqData.hostPlaying.load() : seqData.isPlaying.load()))
					track.running.store(requested);
			}
			else if (layout.mute.contains(e.position))
				track.mute.store(!track.mute.load());
			else if (layout.solo.contains(e.position))
				track.solo.store(!track.solo.load());
			else if (layout.exciter.contains(e.position))
				exciterAccess.cycleExciter(t);
			else if (layout.phrase.contains(e.position) || (playsPhrase(t) && stepArea(rects[t]).contains(e.position)))
			{
				phraseEditor.open(t, trackColour(t));
				edits.beginSequence(); // the button going up closes this empty gesture
			}
			else if (playsPhrase(t) && layout.random.contains(e.position))
				continue; // nothing in a phrase is drawn at random
			else if (layout.random.contains(e.position))
				seqData.randomizeTrack(t);
			else if (layout.clear.contains(e.position) && playsPhrase(t))
				changePhrase(t, [](instrument::Phrase &p) { instrument::PhraseEdit::erase(p, instrument::PhraseEdit::everyLane(), 0.0, p.length); });
			else if (layout.clear.contains(e.position))
				seqData.clearTrack(t);
			else if (layout.transposeDown.contains(e.position))
				transposeTrack(t, -1, e.mods);
			else if (layout.transposeUp.contains(e.position))
				transposeTrack(t, 1, e.mods);
			else
				continue;
			repaint();
			return;
		}

		auto [t, stepIdx, zone, targetArea] = hitTestStep(e.position);
		if (t >= 0 && stepIdx >= 0)
		{
			if (isClick && e.mods.isPopupMenu() && (zone == ClickZone::StrikeZone || zone == ClickZone::Hardness))
			{
				if (zone == ClickZone::StrikeZone)
					seqData.steps(t)[stepIdx].strikeZone.store(instrument::SEQ_ARTICULATION_INHERIT);
				else
					seqData.steps(t)[stepIdx].hardness.store(instrument::SEQ_ARTICULATION_INHERIT);
				repaint();
				return;
			}
			if (isClick)
			{
				if (zone == ClickZone::Gate)
				{
					if (e.mods.isShiftDown())
					{
						auto &step = seqData.steps(t)[stepIdx];
						step.slide.store(false);
						step.hold.store(!step.hold.load());
						step.gate.store(true);
					}
					else
						seqData.cycleStep(t, stepIdx);
					repaint();
				}
				else if (zone == ClickZone::Note)
				{
					openNoteMenu(t, stepIdx, targetArea);
				}
				else if (zone == ClickZone::Velocity || zone == ClickZone::StrikeZone || zone == ClickZone::Hardness)
				{
					setArticulationValue(t, stepIdx, zone, e.position, targetArea);
					repaint();
				}
			}
			else if (zone == ClickZone::Velocity || zone == ClickZone::StrikeZone || zone == ClickZone::Hardness)
			{
				setArticulationValue(t, stepIdx, zone, e.position, targetArea);
				repaint();
			}
		}
	}

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepSequencerComponent)
};
