// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "JuceHeader.h"
#include "widgets/shell/Modal.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "widgets/shell/IconButton.h"
#include "widgets/knobs/ParamKnob.h"
#include "widgets/knobs/ParamMenu.h"
#include "widgets/knobs/ParamSwitch.h"
#include "widgets/rolls/RollPicker.h"
#include "widgets/knobs/Segments.h"
#include <cstdio>
#include <memory>

// Defined by juce_events on Windows and Linux (the desktop targets of the editor tests).
namespace juce::detail
{
	bool dispatchNextMessageOnSystemQueue(bool returnIfNoPendingMessages);
}

namespace grmtest::editor
{
	// Line by line: a test that crashes has said how far it went.
	inline const int unbuffered = std::setvbuf(stdout, nullptr, _IONBF, 0);

	// Distinguish a full repaint from a moving playhead or a child button.
	struct Redrawn final : juce::CachedComponentImage
	{
		explicit Redrawn(juce::Component &component) : owner(component) {}
		void paint(juce::Graphics &g) override { owner.paintEntireComponent(g, true); }
		bool invalidateAll() override { ++full; return ++times > 0; }
		bool invalidate(const juce::Rectangle<int> &area) override
		{
			if (area.contains(owner.getLocalBounds()))
				++full;
			return ++times > 0;
		}
		void releaseResources() override {}
		juce::Component &owner;
		int times = 0, full = 0;
	};

	template <typename T, typename Match>
	T *findVisible(juce::Component &parent, Match match)
	{
		for (auto *child : parent.getChildren())
		{
			if (!child->isVisible())
				continue;
			if (auto *item = dynamic_cast<T *>(child); item && match(*item))
				return item;
			if (auto *item = findVisible<T>(*child, match))
				return item;
		}
		return nullptr;
	}

	template <typename T>
	T *named(juce::Component &parent, const juce::String &name)
	{
		return findVisible<T>(parent, [&](const T &item) { return item.getName() == name; });
	}

	// What a test needed and did not find, or expected and did not see, by its line.
	inline int missing(int line)
	{
		std::printf("Missing at line %d\n", line);
		return 1;
	}

	inline bool held(bool condition, int line)
	{
		if (!condition)
			std::printf("Not so at line %d\n", line);
		return condition;
	}

	inline juce::TextButton *button(juce::Component &parent, const juce::String &caption)
	{
		return findVisible<juce::TextButton>(parent, [&](const auto &item) { return item.getButtonText() == caption; });
	}

	inline bool loadInstrument(GrmMonolithAudioProcessor &processor, const juce::String &name)
	{
		auto &presets = processor.getPresetManager();
		for (int i = 0; i < presets.programCount(); ++i)
			if (instrument::PresetManager::titleOf(presets.programName(i)) == name)
			{
				processor.edits().choosePreset(i);
				return true;
			}
		return false;
	}

	inline void set(juce::AudioProcessorValueTreeState &state, const juce::String &id, float value)
	{
		auto &p = *state.getParameter(id);
		p.setValueNotifyingHost(p.convertTo0to1(value));
	}

	inline juce::MouseEvent mouse(juce::Component &c, juce::Point<float> at, juce::Point<float> down, juce::ModifierKeys mods, int clicks, bool dragged)
	{
		const auto now = juce::Time::getCurrentTime();
		return {juce::Desktop::getInstance().getMainMouseSource(), at, mods, juce::MouseInputSource::defaultPressure, 0.0f, 0.0f, 0.0f, 0.0f,
				&c, &c, now, down, now, clicks, dragged};
	}

	// A real gesture of the left button, with the modifier flags of `extra`; from == to: a click.
	inline void dragMouse(juce::Component &c, juce::Point<float> from, juce::Point<float> to, int extra = 0, int clicks = 1)
	{
		const juce::ModifierKeys mods(juce::ModifierKeys::leftButtonModifier | extra);
		c.mouseDown(mouse(c, from, from, mods, clicks, false));
		if (from != to)
			for (int k = 1; k <= 8; ++k)
				c.mouseDrag(mouse(c, from + (to - from) * (k / 8.0f), from, mods, clicks, true));
		c.mouseUp(mouse(c, to, from, mods, clicks, from != to));
	}

	// The same for a component that follows the mouse: the way is told in its window.
	inline void pullMouse(juce::Component &c, juce::Point<float> by)
	{
		const juce::ModifierKeys mods(juce::ModifierKeys::leftButtonModifier);
		auto &parent = *c.getTopLevelComponent();
		const auto from = c.getLocalBounds().getCentre().toFloat(), start = parent.getLocalPoint(&c, from);
		c.mouseDown(mouse(c, from, from, mods, 1, false));
		for (int k = 1; k <= 8; ++k)
			c.mouseDrag(mouse(c, c.getLocalPoint(&parent, start + by * (k / 8.0f)), from, mods, 1, true));
		c.mouseUp(mouse(c, c.getLocalPoint(&parent, start + by), from, mods, 1, true));
	}

	// A place on the desktop that no other test holds while this program runs, left of every screen. Windows sends a click to the
	// window that is under the mouse, and no longer tells one from another past 16 bits of its own pixels.
	inline juce::Point<int> placeAside()
	{
		constexpr int REACH = 32000, SCREENS = 5000, WIDE = 1950, TALL = 1350; // the first two in pixels of the screen
		static std::unique_ptr<juce::InterProcessLock> kept;
		static const int place = []
		{
			constexpr int MOST = 1000;
			for (int i = 0; i < MOST; ++i)
				if (auto lock = std::make_unique<juce::InterProcessLock>("grm-test-place-" + juce::String(i)); lock->enter(0))
				{
					kept = std::move(lock);
					return i;
				}
			return 0;
		}();
		const auto *screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
		const double scale = screen != nullptr ? screen->scale : 1.0;
		const int reach = static_cast<int>(REACH / scale), across = juce::jmax(1, static_cast<int>((REACH - SCREENS) / scale) / WIDE), down = 2 * reach / TALL;
		return {-reach + WIDE * (place % across), -reach + TALL * (place / across % down)};
	}

	// Opens a window on the desktop, on no screen: what is not on a desktop does not move.
	inline void openAside(juce::Component &window)
	{
		window.setTopLeftPosition(placeAside());
		window.setOpaque(true); // or it would be drawn another way than the application's
		window.addToDesktop(0);
		window.setVisible(true);
	}

	// Clicks as the system sends them to the window: JUCE finds who is under the mouse and counts the clicks itself. The
	// window must be on the desktop (openAside). `whileDown` looks at what the press did, before anything else may undo it.
	inline bool clickWindow(juce::Component &target, juce::Point<float> at, int clicks, int finger = juce::ModifierKeys::leftButtonModifier, const std::function<void()> &whileDown = {})
	{
		auto *peer = target.getPeer();
		if (peer == nullptr)
			return false;
		const auto place = peer->globalToLocal(target.localPointToGlobal(at));
		auto time = juce::Time::currentTimeMillis();
		const auto send = [&](int buttons, int later)
		{
			peer->handleMouseEvent(juce::MouseInputSource::InputSourceType::mouse, place, juce::ModifierKeys(buttons), juce::MouseInputSource::defaultPressure, 0.0f, time += later);
		};
		send(0, 0);
		for (int i = 0; i < clicks; ++i)
		{
			send(finger, 60);
			if (whileDown)
				whileDown();
			send(0, 40);
		}
		return true;
	}

	// Pulls with the button held, as the system sends it to the window; `by` the origin: one click, never the second of a double one.
	inline bool dragWindow(juce::Component &target, juce::Point<float> at, juce::Point<float> by, int finger = juce::ModifierKeys::leftButtonModifier)
	{
		auto *peer = target.getPeer();
		if (peer == nullptr)
			return false;
		const auto place = peer->globalToLocal(target.localPointToGlobal(at));
		static auto time = juce::Time::currentTimeMillis();
		const auto send = [&](juce::Point<float> where, int buttons)
		{
			peer->handleMouseEvent(juce::MouseInputSource::InputSourceType::mouse, where, juce::ModifierKeys(buttons), juce::MouseInputSource::defaultPressure, 0.0f, time += 30);
		};
		time += 2000;
		send(place, 0);
		send(place, finger);
		for (int k = 1; k <= 6 && !by.isOrigin(); ++k)
			send(place + by * (k / 6.0f), finger);
		send(place + by, 0);
		return true;
	}

	// Delivers every pending message. Stopping the dispatch loop instead would post a quit that JUCE never
	// clears, and every later asynchronous update (attachments, watchers) would be dropped.
	// Another thread may have put its message in the queue and not have woken the loop yet, which then looks empty: one of
	// our own, behind all the others, says when they are through.
	inline void flushChanges()
	{
		bool through = false;
		if (juce::MessageManager::callAsync([&through] { through = true; }))
			while (!through)
				if (!juce::detail::dispatchNextMessageOnSystemQueue(true))
					juce::Thread::yield();
		while (juce::detail::dispatchNextMessageOnSystemQueue(true))
		{
		}
	}

	// Screen refreshes, one after the other: no screen gives them to a window that is not shown.
	// The switch of every module, as a project that uses them all has it.
	inline void everybodyFollows(GrmMonolithAudioProcessor &processor, bool on)
	{
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			for (const char *id : {instrument::feel::ON, instrument::feel::BLANK})
				set(processor.getAPVTS(), juce::String(instrument::ParameterRegistry::modulePrefix(m)) + id, on ? 1.0f : 0.0f);
		flushChanges();
	}

	inline void frames(GrmMonolithPluginEditor &editor, int count = 3)
	{
		static double now = 1000.0;
		for (int i = 0; i < count; ++i)
		{
			flushChanges();
			editor.frame(now += 1.0 / 60.0);
		}
	}

	inline void showView(GrmMonolithAudioProcessor &processor, GrmMonolithPluginEditor &editor, instrument::MainView view, int module = 0)
	{
		processor.viewState().module.store(module);
		processor.viewState().view.store(static_cast<int>(view));
		frames(editor);
	}

	// A click on a button of any kind, by its name.
	inline bool press(juce::Component &parent, const juce::String &name)
	{
		auto *found = named<juce::Button>(parent, name);
		if (found == nullptr || !found->isEnabled() || !found->onClick)
			return false;
		found->onClick();
		flushChanges();
		return true;
	}

	// The roll of a track: a click on its piano and, unless it is written in that one, on the card of the roll it takes.
	inline bool enterRoll(GrmMonolithPluginEditor &editor, int track, const juce::String &roll = "Piano roll")
	{
		if (!press(editor, "m" + juce::String(track + 1) + "_phrase"))
			return false;
		frames(editor);
		const auto &data = editor.shared().processor.getSequencerData();
		if (named<RollPicker>(editor, "Rolls") == nullptr && roll != instrument::rollInfo(data.rollOf(data.shown(track))).name)
			press(editor, "Roll");
		frames(editor);
		const bool asks = named<RollPicker>(editor, "Rolls") != nullptr, entered = !asks || press(editor, "Use " + roll);
		frames(editor);
		return entered;
	}

	// Whether the window asks something, by what its first button says; and the answer: a click on `caption`.
	inline Modal *question(juce::Component &editor) { return findVisible<Modal>(editor, [](const auto &) { return true; }); }
	inline bool answer(GrmMonolithPluginEditor &editor, const juce::String &caption = "Delete")
	{
		auto *asked = question(editor);
		auto *found = asked != nullptr ? button(*asked, caption) : nullptr;
		if (found == nullptr)
			return false;
		found->onClick();
		frames(editor);
		return true;
	}

	// A button that shows at the next screen refresh: waits for it, for a second at most.
	inline juce::TextButton *awaitButton(juce::Component &parent, const juce::String &caption)
	{
		for (int i = 0; i < 100; ++i)
		{
			flushChanges();
			if (auto *found = button(parent, caption))
				return found;
			juce::Thread::sleep(10);
		}
		return nullptr;
	}

	// The settings button at the top of module `prefix` ("m1_"), the same one whatever its body.
	inline IconButton *awaitSettings(juce::Component &parent, const juce::String &prefix)
	{
		for (int i = 0; i < 100; ++i)
		{
			flushChanges();
			if (auto *found = named<IconButton>(parent, prefix + "settings"))
				return found;
			juce::Thread::sleep(10);
		}
		return nullptr;
	}

	// The control of a parameter that is shown: a knob, a list, a switch.
	template <typename T = ParamControl>
	T *control(juce::Component &parent, const juce::String &id)
	{
		return findVisible<T>(parent, [&](const T &item) { return item.getParameterId() == id; });
	}

	// Turns to a page of the module in Focus, by its tab.
	inline bool turnTo(juce::Component &parent, const juce::String &page)
	{
		auto *tab = awaitButton(parent, page);
		if (tab == nullptr || !tab->onClick)
			return false;
		tab->onClick();
		flushChanges();
		return true;
	}

	// The same, on a page that may be too short to show it at once: its parts are turned until it appears.
	template <typename T = ParamControl>
	T *reach(juce::Component &page, const juce::String &id)
	{
		auto *parts = named<Segments>(page, "Parts");
		for (int part = 0; parts != nullptr && part < parts->size() && control<T>(page, id) == nullptr; ++part)
			parts->button(part).onClick();
		return control<T>(page, id);
	}

	inline bool preview(juce::Component &component, const juce::String &fileName)
	{
		const auto image = component.createComponentSnapshot(component.getLocalBounds());
		juce::MemoryOutputStream png;
		const auto file = juce::File::getCurrentWorkingDirectory().getChildFile(fileName);
		return juce::PNGImageFormat().writeImageToStream(image, png) && file.replaceWithData(png.getData(), png.getDataSize());
	}
}
