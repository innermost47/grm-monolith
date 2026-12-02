// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <tuple>
#include "../core/ParameterRegistry.h"
#include "../models/SequencerData.h"
#include "../models/ui.hpp"
#include "../style/Theme.hpp"
#include "../style/IconLibrary.h"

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
	StepSequencerComponent(instrument::SequencerData& data, bool hostDriven, ExciterAccess exciters)
		: seqData(data), followsHost(hostDriven), exciterAccess(std::move(exciters))
	{
		vblankAttachment = juce::VBlankAttachment(this, [this](double) {
			bool changed = false;
			const int step = seqData.currentStep.load();
			if (step != lastDrawnStep)
			{
				lastDrawnStep = step;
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

	static juce::String formatMidiNote(int midiNote)
	{
		static const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
		int clamped = juce::jlimit(12, 108, midiNote);
		int oct = (clamped / 12) - 2;
		return juce::String(noteNames[clamped % 12]) + juce::String(oct);
	}

	void paint(juce::Graphics& g) override
	{
		auto bounds = getLocalBounds().toFloat();

		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(bounds, borders.corner);
		g.setColour(juce::Colour(palette.darkGrey).withAlpha(0.5f));
		g.drawRoundedRectangle(bounds, borders.corner, 1.0f);

		auto headerArea = bounds.removeFromTop(32.0f);
		drawHeader(g, headerArea);

		const float gap = 6.0f;
		auto gridArea = bounds.reduced(6.0f);
		float colW = (gridArea.getWidth() - gap) * 0.5f;
		float rowH = (gridArea.getHeight() - gap) * 0.5f;

		auto rM1 = juce::Rectangle<float>(gridArea.getX(), gridArea.getY(), colW, rowH);
		auto rM2 = juce::Rectangle<float>(gridArea.getX(), gridArea.getY() + rowH + gap, colW, rowH);
		auto rM3 = juce::Rectangle<float>(gridArea.getX() + colW + gap, gridArea.getY(), colW, rowH);
		auto rM4 = juce::Rectangle<float>(gridArea.getX() + colW + gap, gridArea.getY() + rowH + gap, colW, rowH);

		drawTrack(g, 0, "ALPHA", juce::Colour(palette.terracotta), rM1);
		drawTrack(g, 1, "BETA", juce::Colour(palette.teal), rM2);
		drawTrack(g, 2, "GAMMA", juce::Colour(palette.emerald), rM3);
		drawTrack(g, 3, "DELTA", juce::Colour(palette.mauve), rM4);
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
		auto bounds = getLocalBounds().toFloat();
		auto headerArea = bounds.removeFromTop(32.0f);
		if (headerArea.contains(e.position))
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
			int cur = seqData.tracks[t].steps[stepIdx].note.load();
			seqData.tracks[t].steps[stepIdx].note.store(juce::jlimit(24, 96, cur + delta));
			repaint();
		}
	}

private:
	enum class ClickZone { None, Gate, Note, Velocity };

	struct HeaderLayout
	{
		juce::Rectangle<float> title, transport, bpmBox, minus, plus, random, clear;
	};

	// Single source of the header geometry, shared by painting and hit-testing.
	HeaderLayout headerLayout(juce::Rectangle<float> area) const
	{
		HeaderLayout h;
		auto r = area.reduced(8.0f, 3.0f);
		h.title = r.removeFromLeft(270.0f);
		h.transport = r.removeFromLeft(followsHost ? 120.0f : 68.0f).reduced(2.0f);
		r.removeFromLeft(10.0f);
		h.bpmBox = r.removeFromLeft(125.0f).reduced(1.0f);
		auto inner = h.bpmBox;
		h.minus = inner.removeFromLeft(22.0f);
		h.plus = inner.removeFromRight(22.0f);
		h.clear = r.removeFromRight(65.0f).reduced(2.0f);
		r.removeFromRight(6.0f);
		h.random = r.removeFromRight(68.0f).reduced(2.0f);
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
	int drawnExciter[instrument::SEQ_TRACKS] = {-1, -1, -1, -1};
	ui::Palette palette{};
	ui::Borders borders{};
	int lastDrawnStep = -1;
	juce::VBlankAttachment vblankAttachment;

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

		const bool running = seqData.currentStep.load() >= 0;
		g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
		if (followsHost)
		{
			g.setColour(running ? juce::Colour(palette.sageGreen) : juce::Colour(palette.charcoalLight));
			g.fillRoundedRectangle(h.transport, 3.0f);
			g.setColour(juce::Colour(palette.warmWhite));
			g.drawText(running ? "HOST PLAYING" : "FOLLOWS HOST", h.transport, juce::Justification::centred);
		}
		else
		{
			const bool playing = seqData.isPlaying.load();
			g.setColour(playing ? juce::Colour(palette.sageGreen) : juce::Colour(palette.charcoalLight));
			g.fillRoundedRectangle(h.transport, 3.0f);
			g.setColour(juce::Colour(palette.warmWhite));
			g.drawText(playing ? "STOP" : "PLAY", h.transport, juce::Justification::centred);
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

		g.setColour(juce::Colour(palette.charcoalLight));
		g.fillRoundedRectangle(h.clear, 3.0f);
		g.setColour(juce::Colour(palette.warmWhite));
		g.drawText("CLEAR", h.clear, juce::Justification::centred);

		g.setColour(juce::Colour(palette.charcoalLight));
		g.fillRoundedRectangle(h.random, 3.0f);
		g.setColour(juce::Colour(palette.gold));
		g.drawText("RANDOM", h.random, juce::Justification::centred);
	}

	void drawTrack(juce::Graphics& g, int trackIdx, const juce::String& name, juce::Colour accent, juce::Rectangle<float> area)
	{
		g.setColour(juce::Colour(palette.charcoal));
		g.fillRoundedRectangle(area, 4.0f);
		g.setColour(juce::Colour(palette.charcoalLight));
		g.drawRoundedRectangle(area, 4.0f, 1.0f);

		auto r = area.reduced(4.0f);
		auto header = r.removeFromLeft(98.0f);

		auto topRow = header.removeFromTop(19.0f);
		auto muteBox = topRow.removeFromRight(20.0f).reduced(1.0f);

		bool isMuted = seqData.tracks[trackIdx].mute.load();
		g.setColour(isMuted ? juce::Colour(palette.terracotta) : juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(muteBox, 2.0f);
		g.setColour(juce::Colour(palette.warmWhite));
		g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
		g.drawText("M", muteBox, juce::Justification::centred);

		g.setColour(isMuted ? juce::Colour(palette.darkGrey) : accent);
		g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
		g.drawText(name, topRow, juce::Justification::centredLeft);

		auto exciterBox = header.removeFromTop(23.0f).reduced(0.0f, 2.0f);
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
		g.drawText(excName, exciterBox, juce::Justification::centred);

		auto btns = header.removeFromTop(18.0f);
		auto rndBox = btns.removeFromLeft(46.0f).reduced(1.0f);
		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(rndBox, 2.0f);
		g.setColour(juce::Colour(palette.steelGrey));
		g.setFont(juce::FontOptions(8.0f));
		g.drawText("RND", rndBox, juce::Justification::centred);

		auto clrTrackBox = btns.reduced(1.0f);
		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(clrTrackBox, 2.0f);
		g.setColour(juce::Colour(palette.steelGrey));
		g.drawText("CLR", clrTrackBox, juce::Justification::centred);

		int currentPlayingStep = seqData.currentStep.load();
		float stepW = r.getWidth() / 16.0f;

		for (int i = 0; i < 16; ++i)
		{
			auto stepBox = r.removeFromLeft(stepW).reduced(1.0f, 1.0f);
			if (i % 4 == 0)
				stepBox = stepBox.withTrimmedLeft(2.0f);

			bool gate = seqData.tracks[trackIdx].steps[i].gate.load();
			float vel = seqData.tracks[trackIdx].steps[i].velocity.load();
			int note = seqData.tracks[trackIdx].steps[i].note.load();
			bool isCurrent = (currentPlayingStep == i);

			auto gateArea = stepBox.removeFromTop(18.0f);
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
			g.drawText(formatMidiNote(note), noteArea.reduced(2.0f, 0.0f), juce::Justification::centred);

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
	}

	std::tuple<int, int, ClickZone, juce::Rectangle<float>> hitTestStep(juce::Point<float> pos)
	{
		auto bounds = getLocalBounds().toFloat();
		bounds.removeFromTop(32.0f);
		const float gap = 6.0f;
		auto gridArea = bounds.reduced(6.0f);
		float colW = (gridArea.getWidth() - gap) * 0.5f;
		float rowH = (gridArea.getHeight() - gap) * 0.5f;

		juce::Rectangle<float> rects[4] = {
			{ gridArea.getX(), gridArea.getY(), colW, rowH },
			{ gridArea.getX(), gridArea.getY() + rowH + gap, colW, rowH },
			{ gridArea.getX() + colW + gap, gridArea.getY(), colW, rowH },
			{ gridArea.getX() + colW + gap, gridArea.getY() + rowH + gap, colW, rowH }
		};

		for (int t = 0; t < 4; ++t)
		{
			if (rects[t].contains(pos))
			{
				auto r = rects[t].reduced(4.0f);
				r.removeFromLeft(98.0f);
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
		int currentNote = seqData.tracks[trackIdx].steps[stepIdx].note.load();
		int currentOct = (currentNote / 12) - 2;

		juce::PopupMenu menu;

		menu.addSectionHeader("Octave " + juce::String(currentOct) + " (Direct)");
		for (int s = 0; s < 12; ++s)
		{
			int n = (currentOct + 2) * 12 + s;
			menu.addItem(n, formatMidiNote(n), true, (n == currentNote));
		}

		menu.addSeparator();

		for (int oct = 1; oct <= 6; ++oct)
		{
			juce::PopupMenu octMenu;
			for (int s = 0; s < 12; ++s)
			{
				int n = (oct + 2) * 12 + s;
				octMenu.addItem(n, formatMidiNote(n), true, (n == currentNote));
			}
			juce::String label = "Octave " + juce::String(oct) + " (" + formatMidiNote((oct + 2) * 12) + " - " + formatMidiNote((oct + 2) * 12 + 11) + ")";
			menu.addSubMenu(label, octMenu);
		}

		auto screenRect = localAreaToGlobal(targetArea.toNearestInt());
		menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(screenRect),
			[this, trackIdx, stepIdx](int result)
			{
				if (result > 0)
				{
					seqData.tracks[trackIdx].steps[stepIdx].note.store(result);
					seqData.tracks[trackIdx].steps[stepIdx].gate.store(true);
					repaint();
				}
			});
	}

	void handleMouse(const juce::MouseEvent& e, bool isClick)
	{
		auto bounds = getLocalBounds().toFloat();
		auto headerArea = bounds.removeFromTop(32.0f);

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
			{
				seqData.isPlaying.store(!seqData.isPlaying.load());
				repaint();
			}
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

		const float gap = 6.0f;
		auto gridArea = bounds.reduced(6.0f);
		float colW = (gridArea.getWidth() - gap) * 0.5f;
		float rowH = (gridArea.getHeight() - gap) * 0.5f;

		juce::Rectangle<float> rects[4] = {
			{ gridArea.getX(), gridArea.getY(), colW, rowH },
			{ gridArea.getX(), gridArea.getY() + rowH + gap, colW, rowH },
			{ gridArea.getX() + colW + gap, gridArea.getY(), colW, rowH },
			{ gridArea.getX() + colW + gap, gridArea.getY() + rowH + gap, colW, rowH }
		};

		for (int t = 0; t < 4; ++t)
		{
			if (rects[t].contains(e.position))
			{
				auto r = rects[t].reduced(4.0f);
				auto header = r.removeFromLeft(98.0f);

				if (isClick && header.contains(e.position))
				{
					auto topRow = header.removeFromTop(19.0f);
					auto muteBox = topRow.removeFromRight(20.0f).reduced(1.0f);
					if (muteBox.contains(e.position))
					{
						seqData.tracks[t].mute.store(!seqData.tracks[t].mute.load());
						repaint();
						return;
					}

					auto exciterBox = header.removeFromTop(23.0f).reduced(0.0f, 2.0f);
					if (exciterBox.contains(e.position))
					{
						exciterAccess.cycleExciter(t);
						repaint();
						return;
					}

					auto btns = header.removeFromTop(18.0f);
					if (btns.removeFromLeft(46.0f).reduced(1.0f).contains(e.position))
					{
						seqData.randomizeTrack(t);
						repaint();
						return;
					}

					if (btns.reduced(1.0f).contains(e.position))
					{
						seqData.clearTrack(t);
						repaint();
						return;
					}
				}
			}
		}

		auto [t, stepIdx, zone, targetArea] = hitTestStep(e.position);
		if (t >= 0 && stepIdx >= 0)
		{
			if (isClick)
			{
				if (zone == ClickZone::Gate)
				{
					bool cur = seqData.tracks[t].steps[stepIdx].gate.load();
					seqData.tracks[t].steps[stepIdx].gate.store(!cur);
					repaint();
				}
				else if (zone == ClickZone::Note)
				{
					openNoteMenu(t, stepIdx, targetArea);
				}
				else if (zone == ClickZone::Velocity)
				{
					seqData.tracks[t].steps[stepIdx].gate.store(true);
					float v = juce::jlimit(0.05f, 1.0f, (targetArea.getBottom() - e.position.y) / targetArea.getHeight());
					seqData.tracks[t].steps[stepIdx].velocity.store(v);
					repaint();
				}
			}
			else
			{
				auto boundsLocal = rects[t].reduced(4.0f);
				boundsLocal.removeFromLeft(98.0f);
				float stepW = boundsLocal.getWidth() / 16.0f;
				auto stepBox = juce::Rectangle<float>(boundsLocal.getX() + stepIdx * stepW, boundsLocal.getY(), stepW, boundsLocal.getHeight()).reduced(1.0f, 1.0f);
				stepBox.removeFromTop(18.0f + 2.0f + 19.0f + 2.0f);

				float v = juce::jlimit(0.05f, 1.0f, (stepBox.getBottom() - e.position.y) / stepBox.getHeight());
				seqData.tracks[t].steps[stepIdx].velocity.store(v);
				repaint();
			}
		}
	}

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepSequencerComponent)
};
