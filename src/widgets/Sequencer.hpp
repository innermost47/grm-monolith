// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <random>
#include "../models/ui.hpp"
#include "../style/Theme.hpp"
#include "../style/IconLibrary.h"

namespace instrument
{
	static constexpr int SEQ_STEPS = 16;
	static constexpr int SEQ_TRACKS = 4;

	enum ExciterType
	{
		ExciterStrike = 0,
		ExciterPluck = 1,
		ExciterBow = 2,
		ExciterBlow = 3,
		ExciterBreak = 4
	};

	struct StepState
	{
		std::atomic<bool> gate{ false };
		std::atomic<float> velocity{ 0.8f };
		std::atomic<int> note{ 60 };
	};

	struct TrackState
	{
		std::array<StepState, SEQ_STEPS> steps;
		std::atomic<bool> mute{ false };
		std::atomic<int> exciterType{ 0 };
	};

	struct SequencerData
	{
		std::array<TrackState, SEQ_TRACKS> tracks;
		std::atomic<bool> isPlaying{ false };
		std::atomic<bool> syncToHost{ true };
		std::atomic<float> bpm{ 120.0f };
		std::atomic<int> currentStep{ -1 };

		SequencerData()
		{
			tracks[0].exciterType.store(ExciterStrike);
			tracks[1].exciterType.store(ExciterPluck);
			tracks[2].exciterType.store(ExciterStrike);
			tracks[3].exciterType.store(ExciterBow);

			for (int i = 0; i < SEQ_STEPS; ++i)
			{
				tracks[0].steps[i].note.store(48);
				tracks[1].steps[i].note.store(60);
				tracks[2].steps[i].note.store(67);
				tracks[3].steps[i].note.store(72);
			}
		}

		void saveToXml(juce::XmlElement& xml) const
		{
			auto* seqXml = xml.createNewChildElement("SEQUENCER");
			seqXml->setAttribute("bpm", static_cast<double>(bpm.load()));
			seqXml->setAttribute("syncToHost", syncToHost.load() ? 1 : 0);

			for (int t = 0; t < SEQ_TRACKS; ++t)
			{
				auto* trackXml = seqXml->createNewChildElement("TRACK");
				trackXml->setAttribute("index", t);
				trackXml->setAttribute("mute", tracks[t].mute.load() ? 1 : 0);
				trackXml->setAttribute("exciter", tracks[t].exciterType.load());

				for (int s = 0; s < SEQ_STEPS; ++s)
				{
					auto* stepXml = trackXml->createNewChildElement("STEP");
					stepXml->setAttribute("index", s);
					stepXml->setAttribute("gate", tracks[t].steps[s].gate.load() ? 1 : 0);
					stepXml->setAttribute("vel", static_cast<double>(tracks[t].steps[s].velocity.load()));
					stepXml->setAttribute("note", tracks[t].steps[s].note.load());
				}
			}
		}

		void loadFromXml(const juce::XmlElement& xml)
		{
			if (auto* seqXml = xml.getChildByName("SEQUENCER"))
			{
				bpm.store(static_cast<float>(seqXml->getDoubleAttribute("bpm", 120.0)));
				syncToHost.store(seqXml->getIntAttribute("syncToHost", 1) != 0);

				for (auto* trackXml : seqXml->getChildIterator())
				{
					if (trackXml->hasTagName("TRACK"))
					{
						int t = trackXml->getIntAttribute("index", -1);
						if (t >= 0 && t < SEQ_TRACKS)
						{
							tracks[t].mute.store(trackXml->getIntAttribute("mute", 0) != 0);
							tracks[t].exciterType.store(trackXml->getIntAttribute("exciter", 0));

							for (auto* stepXml : trackXml->getChildIterator())
							{
								if (stepXml->hasTagName("STEP"))
								{
									int s = stepXml->getIntAttribute("index", -1);
									if (s >= 0 && s < SEQ_STEPS)
									{
										tracks[t].steps[s].gate.store(stepXml->getIntAttribute("gate", 0) != 0);
										tracks[t].steps[s].velocity.store(static_cast<float>(stepXml->getDoubleAttribute("vel", 0.8)));
										tracks[t].steps[s].note.store(stepXml->getIntAttribute("note", 60));
									}
								}
							}
						}
					}
				}
			}
		}

		void randomizeTrack(int trackIdx)
		{
			if (trackIdx < 0 || trackIdx >= SEQ_TRACKS) return;
			std::random_device rd;
			std::mt19937 gen(rd());
			std::uniform_int_distribution<> gateDist(0, 100);
			std::uniform_real_distribution<float> velDist(0.4f, 1.0f);

			static const int scaleIntervals[] = { 0, 3, 5, 7, 10, 12, 15, 17, 19, 24 };
			std::uniform_int_distribution<> scaleDist(0, 9);
			int baseNote = (trackIdx == 0) ? 48 : ((trackIdx == 1) ? 60 : ((trackIdx == 2) ? 67 : 55));

			for (auto& s : tracks[trackIdx].steps)
			{
				s.gate.store(gateDist(gen) < 45);
				s.velocity.store(velDist(gen));
				s.note.store(baseNote + scaleIntervals[scaleDist(gen)]);
			}
		}

		void clearTrack(int trackIdx)
		{
			if (trackIdx < 0 || trackIdx >= SEQ_TRACKS) return;
			for (auto& s : tracks[trackIdx].steps)
			{
				s.gate.store(false);
				s.velocity.store(0.8f);
			}
		}

		void randomizeAll()
		{
			for (int t = 0; t < SEQ_TRACKS; ++t)
				randomizeTrack(t);
		}

		void clearAll()
		{
			for (int t = 0; t < SEQ_TRACKS; ++t)
				clearTrack(t);
		}
	};
}

class StepSequencerComponent : public juce::Component, private juce::Timer
{
public:
	StepSequencerComponent(instrument::SequencerData& data)
		: seqData(data)
	{
		vblankAttachment = juce::VBlankAttachment(this, [this](double) {
			int step = seqData.currentStep.load();
			if (step != lastDrawnStep)
			{
				lastDrawnStep = step;
				repaint();
			}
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
			float newBpm = juce::jlimit(20.0f, 300.0f, dragStartBpm + delta * 0.4f);
			seqData.bpm.store(newBpm);
			seqData.syncToHost.store(false);
			repaint();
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
			float delta = (wheel.deltaY > 0.0f) ? 1.0f : ((wheel.deltaY < 0.0f) ? -1.0f : 0.0f);
			seqData.bpm.store(juce::jlimit(20.0f, 300.0f, seqData.bpm.load() + delta));
			seqData.syncToHost.store(false);
			repaint();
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

	instrument::SequencerData& seqData;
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

			float cur = seqData.bpm.load();
			float next = juce::jlimit(20.0f, 300.0f, cur + (float)holdingAction * stepAmt);
			seqData.bpm.store(next);
			seqData.syncToHost.store(false);
			repaint();
		}
	}

	void drawHeader(juce::Graphics& g, juce::Rectangle<float> area)
	{
		g.setColour(juce::Colour(palette.charcoal));
		g.fillRect(area);
		g.setColour(juce::Colour(palette.charcoalLight));
		g.drawLine(area.getX(), area.getBottom(), area.getRight(), area.getBottom(), 1.0f);

		auto r = area.reduced(8.0f, 3.0f);

		g.setColour(juce::Colour(palette.warmWhite));
		g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
		g.drawText("POLY-ACOUSTIC MODULAR SEQUENCER", r.removeFromLeft(270.0f), juce::Justification::centredLeft);

		bool playing = seqData.isPlaying.load();
		auto playBtn = r.removeFromLeft(68.0f).reduced(2.0f);
		g.setColour(playing ? juce::Colour(palette.sageGreen) : juce::Colour(palette.charcoalLight));
		g.fillRoundedRectangle(playBtn, 3.0f);
		g.setColour(juce::Colour(palette.warmWhite));
		g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
		g.drawText(playing ? "STOP" : "PLAY", playBtn, juce::Justification::centred);

		r.removeFromLeft(10.0f);

		bool sync = seqData.syncToHost.load();
		auto syncBtn = r.removeFromLeft(80.0f).reduced(2.0f);
		g.setColour(sync ? juce::Colour(palette.amber) : juce::Colour(palette.charcoalLight));
		g.fillRoundedRectangle(syncBtn, 3.0f);
		g.setColour(sync ? juce::Colour(palette.obsidian) : juce::Colour(palette.warmWhite));
		g.drawText(sync ? "DAW SYNC" : "FREE BPM", syncBtn, juce::Justification::centred);

		r.removeFromLeft(10.0f);

		auto bpmBox = r.removeFromLeft(125.0f).reduced(1.0f);
		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(bpmBox, 3.0f);
		g.setColour(juce::Colour(palette.steelGrey).withAlpha(0.35f));
		g.drawRoundedRectangle(bpmBox, 3.0f, 0.8f);

		auto minusBtn = bpmBox.removeFromLeft(22.0f);
		auto plusBtn = bpmBox.removeFromRight(22.0f);

		g.setColour(juce::Colour(palette.charcoalLight));
		g.fillRoundedRectangle(minusBtn.reduced(1.5f), 2.0f);
		g.setColour(juce::Colour(palette.warmWhite));
		g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
		g.drawText("-", minusBtn, juce::Justification::centred);

		g.setColour(juce::Colour(palette.charcoalLight));
		g.fillRoundedRectangle(plusBtn.reduced(1.5f), 2.0f);
		g.setColour(juce::Colour(palette.warmWhite));
		g.drawText("+", plusBtn, juce::Justification::centred);

		g.setColour(sync ? juce::Colour(palette.amber) : juce::Colour(palette.warmWhite));
		g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
		g.drawText(juce::String(seqData.bpm.load(), 1) + " BPM", bpmBox, juce::Justification::centred);

		auto clearBtn = r.removeFromRight(65.0f).reduced(2.0f);
		g.setColour(juce::Colour(palette.charcoalLight));
		g.fillRoundedRectangle(clearBtn, 3.0f);
		g.setColour(juce::Colour(palette.warmWhite));
		g.drawText("CLEAR", clearBtn, juce::Justification::centred);

		r.removeFromRight(6.0f);
		auto diceBtn = r.removeFromRight(68.0f).reduced(2.0f);
		g.setColour(juce::Colour(palette.charcoalLight));
		g.fillRoundedRectangle(diceBtn, 3.0f);
		g.setColour(juce::Colour(palette.gold));
		g.drawText("RANDOM", diceBtn, juce::Justification::centred);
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
		int excType = seqData.tracks[trackIdx].exciterType.load();
		juce::String excName = "STRIKE";
		juce::Colour excColour = juce::Colour(palette.amber);
		if (excType == instrument::ExciterPluck) { excName = "PLUCK"; excColour = juce::Colour(palette.cyan); }
		else if (excType == instrument::ExciterBow) { excName = "BOW"; excColour = juce::Colour(palette.rose); }
		else if (excType == instrument::ExciterBlow) { excName = "BLOW"; excColour = juce::Colour(palette.teal); }
		else if (excType == instrument::ExciterBreak) { excName = "BREAK"; excColour = juce::Colour(palette.terracotta); }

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
			auto r = headerArea.reduced(8.0f, 3.0f);
			r.removeFromLeft(270.0f);

			auto playBtn = r.removeFromLeft(68.0f).reduced(2.0f);
			if (playBtn.contains(e.position))
			{
				seqData.isPlaying.store(!seqData.isPlaying.load());
				repaint();
				return;
			}
			r.removeFromLeft(10.0f);

			auto syncBtn = r.removeFromLeft(80.0f).reduced(2.0f);
			if (syncBtn.contains(e.position))
			{
				seqData.syncToHost.store(!seqData.syncToHost.load());
				repaint();
				return;
			}

			r.removeFromLeft(10.0f);
			auto bpmBox = r.removeFromLeft(125.0f).reduced(1.0f);
			if (bpmBox.contains(e.position))
			{
				auto minusBtn = bpmBox.removeFromLeft(22.0f);
				auto plusBtn = bpmBox.removeFromRight(22.0f);

				if (minusBtn.contains(e.position))
				{
					holdingAction = -1;
					holdCounter = 0;
					seqData.bpm.store(std::max(20.0f, seqData.bpm.load() - 1.0f));
					seqData.syncToHost.store(false);
					startTimer(400);
				}
				else if (plusBtn.contains(e.position))
				{
					holdingAction = 1;
					holdCounter = 0;
					seqData.bpm.store(std::min(300.0f, seqData.bpm.load() + 1.0f));
					seqData.syncToHost.store(false);
					startTimer(400);
				}
				else
				{
					isDraggingBpm = true;
					dragStartY = e.position.y;
					dragStartBpm = seqData.bpm.load();
				}
				repaint();
				return;
			}

			auto clearBtn = headerArea.reduced(8.0f, 3.0f).removeFromRight(65.0f);
			if (clearBtn.contains(e.position))
			{
				seqData.clearAll();
				repaint();
				return;
			}

			auto diceBtn = headerArea.reduced(8.0f, 3.0f).removeFromRight(139.0f).removeFromLeft(68.0f);
			if (diceBtn.contains(e.position))
			{
				seqData.randomizeAll();
				repaint();
				return;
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
						int currentType = seqData.tracks[t].exciterType.load();
						seqData.tracks[t].exciterType.store((currentType + 1) % 5);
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