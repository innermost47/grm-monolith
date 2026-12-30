// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The master is recorded from its strip, as the artist does it: a click on Master, the round button, the list of takes. Whatever else is
// on the screen meanwhile, the take goes on and is seen; nothing that was played is ever lost or replaced.
#include "support/stage/Studio.hpp"

using namespace grmtest;
using namespace grmtest::studio;

namespace
{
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

int main(int argc, char *argv[]) { return studio::play(argc, argv, {records, keeps, many, leaves, host}); }
