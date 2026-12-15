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
#include "../core/Tuning.h"
#include "../models/ChoiceIconSet.hpp"
#include "../models/SequencerData.h"
#include "../models/ui.hpp"
#include "../style/Theme.hpp"
#include "../style/IconLibrary.h"
#include "NoteGridPicker.h"

class StepSequencerComponent : public juce::Component, private juce::Timer
{
public:
	// Each track plays its module with that module's exciter: `exciterOf(track)` reads it, `cycleExciter(track)`
	// moves the module to its next exciter.
	struct ExciterAccess
	{
		std::function<int(int)> exciterOf;
		std::function<void(int)> cycleExciter;
	};

	// `hostDriven`: inside a DAW the host transport is the master; play and tempo are not editable here.
	StepSequencerComponent(instrument::SequencerData& data, bool hostDriven, ExciterAccess exciters,
		const std::atomic<float>* midiModeParameter)
		: seqData(data), followsHost(hostDriven), exciterAccess(std::move(exciters)), midiMode(midiModeParameter)
	{
		vblankAttachment = juce::VBlankAttachment(this, [this](double) {
			bool changed = false;
			const bool playheadVisible = shouldShowPlayhead();
			const int step = playheadVisible ? seqData.currentStep.load() : -1;
			const int pattern = seqData.editedPattern.load();
			const bool hostPlaying = seqData.hostPlaying.load();
			if (step != lastDrawnStep || pattern != lastDrawnPattern)
			{
				lastDrawnStep = step;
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
				const int exciter = exciterAccess.exciterOf(t);
				changed |= exciter != drawnExciter[t];
				drawnExciter[t] = exciter;
			}
			if (changed)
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

	void resized() override
	{
		if (headerCentre != nullptr)
			headerCentre->setBounds(headerLayout(getLocalBounds().toFloat().removeFromTop(HEADER_HEIGHT)).centre.toNearestInt());
	}

	void paint(juce::Graphics& g) override
	{
		auto bounds = getLocalBounds().toFloat();
		ui::drawPanelFrame(g, bounds);
		drawHeader(g, bounds.removeFromTop(HEADER_HEIGHT));

		const auto areas = trackAreas();
		for (int t = 0; t < instrument::NUM_MODULES; ++t)
			drawTrack(g, t, juce::String(instrument::MODULE_NAMES[t]).toUpperCase(), trackColour(t), areas[t]);
	}

	void mouseDown(const juce::MouseEvent& e) override
	{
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
	}


	void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
	{
		if (getLocalBounds().toFloat().removeFromTop(HEADER_HEIGHT).contains(e.position))
		{
			if (!followsHost)
			{
				float delta = (wheel.deltaY > 0.0f) ? 1.0f : ((wheel.deltaY < 0.0f) ? -1.0f : 0.0f);
				setBpm(seqData.bpm.load() + delta);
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

private:
	enum class ClickZone { None, Gate, Note, Velocity };

	static constexpr float HEADER_HEIGHT = 32.0f;
	static constexpr float GRID_GAP = 6.0f;
	static constexpr float TRACK_HEADER_WIDTH = 98.0f;
	static constexpr float HEADER_BUTTON_WIDTH = 34.0f;
	static constexpr float ICON_PADDING = 4.0f;
	static constexpr float SLIDE_TIE_HEIGHT = 3.0f; // the tie under the gates of a slide and its next step
	static constexpr float HEADER_CENTRE_MARGIN = 14.0f;

	juce::Colour trackColour(int trackIdx) const
	{
		const std::uint32_t colours[instrument::NUM_MODULES] = {palette.terracotta, palette.teal, palette.emerald, palette.mauve};
		return juce::Colour(colours[trackIdx]);
	}

	struct HeaderLayout
	{
		juce::Rectangle<float> title, transport, bpmBox, minus, plus, random, clear, centre;
	};

	struct TrackHeaderLayout
	{
		juce::Rectangle<float> name, solo, mute, exciter, random, clear, transposeDown, transposeUp;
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
		l.name = topRow;
		l.exciter = header.removeFromTop(23.0f).reduced(0.0f, 2.0f);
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
		h.title = r.removeFromLeft(270.0f);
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
		seqData.bpm.store(juce::jlimit(instrument::SEQ_MIN_BPM, instrument::SEQ_MAX_BPM, value));
		repaint();
	}

	instrument::SequencerData& seqData;
	const bool followsHost;
	ExciterAccess exciterAccess;
	const std::atomic<float>* midiMode;
	int drawnExciter[instrument::SEQ_TRACKS] = {-1, -1, -1, -1};
	ui::Palette palette{};
	int lastDrawnStep = -1;
	int lastDrawnPattern = -1;
	bool lastDrawnHostPlaying = false;
	bool lastDrawnPlayheadVisible = true;
	juce::Component *headerCentre = nullptr;
	juce::VBlankAttachment vblankAttachment;

	bool shouldShowPlayhead() const
	{
		const bool patternKeys = midiMode == nullptr ||
			static_cast<int>(std::lround(midiMode->load())) == instrument::SEQ_MIDI_MODE_PATTERNS;
		// Keyboard mode hides the step cursor; the standalone sequencer still shows it while its own clock runs.
		return patternKeys || (!followsHost && seqData.isPlaying.load());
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

			setBpm(seqData.bpm.load() + (float)holdingAction * stepAmt);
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
		g.drawText("POLY-ACOUSTIC MODULAR SEQUENCER", h.title, juce::Justification::centredLeft);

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
		g.drawText(juce::String(seqData.bpm.load(), 1) + " BPM", h.bpmBox, juce::Justification::centred);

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
		const bool isMuted = !seqData.isAudible(trackIdx);
		const bool solo = track.solo.load(), mute = track.mute.load();
		const juce::Colour off(palette.charcoalDark), unlit(palette.steelGrey);
		drawIconBox(g, layout.solo, ui::IconId::headphones, solo ? juce::Colour(palette.gold) : off, solo ? juce::Colour(palette.obsidian) : unlit);
		drawIconBox(g, layout.mute, ui::IconId::speakerSlash, mute ? juce::Colour(palette.terracotta) : off, mute ? juce::Colour(palette.warmWhite) : unlit);

		g.setColour(isMuted ? juce::Colour(palette.darkGrey) : accent);
		g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
		g.drawText(name, layout.name, juce::Justification::centredLeft);

		auto exciterBox = layout.exciter;
		const int excType = juce::jlimit(0, instrument::EXCITER_TYPE_COUNT - 1, exciterAccess.exciterOf(trackIdx));
		const std::uint32_t exciterColours[instrument::EXCITER_TYPE_COUNT] = {
			palette.amber, palette.cyan, palette.rose, palette.teal, palette.terracotta, palette.mauve, palette.gold};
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

		drawIconBox(g, layout.random, ui::IconId::stepsDice, off, unlit);
		drawIconBox(g, layout.clear, ui::IconId::eraser, off, unlit);
		drawIconBox(g, layout.transposeDown, ui::IconId::minus, off, unlit);
		drawIconBox(g, layout.transposeUp, ui::IconId::plus, off, unlit);

		int currentPlayingStep = shouldShowPlayhead() ? seqData.currentStep.load() : -1;
		float stepW = r.getWidth() / 16.0f;
		std::array<juce::Rectangle<float>, instrument::SEQ_STEPS> gateAreas;

		for (int i = 0; i < 16; ++i)
		{
			auto stepBox = r.removeFromLeft(stepW).reduced(1.0f, 1.0f);
			if (i % 4 == 0)
				stepBox = stepBox.withTrimmedLeft(2.0f);

			bool gate = seqData.steps(trackIdx)[i].gate.load();
			float vel = seqData.steps(trackIdx)[i].velocity.load();
			int note = seqData.steps(trackIdx)[i].note.load();
			bool isCurrent = (currentPlayingStep == i);

			auto gateArea = stepBox.removeFromTop(18.0f);
			gateAreas[static_cast<size_t>(i)] = gateArea;
			if (gate)
			{
				g.setColour(isMuted ? juce::Colour(palette.darkGrey) : accent);
				g.fillRoundedRectangle(gateArea, 2.0f);
				g.setColour(juce::Colour(palette.obsidian));
			}
			else
			{
				g.setColour(juce::Colour(palette.charcoalDark));
				g.fillRoundedRectangle(gateArea, 2.0f);
				g.setColour(juce::Colour(palette.steelGrey).withAlpha(0.6f));
			}
			g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
			g.drawText(juce::String(i + 1), gateArea, juce::Justification::centred);

			stepBox.removeFromTop(2.0f);
			auto noteArea = stepBox.removeFromTop(19.0f);
			g.setColour(juce::Colour(palette.charcoalDark));
			g.fillRoundedRectangle(noteArea, 2.0f);
			g.setColour(gate ? accent.withAlpha(0.5f) : juce::Colour(palette.charcoalLight));
			g.drawRoundedRectangle(noteArea, 2.0f, 0.8f);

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
			auto velTrack = stepBox;
			g.setColour(juce::Colour(palette.charcoalDark));
			g.fillRoundedRectangle(velTrack, 1.5f);

			if (gate)
			{
				auto velFill = velTrack.withTop(velTrack.getBottom() - velTrack.getHeight() * vel);
				g.setColour(isMuted ? juce::Colour(palette.steelGrey) : accent.brighter(0.15f));
				g.fillRoundedRectangle(velFill, 1.5f);
			}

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
	void drawSlideTies(juce::Graphics& g, int trackIdx, const std::array<juce::Rectangle<float>, instrument::SEQ_STEPS>& gateAreas)
	{
		g.setColour(juce::Colour(palette.warmWhite).withAlpha(0.85f));
		for (int i = 0; i < instrument::SEQ_STEPS; ++i)
		{
			const auto& step = seqData.steps(trackIdx)[static_cast<size_t>(i)];
			if (!step.gate.load() || !step.slide.load())
				continue;
			const auto& gate = gateAreas[static_cast<size_t>(i)];
			const float end = i + 1 < instrument::SEQ_STEPS ? gateAreas[static_cast<size_t>(i + 1)].getCentreX() : gate.getRight() + 2.0f;
			const auto tie = juce::Rectangle<float>(gate.getCentreX(), gate.getBottom() - SLIDE_TIE_HEIGHT - 1.0f, end - gate.getCentreX(), SLIDE_TIE_HEIGHT);
			g.fillRoundedRectangle(tie, SLIDE_TIE_HEIGHT * 0.5f);
		}
	}

	std::tuple<int, int, ClickZone, juce::Rectangle<float>> hitTestStep(juce::Point<float> pos)
	{
		const auto rects = trackAreas();
		for (int t = 0; t < instrument::NUM_MODULES; ++t)
		{
			if (rects[t].contains(pos))
			{
				auto r = rects[t].reduced(4.0f);
				r.removeFromLeft(TRACK_HEADER_WIDTH);
				float stepW = r.getWidth() / 16.0f;
				int stepIdx = static_cast<int>((pos.x - r.getX()) / stepW);

				if (stepIdx >= 0 && stepIdx < 16)
				{
					auto stepBox = juce::Rectangle<float>(r.getX() + stepIdx * stepW, r.getY(), stepW, r.getHeight()).reduced(1.0f, 1.0f);
					auto gateArea = stepBox.removeFromTop(18.0f);
					if (gateArea.contains(pos))
						return { t, stepIdx, ClickZone::Gate, gateArea };

					stepBox.removeFromTop(2.0f);
					auto noteArea = stepBox.removeFromTop(19.0f);
					if (noteArea.contains(pos))
						return { t, stepIdx, ClickZone::Note, noteArea };

					stepBox.removeFromTop(2.0f);
					if (stepBox.contains(pos))
						return { t, stepIdx, ClickZone::Velocity, stepBox };
				}
			}
		}
		return { -1, -1, ClickZone::None, {} };
	}

	void openNoteMenu(int trackIdx, int stepIdx, juce::Rectangle<float> targetArea)
	{
		auto& step = seqData.steps(trackIdx)[stepIdx];
		juce::Component::SafePointer<StepSequencerComponent> self(this);
		NoteGridPicker::show(*this, targetArea.toNearestInt(), targetArea.getWidth(), step.note.load(), trackColour(trackIdx),
			[self, &step](int note)
			{
				if (self == nullptr)
					return;
				step.note.store(note);
				step.gate.store(true);
				self->repaint();
			});
	}

	// Shift moves the melody by an octave.
	void transposeTrack(int trackIdx, int direction, const juce::ModifierKeys& mods)
	{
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
				setBpm(seqData.bpm.load() + static_cast<float>(holdingAction));
				startTimer(400);
			}
			else if (h.bpmBox.contains(e.position))
			{
				isDraggingBpm = true;
				dragStartY = e.position.y;
				dragStartBpm = seqData.bpm.load();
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
			if (layout.mute.contains(e.position))
				track.mute.store(!track.mute.load());
			else if (layout.solo.contains(e.position))
				track.solo.store(!track.solo.load());
			else if (layout.exciter.contains(e.position))
				exciterAccess.cycleExciter(t);
			else if (layout.random.contains(e.position))
				seqData.randomizeTrack(t);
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
			if (isClick)
			{
				if (zone == ClickZone::Gate)
				{
					seqData.cycleStep(t, stepIdx);
					repaint();
				}
				else if (zone == ClickZone::Note)
				{
					openNoteMenu(t, stepIdx, targetArea);
				}
				else if (zone == ClickZone::Velocity)
				{
					seqData.steps(t)[stepIdx].gate.store(true);
					float v = juce::jlimit(0.05f, 1.0f, (targetArea.getBottom() - e.position.y) / targetArea.getHeight());
					seqData.steps(t)[stepIdx].velocity.store(v);
					repaint();
				}
			}
			else
			{
				auto boundsLocal = rects[t].reduced(4.0f);
				boundsLocal.removeFromLeft(TRACK_HEADER_WIDTH);
				float stepW = boundsLocal.getWidth() / 16.0f;
				auto stepBox = juce::Rectangle<float>(boundsLocal.getX() + stepIdx * stepW, boundsLocal.getY(), stepW, boundsLocal.getHeight()).reduced(1.0f, 1.0f);
				stepBox.removeFromTop(18.0f + 2.0f + 19.0f + 2.0f);

				float v = juce::jlimit(0.05f, 1.0f, (stepBox.getBottom() - e.position.y) / stepBox.getHeight());
				seqData.steps(t)[stepIdx].velocity.store(v);
				repaint();
			}
		}
	}

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepSequencerComponent)
};
