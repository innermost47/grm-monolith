// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/ViewMemory.h"
#include "core/mix/InputConstants.hpp"
#include "core/sequencer/tracks/OpenTracks.h"
#include <limits>

namespace instrument
{
	namespace
	{
		constexpr const char *TAG = "VIEW";
		constexpr int TALLEST = 2000;	// px
		constexpr int MOST_CARD_TURNS = 1 << 30;
		constexpr float FARTHEST = 8.0f; // of the drawing of a room, from the listener

		// The single list of what is kept, walked by both directions.
		template <class Number, class Real, class Flag, class Row>
		void visit(const ViewState &shape, Number number, Real real, Flag flag, Row row)
		{
			auto &s = const_cast<ViewState &>(shape);
			number("view", s.view, static_cast<int>(MainView::Count));
			number("module", s.module, NUM_MODULES);
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				auto &place = s.focusOf(m);
				const juce::String suffix(m + 1);
				number(("topic" + suffix).toRawUTF8(), place.topic, static_cast<int>(FocusTopic::Count));
				number(("side" + suffix).toRawUTF8(), place.side, static_cast<int>(FocusSide::Count));
				row(("parts" + suffix).toRawUTF8(), place.parts, std::numeric_limits<int>::max());
			}
			number("roomSubject", s.roomSubject, 3);
			number("homeTab", s.homeTab, std::numeric_limits<int>::max());
			number("trackScroll", s.trackScroll, TALLEST);
			for (int m = 0; m < NUM_MODULES; ++m)
				number(("gesture" + juce::String(m + 1)).toRawUTF8(), s.gesture[static_cast<size_t>(m)], LFOS_PER_MODULE);
			for (int m = 0; m < NUM_MODULES; ++m)
				number(("folded" + juce::String(m + 1)).toRawUTF8(), s.foldedCurves[static_cast<size_t>(m)], std::numeric_limits<int>::max());
			for (int m = 0; m < NUM_MODULES; ++m)
				row(("curves" + juce::String(m + 1)).toRawUTF8(), s.curveHeights[static_cast<size_t>(m)], TALLEST);
			row("laneCurveHeights", s.laneCurveHeights, TALLEST);
			row("airBoards", s.airBoards, static_cast<int>(ViewState::AirBoard::Count) - 1);
			for (auto *keys : {&s.sungKeys, &s.givenKeys})
				row(keys == &s.sungKeys ? "sungKeys" : "givenKeys", *keys, static_cast<int>(ViewState::SungKeys::Count) - 1);
			row("cards", s.cards, MOST_CARD_TURNS);
			number("skin", s.look.skin, SkinCount);
			for (int m = 0; m < NUM_MODULES; ++m)
				number(("skin" + juce::String(m + 1)).toRawUTF8(), s.look.skins[static_cast<size_t>(m)], SkinCount + 1);
			number("stepsHeight", s.stepsHeight, TALLEST);
			number("linesHeight", s.linesHeight, TALLEST);
			number("openTracks", s.openTracks, OpenTracks::END);
			number("phraseHeight", s.phraseHeight, TALLEST);
			number("detailHeight", s.detailHeight, TALLEST);
			number("keyboardHeight", s.keyboardHeight, TALLEST);
			number("mixerHeight", s.mixerHeight, TALLEST);
			real("roomZoom", s.room.zoom, 1.0f, RoomFraming::MOST);
			real("roomX", s.room.x, -FARTHEST, FARTHEST);
			real("roomY", s.room.y, -FARTHEST, FARTHEST);
			flag("pagesFollow", s.pagesFollow);
			flag("curvesHidden", s.curvesHidden);
			flag("oneTrack", s.oneTrack);
			flag("tuneAll", s.tuneAll);
			number("track", s.track, NUM_MODULES);
			flag("phraseWhole", s.phraseWhole);
			flag("oneOctave", s.oneOctave);
			flag("mouthShown", s.mouthShown);
			flag("mouthFollows", s.mouthFollows);
			flag("wordsShown", s.wordsShown);
			flag("sequencer", s.sequencer);
			flag("keyboard", s.keyboard);
			flag("keyDistance", s.keyDistance);
			flag("padsHeard", s.padsHeard);
			flag("notesHeard", s.notesHeard);
			flag("bodyPlayed", s.bodyPlayed);
			flag("mixer", s.mixer);
			flag("recordRewrites", s.recordRewrites);
			number("rewriteMode", s.rewriteMode, static_cast<int>(RewriteMode::Count));
			flag("recordGrid", s.recordGrid);
		}
	}

	std::unique_ptr<juce::XmlElement> ViewMemory::toXml(const ViewState &state)
	{
		auto xml = std::make_unique<juce::XmlElement>(TAG);
		visit(state, [&](const char *name, std::atomic<int> &value, int) { xml->setAttribute(name, value.load()); },
			  [&](const char *name, std::atomic<float> &value, float, float) { xml->setAttribute(name, static_cast<double>(value.load())); },
			  [&](const char *name, std::atomic<bool> &value) { xml->setAttribute(name, value.load()); },
			  [&](const char *name, const auto &values, int)
			  {
				  juce::StringArray all;
				  for (const auto &value : values)
					  all.add(juce::String(value.load()));
				  xml->setAttribute(name, all.joinIntoString(" "));
			  });
		if (state.showsMaster())
			xml->setAttribute("master", true);
		if (const auto take = state.openTake(); !take.empty())
			xml->setAttribute("take", juce::String::fromUTF8(take.c_str()));
		const auto views = [&]
		{
			const std::lock_guard<std::mutex> lock(state.rollMutex);
			return std::make_pair(state.rollViews, state.laneViews);
		}();
		const auto writeView = [&](const char *tag, PatternId id, const PhraseView &view)
		{
			auto *roll = xml->createNewChildElement(tag);
			roll->setAttribute("pattern", id.index());
			roll->setAttribute("start", view.start);
			roll->setAttribute("end", view.end);
			roll->setAttribute("low", view.low);
			roll->setAttribute("high", view.high);
			roll->setAttribute("rowHeight", static_cast<double>(view.rowHeight));
		};
		for (const auto &[id, view] : views.first)
			writeView("ROLL", id, view);
		for (const auto &[id, view] : views.second)
			writeView("LANE", id, view);
		return xml;
	}

	void ViewMemory::fromXml(const juce::XmlElement &xml, ViewState &state)
	{
		for (auto &place : state.focus)
		{
			place.topic.store(FocusPlace::UNOPENED);
			place.side.store(static_cast<int>(FocusSide::Gestures));
			for (auto &part : place.parts)
				part.store(0);
		}
		state.inputStrip.store(-1);
		state.roomSubject.store(0);
		state.homeTab.store(0);
		state.trackScroll.store(0);
		for (auto &height : state.laneCurveHeights)
			height.store(0);
		state.rewriteMode.store(static_cast<int>(RewriteMode::Bar));
		visit(state, [&](const char *name, std::atomic<int> &value, int end)
			  {
				  const int kept = xml.getIntAttribute(name, value.load());
				  if (kept >= 0 && kept < end)
					  value.store(kept);
			  },
			  [&](const char *name, std::atomic<float> &value, float from, float to)
			  {
				  const double kept = xml.getDoubleAttribute(name, value.load());
				  if (kept >= from && kept <= to)
					  value.store(static_cast<float>(kept));
			  },
			  [&](const char *name, std::atomic<bool> &value) { value.store(xml.getBoolAttribute(name, value.load())); },
			  [&](const char *name, auto &values, int end)
			  {
				  const auto kept = juce::StringArray::fromTokens(xml.getStringAttribute(name), false);
				  for (int i = 0; i < juce::jmin(kept.size(), static_cast<int>(values.size())); ++i)
					  if (const int one = kept[i].getIntValue(); one >= 0 && one < end)
						  values[static_cast<size_t>(i)].store(one);
			  });
		state.masterBeside.store(xml.getBoolAttribute("master") ? state.module.load() : -1);
		if (!xml.hasAttribute("track")) // an older session: the sequencer went with the module, and showed it alone in Focus only
		{
			state.track.store(state.module.load());
			state.oneTrack.store(state.shown() == MainView::Focus && xml.getBoolAttribute("trackDetail", true));
		}
		state.openTake(xml.getStringAttribute("take").toStdString());
		state.takeReturns.store(true);
		// Older sessions kept just the two tabs of the selected module.
		if (!xml.hasAttribute("topic1") && (xml.hasAttribute("topic") || xml.hasAttribute("side")))
		{
			const int topic = xml.getIntAttribute("topic"), side = xml.getIntAttribute("side");
			if (juce::isPositiveAndBelow(topic, static_cast<int>(FocusTopic::Count)))
				state.focusOf(state.module.load()).topic.store(topic);
			if (juce::isPositiveAndBelow(side, static_cast<int>(FocusSide::Count)))
				state.focusOf(state.module.load()).side.store(side);
		}
		std::map<PatternId, PhraseView> views, lanes;
		for (const auto *roll : xml.getChildIterator())
		{
			if (!roll->hasTagName("ROLL") && !roll->hasTagName("LANE"))
				continue;
			const auto id = PatternId::at(roll->getIntAttribute("pattern", -1));
			PhraseView view;
			view.start = roll->getDoubleAttribute("start");
			view.end = roll->getDoubleAttribute("end");
			view.low = roll->getDoubleAttribute("low");
			view.high = roll->getDoubleAttribute("high");
			view.rowHeight = static_cast<float>(roll->getDoubleAttribute("rowHeight"));
			if (id.valid() && view.start >= 0.0 && view.end > view.start && view.end <= PHRASE_MAX_QUARTERS * 1.05
				&& view.low >= 0.0 && view.high > view.low && view.high <= 128.0 && view.rowHeight > 0.0f && view.rowHeight <= TALLEST)
				(roll->hasTagName("LANE") ? lanes : views)[id] = view;
		}
		const std::lock_guard<std::mutex> lock(state.rollMutex);
		state.rollViews.swap(views);
		state.laneViews.swap(lanes);
		++state.restored;
	}
}
