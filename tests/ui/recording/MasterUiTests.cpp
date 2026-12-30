// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The master is recorded from its strip, as the artist does it: a click on Master, the round button, the list of takes. Whatever else is
// on the screen meanwhile, the take goes on and is seen; nothing that was played is ever lost or replaced.
#include "core/recording/TakeLibrary.h"
#include "support/stage/Application.hpp"
#include "support/reference/TestPart.h"
#include "support/stage/EditorHarness.hpp"
#include "widgets/mix/MixerStrip.h"
#include "widgets/mix/StripDetail.h"
#include "widgets/projects/FileQuestion.h"
#include "widgets/recording/MasterPanel.h"
#include "widgets/recording/TakeRow.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;
	constexpr double RATE = 48000.0;
	constexpr int BLOCK = 480;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	juce::String shots; // the folder of the pictures, when the test is given one
	void shot(juce::Component &window, const juce::String &name)
	{
		if (shots.isNotEmpty())
			preview(window, shots + "/" + name + ".png");
	}

	struct Studio
	{
		explicit Studio(const juce::File &root, int height = 0) : folder(root.getChildFile("Takes")), app(root.getChildFile("Presets"), settings)
		{
			folder.createDirectory();
			recorder().choose(folder);
			app.processor->preferences().setVisited();
			app.processor->setRateAndBufferSizeDetails(RATE, BLOCK);
			app.processor->prepareToPlay(RATE, BLOCK);
			auto &view = app.processor->viewState();
			view.sequencer.store(false);
			view.mixer.store(true);
			view.mixerHeight.store(height);
			window = std::make_unique<GrmMonolithPluginEditor>(*app.processor);
			openAside(*window);
			window->setSize(1500, 940);
			frames(*window);
			window->closeHome();
			showView(*app.processor, *window, MainView::Overview);
		}
		MasterRecorder &recorder() { return app.processor->standalone()->recorder; }
		TakePlayer &player() { return app.processor->standalone()->takes; }

		// Sound goes by, and the window with it. A key is held, unless `silent`.
		void run(double seconds, bool silent = false)
		{
			juce::AudioBuffer<float> buffer(app.processor->getTotalNumOutputChannels(), BLOCK);
			for (int b = 0; b < juce::roundToInt(seconds * RATE / BLOCK); ++b)
			{
				juce::MidiBuffer midi;
				if (!silent && b % 50 == 0)
					midi.addEvent(juce::MidiMessage::noteOn(1, 62, 0.8f), 0);
				buffer.clear();
				app.processor->processBlock(buffer, midi);
				recorded += recorder().isRecording() ? BLOCK : 0;
				sounded = juce::jmax(sounded, buffer.getMagnitude(0, BLOCK));
				if (b % 10 == 0)
					frames(*window, 1);
				if (b % 25 == 0)
					juce::Thread::sleep(10);
			}
			frames(*window, 2);
		}
		template <typename Condition>
		bool waits(Condition condition)
		{
			for (int i = 0; i < 500 && !condition(); ++i)
			{
				run(0.01, true);
				juce::Thread::sleep(8);
			}
			return condition();
		}
		juce::Component *strip(const juce::String &name) { return named<MixerStrip>(*window, name); }
		// On the name of the strip, where no knob is.
		void choose(const juce::String &name)
		{
			auto *one = strip(name);
			clickWindow(*one, {0.5f * static_cast<float>(one->getWidth()), 8.0f}, 1);
			frames(*window);
		}
		MasterPanel *panel() { return named<MasterPanel>(*window, "Master panel"); }
		TakeRow *row(int index)
		{
			auto *list = panel() ? findVisible<juce::ListBox>(*panel(), [](const auto &) { return true; }) : nullptr;
			return list != nullptr ? dynamic_cast<TakeRow *>(list->getComponentForRowNumber(index)) : nullptr;
		}
		int rows()
		{
			auto *list = panel() ? named<TakeList>(*panel(), "Takes") : nullptr;
			return list != nullptr ? list->count() : 0;
		}
		bool turn()
		{
			auto *found = named<RecordButton>(*window, "Record the master");
			if (found == nullptr || !found->isEnabled())
				return false;
			clickWindow(*found, found->getLocalBounds().getCentre().toFloat(), 1);
			frames(*window);
			return true;
		}
		RecordMark *mark(juce::Component &in) { return named<RecordMark>(in, "Recording mark"); }
		juce::String said()
		{
			juce::String all;
			for (auto *child : panel()->getChildren())
				if (auto *label = dynamic_cast<juce::Label *>(child))
					all << label->getText();
			return all;
		}
		// A take of that length, by hand.
		void take(double seconds)
		{
			turn();
			run(seconds);
			turn();
		}

		juce::PropertySet settings;
		juce::File folder;
		Application app;
		std::unique_ptr<GrmMonolithPluginEditor> window;
		float sounded = 0.0f;
		juce::int64 recorded = 0; // frames that went by while a take was on
	};

	void records(const juce::File &root)
	{
		Studio s(root);
		check(s.panel() == nullptr && named<StripDetail>(*s.window, "Strip detail") != nullptr, "the mixer opens on the strip of a module");
		s.choose("Master strip");
		check(s.panel() != nullptr && named<StripDetail>(*s.window, "Strip detail") == nullptr, "a click on Master: the panel records");
		check(s.waits([&] { return s.said().startsWith("What is heard is recorded here"); }), "before the first take, it says what it does");
		shot(*s.window, "master-ready");

		check(s.turn() && s.recorder().isRecording(), "a click on the round button: it records");
		s.run(1.5);
		check(s.sounded > 0.001f && s.waits([&] { return s.recorder().seconds() > 1.3; }) && named<LiveWave>(*s.window, "Recorded sound") != nullptr, "the time goes by, and what is heard is drawn");
		shot(*s.window, "master-recording");
		s.choose("m2_strip");
		check(s.panel() == nullptr && s.recorder().isRecording() && s.mark(*s.strip("Master strip"))->getText() == "0:01", "another strip: its knobs come back, the take goes on, its time under Master");
		shot(*s.window, "master-elsewhere");
		auto *rail = findVisible<NavRail>(*s.window, [](const auto &) { return true; });
		check(rail != nullptr && s.mark(*rail) == nullptr && press(*rail, "Mixer") && s.mark(*rail) != nullptr && s.mark(*rail)->shows(), "closed, the rail says that a take is recorded");
		press(*rail, "Mixer");
		frames(*s.window);
		s.choose("Master strip");
		s.run(0.5, true);
		const auto file = s.recorder().file();
		check(s.turn() && !s.recorder().isRecording(), "a second click: it stops");
		const auto reader = TakeLibrary::reader(file);
		check(reader != nullptr && reader->lengthInSamples == s.recorded && file.isAChildOf(s.folder), "everything that was played is in its file");
		juce::AudioBuffer<float> read(2, static_cast<int>(reader->lengthInSamples));
		reader->read(&read, 0, read.getNumSamples(), 0, true, true);
		check(std::abs(read.getMagnitude(0, read.getNumSamples()) - s.sounded) < 1.0e-4f, "as loud as it was heard");
		check(s.waits([&] { return s.rows() == 1; }) && !s.mark(*s.strip("Master strip"))->shows(), "the take heads the list");
	}

	void keeps(const juce::File &root)
	{
		Studio s(root);
		s.choose("Master strip");
		for (int i = 0; i < 3; ++i)
			s.take(0.4);
		check(s.waits([&] { return s.rows() == 3; }), "three takes, even within one second");
		shot(*s.window, "master-takes");

		auto *first = s.row(0);
		const auto file = first->file();
		clickWindow(*first, {120.0f, 12.0f}, 2);
		frames(*s.window);
		auto *text = findVisible<juce::TextEditor>(*s.panel(), [](const auto &) { return true; });
		check(text != nullptr && text->getText() == file.getFileNameWithoutExtension(), "a double click opens its name");
		if (text != nullptr)
		{
			text->setText("The good one", false);
			text->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
		}
		const auto renamed = file.getSiblingFile("The good one.wav");
		check(s.waits([&] { return renamed.existsAsFile() && s.row(0) != nullptr && s.row(0)->file() == renamed; }) && !file.exists(), "Return renames its file");
		auto *list = named<TakeList>(*s.panel(), "Takes");
		check(list->chosen() == renamed && list->keyPressed(juce::KeyPress(juce::KeyPress::F2Key)), "F2 opens it again");
		text = findVisible<juce::TextEditor>(*s.panel(), [](const auto &) { return true; });
		if (text != nullptr)
		{
			text->setText(s.row(1)->file().getFileNameWithoutExtension(), false);
			text->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
		}
		s.run(0.05, true);
		check(renamed.existsAsFile() && s.said().contains("already called"), "a name that is taken is refused, and said");

		check(press(*s.row(0), "Listen to this take") || clickWindow(*s.row(0), {18.0f, 16.0f}, 1), "a click plays it");
		check(s.waits([&] { return s.player().playing() == renamed && s.player().position() > 0.05; }), "it is heard");
		check(s.said().contains("heard over what is played"), "and the panel says that it adds to what is played");
		s.turn();
		s.run(0.2, true);
		check(s.recorder().isRecording(), "a take can be recorded while another is heard");
		const auto apart = s.recorder().file();
		s.turn();
		const auto reader = TakeLibrary::reader(apart);
		juce::AudioBuffer<float> read(2, static_cast<int>(reader->lengthInSamples));
		reader->read(&read, 0, read.getNumSamples(), 0, true, true);
		check(read.getNumSamples() > 0, "and holds what is played, not what is listened to");

		s.player().stop();
		check(s.waits([&] { return s.rows() == 4; }), "the list follows");
		list = named<TakeList>(*s.panel(), "Takes");
		list->choose(renamed);
		list->onDelete(renamed);
		frames(*s.window);
		check(question(*s.window) != nullptr && renamed.existsAsFile(), "deleting asks first");
		check(answer(*s.window, "Cancel") && renamed.existsAsFile(), "Cancel keeps it");
		renamed.deleteFile(); // by another hand
		check(s.waits([&] { return s.rows() == 3; }), "a take that goes by another hand leaves the list");

		// Another folder, another format; then the sound card changes its rate.
		const auto elsewhere = root.getChildFile("Elsewhere");
		elsewhere.createDirectory();
		s.recorder().choose(elsewhere);
		s.recorder().choose(TakeFormat::Flac24);
		s.turn();
		s.run(0.3);
		const auto before = s.recorder().file();
		s.app.processor->prepareToPlay(44100.0, BLOCK);
		s.run(0.3);
		const auto after = s.recorder().file();
		check(before.hasFileExtension("flac") && before.isAChildOf(elsewhere) && s.recorder().isRecording() && after != before, "another rate: that take ends, and the next one goes on");
		s.turn();
		check(TakeLibrary::reader(before)->sampleRate == RATE && TakeLibrary::reader(after)->sampleRate == 44100.0, "each at its own rate");

		TakeWriter::keptFree.store(std::numeric_limits<std::int64_t>::max());
		check(s.turn() && !s.recorder().isRecording() && s.said().contains("full"), "a full disk: nothing starts, and it says why");
		TakeWriter::keptFree.store(recording::KEPT_FREE);
		s.turn();
		TakeWriter::keptFree.store(std::numeric_limits<std::int64_t>::max());
		s.choose("m1_strip");
		s.run(1.6);
		TakeWriter::keptFree.store(recording::KEPT_FREE);
		check(!s.recorder().isRecording() && s.mark(*s.strip("Master strip"))->getText() == "stopped", "it fills up while a take is recorded: the strip says that it stopped");
		s.choose("Master strip");
		check(s.said().contains("saved") && !s.mark(*s.strip("Master strip"))->shows(), "the panel says that what was played is saved");
		shot(*s.window, "master-full");
		s.recorder().choose(root.getChildFile("Unplugged"));
		check(s.turn() && !s.recorder().isRecording() && s.said().contains("not there"), "a folder that is gone is said, and is not made again somewhere else");
	}

	// More takes than the panel can show.
	void many(const juce::File &root)
	{
		Studio s(root);
		const auto place = s.folder.getChildFile("Untitled");
		s.choose("Master strip");
		s.take(0.2);
		if (!held(s.waits([&] { return s.rows() == 1; }), __LINE__))
			return;
		const auto first = s.row(0)->file();
		for (int i = 1; i <= 40; ++i)
		{
			const auto copy = place.getChildFile("Take " + juce::String(i) + ".wav");
			first.copyFileTo(copy);
			copy.setLastModificationTime(juce::Time(2026, 0, i, 12, 0));
		}
		check(s.waits([&] { return s.rows() == 41; }) && s.row(0)->file() == first, "forty more takes: the newest is at the top");
		shot(*s.window, "master-many");
		auto *list = findVisible<juce::ListBox>(*s.panel(), [](const auto &) { return true; });
		auto &bar = list->getVerticalScrollBar();
		check(bar.isVisible() && s.row(40) == nullptr, "they do not all fit: the list has its bar");
		for (int i = 0; i < 60; ++i)
			list->getViewport()->mouseWheelMove(mouse(*list->getViewport(), {20.0f, 20.0f}, {20.0f, 20.0f}, {}, 0, false), {0.0f, -0.5f, false, false, false});
		frames(*s.window);
		check(s.row(40) != nullptr && s.row(40)->file().getFileName() == "Take 1.wav", "the wheel goes down to the oldest");
		clickWindow(*s.row(40), {120.0f, 12.0f}, 1);
		frames(*s.window);
		auto *takes = named<TakeList>(*s.panel(), "Takes");
		const auto chosen = takes->chosen();
		auto *sorter = named<IconButton>(*s.panel(), "Order of the takes");
		check(chosen.getFileName() == "Take 1.wav" && sorter != nullptr && sorter->getTooltip().contains("Newest first"), "the button of the order says which one it is");
		s.recorder().choose(TakeOrder::Name);
		first.copyFileTo(place.getChildFile("Another.wav"));
		check(s.waits([&] { return s.rows() == 42; }) && takes->chosen() == chosen, "listed by name, the chosen take stays chosen");
		list->getViewport()->setViewPosition(0, 0);
		frames(*s.window);
		check(s.row(0)->file().getFileName() == "Another.wav" && s.row(1)->file().getFileName() == "Take 1.wav" && s.row(2)->file().getFileName() == "Take 2.wav", "and Take 2 comes before Take 10");
	}

	// Closing the application in the middle of a take, and the mixer when it is low.
	void leaves(const juce::File &root)
	{
		juce::File file;
		{
			Studio s(root, 122);
			s.choose("Master strip");
			s.take(0.3);
			s.waits([&] { return s.rows() >= 1; });
			shot(*s.window, "master-low");
			auto *panel = s.panel();
			for (auto *a : panel->getChildren())
				for (auto *b : panel->getChildren())
					if (a != b && a->isVisible() && b->isVisible() && a->getBounds().intersects(b->getBounds()))
						check(false, "nothing overlaps in a low mixer");
			s.turn();
			s.run(0.4);
			file = s.recorder().file();
		}
		const auto reader = TakeLibrary::reader(file);
		check(reader != nullptr && reader->lengthInSamples > static_cast<juce::int64>(0.35 * RATE), "the application is closed in the middle of a take: it is whole");
	}

	void host(const juce::File &root)
	{
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
		const auto its = std::make_unique<GrmMonolithAudioProcessor>(root.getChildFile("Host presets")); // too large for a stack
		auto &processor = *its;
		processor.viewState().mixer.store(true);
		processor.viewState().sequencer.store(false);
		GrmMonolithPluginEditor editor(processor);
		openAside(editor);
		editor.setSize(1500, 940);
		processor.viewState().chooseMaster();
		showView(processor, editor, MainView::Overview, processor.viewState().module.load());
		auto *button = named<RecordButton>(editor, "Record the master");
		auto *panel = named<MasterPanel>(editor, "Master panel");
		check(button != nullptr && !button->isEnabled(), "in a host the button is grey");
		check(panel != nullptr && findVisible<juce::Label>(*panel, [](const auto &label) { return label.getText().startsWith("The host records here"); }) != nullptr, "and says that the host records");
		shot(editor, "master-host");
	}
}

int main(int argc, char *argv[])
{
	// [--part 1/5] [the folder of the pictures]
	TestPart part;
	const bool shared = argc > 2 && juce::String(argv[1]) == "--part";
	if (shared && !part.read(argv[2]))
		return 2;
	if (const int at = shared ? 3 : 1; argc > at)
		shots = argv[at];
	const juce::ScopedJuceInitialiser_GUI gui;
	const auto root = juce::File::createTempFile("grm-master");
	root.createDirectory();
	int scene = 0;
	for (const auto &play : {records, keeps, many, leaves, host})
	{
		if (part.holds(scene))
			play(root.getChildFile(juce::String(scene)));
		++scene;
	}
	root.deleteRecursively();
	std::printf("%d failure(s)\n", failures);
	return failures;
}
