// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/mix/MixerConstants.hpp"
#include "core/projects/ViewMemory.h"
#include "models/bodies/ExciterType.hpp"
#include "support/stage/EditorHarness.hpp"
#include "widgets/mix/MixerDock.h"
#include "widgets/modules/ModuleCard.h"
#include "widgets/modules/ModuleFold.h"
#include "widgets/modules/ModuleTabs.h"
#include "widgets/shell/NavRail.h"
#include "widgets/sequencer/SequencerDock.h"
#include "widgets/shell/SideTip.h"
#include "widgets/pages/ModulePage.h"

// How the views make room for more modules: a narrow rail that names its icons, modules that fold into a column, one track open
// above the lines of the others, strips and what the chosen one carries.
int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("views-test"));
	auto &state = processor->getAPVTS();
	auto &view = processor->viewState();
	auto &data = processor->getSequencerData();
	GrmMonolithPluginEditor editor(*processor);
	openAside(editor); // what is not on a desktop does not move
	frames(editor);
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	const auto picture = [&](const char *name) { if (argc > 1) preview(editor, juce::String(argv[1]) + "/" + name + ".png"); };

	{ // the rail
		auto *rail = findVisible<NavRail>(editor, [](const auto &) { return true; });
		if (rail == nullptr)
			return missing(__LINE__);
		const auto tip = [&] { return findVisible<SideTip>(editor, [](const auto &) { return true; }); };
		const auto over = [&](const char *name)
		{
			juce::Component *item = named<juce::Button>(*rail, name);
			if (item == nullptr)
				return juce::String("none");
			const auto centre = item->getLocalBounds().getCentre().toFloat();
			item->mouseEnter(mouse(*item, centre, centre, {}, 0, false));
			const auto *shown = tip();
			const bool beside = shown != nullptr && shown->getX() >= rail->getRight() - 10 && std::abs(shown->getBounds().getCentreY() - shown->getParentComponent()->getLocalArea(item, item->getLocalBounds()).getCentreY()) <= 1;
			const auto text = beside ? shown->getText() : juce::String("astray");
			item->mouseExit(mouse(*item, centre, centre, {}, 0, false));
			return text;
		};
		check(rail->getWidth() == 58 && over("Overview") == "Overview" && over("Home") == "Home" && over("Look") == "Look", "a narrow rail names its icons beside them");
		const bool open = over("Sequencer") == "Hide the sequencer" && over("Mixer") == "Show the mixer";
		check(open && press(*rail, "Mixer") && over("Mixer") == "Hide the mixer" && press(*rail, "Mixer"), "it says what a click will do to a panel");
		check(tip() == nullptr, "the name goes with the mouse");
	}

	{ // the Overview
		const auto card = [&](int m) { return named<ModuleCard>(editor, "m" + juce::String(m + 1) + "_card"); };
		const auto fold = [&](int m) { return named<ModuleFold>(editor, "m" + juce::String(m + 1) + "_fold"); };
		const auto power = [&](int m, float on)
		{
			set(state, "m" + juce::String(m + 1) + "_power", on);
			frames(editor);
		};
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			set(state, "m" + juce::String(m + 1) + "_geom", static_cast<float>(GEOM_STRING));
			power(m, 1.0f);
		}
		bool whole = true;
		for (int m = 0; m < NUM_MODULES; ++m)
			whole &= card(m) != nullptr && fold(m) == nullptr;
		check(whole, "four modules that are on are open side by side");
		if (!whole)
			return missing(__LINE__);
		const int width = card(0)->getWidth();
		picture("four");
		const auto click = [&](juce::Component &target)
		{
			const bool sent = clickWindow(target, target.getLocalBounds().getCentre().toFloat(), 1);
			frames(editor);
			return sent;
		};
		check(click(card(3)->getPower()) && state.getRawParameterValue("m4_power")->load() == 0.0f &&
				  card(3) && card(0)->getWidth() == width, "switching off leaves all cards in place");
		if (!card(3))
			return missing(__LINE__);
		auto *arrow = named<juce::Button>(*card(3), "m4_fold_card");
		if (!arrow || !click(*arrow))
			return missing(__LINE__);
		auto *last = fold(3);
		check(last != nullptr && card(3) == nullptr && last->getWidth() == ModuleFold::WIDTH && card(0)->getWidth() > width, "the arrow folds a silent module, and the others take its room");
		picture("three");
		if (last == nullptr)
			return missing(__LINE__);
		dragWindow(*last, {30.0f, 100.0f}, {-60.0f, 0.0f});
		check(fold(3) == last, "releasing outside the column cancels opening");
		click(*last);
		frames(editor);
		check(card(3) != nullptr && fold(3) == nullptr && view.module.load() == 3, "a click opens it, switched off as it is");
		check(press(*card(3), "m4_fold_card") && card(3) == nullptr && fold(3) != nullptr, "its card folds again");
		check(press(*card(0), "m1_fold_card") && fold(0) != nullptr && state.getRawParameterValue("m1_power")->load() == 1.0f, "one that sounds folds too, and goes on sounding");
		picture("two");
		juce::MemoryBlock saved;
		processor->getStateInformation(saved);
		view.cards[0].store(0);
		frames(editor);
		processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		frames(editor);
		check(fold(0) != nullptr && card(1) != nullptr, "a session keeps what is folded");
		if (!fold(3))
			return missing(__LINE__);
		check(click(fold(3)->getPower()) && state.getRawParameterValue("m4_power")->load() == 1.0f &&
				  fold(3), "switching on leaves the column folded");
		for (int m = 1; m < NUM_MODULES; ++m)
			power(m, 0.0f);
		check(fold(0) && card(1) && card(2) && fold(3), "host changes leave the layout alone");
		if (!card(2) || !press(*card(2), "m3_fold_card"))
			return missing(__LINE__);
		showView(*processor, editor, MainView::Focus);
		showView(*processor, editor, MainView::Overview);
		check(card(1) && card(1)->getWidth() > 2 * width && fold(0) && fold(2) && fold(3), "one alone has all the room");
		picture("one");
		for (int m = 0; m < NUM_MODULES; ++m)
			if (auto *column = fold(m))
				click(*column);
		for (int m = 1; m < NUM_MODULES; ++m)
			power(m, 1.0f);
	}

	{ // the sequencer
		auto *dock = named<SequencerDock>(editor, "Sequencer dock");
		if (dock == nullptr)
			return missing(__LINE__);
		const auto lane = [&](int m) { return named<TrackLane>(*dock, "m" + juce::String(m + 1) + "_track"); };
		const auto line = [&](int m) { return named<TrackLine>(*dock, "m" + juce::String(m + 1) + "_line"); };
		view.module.store(0);
		data.clearAll();
		for (const int step : {0, 4, 8, 12})
			data.steps(1)[static_cast<std::size_t>(step)].gate.store(true);
		data.steps(1)[4].strikeZone.store(0.9f);
		data.steps(1)[4].velocity.store(1.0f);
		data.steps(1)[8].velocity.store(0.4f);
		data.steps(1)[8].hold.store(true);
		frames(editor, 12);
		check(lane(0) != nullptr && line(0) == nullptr && lane(1) == nullptr && line(1) != nullptr && line(2) != nullptr && line(3) != nullptr, "one track is open, the others are lines");
		if (line(1) == nullptr)
			return missing(__LINE__);
		const auto &marks = line(1)->getGlance().getMarks();
		check(marks.size() == 4 && marks[1].from == 0.25f, "a line shows the whole sequence of its track");
		check(marks.size() == 4 && marks[1].height == 0.9f && marks[2].height == marks[0].height && marks[1].strength > marks[2].strength && marks[1].hardness > marks[2].hardness, "each step says what its circle says: how strong, where it strikes, how hard");
		check(marks.size() == 4 && marks[2].until == 0.75f && marks[0].until < 0.0f, "and how long it is held");
		check(line(1)->getGlance().getCells() == data.trackGrid(1).count() && line(2)->getGlance().getMarks().empty() && line(2)->getGlance().getCells() > 0, "its steps are there, even with nothing written");
		auto &dial = line(1)->getDial();
		check(dial.isVisible() && line(1)->getLocalBounds().contains(dial.getBounds()) && dial.getWidth() >= 24 && dial.shown().at < 0.0, "the circle of its loop stays on the line");
		data.places[1].store(7);
		data.heard[1].store(data.shown(1).index());
		frames(editor);
		check(std::abs(dial.shown().at - 8.0 / data.trackGrid(1).count()) < 1e-9 && dial.shown().bar == 1, "and tells where it plays");
		picture("playing");
		data.places[1].store(-1);
		frames(editor);
		check(lane(0)->getWidth() == line(1)->getWidth() && lane(0)->getY() < line(1)->getY() && lane(0)->getHeight() > 2 * line(1)->getHeight(), "in one column, in the order of the modules");
		picture("tracks");
		const bool wasMuted = data.tracks[1].mute.load();
		check(press(*line(1), "m2_mute") && data.tracks[1].mute.load() != wasMuted && lane(0) != nullptr && press(*line(1), "m2_mute"), "its buttons work there, and open nothing");
		check(press(*line(1), "m2_track_fold") && lane(1) != nullptr && lane(0) != nullptr && line(1) == nullptr && view.module.load() == 1, "the left of a line opens its track");
		frames(editor);
		check(press(*lane(0), "m1_track_fold") && line(0) != nullptr && lane(1) != nullptr && lane(1)->getY() > line(0)->getY(), "where it stands, and folds the other");
		frames(editor);
		picture("second");
	}

	{ // the mixer
		view.mixer.store(true);
		view.sequencer.store(false);
		showView(*processor, editor, MainView::Overview, 0);
		showView(*processor, editor, MainView::Focus, 0);
		auto *dock = named<MixerDock>(editor, "Mixer dock");
		auto *detail = dock != nullptr ? named<StripDetail>(*dock, "Strip detail") : nullptr;
		if (detail == nullptr)
			return missing(__LINE__);
		int strips = 0;
		for (auto *child : dock->getChildren())
			strips += dynamic_cast<MixerStrip *>(child) != nullptr ? 1 : 0;
		auto *first = named<MixerStrip>(*dock, "m1_strip"), *master = named<MixerStrip>(*dock, "Master strip"), *free = named<MixerStrip>(*dock, "Free strip 6");
		check(strips == instrument::mixer::CHANNELS + 1 && first && master && free && free->getRight() < detail->getX() && detail->getRight() < master->getX() && named<MixerStrip>(*dock, "m9_strip") && named<MixerStrip>(*dock, "m10_strip"), "ten strips, what the chosen one carries, then the master");
		check(first && std::abs(first->getWidth() - dock->getWidth() / 17) <= 5, "a strip is as wide as it was among sixteen");
		const auto holds = [&](const char *id)
		{
			for (const auto *one : detail->getShown())
				if (one->getParameterId() == id && detail->getLocalBounds().contains(one->getBounds()) && !one->getBounds().isEmpty())
					return true;
			return false;
		};
		check(holds("m1_gain") && holds("m1_distance") && !holds("m1_tarab_level"), "a string sends its gain from its distance");
		set(state, "m1_string_set", static_cast<float>(Sitar));
		set(state, "m1_tarab_enabled", 1.0f);
		frames(editor);
		check(holds("m1_tarab_level") && holds("m1_tarab_enabled"), "a sitar has its tarab there");
		picture("mixer");
		view.module.store(1);
		frames(editor);
		check(detail->getModule() == 1 && holds("m2_gain") && !holds("m1_gain"), "another strip, another instrument");
		showView(*processor, editor, MainView::Overview, 1);
		check(press(editor, "Strip in Focus") && view.shown() == MainView::Focus && view.module.load() == 1, "it opens in Focus");
	}
	{
		const auto click = [&](juce::Button *button)
		{
			if (!button || !clickWindow(*button, button->getLocalBounds().getCentre().toFloat(), 1))
				return false;
			frames(editor);
			return true;
		};
		const auto go = [&](const char *name) { return click(named<juce::Button>(editor, name)); };
		const auto choose = [&](const char *group, const char *name)
		{
			auto *tabs = named<Segments>(editor, group);
			return tabs && click(named<juce::Button>(*tabs, name));
		};
		const auto selected = [&](const char *group, const char *name)
		{
			auto *tabs = named<Segments>(editor, group);
			return tabs && tabs->button(tabs->getChosen()).getButtonText() == name;
		};
		const auto alpha = [&] { return selected("Pages", "Keys") && selected("Side", "Breath"); };
		const auto beta = [&] { return selected("Pages", "Strings") && selected("Side", "Listens"); };
		const auto compact = [&]() -> Segments *
		{
			auto *page = named<ModulePage>(editor, "m1_page");
			if (!page)
				return nullptr;
			page->setSize(556, 198);
			return named<Segments>(*page, "Parts");
		};
		set(state, "m2_keytrack", 1.0f);
		set(state, "m3_keytrack", 1.0f);
		set(state, "m3_exciter", static_cast<float>(ExciterPluck));
		frames(editor);
		check(go("Overview") && go("m3_settings") && selected("Pages", "Strings"), "the first settings click opens the instrument");
		check(go("Overview") && go("m3_source") && selected("Pages", "Pluck") && go("Overview") && go("Gamma") && selected("Pages", "Pluck"),
			  "the source shortcut chooses its tab and the module name returns to it");
		if (!go("Overview") || !go("m1_settings") || !selected("Pages", "Sound") || !choose("Pages", "Keys") || !choose("Side", "Breath"))
			return missing(__LINE__);
		auto *parts = compact();
		if (!parts || parts->size() < 2)
			return missing(__LINE__);
		const int last = parts->size() - 1;
		check(click(&parts->button(last)) && parts->getChosen() == last, "the last section of a short page");
		auto *modules = findVisible<ModuleTabs>(editor, [](const auto &) { return true; });
		if (!modules || !click(named<juce::Button>(*modules, "Beta")) || !choose("Pages", "Strings") || !choose("Side", "Listens"))
			return missing(__LINE__);
		check(beta() && go("Overview") && go("m1_settings") && alpha(), "the settings button restores both tabs of Alpha");
		check(compact() && compact()->getChosen() == last, "the short page opens at its previous section");
		check(go("Overview") && go("Strip in Focus") && alpha(), "the mixer returns to the same settings");
		check(go("Overview") && go("m2_settings") && beta() && go("Overview") && go("Focus") && beta(), "Beta keeps its own tabs from the card and the rail");
		const auto saved = ViewMemory::toXml(view);
		juce::XmlElement old("VIEW");
		old.setAttribute("module", 1);
		old.setAttribute("topic", static_cast<int>(FocusTopic::Keys));
		ViewMemory::fromXml(old, view);
		check(view.focusOf(1).topic.load() == static_cast<int>(FocusTopic::Keys) && view.focusOf(0).topic.load() == FocusPlace::UNOPENED, "an older session gives its tab only to the selected module");
		frames(editor);
		check(selected("Pages", "Keys") && selected("Side", "Gestures"), "restoring another session updates an open module");
		ViewMemory::fromXml(*saved, view);
		frames(editor);
		check(beta(), "both tabs return without leaving Focus");
		set(state, "m2_power", 0.0f);
		frames(editor);
		check(selected("Pages", "Sound"), "an unavailable page falls back to Sound");
		set(state, "m2_power", 1.0f);
		frames(editor);
		check(beta(), "the page comes back with the instrument");
		check(go("Overview") && go("m1_settings") && alpha() && compact() && compact()->getChosen() == last, "the session keeps the section and both tabs");
		check(go("Sequencer") && go("Room") && choose("Subjects", "Place") && go("Overview") && go("Room") && selected("Subjects", "Place"), "Room remembers its panel");
	}
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
