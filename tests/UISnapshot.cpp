// Renders the real Xoxicoa Vox editor to a PNG without opening a window, and runs the UI tests.
//   XoxicoaVoxUISnapshot out.png [scale] [preset]
//   XoxicoaVoxUISnapshot uitest
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Material.h"

using namespace xvx;

struct Head : juce::AudioPlayHead
{
    juce::int64 s = 0;
    juce::Optional<PositionInfo> getPosition() const override
    { PositionInfo p; p.setBpm (160); p.setIsPlaying (true); p.setPpqPosition ((double) s / 48000.0 * 160.0 / 60.0); return p; }
};

static void feed (XoxicoaVoxProcessor& proc, double seconds)
{
    Head head; proc.setPlayHead (&head);
    proc.setPlayConfigDetails (2, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    auto loop = mat::rageLead (48000.0, 160.0, 2);
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
    const int total = juce::jmin (loop.getNumSamples(), (int) (seconds * 48000));
    for (int pos = 0; pos + 512 <= total; pos += 512)
    {
        for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, loop, c, pos, 512);
        head.s = pos; proc.processBlock (b, m);
    }
    proc.setPlayHead (nullptr);
}

static int uiTest()
{
    XoxicoaVoxProcessor proc;
    std::unique_ptr<XoxicoaVoxEditor> ed (dynamic_cast<XoxicoaVoxEditor*> (proc.createEditor()));
    ed->setVisible (true);
    int pass = 0, fail = 0;
    auto check = [&] (bool ok, const juce::String& n) { (ok ? pass : fail)++; std::printf ("%s  ui: %s\n", ok ? "PASS" : "FAIL", n.toRawUTF8()); };
    check (ed->getWidth() == 900 && ed->getHeight() == 560, "window is 900 x 560 (fits an 800 px tall screen with room for FL's title bar)");

    // every child inside the window
    bool inside = true;
    for (auto* c : ed->getChildren()) if (c->isVisible() && ! ed->getLocalBounds().contains (c->getBounds())) inside = false;
    check (inside, "every control sits inside the window");

    // step grid: click sets vowel, click again rests
    auto& grid = ed->getGrid();
    auto ev = [&] (juce::Component& c, juce::Point<float> p, bool right = false)
    {
        return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), p, right ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier,
                                 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &c, &c, juce::Time::getCurrentTime(), p, juce::Time::getCurrentTime(), 1, false);
    };
    auto cc = grid.cell (2, 3).getCentre();
    grid.mouseDown (ev (grid, cc)); grid.mouseUp (ev (grid, cc));
    check (proc.stepVowel (2) == 3 && proc.stepGate (2), "click grid cell step 3 / O: step 3 plays O");
    grid.mouseDown (ev (grid, cc)); grid.mouseUp (ev (grid, cc));
    check (proc.stepVowel (2) == 3 && ! proc.stepGate (2), "click it again: step 3 becomes a rest");
    // paint drag
    auto c0 = grid.cell (4, 1).getCentre(), c1 = grid.cell (7, 1).getCentre();
    grid.mouseDown (ev (grid, c0));
    for (int i = 1; i <= 6; ++i) grid.mouseDrag (ev (grid, c0 + (c1 - c0) * ((float) i / 6.0f)));
    grid.mouseUp (ev (grid, c1));
    check (proc.stepVowel (4) == 1 && proc.stepVowel (5) == 1 && proc.stepVowel (6) == 1 && proc.stepVowel (7) == 1 && proc.stepGate (6), "drag across the grid paints E on steps 5-8");
    grid.mouseDown (ev (grid, grid.cell (9, 0).getCentre(), true));
    const bool g9 = proc.stepGate (9);
    grid.mouseDown (ev (grid, grid.cell (9, 0).getCentre(), true));
    check (g9 != proc.stepGate (9), "right-click toggles a step between play and rest");

    // formant view drag
    auto& view = ed->getView();
    const float vw = (float) view.getWidth(), vh = (float) view.getHeight();
    view.mouseDown (ev (view, { 12.0f + (vw - 24.0f) * 0.5f, 14.0f + (vh - 60.0f) * 0.25f }));
    view.mouseUp (ev (view, { 0, 0 }));
    check (std::abs (proc.getParam (ID::vowel) - 2.0f) < 0.05f && std::abs (proc.getParam (ID::size) - 0.5f) < 0.05f,
           "drag on the vowel display: middle = I, upper half = smaller mouth (vowel " + juce::String (proc.getParam (ID::vowel), 2) + ", size " + juce::String (proc.getParam (ID::size), 2) + ")");
    view.mouseDoubleClick (ev (view, { 10, 10 }));
    check (proc.getParam (ID::vowel) == 0.0f && proc.getParam (ID::size) == 0.0f, "double-click the display: back to A, normal size");

    // generate
    ed->setGenStyle (gen::sPluggnbChoir); ed->setWild (0.7f);
    ed->clickGenerate();
    check (proc.genStyle == gen::sPluggnbChoir && std::abs (proc.wild - 0.7f) < 1e-4 && proc.presetName.startsWith ("Gen: Pluggnb Choir "), "GENERATE with style + wild: " + proc.presetName);
    check (! proc.presetName.containsChar ('#'), "generated names have no '#'");

    // idle = no redraw; redraw cost
    ed->tick(); ed->tick();
    check (! view.refresh() && ! grid.refresh(), "nothing moving = no redraw");
    juce::Image img (juce::Image::RGB, view.getWidth(), view.getHeight(), true);
    proc.loadFactory (5);
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    for (int i = 0; i < 200; ++i) { proc.dispVowel.store ((float) (i % 50) / 10.0f); view.refresh(); juce::Graphics g (img); view.paintEntireComponent (g, true); }
    const double ms = (juce::Time::getMillisecondCounterHiRes() - t0) / 200.0;
    check (ms < 8.0, "vowel display redraw " + juce::String (ms, 2) + " ms per frame (" + juce::String (ms * 3.0, 1) + " % of a core at 30 fps while it moves)");
    std::printf ("%d passed, %d failed\n", pass, fail);
    ed.reset();
    return fail == 0 ? 0 : 1;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc > 1 && juce::String (argv[1]) == "uitest") return uiTest();
    const juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? juce::String (argv[1]) : juce::String ("XoxicoaVox_ui.png")));
    const float scale = argc > 2 ? (float) std::atof (argv[2]) : 1.0f;
    const juce::String preset = argc > 3 ? juce::String (argv[3]) : juce::String ("Pluggnb Yeah Chops");
    XoxicoaVoxProcessor proc;
    for (int i = 0; i < proc.getNumPrograms(); ++i) if (proc.getProgramName (i) == preset) proc.loadFactory (i);
    feed (proc, argc > 4 ? std::atof (argv[4]) : 1.37);
    std::unique_ptr<XoxicoaVoxEditor> ed (dynamic_cast<XoxicoaVoxEditor*> (proc.createEditor()));
    ed->setVisible (true);
    ed->tick();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
    out.deleteFile();
    juce::FileOutputStream os (out);
    juce::PNGImageFormat png;
    const bool ok = os.openedOk() && png.writeImageToStream (img, os);
    std::printf ("%s %s (%dx%d) preset %s\n", ok ? "wrote" : "FAILED", out.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight(), proc.presetName.toRawUTF8());
    ed.reset();
    return ok ? 0 : 1;
}
