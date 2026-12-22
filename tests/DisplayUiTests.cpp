// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "StandaloneDisplay.hpp"
#include "WorkAreaWindow.h"
#include "style/IconLibrary.h"
#include "support/EditorHarness.hpp"
#include <cstdio>

int main()
{
    using namespace grmtest::editor;
    juce::ScopedJuceInitialiser_GUI runtime;
    const auto &icons = IconLibrary::getInstance();
    if (!icons.isLoaded(ui::IconId::enterFullscreen) || !icons.isLoaded(ui::IconId::leaveFullscreen))
        return 1;
    const auto screenButton = [](juce::Component &view)
    {
        return findVisible<IconButton>(view, [](const IconButton &item)
        {
            const auto icon = item.getShownIcon();
            return icon == ui::IconId::enterFullscreen || icon == ui::IconId::leaveFullscreen;
        });
    };
    const bool capture = juce::SystemStats::getEnvironmentVariable("GRM_DISPLAY_PREVIEW", "") == "1";
    const auto sizeFile = juce::File::createTempFile("xml");
    for (int pass = 0; pass < 2; ++pass)
    {
        juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
        auto hosted = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("display-host"));
        GrmMonolithPluginEditor view(*hosted, sizeFile);
        if (pass == 0)
            view.setSize(1375, 756);
        else if (view.getWidth() != 1375 || view.getHeight() != 756 || screenButton(view))
            return 1;
    }
    if (!sizeFile.deleteFile()) return 1;
    juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
    auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("display-test"));
    GrmMonolithPluginEditor editor(*processor);
    bool ok = true;
    set(processor->getAPVTS(), "m1_exciter", instrument::ExciterPluck);
    flushChanges();
    auto *canvas = named<juce::Component>(editor, "Monolith content");
    auto *pluck = button(editor, "Pluck");
    if (!canvas || !pluck) return 1;
    const auto referenceControl = canvas->getLocalArea(pluck, pluck->getLocalBounds());

    for (auto size : {juce::Point<int>(800, 450), {1280, 720}, {1920, 1080}, {2560, 1440}, {2880, 1550}, {1646, 886}, {3440, 1440}})
    {
        editor.setSize(size.x, size.y);
        // The same physical monitor exposes fewer logical pixels at 175%.
        // Both views must retain precisely the same internal composition.
        ok &= canvas->getLocalBounds() == juce::Rectangle<int>(0, 0, 1560, 822);
        ok &= canvas->getLocalArea(pluck, pluck->getLocalBounds()) == referenceControl;
        const auto transform = canvas->getTransform();
        ok &= std::abs(transform.mat00 - transform.mat11) < 1e-6f;
        const float expected = std::min(size.x / 1560.0f, size.y / 822.0f);
        ok &= std::abs(transform.mat00 - expected) < 1e-6f;
        const auto onScreen = editor.getLocalArea(canvas, canvas->getLocalBounds());
        ok &= editor.getLocalBounds().expanded(1).contains(onScreen);
        ok &= std::abs(onScreen.getCentreX() - size.x / 2) <= 1;
        ok &= onScreen.getY() == 0;
        std::printf("canvas %s control %s vs %s scale %.6f/%.6f expected %.6f screen %s\n",
            canvas->getBounds().toString().toRawUTF8(),
            canvas->getLocalArea(pluck, pluck->getLocalBounds()).toString().toRawUTF8(),
            referenceControl.toString().toRawUTF8(), transform.mat00,transform.mat11,expected,
            onScreen.toString().toRawUTF8());
        const auto bar = editor.createComponentSnapshot(editor.getLocalBounds());
        const auto point = editor.getLocalPoint(canvas, juce::Point<int>(500, 15));
        ok &= bar.getPixelAt(point.x, point.y) == juce::Colour(ui::defaultPalette.charcoal);
        auto *action = button(editor, "Body");
        // The LFO also has a Body tab. Open the module's pluck dialog instead.
        set(processor->getAPVTS(), "m1_exciter", instrument::ExciterPluck);
        flushChanges();
        action = button(editor, "Pluck");
        if (!action) return 1;
        ok &= editor.getLocalBounds().contains(editor.getLocalArea(action, action->getLocalBounds()));
        action->onClick();
        auto *done = button(editor, "Done");
        auto *tool = named<juce::ComboBox>(editor, "Pluck Tool");
        if (!done || !tool) return 1;
        ok &= editor.getLocalBounds().contains(editor.getLocalArea(done, done->getLocalBounds()));
        tool->setSelectedId(4, juce::sendNotificationSync);
        flushChanges();
        ok &= processor->getAPVTS().getRawParameterValue("m1_pluck_tool")->load() == 3;
        done->onClick();
        std::printf("%d x %d %s\n",size.x,size.y,ok ? "PASS" : "FAIL");
    }
    // Every note of the scale has its knob in view: C at the bottom, B at the top, written to the parameter.
    if (auto *strip = findVisible<TemperamentStrip>(editor, [](const auto &) { return true; }))
    {
        const auto view = canvas->getLocalBounds();
        int below = view.getBottom();
        for (int i = 0; i < instrument::OCTAVE_SEMITONES; ++i)
        {
            const auto &knob = *strip->all()[static_cast<size_t>(i)];
            const auto bounds = canvas->getLocalArea(&knob, knob.getLocalBounds());
            ok &= view.contains(bounds) && bounds.getBottom() <= below && !bounds.isEmpty();
            below = bounds.getY();
            strip->all()[static_cast<size_t>(i)]->getSlider().setValue(0.5 * (i % 5) - 1.0, juce::sendNotificationSync);
            ok &= std::abs(processor->getAPVTS().getRawParameterValue(instrument::temperament::commaId(i))->load() - (0.5f * (i % 5) - 1.0f)) < 1e-4f;
        }
        std::printf("scale strip %s\n", ok ? "PASS" : "FAIL");
    }
    else
        ok = false;
    const auto scenePath = juce::SystemStats::getEnvironmentVariable("GRM_EDITOR_PNG", "");
    if (scenePath.isNotEmpty())
    {
        editor.setSize(1560, 822);
        juce::MemoryOutputStream png;
        juce::PNGImageFormat().writeImageToStream(editor.createComponentSnapshot(editor.getLocalBounds()), png);
        juce::File(scenePath).replaceWithData(png.getData(), png.getDataSize());
    }
    juce::DocumentWindow window("Display test", juce::Colours::black, juce::DocumentWindow::allButtons);
    window.setContentNonOwned(&editor, true);
    window.setVisible(true);
    auto fitsDisplay = [&](const juce::DocumentWindow &window)
    {
        if (window.isFullScreen())
        {
            const auto occupied = editor.getLocalArea(canvas, canvas->getLocalBounds());
            const auto transform = canvas->getTransform();
            if (occupied.getX() != 0 || std::abs(occupied.getRight() - editor.getWidth()) > 1
                || occupied.getBottom() > editor.getHeight() + 1 || std::abs(transform.mat00 - transform.mat11) > 1e-6f)
                return false;
        }
#if JUCE_WINDOWS
        const auto bounds = window.getScreenBounds();
        const auto area = juce::Desktop::getInstance().getDisplays().getDisplayForRect(bounds)->userArea;
        std::printf("Window %s work area %s\n", bounds.toString().toRawUTF8(), area.toString().toRawUTF8());
        return window.isFullScreen() ? bounds == area : area.contains(bounds);
#else
        return true;
#endif
    };
#if JUCE_WINDOWS
    window.setBounds(juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea.translated(0, 60));
    standaloneDisplay::fitWorkArea(window);
    ok &= fitsDisplay(window);
#endif
    window.setBounds(40, 50, 900, 520);
    const auto previous = window.getBounds();
    juce::PropertySet normal, full;
    standaloneDisplay::save(window, normal);
    auto *screen = screenButton(editor);
    if (!screen || screen->getShownIcon() != ui::IconId::enterFullscreen) return 1;
    const auto normalTip = screen->getTooltip();
    screen->onClick();
    ok &= window.isFullScreen() && screen->getShownIcon() == ui::IconId::leaveFullscreen;
    ok &= screen->getTooltip().contains("Esc");
    screen->onClick();
    ok &= !window.isFullScreen() && screen->getShownIcon() == ui::IconId::enterFullscreen;
    ok &= window.getBounds() == previous;
    window.setBounds(80, 65, 960, 550);
    const auto resized = window.getBounds();
    ok &= editor.keyPressed(juce::KeyPress(juce::KeyPress::F11Key));
    flushChanges();
    ok &= window.isFullScreen() && fitsDisplay(window);
    ok &= screen->getShownIcon() == ui::IconId::leaveFullscreen;
    standaloneDisplay::save(window, full);
    ok &= full.getBoolValue(standaloneDisplay::fullScreenKey);
    screen->onClick();
    ok &= window.getBounds() == resized;
    window.setBounds(100, 100, 700, 400);
    standaloneDisplay::restore(window, normal);
    ok &= window.getBounds() == previous;
    ok &= screen->getShownIcon() == ui::IconId::enterFullscreen;
    standaloneDisplay::restore(window, full);
    flushChanges();
    ok &= window.isFullScreen() && fitsDisplay(window);
    ok &= screen->getShownIcon() == ui::IconId::leaveFullscreen;
    if (capture)
        ok &= preview(window, "build/display-work-area.png");
    ok &= editor.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
    flushChanges();
    ok &= !window.isFullScreen() && window.getBounds() == resized;
    ok &= screen->getShownIcon() == ui::IconId::enterFullscreen && screen->getTooltip() == normalTip;
    ok &= canvas->getWidth() == 1560;
    window.setVisible(false);
    window.clearContentComponent();
    // The standalone window's own title bar: nothing to maximise with, so Windows needs the declared style.
    WorkAreaWindow<juce::DocumentWindow> reopened("Reopened", juce::Colours::black,
        juce::DocumentWindow::minimiseButton | juce::DocumentWindow::closeButton);
    reopened.setContentNonOwned(&editor, true);
    reopened.setResizable(true, false);
    reopened.setVisible(true);
    standaloneDisplay::restore(reopened, full);
    flushChanges();
    ok &= reopened.isFullScreen() && fitsDisplay(reopened);
    screen->onClick();
    flushChanges();
    ok &= !reopened.isFullScreen() && reopened.getBounds() == resized;
#if JUCE_WINDOWS
    const auto work = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
    juce::PropertySet legacy;
    for (const bool maximised : {false, true})
    {
        legacy.setValue(standaloneDisplay::windowStateKey, (maximised ? "fs " : "") + work.toString());
        standaloneDisplay::restore(reopened, legacy);
        ok &= reopened.isFullScreen() == maximised;
        if (maximised) screen->onClick();
        ok &= reopened.getBounds() == resized.withCentre(work.getCentre());
    }
#endif
    reopened.setVisible(false);
    reopened.clearContentComponent();
    editor.setSize(1280, 720);
    // Capture only when explicitly requested, after all checks.
    if (capture)
    {
        editor.setSize(2880, 1550);
        ok &= preview(editor, "build/display-fixed-100.png");
        editor.setSize(1646, 886);
        ok &= preview(editor, "build/display-fixed-175.png");
    }
    std::printf("Fullscreen, escape and restored bounds %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
