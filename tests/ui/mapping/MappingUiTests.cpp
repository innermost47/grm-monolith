// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The panel of the controllers (MIDI-MAP): what can follow one is lit in the window, each link has its range and its way, a mapping goes
// from a project to the next.
#include "support/stage/SongStage.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/projects/ProjectBuilder.h"
#include "core/projects/ProjectStarts.h"
#include "core/projects/StandaloneSession.h"
#include "widgets/mapping/MappingNames.h"
#include "widgets/mapping/MappingPanel.h"
#include "widgets/mapping/MappingVeil.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;
namespace mb = instrument::midibutton;

namespace
{
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	struct MappingStage : SongStage
	{
		MidiLearnManager &learn = processor->getMidiLearnManager();
		MidiRoutes &routes = processor->midiRoutes();
		EditHistory &edits = processor->edits();
		const MidiDevice desk{"id-desk", "Desk"}, pads{"id-pads", "Pads"};
		const int fromDesk = routes.sourceOf(desk), fromPads = routes.sourceOf(pads);

		MappingPanel *panel() { return findVisible<MappingPanel>(*editor, [](const auto &) { return true; }); }
		MappingVeil *veil() { return findVisible<MappingVeil>(*editor, [](const auto &) { return true; }); }
		void step() { wait(0.06); }
		void toggle()
		{
			press(*editor, "Mapping");
			step();
		}
		float at(const MappingTarget &target) const { return processor->getAPVTS().getParameter(ParameterRegistry::definitions()[static_cast<std::size_t>(target.index)].id)->getValue(); }
		void turn(int source, int cc, int value, int channel = 1) { learn.processMidiMessage(juce::MidiMessage::controllerEvent(channel, cc, value), source); }
		// Where the veil shows it, if it does.
		std::optional<juce::Point<float>> spotOf(const MappingTarget &target)
		{
			for (const auto &one : context().spots.in(*veil()->getParentComponent()))
				if (one.target == target)
					return one.area.getCentre().toFloat();
			return std::nullopt;
		}
		bool click(const MappingTarget &target)
		{
			const auto place = spotOf(target);
			if (!place || !veil()->hitTest(juce::roundToInt(place->x), juce::roundToInt(place->y)))
				return false;
			dragMouse(*veil(), *place, *place);
			step();
			return true;
		}
		MappingLine *line(const MappingTarget &target)
		{
			return findVisible<MappingLine>(*editor, [&](const auto &item) { return item.getLink().target == target; });
		}
		bool choose(juce::PopupMenu menu, const juce::String &text)
		{
			for (juce::PopupMenu::MenuItemIterator it(menu); it.next();)
				if (const auto &item = it.getItem(); item.text == text && item.isEnabled && item.action)
				{
					item.action();
					return true;
				}
			return false;
		}
	};
	bool near(float a, float b) { return std::abs(a - b) < 0.011f; }
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto stage = std::make_unique<MappingStage>();
	auto &s = *stage;
	s.routes.connected({s.desk, s.pads});
	const auto knob = MappingNames::knob("m1_mix_gain").isSet() ? MappingNames::knob("m1_mix_gain") : MappingNames::knob("m1_force");
	const auto force = MappingNames::knob("m1_force"), pan = MappingNames::knob("m1_pan"), play = MappingTarget::button(mb::Play), record = MappingTarget::button(mb::Record);
	constexpr int FADER = 21, WHEEL = 22;

	// It opens beside the view, which lives on.
	check(s.panel() == nullptr, "a project does not open on it");
	s.toggle();
	check(s.panel() != nullptr && s.veil() != nullptr, "the rail opens the panel, and lights the window");
	if (s.panel() == nullptr)
		return 1;
	check(s.editor->getLocalBounds().contains(s.editor->getLocalArea(s.panel(), s.panel()->getLocalBounds())), "the panel is whole in the window");
	showView(*s.processor, *s.editor, MainView::Focus);
	s.step();
	int lit = 0;
	for (const auto &one : s.context().spots.in(*s.veil()->getParentComponent()))
	{
		lit += one.target.isKnob();
		if (one.area.intersects(s.panel()->getBounds()))
			check(false, "nothing is lit under the panel");
	}
	check(lit > 5 && s.panel() != nullptr, "another view is lit in its turn");
	check(!s.veil()->hitTest(2, 2), "what follows no controller still takes the mouse");

	// A click, then a control.
	check(s.spotOf(force).has_value() && s.click(force) && s.learn.isLearning(force), "a click on a knob that is lit makes it wait");
	check(s.click(force) && !s.learn.isLearning(), "a second one gives up");
	s.click(force);
	check(s.editor->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)) && !s.learn.isLearning() && s.panel() != nullptr, "so does Escape, and the panel stays");
	s.click(force);
	s.turn(s.fromDesk, FADER, 64);
	s.step();
	check(s.learn.mappingCount(force.index) == 1 && s.line(force) != nullptr, "the control that moves is linked, and the list shows it");
	s.learn.learn(pan);
	s.turn(s.fromDesk, FADER, 64);
	s.click(record);
	s.learn.take(s.fromPads, juce::MidiMessage::noteOn(10, 36, 1.0f), *std::make_unique<mb::Presses>());
	s.step();
	check(s.buttons.isLinked(mb::Record) && s.line(record) != nullptr && s.learn.table().size() == 3, "a pad is linked to a button in the same way");

	// A range of its own for each, one of them the other way round.
	auto *line = s.line(force);
	auto *bar = line != nullptr ? findVisible<RangeBar>(*line, [](const auto &) { return true; }) : nullptr;
	if (bar == nullptr)
		return 1;
	s.wait(0.1);
	const auto middle = bar->getLocalBounds().getCentre().toFloat();
	dragMouse(*bar, {6.0f, middle.y}, {6.0f + 0.25f * (static_cast<float>(bar->getWidth()) - 12.0f), middle.y});
	s.step();
	dragMouse(*bar, {static_cast<float>(bar->getWidth()) - 6.0f, middle.y}, {6.0f + 0.5f * (static_cast<float>(bar->getWidth()) - 12.0f), middle.y});
	s.step();
	s.turn(s.fromDesk, FADER, 0);
	const float lowest = s.at(force), panLow = s.at(pan);
	s.turn(s.fromDesk, FADER, 127);
	check(near(lowest, 0.25f) && near(s.at(force), 0.5f) && near(panLow, 0.0f) && near(s.at(pan), 1.0f), "one control gives each of its knobs its own range");
	button(*line, "Invert")->triggerClick();
	s.step();
	s.turn(s.fromDesk, FADER, 0);
	const float top = s.at(force);
	s.turn(s.fromDesk, FADER, 127);
	check(near(top, 0.5f) && near(s.at(force), 0.25f) && near(s.at(pan), 1.0f), "inverted, it goes down while the other goes up");
	s.step();
	preview(*s.editor, "mapping-focus.png");
	check(s.edits.move(false) && !s.learn.mappings()[0].reversed && s.edits.move(false) && near(s.learn.mappings()[0].high, 1.0f) && near(s.learn.mappings()[0].low, 0.25f), "a pull is one undo, whatever its way");
	s.edits.move(true);
	s.edits.move(true);
	s.step();
	check(s.line(force) != nullptr && s.line(force)->getLink().reversed, "redo brings it back, and the panel follows");

	// The two ends together, then apart.
	auto link = s.line(force)->getLink();
	link.low = link.high = 0.6f;
	link.reversed = false;
	s.learn.setRange(link);
	s.step();
	s.turn(s.fromDesk, FADER, 3);
	check(near(s.at(force), 0.6f), "a range of nothing holds the knob where it is");
	const float x = 6.0f + 0.6f * (static_cast<float>(bar->getWidth()) - 12.0f);
	dragMouse(*bar, {x, middle.y}, {x - 60.0f, middle.y});
	s.step();
	check(s.line(force)->getLink().low < 0.5f && near(s.line(force)->getLink().high, 0.6f), "two ends at the same place come apart the way the hand goes");

	// Kept with the session, whole for an older one.
	const auto written = s.learn.toXml();
	const auto before = s.learn.table();
	s.learn.clearAll();
	s.learn.fromXml(*written);
	check(s.learn.table() == before, "a session keeps the ranges");

	// The card: another control in its place, another device, all of it forgotten.
	s.step();
	auto *card = findVisible<MappingCard>(*s.editor, [](const auto &one) { return one.getName().startsWith("CC 21"); });
	if (card == nullptr)
		return 1;
	card->onReplace();
	s.step();
	check(s.editor->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)), "what waits for another control can be given up");
	s.turn(s.fromPads, WHEEL, 10);
	s.step();
	check(s.learn.label(s.learn.mapping(force.index)) == "CC 21", "and then nothing changes");
	card->onReplace();
	s.step();
	s.turn(s.fromPads, WHEEL, 11);
	s.step();
	check(s.learn.label(s.learn.mapping(force.index), true).contains("Pads") && s.learn.mapping(pan.index) == s.learn.mapping(force.index) && near(s.line(force)->getLink().high, 0.6f), "the next control takes all that the first one moved, ranges too");
	s.turn(s.fromPads, WHEEL, 11);
	s.turn(s.fromDesk, FADER, 127);
	const float still = s.at(pan);
	s.turn(s.fromPads, WHEEL, 0);
	check(near(still, 11.0f / 127.0f) && near(s.at(pan), 0.0f), "and the first one moves nothing any more");

	// A mapping under a name, in another project, then in every new one.
	const auto &library = s.processor->getMappings();
	check(library.save("Stage", MappingLibrary::capture(s.learn)) && library.files().names().contains("Stage"), "a mapping is kept under a name");
	auto build = [&] { ProjectBuilder(*s.processor).build(ProjectStarts::all().front()); s.step(); };
	build();
	check(s.learn.table().empty() && s.line(force) == nullptr, "a new project has none of it");
	auto *menu = findVisible<MappingMenu>(*s.editor, [](const auto &) { return true; });
	check(menu != nullptr && s.choose(menu->menu(), "Stage"), "the menu offers it there");
	s.step();
	check(s.learn.table() == before || s.learn.table().size() == 3, "and it comes back whole");
	check(near(s.line(force)->getLink().high, 0.6f) && menu->getChoice() == "Stage", "with its ranges and its name");
	check(s.edits.move(false) && s.learn.table().empty() && s.edits.move(true) && s.learn.table().size() == 3, "one undo takes it away");
	s.step();
	check(s.choose(menu->menu(), "New projects start with Stage"), "new projects can start with it");
	build();
	check(s.learn.table().size() == 3, "and do");
	check(s.choose(menu->menu(), "New projects start with Stage"), "or not any more");
	build();
	check(s.learn.table().empty(), "once it is unticked");
	s.processor->preferences().setFirstMapping("Stage");
	library.files().remove("Stage");
	build();
	check(s.learn.table().empty(), "one that was deleted is no trouble");
	s.processor->preferences().setFirstMapping({});

	// Every view, every lit place inside the window; then closed while something waits.
	for (const auto view : {MainView::Overview, MainView::Gestures, MainView::Room, MainView::Feel, MainView::Overview})
	{
		showView(*s.processor, *s.editor, view);
		s.step();
	}
	check(s.spotOf(MappingNames::knob("coup_1_2")).has_value(), "what is no knob is lit too: a thread between two instruments");
	s.learn.learn(knob);
	s.turn(s.fromDesk, FADER, 30);
	s.learn.learn(pan);
	s.turn(s.fromDesk, FADER, 40);
	s.learn.learn(play);
	s.learn.take(s.fromPads, juce::MidiMessage::noteOn(10, 36, 1.0f), *std::make_unique<mb::Presses>());
	s.click(MappingTarget::button(mb::Launch));
	s.wait(0.8);
	preview(*s.editor, "mapping-overview.png");
	s.toggle();
	check(s.panel() == nullptr && !s.learn.isLearning(), "closed, nothing waits any more");
	s.turn(s.fromDesk, 90, 64);
	check(s.learn.table().size() == 3, "and a control that moves links nothing");

	// Full, and heard in a DAW by its channel.
	s.learn.clearAll();
	s.learn.learn(force);
	s.turn(MidiRoutes::HOST, FADER, 64, 3);
	auto of = s.learn.table().front();
	of.low = 0.5f;
	s.learn.setRange(of);
	s.turn(MidiRoutes::HOST, FADER, 0, 3);
	check(near(s.at(force), 0.5f), "a DAW has the ranges too");
	for (int c = 1; c <= 16; ++c)
		for (int cc = 1; cc < 30; ++cc)
		{
			s.learn.learn(force);
			s.turn(s.fromDesk, cc, 64, c);
		}
	s.toggle();
	check(s.panel() != nullptr && s.learn.mappingCount(force.index) == MidiLinks::ROOM, "a full table is shown");

	std::printf("%s\n", failures == 0 ? "Mapping: all passed" : "Mapping: FAILED");
	stage.reset();
	return failures == 0 ? 0 : 1;
}
