// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// A take is edited as the artist does it: it opens from the list, a hand chooses, cuts, brings back, fades, listens, comes closer. What is
// seen, what is heard and what is kept beside the take always agree, and nothing done here touches the project.
#include "core/recording/TakeStore.h"
#include "support/stage/Studio.hpp"
#include "widgets/modules/OverviewPage.h"
#include "widgets/recording/TakePage.h"

using namespace grmtest;
using namespace grmtest::studio;

namespace
{
	constexpr int SECOND = static_cast<int>(RATE);

	// Strokes that ring, each softer than the last eight, as something that was played.
	juce::File played(const juce::File &folder, const juce::String &name, double seconds, const TakeNotes &notes = {})
	{
		const auto place = folder.getChildFile("Untitled");
		place.createDirectory();
		const auto file = place.getChildFile(name + ".wav");
		std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream>(file);
		const auto writer = juce::WavAudioFormat().createWriterFor(out, juce::AudioFormatWriterOptions{}.withSampleRate(RATE).withNumChannels(2).withBitsPerSample(24));
		const int frames = juce::roundToInt(seconds * RATE);
		juce::AudioBuffer<float> all(2, frames);
		for (int i = 0; i < frames; ++i)
		{
			const double t = i / RATE, beat = std::fmod(t, 0.5), strong = 0.35 + 0.3 * std::sin(t * 0.7) + (static_cast<int>(t * 2.0) % 4 == 0 ? 0.25 : 0.0);
			const double one = strong * std::exp(-6.0 * beat) * std::sin(juce::MathConstants<double>::twoPi * 180.0 * t);
			all.setSample(0, i, static_cast<float>(0.8 * one));
			all.setSample(1, i, static_cast<float>(0.6 * one));
		}
		writer->writeFromAudioSampleBuffer(all, 0, frames);
		TakeStore::write(file, frames, notes);
		return file;
	}

	struct Edited : Studio
	{
		using Studio::Studio;
		TakeSession &take() { return app.processor->standalone()->editing; }
		TakePage *page() { return named<TakePage>(*window, "Take editor"); }
		TakeCanvas &canvas() { return *named<TakeCanvas>(*page(), "Take"); }
		TakeRow *rowOf(const juce::File &file)
		{
			for (int i = 0; i < rows(); ++i)
				if (auto *one = row(i); one != nullptr && one->file() == file)
					return one;
			return nullptr;
		}
		bool open(const juce::File &file)
		{
			choose("Master strip");
			waits([&] { return rowOf(file) != nullptr; });
			if (rowOf(file) == nullptr)
				return false;
			clickWindow(*rowOf(file), {120.0f, 12.0f}, 1);
			frames(*window);
			return page() != nullptr && waits([&] { return take().peaks() != nullptr && take().peaks()->isWhole(); });
		}
		bool key(const juce::KeyPress &press)
		{
			const bool did = page()->keyPressed(press);
			frames(*window);
			return did;
		}
		bool command(char letter) { return key(juce::KeyPress(letter, juce::ModifierKeys::commandModifier, 0)); }
		bool tool(const juce::String &name)
		{
			auto *found = findVisible<juce::Button>(*page(), [&](const auto &one) { return one.getName() == name || one.getTitle() == name; });
			if (found == nullptr || !found->isEnabled())
				return false;
			clickWindow(*found, found->getLocalBounds().getCentre().toFloat(), 1);
			frames(*window);
			return true;
		}
		bool offers(const juce::String &name)
		{
			auto *found = findVisible<juce::Button>(*page(), [&](const auto &one) { return one.getName() == name || one.getTitle() == name; });
			return found != nullptr && found->isEnabled();
		}
		float x(double seconds)
		{
			const auto &sight = take().sight();
			return static_cast<float>((seconds * RATE - static_cast<double>(sight.from)) / static_cast<double>(sight.span()) * canvas().getWidth());
		}
		void drag(juce::Point<float> from, juce::Point<float> to)
		{
			dragWindow(canvas(), from, window->getLocalPoint(&canvas(), to) - window->getLocalPoint(&canvas(), from));
			frames(*window);
		}
		void drag(double from, double to) { drag({x(from), 120.0f}, {x(to), 120.0f}); }
		void click(double at, int clicks = 1)
		{
			clickWindow(canvas(), {x(at), 120.0f}, clicks);
			frames(*window);
		}
		bool chosen(double from, double to)
		{
			const auto &now = take().sight().chosen;
			const double slack = 2.0 * static_cast<double>(take().sight().span()) / canvas().getWidth();
			return now && std::abs(static_cast<double>(now->first) - from * RATE) <= slack && std::abs(static_cast<double>(now->second) - to * RATE) <= slack;
		}
		double heard() { return take().seconds(take().heard()); }
	};

	void opens(const juce::File &root)
	{
		Edited s(root);
		const auto one = played(s.folder, "Morning raga", 24.0), other = played(s.folder, "Evening raga", 6.0);
		check(s.open(one) && s.take().file() == one && named<OverviewPage>(*s.window, "Overview") == nullptr, "a click on a take: the editor has the place of the view");
		check(s.panel() != nullptr && s.strip("Master strip") != nullptr, "the mixer stays under it");
		auto *title = findVisible<juce::Label>(*s.page(), [](const auto &label) { return label.getName() == "Name of the take"; });
		check(title != nullptr && title->getText() == "Morning raga" && std::abs(s.heard() - 24.0) < 0.01, "its name, and how long it is heard");
		shot(*s.window, "take-open");
		for (auto *part : s.page()->getChildren())
			if (part->isVisible() && !s.page()->getLocalBounds().contains(part->getBounds()))
				check(false, "everything is inside the page");
		s.open(other);
		check(s.take().file() == other && title->getText() == "Evening raga", "another one: it takes its place");
		check(s.key(juce::KeyPress(juce::KeyPress::escapeKey)) && !s.take().isOpen(), "Escape closes the editor");
		frames(*s.window);
		check(s.page() == nullptr, "and the view comes back");
		check(clickWindow(*named<IconButton>(*s.rowOf(other), "Edit this take"), {14.0f, 14.0f}, 1), "the pencil of a take");
		frames(*s.window);
		check(s.page() != nullptr && s.take().file() == other, "opens that one");
		auto *rail = findVisible<NavRail>(*s.window, [](const auto &) { return true; });
		auto *view = findVisible<juce::Button>(*rail, [](const auto &one) { return one.getName() == "Overview"; });
		check(!view->getToggleState(), "no view is lit meanwhile");
		press(*rail, "Overview");
		frames(*s.window);
		check(s.page() == nullptr && !s.take().isOpen() && view->getToggleState(), "a view that is chosen comes, even the one that was there");

		// Every panel open: the least room there is.
		auto &places = s.app.processor->viewState();
		places.sequencer.store(true);
		places.keyboard.store(true);
		s.window->resized();
		check(s.open(one), "every panel is open");
		s.window->setSize(1500, 939);
		frames(*s.window);
		check(s.canvas().getHeight() >= 110 && s.page()->getHeight() >= 240, "the take can still be read");
		for (auto *a : s.page()->getChildren())
			for (auto *b : s.page()->getChildren())
				if (a != b && a->isVisible() && b->isVisible() && a->getBounds().intersects(b->getBounds()))
					check(false, "nothing overlaps in the least room there is");
		shot(*s.window, "take-low");
	}

	void edits(const juce::File &root)
	{
		Edited s(root);
		const auto one = played(s.folder, "Raga", 24.0);
		s.open(one);
		check(!s.offers("Cut out") && !s.offers("Undo this edit") && !s.offers("Paste into the take") && !s.offers("Back to the original"), "nothing chosen, nothing done: those buttons are grey");
		s.drag(4.0, 8.0);
		check(s.chosen(4.0, 8.0) && s.take().playhead() == s.take().sight().chosen->first, "a drag chooses a stretch, and the playhead waits at its start");
		s.drag(8.0, 10.0);
		check(s.chosen(4.0, 10.0), "its edge is pulled");
		check(s.key(juce::KeyPress(juce::KeyPress::deleteKey)) && std::abs(s.heard() - 18.0) < 0.1, "Delete takes it out");
		shot(*s.window, "take-cut");
		const auto kept = TakeStore::read(one, s.take().edit().frames());
		check(kept.shape == s.take().edit().state(), "it is kept beside the take at once");
		const auto length = TakeLibrary::reader(one)->lengthInSamples;
		check(length == 24 * SECOND, "the take itself did not change");
		check(s.waits([&] { return s.rowOf(one) != nullptr && s.rowOf(one)->isEdited(); }), "the list says that it is edited");
		s.command('Z');
		check(std::abs(s.heard() - 24.0) < 0.01 && !s.offers("Undo this edit") && s.offers("Redo this edit"), "Ctrl+Z brings it back");
		s.command('Y');
		s.click(7.0, 2);
		check(std::abs(s.heard() - 24.0) < 0.01, "so does a double click on what is cut out");
		s.click(7.0, 2);
		check(s.chosen(0.0, 24.0), "a double click elsewhere chooses the clip that is there");
		s.click(20.0);
		check(!s.take().sight().chosen && std::abs(s.take().seconds(s.take().playhead()) - 20.0) < 0.05, "a click puts the playhead there, and chooses nothing");

		s.drag(2.0, 4.0);
		check(s.tool("Silence") && std::abs(s.heard() - 24.0) < 0.01 && s.take().edit().program(false).parts[1].silent, "Silence: its length stays");
		s.command('C');
		s.drag(10.0, 12.0);
		s.command('C');
		s.click(16.0);
		s.command('V');
		check(std::abs(s.heard() - 26.0) < 0.1 && s.chosen(16.0, 18.0), "copied and pasted where the playhead stands: it is chosen");
		check(s.take().sight().from == 0 && s.take().sight().to == s.take().edit().length(), "all of it was in sight, and still is");
		shot(*s.window, "take-pasted");
		s.command('X');
		check(std::abs(s.heard() - 24.0) < 0.1 && s.offers("Paste into the take"), "Ctrl+X takes it out and keeps it");
		s.command('A');
		s.key(juce::KeyPress(juce::KeyPress::deleteKey));
		check(s.heard() == 0.0 && !s.offers("Play the take (Space)"), "all cut out: there is nothing to play");
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));
		check(!s.take().isPlaying(), "and nothing plays");
		shot(*s.window, "take-empty");
		s.command('Z');
		s.drag(6.0, 9.0);
		check(s.tool("Keep only") && std::abs(s.heard() - 3.0) < 0.1, "Keep only");
		const auto state = s.take().edit().state();

		// The project is another world.
		auto &tempo = *s.app.processor->getAPVTS().getParameter("m1_out_mix");
		const float before = tempo.getValue();
		tempo.beginChangeGesture();
		tempo.setValueNotifyingHost(before > 0.5f ? 0.1f : 0.9f);
		tempo.endChangeGesture();
		s.run(0.05, true);
		while (s.take().can(TakeAct::Undo))
			s.command('Z');
		s.command('Z');
		check(s.take().edit().isWhole() && std::abs(tempo.getValue() - before) > 0.1f, "undone to the first step, and once more: the project does not move");
		while (s.take().can(TakeAct::Redo))
			s.command('Y');
		check(s.take().edit().state() == state, "and all of it comes back");

		s.key(juce::KeyPress(juce::KeyPress::escapeKey));
		check(s.page() != nullptr && !s.take().sight().chosen, "Escape lets go of the selection first");
		s.key(juce::KeyPress(juce::KeyPress::escapeKey));
		check(s.page() == nullptr, "then closes");
		s.open(one);
		check(s.take().edit().state() == state && !s.take().can(TakeAct::Undo), "opened again, it is as it was left");
		check(s.tool("Back to the original") && s.take().edit().isWhole() && s.take().can(TakeAct::Undo), "Back to the original: whole again, and it can be undone");
		check(s.waits([&] { return s.rowOf(one) != nullptr && !s.rowOf(one)->isEdited(); }) && !TakeStore::beside(one).exists(), "nothing is left beside it");
	}

	void listens(const juce::File &root)
	{
		Edited s(root);
		const auto one = played(s.folder, "Raga", 24.0);
		s.open(one);
		const auto stands = [&] { return s.take().seconds(s.take().playhead()); };
		s.click(3.0);
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));
		check(s.waits([&] { return s.take().isPlaying() && stands() > 3.4; }) && stands() < 8.0, "Space plays from the playhead");
		check(!s.app.processor->getSequencerData().isPlaying.load(), "and not the sequencer");
		s.click(15.0);
		check(s.waits([&] { return stands() > 15.05; }) && stands() < 18.0 && s.take().isPlaying(), "a click while it plays: it goes on from there");
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));
		const double rest = stands();
		check(!s.take().isPlaying() && rest > 15.0 && rest < 19.0, "Space again: it stops there");

		s.drag(5.0, 5.6);
		s.key(juce::KeyPress('l', 0, 'l'));
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));
		int inside = 0, looks = 0;
		double least = 9.0, most = 0.0;
		for (int i = 0; i < 120; ++i, ++looks)
		{
			s.run(0.02, true);
			inside += stands() >= 4.95 && stands() <= 5.65;
			least = juce::jmin(least, stands());
			most = juce::jmax(most, stands());
		}
		check(inside == looks && least < 5.15 && most > 5.45, "L: the selection goes round and round");
		shot(*s.window, "take-loop");
		s.key(juce::KeyPress('l', 0, 'l'));
		check(s.waits([&] { return stands() > 6.0; }), "without the loop, it goes on");
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));

		// What is cut out under the playhead.
		s.drag(8.0, 20.0);
		s.key(juce::KeyPress(juce::KeyPress::deleteKey));
		s.click(7.7);
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));
		bool never = false;
		check(s.waits([&] { never |= stands() > 8.1 && stands() < 19.9; return stands() > 20.1; }) && !never, "what is cut out is not heard: the playhead passes over it");
		check(s.waits([&] { return !s.take().isPlaying(); }) && std::abs(stands() - 7.7) < 0.1, "at its end it stops, and the playhead waits where it was started");
		check(s.tool("Original") && std::abs(s.heard() - 24.0) < 0.01, "Original: the take as it was played");
		shot(*s.window, "take-original");
		s.click(9.0);
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));
		check(s.waits([&] { return stands() > 9.2; }) && stands() < 12.0, "what was cut out is heard");
		s.command('Z');
		check(!s.take().is(TakeAct::Original), "an edit is heard: Original goes out");
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));

		// Follow.
		s.take().look(0, 4 * SECOND);
		s.click(3.8);
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));
		check(s.waits([&] { return s.take().sight().from > 3 * SECOND; }), "the take follows the playhead");
		check(s.tool("Follow"), "Follow can be turned off");
		s.take().look(0, 4 * SECOND);
		s.run(0.5, true);
		check(s.take().sight().from == 0 && s.take().isPlaying(), "it stays where it is left");
		check(!s.settings.getBoolValue("takeFollow", true), "and it is kept");
		check(s.tool("Alone") && s.take().is(TakeAct::Alone), "Alone");
		s.key(juce::KeyPress(juce::KeyPress::escapeKey));
		frames(*s.window);
		check(s.page() == nullptr && s.waits([&] { return s.player().playing() == juce::File(); }), "closed, it is no longer heard");

		// The list plays what was made of it.
		s.open(one);
		s.drag(2.0, 22.0);
		s.key(juce::KeyPress(juce::KeyPress::deleteKey));
		s.key(juce::KeyPress(juce::KeyPress::escapeKey));
		s.key(juce::KeyPress(juce::KeyPress::escapeKey));
		s.waits([&] { return s.rowOf(one) != nullptr; });
		clickWindow(*s.rowOf(one), {18.0f, 16.0f}, 1);
		check(s.waits([&] { return s.player().playing() == one; }) && s.page() == nullptr, "in the list, its key plays it and opens nothing");
		check(s.waits([&] { return s.player().playing() == juce::File(); }), "as it was edited: four seconds, not twenty-four");
	}

	void looks(const juce::File &root)
	{
		Edited s(root);
		const TakeNotes metre{{120.0, 4.0, SECOND, true}, {}}; // a bar lasts two seconds, the first after one
		const auto one = played(s.folder, "With bars", 24.0, metre), other = played(s.folder, "Without", 6.0);
		s.open(one);
		const auto under = [&](float x) { return static_cast<double>(s.take().sight().from) + x / s.canvas().getWidth() * static_cast<double>(s.take().sight().span()); };
		const auto wheel = [&](float at, float by, int mods)
		{
			auto &c = s.canvas();
			c.mouseWheelMove(mouse(c, {at, 100.0f}, {at, 100.0f}, juce::ModifierKeys(mods), 0, false), {0.0f, by, false, false, false});
			frames(*s.window);
		};
		const double place = under(300.0f);
		wheel(300.0f, 0.5f, juce::ModifierKeys::commandModifier);
		check(std::abs(s.take().sight().span() - 12 * SECOND) < 100 && std::abs(under(300.0f) - place) < 100.0, "Ctrl and the wheel: closer, around the pointer");
		const auto from = s.take().sight().from;
		wheel(300.0f, -0.25f, 0);
		check(s.take().sight().from > from && s.take().sight().span() > 11 * SECOND, "the wheel alone goes along");
		for (int i = 0; i < 40; ++i)
			wheel(300.0f, 0.5f, juce::ModifierKeys::commandModifier);
		check(s.take().sight().span() == SECOND / 2 && !s.offers("Come closer to the take"), "as close as half a second");
		shot(*s.window, "take-close");
		for (int i = 0; i < 40; ++i)
			wheel(300.0f, -0.5f, juce::ModifierKeys::commandModifier);
		check(s.take().sight().from == 0 && s.take().sight().span() == 24 * SECOND && !s.offers("See more of the take"), "as far as the whole take");
		check(s.tool("Come closer to the take") && s.take().sight().span() < 24 * SECOND && s.tool("See more of the take") && s.take().sight().span() == 24 * SECOND, "the buttons do the same");
		s.drag(4.0, 7.0);
		check(s.command('0') && s.take().sight().span() < 4 * SECOND && s.take().sight().from < 4 * SECOND && s.take().sight().to > 7 * SECOND, "Ctrl+0 brings the selection near");
		s.key(juce::KeyPress(juce::KeyPress::escapeKey));
		s.tool("Fit the take");
		check(s.take().sight().span() == 24 * SECOND, "without a selection, the whole take");

		check(s.tool("Bars") && s.take().is(TakeAct::Bars), "Bars");
		s.drag(2.93, 9.05);
		check(s.take().sight().chosen && s.take().sight().chosen->first == 3 * SECOND && s.take().sight().chosen->second == 9 * SECOND, "the selection holds to the bars it is near");
		shot(*s.window, "take-bars");
		s.drag(4.0, 10.0);
		check(s.chosen(4.0, 10.0), "and stays free between them");

		// Fades: on the picture and on the knobs, the same thing.
		const float top = TakeCanvas::RULER + 7.0f;
		s.drag({7.0f, top}, {s.x(3.0), top});
		check(std::abs(s.take().seconds(s.take().edit().fades().in) - 3.0) < 0.05, "the handle at the top left is pulled: it fades in");
		s.drag({static_cast<float>(s.canvas().getWidth()) - 7.0f, top}, {s.x(19.0), top});
		check(std::abs(s.take().seconds(s.take().edit().fades().out) - 5.0) < 0.05, "at the top right, it fades out");
		auto *knob = findVisible<juce::Slider>(*s.page(), [](const auto &one) { return one.getName() == "Fade in"; });
		check(knob != nullptr && std::abs(knob->getValue() - 3.0) < 0.11, "its knob says the same");
		shot(*s.window, "take-fades");
		pullMouse(*knob, {0.0f, -40.0f});
		frames(*s.window);
		const double turned = s.take().seconds(s.take().edit().fades().in);
		check(turned > 3.2, "the knob is turned: the handle follows");
		s.command('Z');
		check(std::abs(s.take().seconds(s.take().edit().fades().in) - 3.0) < 0.05, "the whole gesture is one step back");
		s.drag({s.x(3.0), top}, {-60.0f, top});
		check(s.take().edit().fades().in == 0, "pulled back to the edge, there is no fade left");

		s.open(other);
		check(!s.take().can(TakeAct::Bars) && !s.take().is(TakeAct::Bars) && s.take().whyNoBars().contains("Nothing was playing"), "a take without bars says so, and is measured in seconds");
		s.click(1.0);
		s.key(juce::KeyPress(juce::KeyPress::rightKey));
		check(s.take().seconds(s.take().playhead()) > 1.03, "the arrows move the playhead");
		s.key(juce::KeyPress(juce::KeyPress::rightKey, juce::ModifierKeys::shiftModifier, 0));
		check(s.take().sight().chosen.has_value(), "with Shift, they choose");
	}

	void files(const juce::File &root)
	{
		Edited s(root);
		const auto one = played(s.folder, "Raga", 24.0), other = played(s.folder, "Another", 6.0);
		s.open(one);
		s.drag(2.0, 4.0);
		s.key(juce::KeyPress(juce::KeyPress::deleteKey));
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));
		s.waits([&] { return s.player().position() > 0.1; });
		check(s.key(juce::KeyPress(juce::KeyPress::F2Key)), "F2 opens its name");
		auto *text = findVisible<juce::TextEditor>(*s.page(), [](const auto &) { return true; });
		check(text != nullptr && text->getText() == "Raga", "ready to be written over");
		if (text != nullptr)
		{
			text->setText("The one: at dawn", false);
			text->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
		}
		frames(*s.window);
		const auto renamed = one.getSiblingFile("The one at dawn.wav");
		check(renamed.existsAsFile() && !one.exists() && s.take().file() == renamed && std::abs(s.heard() - 22.0) < 0.1, "renamed while it plays: the file, the editor, and what was made of it");
		check(TakeStore::beside(renamed).existsAsFile() && !TakeStore::beside(one).exists() && s.take().can(TakeAct::Undo), "nothing is lost on the way");
		check(s.waits([&] { return s.rowOf(renamed) != nullptr; }), "the list follows");
		s.key(juce::KeyPress(juce::KeyPress::F2Key));
		text = findVisible<juce::TextEditor>(*s.page(), [](const auto &) { return true; });
		if (text != nullptr)
		{
			text->setText("Another", false);
			text->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
		}
		frames(*s.window);
		check(renamed.existsAsFile() && s.take().problem().contains("already called") && other.existsAsFile(), "a name that is taken is refused, and said");

		// The window is built again when its skin changes.
		s.take().look(3 * SECOND, 5 * SECOND);
		auto &look = s.app.processor->viewState().look;
		auto worn = look.read();
		worn.skin = worn.skin == 0 ? 1 : 0;
		look.write(worn);
		frames(*s.window);
		check(s.page() != nullptr && s.take().sight().from == 3 * SECOND && s.take().can(TakeAct::Undo), "another skin: the take stays open, where it was");
		shot(*s.window, "take-skin");

		// By another hand.
		s.take().act(TakeAct::Fit);
		const auto away = renamed.getSiblingFile("away.bin");
		check(renamed.moveFileTo(away), "its file is free while it is only looked at");
		check(s.waits([&] { return !s.take().isThere(); }) && !s.offers("Play the take (Space)") && !s.offers("Undo this edit"), "it goes away: the editor says so, and nothing can be done");
		shot(*s.window, "take-gone");
		away.moveFileTo(renamed);
		check(s.waits([&] { return s.take().isThere(); }) && s.offers("Undo this edit"), "it comes back");

		check(s.tool("Delete this take") && question(*s.window) != nullptr && answer(*s.window, "Cancel") && renamed.existsAsFile() && s.page() != nullptr, "deleting asks first, and Cancel keeps it");
		TakeStore::write(renamed, 24 * SECOND, {}); // the test leaves nothing in the trash of the computer
		renamed.deleteFile();
		s.tool("Close the editor (Escape)");
		frames(*s.window);
		check(s.page() == nullptr, "the cross closes it");

		// A take that is recorded has the bars it was played on.
		s.app.processor->getSequencerData().isPlaying.store(true);
		s.run(0.2);
		s.turn();
		s.run(1.5);
		const auto take = s.recorder().file();
		s.turn();
		s.app.processor->getSequencerData().isPlaying.store(false);
		s.run(0.1, true);
		check(s.open(take) && s.take().can(TakeAct::Bars) && std::abs(s.take().tempo().bpm - s.app.processor->getSequencerData().displayedTempo()) < 0.01, "recorded while the sequencer plays: its bars come with it");
		s.turn();
		s.run(0.3);
		check(s.page() != nullptr && s.recorder().isRecording(), "another take is recorded while this one is open");
		s.turn();
		const auto blank = s.folder.getChildFile("Untitled").getChildFile("Not a sound.wav");
		blank.replaceWithText("nothing");
		check(!s.take().open(blank) && s.take().file() == take, "a file that is no sound does not open, and what was open stays");
	}
}

int main(int argc, char *argv[]) { return studio::play(argc, argv, {opens, edits, listens, looks, files}); }
