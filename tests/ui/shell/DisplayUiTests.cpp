// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "StandaloneDisplay.hpp"
#include "WorkAreaWindow.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "style/IconLibrary.h"
#include "support/stage/EditorHarness.hpp"
#include <cstdio>

int main()
{
    using namespace grmtest::editor;
    juce::ScopedJuceInitialiser_GUI runtime;
    const auto &icons = IconLibrary::getInstance();
    if (!icons.isLoaded(ui::IconId::enterFullscreen) || !icons.isLoaded(ui::IconId::leaveFullscreen))
        return missing(__LINE__);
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
            return missing(__LINE__);
    }
    if (!sizeFile.deleteFile()) return missing(__LINE__);
    juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
    auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("display-test"));
    GrmMonolithPluginEditor editor(*processor);
    bool ok = true;
    set(processor->getAPVTS(), "m1_exciter", instrument::ExciterPluck);
    flushChanges();
    auto *canvas = named<juce::Component>(editor, "Monolith content");
    auto *pluck = button(editor, "Pluck");
    if (!canvas || !pluck) return missing(__LINE__);
    const auto referenceControl = canvas->getLocalArea(pluck, pluck->getLocalBounds());

    for (auto size : {juce::Point<int>(800, 450), {1280, 720}, {1920, 1080}, {2560, 1440}, {2880, 1550}, {1646, 886}, {3440, 1440}})
    {
        editor.setSize(size.x, size.y);
        // The same physical monitor exposes fewer logical pixels at 175%.
        // Both views must retain precisely the same internal composition.
        ok &= held(canvas->getLocalBounds() == juce::Rectangle<int>(0, 0, Desk::WIDTH, Desk::HEIGHT), __LINE__);
        ok &= held(canvas->getLocalArea(pluck, pluck->getLocalBounds()) == referenceControl, __LINE__);
        const auto transform = canvas->getTransform();
        ok &= held(std::abs(transform.mat00 - transform.mat11) < 1e-6f, __LINE__);
        const float expected = std::min(size.x / static_cast<float>(Desk::WIDTH), size.y / static_cast<float>(Desk::HEIGHT));
        ok &= held(std::abs(transform.mat00 - expected) < 1e-6f, __LINE__);
        const auto onScreen = editor.getLocalArea(canvas, canvas->getLocalBounds());
        ok &= held(editor.getLocalBounds().expanded(1).contains(onScreen), __LINE__);
        ok &= held(std::abs(onScreen.getCentreX() - size.x / 2) <= 1, __LINE__);
        ok &= held(onScreen.getY() == 0, __LINE__);
        std::printf("canvas %s control %s vs %s scale %.6f/%.6f expected %.6f screen %s\n",
            canvas->getBounds().toString().toRawUTF8(),
            canvas->getLocalArea(pluck, pluck->getLocalBounds()).toString().toRawUTF8(),
            referenceControl.toString().toRawUTF8(), transform.mat00,transform.mat11,expected,
            onScreen.toString().toRawUTF8());
        set(processor->getAPVTS(), "m1_exciter", instrument::ExciterPluck);
        flushChanges();
        auto *action = button(editor, "Pluck");
        if (!action) return missing(__LINE__);
        ok &= held(editor.getLocalBounds().contains(editor.getLocalArea(action, action->getLocalBounds())), __LINE__);
        action->onClick();
        auto *tool = control<ParamMenu>(editor, "m1_pluck_tool");
        if (!tool) return missing(__LINE__);
        ok &= held(editor.getLocalBounds().contains(editor.getLocalArea(tool, tool->getLocalBounds())), __LINE__);
        tool->choose(3);
        flushChanges();
        ok &= held(processor->getAPVTS().getRawParameterValue("m1_pluck_tool")->load() == 3, __LINE__);
        showView(*processor, editor, instrument::MainView::Overview);
        pluck = button(editor, "Pluck"); // the page was made again
        if (!pluck) return missing(__LINE__);
        std::printf("%d x %d %s\n",size.x,size.y,ok ? "PASS" : "FAIL");
    }
    // Every note of the scale has its knob in view: C at the bottom, B at the top, written to the parameter.
    if (auto *strip = named<TuningColumn>(editor, "Tuning"))
    {
        const auto view = canvas->getLocalBounds();
        int below = view.getBottom();
        for (int i = 0; i < instrument::OCTAVE_SEMITONES; ++i)
        {
            const auto id = "m1_" + instrument::temperament::degreeId(i);
            auto *found = named<juce::Slider>(*strip, id);
            if (!found) return missing(__LINE__);
            auto &knob = *found;
            const auto bounds = canvas->getLocalArea(&knob, knob.getLocalBounds());
            ok &= held(view.contains(bounds) && bounds.getBottom() <= below && !bounds.isEmpty(), __LINE__);
            below = bounds.getY();
            knob.setValue(0.5 * (i % 5) - 1.0, juce::sendNotificationSync);
            ok &= held(std::abs(processor->getAPVTS().getRawParameterValue(id)->load() - (0.5f * (i % 5) - 1.0f)) < 1e-4f, __LINE__);
        }
        std::printf("scale strip %s\n", ok ? "PASS" : "FAIL");
    }
    else
        ok = false;
    const auto scenePath = juce::SystemStats::getEnvironmentVariable("GRM_EDITOR_PNG", "");
    if (scenePath.isNotEmpty())
    {
        editor.setSize(Desk::WIDTH, Desk::HEIGHT);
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
            std::printf("Full: canvas %s in %s\n", occupied.toString().toRawUTF8(), editor.getLocalBounds().toString().toRawUTF8());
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
    ok &= held(fitsDisplay(window), __LINE__);
#endif
    window.setBounds(40, 50, 900, 520);
    // Windows checks the actual window under each simulated click, even when another app has focus.
    window.setAlwaysOnTop(true);
    flushChanges();
    const auto previous = window.getBounds();
    juce::PropertySet normal, full;
    standaloneDisplay::save(window, normal);
    auto *screen = screenButton(editor);
    if (!screen || screen->getShownIcon() != ui::IconId::enterFullscreen) return missing(__LINE__);
    const auto normalTip = screen->getTooltip();
    const auto clickScreen = [&]
    {
        return clickWindow(*screen, screen->getLocalBounds().toFloat().getCentre(), 1);
    };
    const auto escape = [&]
    {
        window.getPeer()->handleKeyPress(juce::KeyPress(juce::KeyPress::escapeKey));
        flushChanges();
    };
    ok &= held(clickScreen(), __LINE__);
    ok &= held(window.isFullScreen() && screen->getShownIcon() == ui::IconId::leaveFullscreen, __LINE__);
    ok &= held(screen->getTooltip().contains("F11") && !screen->getTooltip().contains("Esc"), __LINE__);
    editor.grabKeyboardFocus();
    escape();
    ok &= held(window.isFullScreen(), __LINE__);
    ok &= held(press(editor, "Home") && named<HomePanel>(editor, "Home"), __LINE__);
    escape();
    ok &= held(!named<HomePanel>(editor, "Home") && window.isFullScreen(), __LINE__);
    ok &= held(clickScreen(), __LINE__);
    ok &= held(!window.isFullScreen() && screen->getShownIcon() == ui::IconId::enterFullscreen, __LINE__);
    ok &= held(window.getBounds() == previous, __LINE__);
    window.setAlwaysOnTop(false);
    window.setBounds(80, 65, 960, 550);
    const auto resized = window.getBounds();
    ok &= held(editor.keyPressed(juce::KeyPress(juce::KeyPress::F11Key)), __LINE__);
    flushChanges();
    ok &= held(window.isFullScreen() && fitsDisplay(window), __LINE__);
    ok &= held(screen->getShownIcon() == ui::IconId::leaveFullscreen, __LINE__);
    standaloneDisplay::save(window, full);
    ok &= held(full.getBoolValue(standaloneDisplay::fullScreenKey), __LINE__);
    screen->onClick();
    ok &= held(window.getBounds() == resized, __LINE__);
    window.setBounds(100, 100, 700, 400);
    standaloneDisplay::restore(window, normal);
    ok &= held(window.getBounds() == previous, __LINE__);
    ok &= held(screen->getShownIcon() == ui::IconId::enterFullscreen, __LINE__);
    standaloneDisplay::restore(window, full);
    flushChanges();
    ok &= held(window.isFullScreen() && fitsDisplay(window), __LINE__);
    ok &= held(screen->getShownIcon() == ui::IconId::leaveFullscreen, __LINE__);
    if (capture)
        ok &= held(preview(window, "build/display-work-area.png"), __LINE__);
    editor.grabKeyboardFocus();
    escape();
    ok &= held(window.isFullScreen(), __LINE__);
    ok &= held(editor.keyPressed(juce::KeyPress(juce::KeyPress::F11Key)), __LINE__);
    flushChanges();
    ok &= held(!window.isFullScreen() && window.getBounds() == resized, __LINE__);
    ok &= held(screen->getShownIcon() == ui::IconId::enterFullscreen && screen->getTooltip() == normalTip, __LINE__);
    ok &= held(canvas->getWidth() == Desk::WIDTH, __LINE__);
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
    ok &= held(reopened.isFullScreen() && fitsDisplay(reopened), __LINE__);
    screen->onClick();
    flushChanges();
    ok &= held(!reopened.isFullScreen() && reopened.getBounds() == resized, __LINE__);
#if JUCE_WINDOWS
    const auto work = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
    juce::PropertySet legacy;
    for (const bool maximised : {false, true})
    {
        legacy.setValue(standaloneDisplay::windowStateKey, (maximised ? "fs " : "") + work.toString());
        standaloneDisplay::restore(reopened, legacy);
        ok &= held(reopened.isFullScreen() == maximised, __LINE__);
        if (maximised) screen->onClick();
        ok &= held(reopened.getBounds() == resized.withCentre(work.getCentre()), __LINE__);
    }
#endif
    reopened.setVisible(false);
    reopened.clearContentComponent();
    editor.setSize(1280, 720);
    // Capture only when explicitly requested, after all checks.
    if (capture)
    {
        editor.setSize(2880, 1550);
        ok &= held(preview(editor, "build/display-fixed-100.png"), __LINE__);
        editor.setSize(1646, 886);
        ok &= held(preview(editor, "build/display-fixed-175.png"), __LINE__);
    }
    std::printf("Fullscreen, escape and restored bounds %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
