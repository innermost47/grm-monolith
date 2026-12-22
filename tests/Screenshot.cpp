// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/PhraseEdit.h"
#include "support/EditorHarness.hpp"
#include "widgets/PhraseCanvas.h"
#include <cstdio>

// Draws the picture of the README: a sitar phrase over tabla steps, in the real editor.  GrmScreenshot <file.png>
int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	if (argc != 2)
	{
		std::printf("usage: GrmScreenshot <file.png>\n");
		return 1;
	}
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	const auto folder = juce::File::createTempFile("grm-screenshot");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	for (int i = 0; i < processor->getNumPrograms(); ++i)
		if (processor->getProgramName(i) == "Factory / Sitar and Tabla")
			processor->edits().choosePreset(i);

	auto &data = processor->getSequencerData();
	const auto steps = [&data](int track, std::initializer_list<std::pair<int, int>> strokes)
	{
		for (const auto &[step, note] : strokes)
		{
			auto &s = data.steps(track)[static_cast<std::size_t>(step)];
			s.gate.store(true);
			s.note.store(note);
			s.velocity.store(step % 4 == 0 ? 0.9f : 0.6f);
		}
	};
	steps(2, {{0, 38}, {3, 40}, {6, 38}, {8, 41}, {11, 40}, {14, 43}});
	steps(3, {{0, 36}, {4, 37}, {8, 36}, {10, 36}, {12, 37}});
	instrument::Phrase phrase;
	instrument::PhraseEdit::resize(phrase, 16.0);
	phrase.enabled = phrase.loop = true;
	phrase.loopEnd = 16.0;
	phrase.notes = {{0.0, 3.0, 60, 0.8f}, {3.0, 1.0, 62, 0.7f}, {4.0, 3.5, 64, 0.9f}, {8.0, 2.0, 67, 0.8f}, {10.0, 2.0, 64, 0.7f}, {12.0, 4.0, 60, 0.8f}};
	phrase.curve(instrument::LfoForce) = {{0.0, 0.3f, 0.4f}, {4.0, 0.8f}, {7.0, 0.4f, -0.5f}, {10.0, 0.9f}, {13.0, 0.35f}, {16.0, 0.3f}};
	phrase.arrange();
	data.phrases.set(0, 0, phrase);

	GrmMonolithPluginEditor editor(*processor);
	editor.setSize(1560, 822);
	for (int i = 0; i < 20; ++i)
		flushChanges();
	const auto image = editor.createComponentSnapshot(editor.getLocalBounds(), true, 1.0f);
	juce::MemoryOutputStream png;
	const auto file = juce::File::getCurrentWorkingDirectory().getChildFile(juce::String(argv[1]));
	const bool ok = juce::PNGImageFormat().writeImageToStream(image, png) && file.replaceWithData(png.getData(), png.getDataSize());
	folder.deleteRecursively();
	return ok ? 0 : 1;
}
