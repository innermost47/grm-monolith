// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/recording/TakeExportTest.h"
#include <cmath>
#include <cstdio>
#include <random>
#include "core/recording/TakeEdit.h"
#include "core/recording/TakeLibrary.h"
#include "core/recording/TakePlayer.h"
#include "core/recording/TakeStore.h"
#include "core/recording/TakeWriter.h"
#include "core/recording/finish/FinishedPeaks.h"
#include "core/recording/finish/FinishedTake.h"
#include "core/recording/finish/LoudnessMeter.h"
#include "core/recording/finish/TakeExporter.h"
#include "core/recording/finish/TakeLeveller.h"
#include "core/recording/finish/TakeMeasurer.h"

namespace grmtest
{
	using namespace instrument;
	namespace
	{
		constexpr double RATE = 48000.0, TURN = juce::MathConstants<double>::twoPi;
		using Sound = juce::AudioBuffer<float>;

		bool expect(bool condition, const char *what)
		{
			std::printf("    [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}
		bool near(double value, double wanted, double within) { return std::abs(value - wanted) <= within; }
		double amplitude(double dB) { return std::pow(10.0, dB / 20.0); }
		double dB(double value) { return 20.0 * std::log10(value + 1.0e-12); }

		// Strokes that ring, soft then strong, over a drone, with a little breath: what a take is made of.
		Sound phrase(double seconds, double rate = RATE)
		{
			const int frames = juce::roundToInt(seconds * rate);
			Sound made(2, frames);
			std::minstd_rand dice(7);
			for (int i = 0; i < frames; ++i)
			{
				const double t = i / rate, since = std::fmod(t, 0.4);
				const int stroke = static_cast<int>(t / 0.4);
				const double force = stroke % 5 == 0 ? 0.8 : 0.12 + 0.05 * (stroke % 3), pitch = 180.0 + 60.0 * (stroke % 7);
				const double breath = 0.002 * (2.0 * dice() / static_cast<double>(std::minstd_rand::max()) - 1.0);
				const double ring = force * std::exp(-9.0 * since) * (std::sin(TURN * pitch * t) + 0.4 * std::sin(TURN * 11.3 * pitch * t) * std::exp(-30.0 * since));
				made.setSample(0, i, static_cast<float>(0.7 * ring + 0.02 * std::sin(TURN * 110.0 * t) + breath));
				made.setSample(1, i, static_cast<float>(0.6 * ring + 0.02 * std::sin(TURN * 110.0 * t + 0.4) - breath));
			}
			return made;
		}

		juce::File write(const juce::File &file, const Sound &sound, int bits = 24, double rate = RATE)
		{
			std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream>(file);
			using Kind = juce::AudioFormatWriterOptions::SampleFormat;
			const auto writer = juce::WavAudioFormat().createWriterFor(out, juce::AudioFormatWriterOptions{}.withSampleRate(rate).withNumChannels(2).withBitsPerSample(bits).withSampleFormat(bits == 32 ? Kind::floatingPoint : Kind::integral));
			writer->writeFromAudioSampleBuffer(sound, 0, sound.getNumSamples());
			return file;
		}

		Sound read(const juce::File &file, double *rate = nullptr)
		{
			Sound all;
			std::unique_ptr<juce::AudioFormatReader> reader;
			if (file.hasFileExtension(".mp3"))
			{
#if JUCE_WINDOWS
				reader.reset(juce::WindowsMediaAudioFormat().createReaderFor(file.createInputStream().release(), true));
#elif JUCE_MAC
				reader.reset(juce::CoreAudioFormat().createReaderFor(file.createInputStream().release(), true));
#endif
			}
			else
				reader = TakeLibrary::reader(file);
			if (reader == nullptr)
				return all;
			if (rate != nullptr)
				*rate = reader->sampleRate;
			all.setSize(2, static_cast<int>(reader->lengthInSamples));
			reader->read(&all, 0, all.getNumSamples(), 0, true, true);
			return all;
		}

		std::pair<double, double> heard(const Sound &sound, double rate = RATE) // LUFS, dB
		{
			LoudnessMeter meter(rate);
			for (int at = 0; at < sound.getNumSamples(); at += 1000)
				meter.add(sound.getReadPointer(0, at), sound.getReadPointer(1, at), juce::jmin(1000, sound.getNumSamples() - at));
			return {meter.loudness(), meter.peak()};
		}

		// The furthest that two sounds are from each other, `late` frames apart.
		double apart(const Sound &one, const Sound &other, int late = 0)
		{
			double most = 0.0;
			for (int c = 0; c < 2; ++c)
				for (int i = 0; i < one.getNumSamples() && i + late < other.getNumSamples(); ++i)
					most = juce::jmax(most, std::abs(static_cast<double>(one.getSample(c, i)) - other.getSample(c, i + late)));
			return most;
		}

		// How alike two sounds are, 1 at the most, wherever the second begins.
		double likeness(const Sound &one, const Sound &other)
		{
			constexpr int FROM = 40000, LONG = 1500;
			double best = 0.0;
			for (int late = 0; late < 3000; ++late)
			{
				double both = 0.0, first = 0.0, second = 0.0;
				for (int i = FROM; i < FROM + LONG; ++i)
				{
					const double a = one.getSample(0, i), b = other.getSample(0, i + late);
					both += a * b;
					first += a * a;
					second += b * b;
				}
				best = juce::jmax(best, both / std::sqrt(first * second + 1.0e-30));
			}
			return best;
		}

		void tone(Sound &into, int from, int to, double pitch, double level, double phase, double rate)
		{
			for (int c = 0; c < 2; ++c)
				for (int i = from; i < to; ++i)
					into.setSample(c, i, static_cast<float>(level * std::sin(TURN * pitch * i / rate + phase)));
		}

		// The signals of EBU Tech 3341, and what a meter must say of them.
		bool standards()
		{
			bool ok = true;
			for (const double rate : {44100.0, 48000.0, 96000.0})
			{
				const int second = static_cast<int>(rate);
				Sound sound(2, 20 * second);
				tone(sound, 0, 20 * second, 1000.0, amplitude(-23.0), 0.0, rate);
				const auto usual = heard(sound, rate);
				sound.applyGain(static_cast<float>(amplitude(-10.0)));
				const auto soft = heard(sound, rate);
				Sound steps(2, 80 * second);
				tone(steps, 0, 10 * second, 1000.0, amplitude(-36.0), 0.0, rate);
				tone(steps, 10 * second, 70 * second, 1000.0, amplitude(-23.0), 0.0, rate);
				tone(steps, 70 * second, 80 * second, 1000.0, amplitude(-36.0), 0.0, rate);
				const auto gated = heard(steps, rate);
				Sound quarter(2, second);
				tone(quarter, 0, second, rate / 4.0, 0.5, juce::MathConstants<double>::pi / 4.0, rate); // its samples miss its top by 3 dB
				const auto top = heard(quarter, rate);
				std::printf("    at %.0f Hz: %.2f, %.2f, %.2f LUFS; a peak between the samples: %.2f dB\n", rate, usual.first, soft.first, gated.first, top.second);
				ok &= expect(near(usual.first, -23.0, 0.1) && near(soft.first, -33.0, 0.1), "a tone at -23, then at -33");
				ok &= expect(near(gated.first, -23.0, 0.1), "what is much softer than the rest does not count");
				ok &= expect(top.second <= -5.8 && top.second >= -6.4, "a peak between two samples is seen");
			}
			Sound nothing(2, 48000);
			nothing.clear();
			ok &= expect(heard(nothing).first == TakeLevels::SILENCE && heard(nothing).second == TakeLevels::SILENCE, "silence is silence");
			return ok;
		}

		Sound finished(Sound sound, const FinishSettings &settings, int block)
		{
			TakeFinisher finisher;
			finisher.prepare(RATE);
			finisher.set(settings, true);
			for (int at = 0; at < sound.getNumSamples(); at += block)
				finisher.process(sound.getWritePointer(0, at), sound.getWritePointer(1, at), juce::jmin(block, sound.getNumSamples() - at));
			return sound;
		}

		bool lastTouch()
		{
			bool ok = true;
			const auto music = phrase(6.0);
			TakeFinisher any;
			any.prepare(RATE);
			ok &= expect(apart(music, finished(music, {}, 333), any.latency()) == 0.0, "with nothing to do, nothing changes, to the last bit");
			const FinishSettings hard{0.7, -24.0, 18.0, -1.0};
			ok &= expect(apart(finished(music, hard, 64), finished(music, hard, 1000)) == 0.0, "whatever the blocks, it is the same");

			// Noise, clicks, a square: the worst for a ceiling.
			Sound worst(2, 48000);
			std::minstd_rand dice(3);
			for (int i = 0; i < worst.getNumSamples(); ++i)
				for (int c = 0; c < 2; ++c)
				{
					const double noise = 2.0 * dice() / static_cast<double>(std::minstd_rand::max()) - 1.0;
					worst.setSample(c, i, static_cast<float>(i < 16000 ? noise : i < 32000 ? (i % 4000 == 0 ? 1.0 : 0.01 * noise) : (i / 50 % 2 == 0 ? 0.9 : -0.9)));
				}
			for (const double gain : {0.0, 6.0, 24.0})
			{
				const auto top = heard(finished(worst, {0.0, -20.0, gain, -1.0}, 512)).second;
				std::printf("    noise, clicks and squares, +%.0f dB: they peak at %.2f dB\n", gain, top);
				ok &= expect(top <= -0.95, "never over its ceiling, between the samples either");
			}

			const auto steady = [](double level, double compress)
			{
				Sound sound(2, 48000);
				tone(sound, 0, 48000, 500.0, amplitude(level), 0.0, RATE);
				sound = finished(sound, {compress, -20.0, 0.0, FinishSettings::OPEN}, 512);
				return dB(sound.getRMSLevel(0, 24000, 24000) * std::sqrt(2.0)) - level;
			};
			std::printf("    compress at 25, 50, 100 %%: a sound at -6 dB moves by %.1f, %.1f, %.1f dB; one at -45 dB by %.2f dB\n", steady(-6.0, 0.25), steady(-6.0, 0.5), steady(-6.0, 1.0), steady(-45.0, 1.0));
			ok &= expect(steady(-6.0, 0.25) < -1.0 && steady(-6.0, 0.5) < steady(-6.0, 0.25) - 2.0 && steady(-6.0, 1.0) < steady(-6.0, 0.5) - 3.0 && near(steady(-45.0, 1.0), 0.0, 0.05), "the more it is turned, the closer what is strong comes to what is soft");

			// Every knob thrown from one end to the other, under a tone that has no edge of its own.
			Sound under(2, 96000);
			tone(under, 0, 96000, 100.0, 0.25, 0.0, RATE);
			TakeFinisher turned;
			turned.prepare(RATE);
			turned.set({}, true);
			std::uniform_real_distribution<double> part(0.0, 1.0);
			for (int at = 0; at < 96000; at += 480)
			{
				if (at % 4800 == 0 && at > 0)
					turned.set(part(dice) < 0.3 ? FinishSettings{} : FinishSettings{part(dice), -20.0 - 10.0 * part(dice), 14.0 * part(dice), -1.0}, false);
				turned.process(under.getWritePointer(0, at), under.getWritePointer(1, at), 480);
			}
			double bend = 0.0; // what is left when a smooth line is taken out: a click has no neighbours
			for (int i = 480; i < 95998; ++i) // after its own beginning
				bend = juce::jmax(bend, std::abs(under.getSample(0, i - 2) - 4.0 * under.getSample(0, i - 1) + 6.0 * under.getSample(0, i) - 4.0 * under.getSample(0, i + 1) + under.getSample(0, i + 2)));
			std::printf("    knobs thrown twenty times: %.6f off a smooth line at the most\n", bend);
			ok &= expect(bend < 0.002, "a knob that jumps is never heard as a click");
			return ok;
		}

		std::shared_ptr<const TakeProgram> whole(const Sound &sound)
		{
			TakeProgram all;
			all.parts.push_back({0, sound.getNumSamples(), false});
			return std::make_shared<const TakeProgram>(all);
		}
		const auto ALWAYS = [] { return true; };

		// The furthest that what is drawn is from what is heard, over stretches of that many frames.
		double drawn(const TakeRecipe &recipe, const Sound &played, const Sound &heard, int each)
		{
			double most = 0.0;
			int start = 0;
			const auto length = recipe.program->length();
			for (const auto &part : recipe.program->parts)
			{
				// Where two parts meet, one glides into the other: from close, what is drawn is each of them alone.
				const std::int64_t edge = each < 1024 && recipe.program->parts.size() > 1 ? 1024 : 0;
				for (auto from = (part.from + edge + each - 1) / each * each; !part.silent && from + each <= part.to - edge; from += each)
					for (int c = 0; c < 2; ++c)
					{
						const float bare = played.getMagnitude(c, static_cast<int>(from), each);
						const float shape = recipe.levels.shape != nullptr ? recipe.levels.shape->highest(c, from, from + each, bare) : bare * static_cast<float>(amplitude(recipe.levels.gain));
						double now = 0.0;
						bool faint = false; // so far down a fade, what is behind it is not told
						for (int i = 0; i < each; ++i)
						{
							const int at = start + static_cast<int>(from - part.from) + i;
							const double fade = recipe.program->fades.gain(at, length);
							faint |= fade < 0.05;
							now = juce::jmax(now, std::abs(heard.getSample(c, at)) / juce::jmax(0.05, fade));
						}
						most = !faint ? juce::jmax(most, std::abs(now - shape)) : most;
					}
				start += static_cast<int>(part.to - part.from);
			}
			return most;
		}

		// What the picture shows is what is heard: cut, faded, evened out and held under its ceiling.
		bool picture(const juce::File &folder)
		{
			bool ok = true;
			const auto music = phrase(12.0);
			const auto take = write(folder.getChildFile("drawn.wav"), music);
			TakeProgram cut;
			cut.parts = {{8192, 200000, false}, {200000, 220000, true}, {300000, 500000, false}};
			cut.fades = {30000, 50000};
			for (const auto &program : {whole(music), std::shared_ptr<const TakeProgram>(std::make_shared<const TakeProgram>(cut))})
				for (const auto &polish : {TakePolish{0.0, TakeLoudness::Broadcast}, TakePolish{0.7, TakeLoudness::AsPlayed}, TakePolish{0.0, TakeLoudness::Streaming}, TakePolish{0.6, TakeLoudness::Streaming}})
				{
					TakeRecipe recipe{take, program, polish, {}};
					recipe.levels = TakeLeveller::find(recipe, ALWAYS);
					FinishedTake made(TakeLibrary::reader(take), program, RATE, FinishSettings::of(polish, recipe.levels));
					Sound sound(2, static_cast<int>(program->length()));
					made.read(sound, sound.getNumSamples());
					const double wide = drawn(recipe, music, sound, 2048), close = juce::jmax(drawn(recipe, music, sound, 64), drawn(recipe, music, sound, 16));
					auto again = recipe;
					again.levels.shape = nullptr;
					again.levels.drawn = false;
					again.levels = TakeLeveller::find(again, ALWAYS);
					std::printf("    compress %2.0f %%, %s: %.4f away from afar, %.4f from close\n", 100.0 * polish.compress, goalOf(polish.loudness).name, wide, close);
					ok &= expect(recipe.levels.drawn && wide < 0.002 && close < 0.03, "the picture is as high as what is heard");
					ok &= expect(again.levels.gain == recipe.levels.gain && std::abs(drawn(again, music, sound, 2048) - wide) < 0.002, "opened again, only its picture is looked for: it is the same");
				}
			return ok;
		}

		bool loudness(const juce::File &folder)
		{
			bool ok = true;
			const auto music = phrase(12.0);
			const auto take = write(folder.getChildFile("loud.wav"), music);
			const auto own = heard(music);
			for (const double compress : {0.0, 0.5, 1.0})
				for (int goal = 0; goal < static_cast<int>(TakeLoudness::Count); ++goal)
				{
					TakeRecipe recipe{take, whole(music), {compress, static_cast<TakeLoudness>(goal)}, {}};
					recipe.levels = TakeLeveller::find(recipe, ALWAYS);
					const double wanted = goal == 0 ? own.first : goalOf(recipe.polish.loudness).lufs;
					FinishedTake made(TakeLibrary::reader(take), recipe.program, RATE, FinishSettings::of(recipe.polish, recipe.levels));
					Sound sound(2, music.getNumSamples() + 100);
					const int frames = made.read(sound, sound.getNumSamples());
					sound.setSize(2, frames, true);
					const auto now = heard(sound);
					std::printf("    compress %3.0f %%, %-22s %.2f to %.2f LUFS, peak %.2f dB, gain %.1f dB\n", 100.0 * compress, goalOf(recipe.polish.loudness).name, recipe.levels.before, now.first, now.second, recipe.levels.gain);
					ok &= expect(recipe.levels.known && near(recipe.levels.before, own.first, 0.02) && near(now.first, wanted, 0.1) && now.second <= (recipe.polish.isNone() ? own.second + 0.01 : -0.95) && frames == music.getNumSamples(), "it is as loud as was asked, under its ceiling, and as long");
					ok &= expect(near(now.first, recipe.levels.after, 0.02) && near(now.second, recipe.levels.peak, 0.05), "and what is written of it is what it is");
				}
			Sound nothing(2, 48000);
			nothing.clear();
			const auto silence = TakeLeveller::find({write(folder.getChildFile("silence.wav"), nothing), whole(nothing), {1.0, TakeLoudness::Streaming}, {}}, ALWAYS);
			ok &= expect(silence.known && silence.gain == 0.0, "nothing is not made louder");
			const auto lost = TakeLeveller::find({folder.getChildFile("nowhere.wav"), whole(nothing), {}, {}}, ALWAYS);
			ok &= expect(!lost.known, "a take that is gone has no loudness");
			return ok;
		}

		bool settle(TakeExporter &exporter)
		{
			for (int i = 0; i < 4000 && exporter.isBusy(); ++i)
				juce::Thread::sleep(5);
			return !exporter.isBusy();
		}

		bool files(const juce::File &folder)
		{
			bool ok = true;
			juce::PropertySet settings;
			TakeExporter exporter(settings);
			const auto music = phrase(2.5);
			const auto take = write(folder.getChildFile("music.wav"), music);
			const auto source = read(take); // as 24 bits hold it
			const TakeRecipe bare{take, whole(music), {}, {}};
			const auto name = juce::String::fromUTF8("\xc3\x89t\xc3\xa9 \xe6\x97\xa5\xe6\x9c\xac");
			ok &= expect(exporter.format().kind == ExportKind::Wav && exporter.format().its().bits == 24 && exporter.format().rate == 0.0, "the first time: WAV, 24 bits, as recorded");
			for (int kind = 0; kind < static_cast<int>(ExportKind::Count); ++kind)
			{
				const auto &look = lookOf(static_cast<ExportKind>(kind));
				for (int quality = 0; quality < static_cast<int>(look.qualities.size()); ++quality)
					for (const double rate : {0.0, 44100.0, 48000.0, 88200.0, 96000.0})
					{
						const ExportFormat format{static_cast<ExportKind>(kind), quality, rate};
						if (rate > 0.0 && (!ExportFormat::holds(format.kind, rate) || (quality > 0 && rate != 44100.0)))
							continue;
						exporter.choose(format);
						const auto target = folder.getChildFile(name + juce::String(look.extension));
						const bool made = exporter.start(bare, target) && settle(exporter) && exporter.isMade() && exporter.problem().isEmpty();
						double at = 0.0;
						const auto back = read(target, &at);
						const double wanted = format.rateFor(RATE);
						const auto what = juce::String(look.name) + ", " + look.qualities[static_cast<std::size_t>(quality)].name + ", " + juce::String(wanted);
						if (format.kind == ExportKind::Mp3 && back.getNumSamples() == 0)
						{
							ok &= expect(made && target.getSize() > 1000, (what + ": made (nothing reads it here)").toRawUTF8());
							continue;
						}
						const auto now = heard(back, at), was = heard(source);
						const bool lossless = format.its().bits > 0, same = wanted == RATE;
						const int length = juce::roundToInt(music.getNumSamples() * wanted / RATE);
						bool right = made && at == wanted && near(now.first, was.first, lossless ? 0.05 : 0.5);
						right &= lossless ? back.getNumSamples() == length : back.getNumSamples() >= length && back.getNumSamples() - length < 4000 && (!same || likeness(source, back) > 0.99); // Windows leaves the edges that an MP3 says to leave out
						if (lossless && same)
							right &= apart(source, back) <= (format.its().bits == 16 ? 2.01 / 32768.0 : 0.0);
						if (!right)
							std::printf("    %d frames for %d, %.2f LUFS for %.2f, %.6f apart, \"%s\"\n", back.getNumSamples(), length, now.first, was.first, apart(source, back), exporter.problem().toRawUTF8());
						ok &= expect(right, what.toRawUTF8());
					}
			}
			ok &= expect(folder.findChildFiles(juce::File::findFiles, false, "*temp*").isEmpty(), "and nothing else is left in the folder");
			ok &= expect(TakeExporter(settings).format().kind == ExportKind::Ogg, "what was chosen stays chosen");

			// Sixteen bits: what is lost is an even noise, not an echo of the music.
			Sound faint(2, 48000);
			tone(faint, 0, 48000, 1000.0, 0.4 / 32768.0, 0.0, RATE); // under half a step: without the noise, nothing would be left
			const auto soft = write(folder.getChildFile("faint.wav"), faint);
			exporter.choose({ExportKind::Wav, 0, 0.0});
			exporter.start({soft, whole(faint), {}, {}}, folder.getChildFile("faint 16.wav"));
			settle(exporter);
			const auto grains = read(folder.getChildFile("faint 16.wav"));
			double follows = 0.0;
			for (int i = 0; i < grains.getNumSamples(); ++i)
				follows += grains.getSample(0, i) * std::sin(TURN * 1000.0 * i / RATE) * 2.0 / grains.getNumSamples();
			std::printf("    a tone of 0.40 step, on 16 bits: %.2f step, under %.2f step of noise\n", follows * 32768.0, grains.getRMSLevel(0, 0, 48000) * 32768.0);
			ok &= expect(near(follows * 32768.0, 0.4, 0.03) && grains.getRMSLevel(0, 0, 48000) * 32768.0 < 0.75, "on 16 bits, what is softer than a step is still there");
			exporter.start({folder.getChildFile("faint 16.wav"), whole(faint), {}, {}}, folder.getChildFile("again.wav"));
			settle(exporter);
			ok &= expect(apart(grains, read(folder.getChildFile("again.wav"))) == 0.0, "and what already has 16 bits is copied as it is");

			// Louder than the full scale: a floating file keeps it, the others hold it back without breaking it.
			auto hot = phrase(2.0);
			hot.applyGain(4.0f);
			const auto over = write(folder.getChildFile("hot.wav"), hot, 32);
			for (const int quality : {1, 2})
			{
				exporter.choose({ExportKind::Wav, quality, 0.0});
				exporter.start({over, whole(hot), {}, {}}, folder.getChildFile("hot out.wav"));
				settle(exporter);
				const auto back = read(folder.getChildFile("hot out.wav"));
				ok &= quality == 2 ? expect(apart(hot, back) == 0.0, "32 bits floating: over the full scale, it is kept") : expect(back.getMagnitude(0, back.getNumSamples()) <= 1.0f && back.getMagnitude(0, back.getNumSamples()) > 0.98f && heard(back).first > heard(hot).first - 6.0, "24 bits: it is held at the full scale");
			}
			return ok;
		}

		// What is cut, faded, evened out: what is heard by the ear is what the file holds.
		bool asHeard(const juce::File &folder)
		{
			bool ok = true;
			const auto music = phrase(6.0);
			const auto take = write(folder.getChildFile("edited.wav"), music);
			TakeEdit edit(music.getNumSamples());
			edit.cut({60000, 90000});
			edit.silence({150000, 160000});
			edit.fade({9600, 24000});
			edit.polish({0.6, TakeLoudness::Streaming});
			TakeRecipe recipe{take, std::make_shared<const TakeProgram>(edit.program(false)), edit.polish(), {}};
			juce::PropertySet settings;
			TakeExporter exporter(settings);
			exporter.choose({ExportKind::Wav, 2, 0.0});
			exporter.start(recipe, folder.getChildFile("as heard.wav")); // its loudness is not known: it is measured first
			ok &= expect(settle(exporter) && exporter.isMade(), "a take whose loudness is not known yet is measured on the way");
			const auto file = read(folder.getChildFile("as heard.wav"));
			ok &= expect(file.getNumSamples() == edit.heard() && near(heard(file).first, -14.0, 0.1) && heard(file).second <= -0.95, "as long as what is heard, as loud as was asked");

			recipe.levels = TakeLeveller::find(recipe, ALWAYS);
			TakePlayer player;
			player.prepare(RATE);
			player.play(take, recipe.program, 0, FinishSettings::of(recipe.polish, recipe.levels));
			Sound ear(2, file.getNumSamples() + 48000);
			ear.clear();
			int at = 0;
			for (; at + 480 <= ear.getNumSamples(); at += 480)
			{
				player.render(ear.getWritePointer(0, at), ear.getWritePointer(1, at), 480);
				juce::Thread::sleep(1);
			}
			int first = 0;
			while (first < ear.getNumSamples() && ear.getSample(0, first) == 0.0f)
				++first;
			int start = 0;
			while (start < file.getNumSamples() && file.getSample(0, start) == 0.0f)
				++start;
			// The fade hides its very first frames: the place is the one where they agree.
			double best = 1.0;
			for (int late = juce::jmax(0, first - start - 300); late < first - start + 300; ++late)
			{
				double most = 0.0;
				for (int i = 30000; i < 30200 && i + late < ear.getNumSamples(); ++i)
					most = juce::jmax(most, std::abs(static_cast<double>(file.getSample(0, i)) - ear.getSample(0, i + late)));
				if (most < best)
				{
					best = most;
					first = late;
				}
			}
			double most = 0.0;
			for (int i = 1000; i < file.getNumSamples() - 1000 && i + first < ear.getNumSamples(); ++i)
				most = juce::jmax(most, std::abs(static_cast<double>(file.getSample(1, i)) - ear.getSample(1, i + first)));
			std::printf("    heard and exported: %.7f apart at the most\n", most);
			ok &= expect(most < 1.0e-6, "what was heard is what was exported");
			return ok;
		}

		bool accidents(const juce::File &folder)
		{
			bool ok = true;
			const auto music = phrase(20.0);
			const auto take = write(folder.getChildFile("long.wav"), music);
			const TakeRecipe recipe{take, whole(music), {}, {}};
			const auto target = folder.getChildFile("kept.mp3");
			target.replaceWithText("what stood there");
			juce::PropertySet settings;
			TakeExporter exporter(settings);
			exporter.choose({ExportKind::Mp3, 0, 0.0});
			const auto untouched = [&] { return target.loadFileAsString() == "what stood there" && folder.findChildFiles(juce::File::findFiles, false, "*temp*").isEmpty(); };
			exporter.start(recipe, target);
			ok &= expect(!exporter.start(recipe, folder.getChildFile("other.mp3")) && exporter.holds(take), "one at a time");
			for (int i = 0; i < 2000 && exporter.progress() < 0.1; ++i)
				juce::Thread::sleep(1);
			exporter.stop();
			settle(exporter);
			ok &= expect(!exporter.isMade() && exporter.problem().isEmpty() && exporter.progress() < 1.0 && untouched(), "stopped, nothing is left of it, and the file that stood there is still there");
			ok &= expect(!exporter.start(recipe, take) && exporter.problem().isNotEmpty() && apart(read(take), music) < 1.0e-6, "a take is never written over");
			const auto free = TakeWriter::keptFree.exchange(std::numeric_limits<std::int64_t>::max());
			exporter.start(recipe, target);
			settle(exporter);
			TakeWriter::keptFree.store(free);
			ok &= expect(!exporter.isMade() && exporter.problem().contains("full") && untouched(), "a full disk is said, and nothing is broken");
			exporter.start({folder.getChildFile("gone.wav"), recipe.program, {}, {}}, target);
			settle(exporter);
			ok &= expect(!exporter.isMade() && exporter.problem().contains("read") && untouched(), "a take that is gone too");
			exporter.start(recipe, target);
			settle(exporter);
			ok &= expect(exporter.isMade() && exporter.problem().isEmpty() && target.getSize() > 700000, "asked again, it takes its place");
			{
				TakeExporter leaving(settings);
				leaving.start(recipe, folder.getChildFile("leaving.mp3"));
			}
			ok &= expect(!folder.getChildFile("leaving.mp3").exists() && folder.findChildFiles(juce::File::findFiles, false, "*temp*").isEmpty(), "the application closes meanwhile: nothing is left half made");

			// Measured on the side, and kept with the take.
			TakeEdit edit(music.getNumSamples());
			edit.polish({0.3, TakeLoudness::Soft});
			TakeStore::write(take, edit.frames(), {{}, edit.state(), {}});
			TakeMeasurer measurer;
			TakeRecipe touched{take, whole(music), edit.polish(), {}};
			touched.polish.compress = 0.9;
			auto other = edit.state();
			other.polish.compress = 0.9;
			measurer.ask(touched, other);
			touched.polish.compress = 0.3;
			measurer.ask(touched, edit.state());
			std::optional<TakeMeasurer::Answer> found;
			for (int i = 0; i < 4000 && !(found = measurer.answer()); ++i)
				juce::Thread::sleep(5);
			ok &= expect(found && found->shape == edit.state() && near(found->levels.after, -16.0, 0.1), "asked twice, only the last answer comes");
			TakeStore::level(take, found->shape, found->levels);
			const auto notes = TakeStore::read(take, edit.frames());
			ok &= expect(notes.shape == edit.state() && notes.levels.known && near(notes.levels.gain, found->levels.gain, 1.0e-6), "it is found again with the take");
			measurer.ask(touched, edit.state());
			measurer.forget(take);
			ok &= expect(take.moveFileTo(folder.getChildFile("moved.wav")) && !measurer.answer(), "forgotten, its file is free");
			return ok;
		}
	}

	bool TakeExportTest::run()
	{
		const auto folder = juce::File::createTempFile("exports");
		folder.createDirectory();
		bool ok = true;
		const auto began = juce::Time::getMillisecondCounterHiRes();
		const auto say = [&](const char *what) { std::printf("  %s  [%.1f s]\n", what, 0.001 * (juce::Time::getMillisecondCounterHiRes() - began)); };
		say("the standards");
		ok &= standards();
		say("the last touch");
		ok &= lastTouch();
		say("the loudness");
		ok &= loudness(folder);
		say("the picture");
		ok &= picture(folder);
		say("the files");
		ok &= files(folder);
		say("what is heard");
		ok &= asHeard(folder);
		say("accidents");
		ok &= accidents(folder);
		say("done");
		folder.deleteRecursively();
		return ok;
	}
}
