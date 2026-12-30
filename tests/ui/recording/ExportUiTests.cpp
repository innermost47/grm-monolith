// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// A take is finished and exported as the artist does it: it is evened out, brought to its loudness, heard, then a file is made of it while
// the music goes on. What is written on the card, what is heard, what is kept and what the file holds agree.
#include "core/recording/finish/LoudnessMeter.h"
#include "support/stage/EditedTake.hpp"

using namespace grmtest;
using namespace grmtest::studio;

namespace
{
	struct Finishing : Edited
	{
		explicit Finishing(const juce::File &root) : Edited(root), out(root.getChildFile("Exports"))
		{
			out.createDirectory();
			settings.setValue("exportFolder", out.getFullPathName());
		}
		~Finishing() { FileQuestion::answer = nullptr; }

		TakeFinish &card() { return *named<TakeFinish>(*page(), "Finish"); }
		TakeExporter &exporter() { return take().exports(); }
		juce::Slider &knob(const juce::String &name) { return *findVisible<juce::Slider>(card(), [&](const auto &one) { return one.getName() == name; }); }
		juce::String label(const juce::String &name)
		{
			auto *found = findVisible<juce::Label>(card(), [&](const auto &one) { return one.getName() == name; });
			return found != nullptr ? found->getText() : juce::String();
		}
		bool measured() { return waits([&] { return take().levels().known; }); }
		bool pick(juce::PopupMenu menu, const juce::String &name) // a line of a menu
		{
			for (juce::PopupMenu::MenuItemIterator item(menu); item.next();)
				if (item.getItem().text.contains(name) && item.getItem().action)
				{
					item.getItem().action();
					frames(*window);
					return true;
				}
			return false;
		}
		static int lines(juce::PopupMenu menu)
		{
			int count = 0;
			for (juce::PopupMenu::MenuItemIterator item(menu); item.next();)
				count += !item.getItem().isSeparator;
			return count;
		}
		ExportChoice &choice() { return *findVisible<ExportChoice>(card(), [](const auto &) { return true; }); }
		// The window of the system answers with that name.
		bool exports(const juce::String &name)
		{
			FileQuestion::answer = [this, name](FileQuestion::For, const juce::File &first)
			{
				proposed = first;
				return name.isEmpty() ? first : out.getChildFile(name);
			};
			auto *button = findVisible<ExportButton>(card(), [](const auto &) { return true; });
			if (button == nullptr || !button->isEnabled())
				return false;
			clickWindow(*button, button->getLocalBounds().getCentre().toFloat(), 1);
			frames(*window);
			return true;
		}
		// How much of the sound is in gold between two moments, in parts of the canvas.
		double gold(double from, double to)
		{
			const auto area = canvas().getLocalBounds();
			const auto image = canvas().createComponentSnapshot(area, true, 1.0f);
			const juce::Colour ink(ui::palette().gold);
			const int left = juce::jmax(0, juce::roundToInt(x(from))), right = juce::jmin(area.getWidth(), juce::roundToInt(x(to)));
			int count = 0;
			for (int i = left; i < right; ++i)
				for (int j = 30; j < area.getHeight(); ++j)
				{
					const auto c = image.getPixelAt(i, j);
					count += std::abs(c.getRed() - ink.getRed()) + std::abs(c.getGreen() - ink.getGreen()) + std::abs(c.getBlue() - ink.getBlue()) < 60;
				}
			return static_cast<double>(count) / ((right - left) * (area.getHeight() - 30));
		}
		bool ended() { return waits([&] { return !exporter().isBusy(); }); }
		static std::pair<double, double> told(const juce::File &file)
		{
			const auto reader = TakeLibrary::reader(file);
			if (reader == nullptr)
				return {};
			juce::AudioBuffer<float> all(2, static_cast<int>(reader->lengthInSamples));
			reader->read(&all, 0, all.getNumSamples(), 0, true, true);
			LoudnessMeter meter(reader->sampleRate);
			meter.add(all.getReadPointer(0), all.getReadPointer(1), all.getNumSamples());
			return {meter.loudness(), reader->lengthInSamples / reader->sampleRate};
		}

		juce::File out, proposed;
	};
	bool near(double a, double b, double within) { return std::abs(a - b) <= within; }

	void finishes(const juce::File &root)
	{
		Finishing s(root);
		const auto one = played(s.folder, "Raga", 12.0);
		const double own = Finishing::told(one).first;
		s.open(one);
		check(s.measured() && s.label("Loudness of the take") == juce::String(own, 1) + " LUFS" && s.label("Peak of the take").startsWith("peak -"), "opened, its loudness and its peak are written");
		check(!TakeStore::beside(one).exists(), "and nothing is written on the disk for that");
		shot(*s.window, "export-open");
		pullMouse(s.knob("Compress"), {0.0f, -60.0f});
		frames(*s.window);
		const double turned = s.take().edit().polish().compress;
		check(turned > 0.2 && s.take().can(TakeAct::Undo) && s.offers("Back to the original"), "Compress is turned");
		check(s.measured() && near(s.take().levels().after, own, 0.1), "the take stays as loud as it was");
		check(s.pick(s.card().loudnessMenu(), "Streaming") && s.measured() && near(s.take().levels().after, -14.0, 0.1), "Loudness: -14 LUFS");
		frames(*s.window);
		check(s.label("Loudness of the take") == juce::String(own, 1) + " to -14.0 LUFS" && s.take().levels().peak <= -0.95, "both are written, and its peaks are held");
		shot(*s.window, "export-finished");
		const auto kept = TakeStore::read(one, s.take().edit().frames());
		check(kept.shape == s.take().edit().state() && kept.levels.known && near(kept.levels.gain, s.take().levels().gain, 1.0e-6), "it is kept beside the take, with what was measured");

		s.command('Z');
		check(s.take().edit().polish().loudness == TakeLoudness::AsPlayed && s.take().edit().polish().compress == turned && s.take().levels().known, "Ctrl+Z: one step, and nothing is measured again");
		s.command('Z');
		check(s.take().edit().isWhole() && !TakeStore::beside(one).exists(), "another one: as it was played");
		s.command('Y');
		s.command('Y');
		check(s.take().edit().polish().loudness == TakeLoudness::Streaming, "and back");
		s.drag(4.0, 8.0);
		s.key(juce::KeyPress(juce::KeyPress::deleteKey));
		check(s.take().edit().polish().loudness == TakeLoudness::Streaming && s.measured() && near(s.take().levels().after, -14.0, 0.1), "a stretch is cut out: the rest is as loud as was asked");

		// Heard as it is written.
		const auto loud = [&](double seconds)
		{
			LoudnessMeter meter(RATE);
			juce::AudioBuffer<float> buffer(s.app.processor->getTotalNumOutputChannels(), BLOCK);
			for (int b = 0; b < juce::roundToInt(seconds * RATE / BLOCK); ++b)
			{
				juce::MidiBuffer midi;
				buffer.clear();
				s.app.processor->processBlock(buffer, midi);
				meter.add(buffer.getReadPointer(0), buffer.getReadPointer(1), BLOCK);
				juce::Thread::sleep(1);
			}
			return meter.loudness();
		};
		s.click(0.0);
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));
		s.waits([&] { return s.player().position() > 0.05; });
		const double finished = loud(3.0);
		check(s.tool("Original"), "Original, while it plays");
		s.take().stand(0);
		s.run(0.05, true);
		const double bare = loud(3.0);
		std::printf("    heard: %.1f LUFS finished, %.1f as it was played\n", finished, bare);
		check(finished > -17.0 && near(bare, own, 2.0) && finished - bare > 2.0, "the last touch is heard, and Original goes without it");
		check(s.pick(s.card().loudnessMenu(), "Broadcast") && !s.take().is(TakeAct::Original), "a choice is heard at once: Original goes out");
		s.key(juce::KeyPress(juce::KeyPress::spaceKey));
		s.measured();
		s.take().act(TakeAct::None);
		s.key(juce::KeyPress(juce::KeyPress::escapeKey));
		check(s.page() == nullptr, "closed");
		s.open(one);
		check(s.take().levels().known && s.take().edit().polish().loudness == TakeLoudness::Broadcast, "opened again, it is as it was left, and known at once");
		check(s.tool("Back to the original") && s.take().edit().isWhole() && s.take().edit().polish().isNone(), "Back to the original takes the last touch away too");

		// Closed before it was measured: it is measured all the same.
		s.pick(s.card().loudnessMenu(), "Soft");
		s.take().close();
		check(s.waits([&] { return TakeStore::read(one, 12 * SECOND).levels.known; }), "closed at once, its loudness is still found and kept");
	}

	void draws(const juce::File &root)
	{
		Finishing s(root);
		const auto one = played(s.folder, "Raga", 12.0);
		s.open(one);
		s.measured();
		const double bare = s.gold(1.0, 11.0);
		s.pick(s.card().loudnessMenu(), "Broadcast");
		s.measured();
		frames(*s.window);
		const double soft = s.gold(1.0, 11.0);
		s.pick(s.card().loudnessMenu(), "Streaming");
		s.measured();
		frames(*s.window);
		const double loud = s.gold(1.0, 11.0);
		pullMouse(s.knob("Compress"), {0.0f, -150.0f});
		frames(*s.window);
		s.measured();
		frames(*s.window);
		const double even = s.gold(1.0, 11.0);
		std::printf("    in gold: %.3f as played, %.3f softer, %.3f louder, %.3f evened out too\n", bare, soft, loud, even);
		check(soft < 0.8 * bare && loud > 1.1 * bare && even > 1.05 * loud, "the wave is seen softer, louder, then fuller, as it is heard");
		check(s.tool("Original") && std::abs(s.gold(1.0, 11.0) - bare) < 0.01 * bare + 0.001, "Original: as it was played");
		s.tool("Original");
		check(std::abs(s.gold(1.0, 11.0) - even) < 0.01, "and back");

		const double before = s.gold(0.0, 1.0), rest = s.gold(5.0, 11.0);
		s.take().grab();
		s.take().fade({3 * SECOND, 0});
		frames(*s.window);
		check(s.gold(0.0, 1.0) < 0.6 * before && std::abs(s.gold(5.0, 11.0) - rest) < 0.005, "a fade is seen on the wave while it is pulled, and nowhere else");
		s.take().release();
		s.measured();
		frames(*s.window);
		shot(*s.window, "export-drawn");
		s.drag(6.0, 8.0);
		s.key(juce::KeyPress(juce::KeyPress::deleteKey));
		check(s.gold(8.5, 11.0) > 0.7 * rest, "after a cut, what follows keeps its shape at once");
		shot(*s.window, "export-drawn-cut");
		s.take().act(TakeAct::None);
		s.measured();
		s.take().look(9 * SECOND, SECOND / 2);
		frames(*s.window);
		shot(*s.window, "export-drawn-close");

		// Left and found again.
		const double left = (s.take().act(TakeAct::Fit), frames(*s.window), s.gold(1.0, 11.0));
		s.key(juce::KeyPress(juce::KeyPress::escapeKey));
		const auto beside = TakeStore::beside(one).getLastModificationTime();
		s.open(one);
		s.waits([&] { return s.take().levels().drawn; });
		frames(*s.window);
		check(s.take().levels().drawn && std::abs(s.gold(1.0, 11.0) - left) < 0.01, "opened again, it is seen as it was left");
		check(TakeStore::beside(one).getLastModificationTime() == beside, "and nothing is written for that");
	}

	void exports(const juce::File &root)
	{
		Finishing s(root);
		const auto one = played(s.folder, "Raga", 12.0);
		s.open(one);
		check(Finishing::lines(s.choice().kinds()) == 5 && Finishing::lines(s.choice().qualities()) == 3 && Finishing::lines(s.choice().rates()) == 5, "WAV: three depths, five rates");
		check(s.exports({}) && s.proposed == s.out.getChildFile("Raga.wav") && s.ended() && s.proposed.existsAsFile(), "Export: its name is ready, a click makes the file");
		frames(*s.window);
		check(findVisible<juce::Button>(s.card(), [](const auto &b) { return b.getButtonText() == "Show the export"; }) != nullptr, "and it can be shown");
		shot(*s.window, "export-made");
		check(near(Finishing::told(s.proposed).second, 12.0, 0.001) && near(Finishing::told(s.proposed).first, Finishing::told(one).first, 0.02), "the file is the take");

		s.drag(4.0, 8.0);
		s.key(juce::KeyPress(juce::KeyPress::deleteKey));
		s.pick(s.card().loudnessMenu(), "Streaming");
		check(s.pick(s.choice().kinds(), "FLAC") && s.pick(s.choice().qualities(), "16-bit") && s.pick(s.choice().rates(), "44.1"), "FLAC, 16 bits, 44.1 kHz");
		check(s.exports({}) && s.ended() && s.proposed == s.out.getChildFile("Raga.flac"), "exported before its loudness was measured");
		const auto reader = TakeLibrary::reader(s.proposed);
		check(reader != nullptr && reader->sampleRate == 44100.0 && reader->bitsPerSample == 16 && near(Finishing::told(s.proposed).first, -14.0, 0.15) && near(Finishing::told(s.proposed).second, 8.0, 0.01), "the file is what is heard: cut, and as loud as was asked");

		s.pick(s.choice().rates(), "96");
		check(s.pick(s.choice().kinds(), "MP3") && s.exporter().format().rate == 0.0 && Finishing::lines(s.choice().rates()) == 3 && Finishing::lines(s.choice().qualities()) == 4, "MP3 does not hold 96 kHz: it is not offered, nor kept");
		check(s.exports("A name without its end") && s.ended() && s.out.getChildFile("A name without its end.mp3").existsAsFile(), "the end of its name is added");
		s.exports("A name without its end");
		s.ended();
		check(s.out.findChildFiles(juce::File::findFiles, false, "A name*").size() == 2, "and never over a file that the artist was not asked about");
		check(s.pick(s.choice().kinds(), "FLAC") && s.exporter().format().its().bits == 16, "each format keeps its own depth");
		shot(*s.window, "export-format");

		FileQuestion::answer = [](FileQuestion::For, const juce::File &) { return juce::File(); };
		const int before = s.out.getNumberOfChildFiles(juce::File::findFiles);
		s.tool("Export");
		check(!s.exporter().isBusy() && s.out.getNumberOfChildFiles(juce::File::findFiles) == before, "the window is closed without a name: nothing happens");
		s.pick(s.choice().kinds(), "WAV");
		s.exports(s.take().file().getFullPathName());
		check(!s.exporter().isBusy() && s.label("About the export").contains("take"), "over the take itself: refused, and said");
		shot(*s.window, "export-refused");
		s.command('A');
		s.key(juce::KeyPress(juce::KeyPress::deleteKey));
		check(!s.offers("Export"), "all of it cut out: there is nothing to export");
	}

	void meanwhile(const juce::File &root)
	{
		Finishing s(root);
		const auto one = played(s.folder, "Long", 400.0), other = played(s.folder, "Other", 6.0);
		s.open(one);
		s.pick(s.choice().kinds(), "MP3");
		check(s.exports("Long.mp3") && s.exporter().isBusy(), "a long one is on its way");
		s.run(0.3);
		shot(*s.window, "export-busy");
		check(s.sounded > 0.001f && s.exporter().isBusy(), "the music goes on");
		juce::File renamed;
		check(s.take().rename(one, "Another name", renamed).contains("exported") && one.existsAsFile() && renamed == one, "its name waits for the end");
		check(s.take().remove(one).contains("exported") && one.existsAsFile(), "and it is not deleted meanwhile");
		check(!s.choice().getChildComponent(0)->isEnabled(), "the format cannot change under it");
		s.open(other);
		check(s.page() != nullptr && s.exporter().take() == one, "another take can be opened");
		s.take().close();
		frames(*s.window);
		s.run(0.05, true);
		check(s.said().startsWith("Exporting Long.mp3"), "the editor closed, the panel says how far it is");
		shot(*s.window, "export-panel");
		s.open(one);
		check(s.offers("Stop the export") && s.tool("Stop the export") && s.ended(), "a click stops it");
		frames(*s.window);
		check(!s.out.getChildFile("Long.mp3").exists() && s.out.getNumberOfChildFiles(juce::File::findFilesAndDirectories | juce::File::ignoreHiddenFiles) == 0 && s.label("About the export").contains("stays as it was played"), "nothing is left of it");
		s.open(other);
		s.exports("Other.mp3");
		s.take().close();
		check(s.ended() && s.waits([&] { return s.said().startsWith("Exported: ") && s.said().contains("Other.mp3"); }), "made while the editor is closed: the panel says where it is");
		s.open(one);
		check(s.exports("Long.mp3") && s.exporter().isBusy(), "asked again");
		s.window.reset(); // its window closes, then the application, in the middle of it
	}

	void low(const juce::File &root)
	{
		Finishing s(root);
		const auto one = played(s.folder, "Raga", 12.0);
		auto &places = s.app.processor->viewState();
		places.sequencer.store(true);
		places.keyboard.store(true);
		s.window->setSize(1500, 939);
		s.open(one);
		s.pick(s.card().loudnessMenu(), "Streaming");
		s.measured();
		frames(*s.window);
		shot(*s.window, "export-low");
		int covered = 0, outside = 0;
		auto *tools = findVisible<TakeTools>(*s.page(), [](const auto &) { return true; });
		for (auto *a : tools->getChildren())
			for (auto *b : tools->getChildren())
				covered += a != b && a->getBounds().intersects(b->getBounds());
		for (int height = s.card().getHeight(); height < 640; height += 30)
		{
			auto &card = s.card();
			card.setSize(TakeFinish::widthFor(height), height);
			for (auto *a : card.getChildren())
			{
				outside += a->isVisible() && !card.getLocalBounds().contains(a->getBounds());
				for (auto *b : card.getChildren())
					covered += a != b && a->isVisible() && b->isVisible() && a->getBounds().intersects(b->getBounds());
			}
		}
		std::printf("    the page is %d px high\n", s.page()->getHeight());
		check(covered == 0 && outside == 0, "from the least room to the most, nothing overlaps and nothing goes out");
	}
}

int main(int argc, char *argv[]) { return studio::play(argc, argv, {finishes, exports, meanwhile, low, draws}); }
