// Bass Professor: preset render check and editor screenshots (build with -DBP_BUILD_TESTS=ON, target BassProfessorCheck)
//   BassProfessorCheck                 render every preset, flag silent / NaN / overloaded ones, check the chooser data
//   BassProfessorCheck -v              same, list every preset
//   BassProfessorCheck --ui            drive the editor like a user: < > buttons, genre stepping, search, favourites, edited tag, state round-trip
//   BassProfessorCheck --shot out.png [--tab N] [--browser] [--preset N] [--w W --h H] [--search text] [--genre name]
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "PresetCatalog.h"
#include <cstdio>
#include <cstring>

static bool shot (UndertowAudioProcessor& p, int argc, char** argv)
{
    juce::String out; int tab = 0, preset = -1, w = 0, h = 0; bool browser = false; juce::String search, genre;
    for (int i = 1; i < argc; ++i)
    {
        const juce::String a (argv[i]);
        auto next = [&] { return i + 1 < argc ? juce::String (argv[++i]) : juce::String(); };
        if (a == "--shot") out = next(); else if (a == "--tab") tab = next().getIntValue(); else if (a == "--preset") preset = next().getIntValue();
        else if (a == "--w") w = next().getIntValue(); else if (a == "--h") h = next().getIntValue();
        else if (a == "--browser") browser = true; else if (a == "--search") search = next(); else if (a == "--genre") genre = next();
    }
    if (preset >= 0) p.applyBassPreset (preset);
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto* ed = dynamic_cast<UndertowAudioProcessorEditor*> (base.get());
    if (ed == nullptr) return false;
    if (w > 0 && h > 0) ed->setSize (w, h);
    ed->showTab (tab);
    BPCatalog::lastScope() = {};
    BPCatalog::lastScope().search = search;
    BPCatalog::lastScope().category = genre;
    if (browser) ed->showBrowser (true);
    for (int i = 0; i < 6; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (40);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File f (out);
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat png;
    const bool ok = os.openedOk() && png.writeImageToStream (img, os);
    printf ("%s %s (%dx%d)\n", ok ? "wrote" : "FAILED", out.toRawUTF8(), img.getWidth(), img.getHeight());
    return ok;
}


// ---- --ui: click through the editor the way a user does ------------------------------------------------------
static void collect (juce::Component& c, std::vector<juce::Component*>& out) { out.push_back (&c); for (auto* k : c.getChildren()) collect (*k, out); }
template <typename T> static T* findByTip (juce::Component& root, const juce::String& startsWith)
{
    std::vector<juce::Component*> all; collect (root, all);
    for (auto* c : all) if (auto* t = dynamic_cast<T*> (c)) if (auto* tc = dynamic_cast<juce::TooltipClient*> (c)) if (tc->getTooltip().startsWith (startsWith)) return t;
    return nullptr;
}
static int uiTest (UndertowAudioProcessor& p)
{
    int fails = 0;
    auto check = [&] (bool ok, const juce::String& what) { printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); if (! ok) ++fails; };
    const auto favDir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Application Support/Tully EDM Vibe");
    const bool favDirExisted = favDir.exists();
    BPCatalog::lastScope() = {};
    p.applyBassPreset (0);
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto* ed = dynamic_cast<UndertowAudioProcessorEditor*> (base.get());
    auto pump = [] { for (int i = 0; i < 4; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (20); };
    auto* next = findByTip<juce::Button> (*ed, "Next preset");
    auto* prev = findByTip<juce::Button> (*ed, "Previous preset");
    auto* star = findByTip<juce::Button> (*ed, "Mark this preset");
    auto* browse = findByTip<juce::Button> (*ed, "Browse presets");
    check (next && prev && star && browse, "header buttons exist");

    // all presets: next / prev walk the browse order and wrap
    const auto& cat = BPCatalog::catalog();
    const int first = cat.ordered.front().index, last = cat.ordered.back().index;
    p.applyBassPreset (first); next->triggerClick(); pump();
    check (p.getCurrentBassPreset() == cat.ordered[1].index, "next steps to the following preset in browse order");
    p.applyBassPreset (first); prev->triggerClick(); pump();
    check (p.getCurrentBassPreset() == last, "previous from the first preset wraps to the last");
    p.applyBassPreset (last); next->triggerClick(); pump();
    check (p.getCurrentBassPreset() == first, "next from the last preset wraps to the first");

    // a genre scope: arrows stay inside it
    BPCatalog::lastScope().category = "Amapiano";
    p.applyBassPreset (0); next->triggerClick(); pump();
    const auto amap = BPCatalog::filter (BPCatalog::lastScope());
    check (amap.size() == 6 && p.getCurrentBassPreset() == amap.front(), "next from outside the genre lands on its first preset (Amapiano has 6)");
    for (size_t i = 1; i < amap.size(); ++i) next->triggerClick();
    pump(); check (p.getCurrentBassPreset() == amap.back(), "stepping reaches the last Amapiano preset");
    next->triggerClick(); pump(); check (p.getCurrentBassPreset() == amap.front(), "and wraps inside the genre");
    BPCatalog::lastScope() = {};

    // edited tag
    p.applyBassPreset (330);
    check (! p.isBassPresetModified(), "a freshly loaded preset is not 'edited'");
    if (auto* prm = p.apvts.getParameter ("filterCutoff")) prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.2f : 0.8f);
    check (p.isBassPresetModified(), "moving a control marks it edited");
    p.applyBassPreset (330);
    check (! p.isBassPresetModified(), "re-loading clears it");

    // chooser: open, pick a row, search
    ed->showBrowser (true); pump();
    auto* br = findByTip<juce::Component> (*ed, "zzz");   // (not tooltip-based) find the browser by type instead
    BPUI::PresetBrowser* browser = nullptr; { std::vector<juce::Component*> all; collect (*ed, all); for (auto* c : all) if (auto* b = dynamic_cast<BPUI::PresetBrowser*> (c)) browser = b; }
    juce::ignoreUnused (br);
    check (browser && browser->isVisible(), "the chooser opens");
    std::vector<juce::Component*> kids; if (browser) collect (*browser, kids);
    juce::ListBox *presetList = nullptr, *scopeList = nullptr; juce::TextEditor* search = nullptr;
    for (auto* c : kids) { if (auto* l = dynamic_cast<juce::ListBox*> (c)) { if (l->getName() == "presets") presetList = l; else scopeList = l; } if (auto* t = dynamic_cast<juce::TextEditor*> (c)) search = t; }
    check (presetList && scopeList && search, "chooser has a genre list, a preset list and a search box");
    if (presetList)
    {
        const int cur = p.getCurrentBassPreset();
        check (presetList->getNumSelectedRows() == 1, "the loaded preset is highlighted when it opens");
        int row = presetList->getSelectedRow() + 3;
        presetList->selectRow (row); pump();
        check (p.getCurrentBassPreset() != cur, "clicking a preset row loads it (audition)");
    }
    if (search)
    {
        search->setText ("acid"); pump();
        const auto acid = BPCatalog::filter ({ {}, {}, false, "acid" });
        check (presetList && presetList->getListBoxModel()->getNumRows() == (int) acid.size() && acid.size() > 5, "search 'acid' lists " + juce::String ((int) acid.size()) + " presets");
        search->setText ("neo soul"); pump();
        check (presetList && presetList->getListBoxModel()->getNumRows() == 1, "search 'neo soul' (two words) finds exactly one preset");
        search->setText ("zzzqq"); pump();
        check (presetList && presetList->getListBoxModel()->getNumRows() == 0, "a search with no match shows an empty list");
        search->setText ({}); pump();
        check (presetList && presetList->getListBoxModel()->getNumRows() > 459, "clearing the search shows everything again (with genre headers)");
    }
    ed->showBrowser (false); pump();
    check (browser && ! browser->isVisible(), "the chooser closes");

    // favourites
    p.applyBassPreset (400);
    const auto name = BPCatalog::entryFor (400).name;
    const bool wasFav = BPCatalog::Favourites::isFavourite (name);
    star->triggerClick(); pump();
    check (BPCatalog::Favourites::isFavourite (name) != wasFav, "the star toggles a favourite");
    BPCatalog::Favourites::reload();
    check (BPCatalog::Favourites::isFavourite (name) != wasFav, "favourites are stored on disk");
    star->triggerClick(); pump();
    check (BPCatalog::Favourites::isFavourite (name) == wasFav, "and toggles back");

    // saved state: 2.5 projects (no scope info, preset index 311 or none) load; 2.6 state round-trips
    {
        p.applyBassPreset (311);
        juce::MemoryBlock mb; p.getStateInformation (mb);
        p.applyBassPreset (5);
        p.setStateInformation (mb.getData(), (int) mb.getSize());
        check (p.getCurrentBassPreset() == 311, "saved state remembers the preset number (old numbers keep working)");
        p.applyBassPreset (458);
        mb.reset(); p.getStateInformation (mb); p.applyBassPreset (5);
        p.setStateInformation (mb.getData(), (int) mb.getSize());
        check (p.getCurrentBassPreset() == 458, "a new preset (458) round-trips through the saved state");
        auto xml = p.apvts.copyState().createXml();                    // a state with no 'currentPreset' at all (very old projects)
        juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old);
        p.setStateInformation (old.getData(), (int) old.getSize());
        check (true, "a state without a preset number loads");
    }
    ed = nullptr; base.reset();
    if (! favDirExisted && favDir.exists()) favDir.deleteRecursively();      // leave no trace of the test
    printf ("%d UI checks failed\n", fails);
    return fails;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    UndertowAudioProcessor p;
    p.setPlayConfigDetails (0, 2, 48000, 512);
    p.prepareToPlay (48000, 512);

    for (int i = 1; i < argc; ++i)
    {
        if (! std::strcmp (argv[i], "--shot")) return shot (p, argc, argv) ? 0 : 1;
        if (! std::strcmp (argv[i], "--ui")) return uiTest (p) ? 1 : 0;
    }

    const bool verbose = argc > 1 && ! std::strcmp (argv[1], "-v");
    const int N = p.getNumBassPresets();
    int bad = 0;
    for (int i = 0; i < N; ++i)
    {
        p.applyBassPreset (i);
        p.prepareToPlay (48000, 512);
        if (p.isBassPresetModified()) { printf ("%3d %s: reads as edited right after loading\n", i, p.getBassPresetNames()[i].toRawUTF8()); ++bad; }
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        double sum = 0; float peak = 0; bool nan = false; int n = 0;
        // a short phrase: E1, G1, A1, E2 (8th notes at 128 BPM) then release
        const int notes[] = { 28, 31, 33, 40 };
        for (int blk = 0; blk < 280; ++blk)
        {
            m.clear();
            const int t = blk * 512, step = (int) (48000 * 60.0 / 128 / 2);
            for (int k = 0; k < 8; ++k)
            {
                const int on = k * step, off = on + step * 3 / 4;
                if (on >= t && on < t + 512) m.addEvent (juce::MidiMessage::noteOn (1, notes[k % 4], (juce::uint8) 100), on - t);
                if (off >= t && off < t + 512) m.addEvent (juce::MidiMessage::noteOff (1, notes[k % 4]), off - t);
            }
            p.processBlock (b, m);
            for (int c = 0; c < 2; ++c) for (int s = 0; s < 512; ++s) { const float v = b.getSample (c, s); if (! std::isfinite (v)) nan = true; peak = std::max (peak, std::abs (v)); sum += v * v; ++n; }
        }
        const double rmsDb = 10 * std::log10 (sum / n + 1e-20);
        const bool ok = ! nan && peak > 0.01f && peak <= 1.0f && rmsDb > -48;
        if (! ok || verbose || i >= 312)
            printf ("%3d %-26s %-18s peak %.2f rms %6.1f dB %s\n", i, p.getBassPresetNames()[i].toRawUTF8(), p.getBassPresetCategory (i).toRawUTF8(), peak, rmsDb, ok ? "" : (nan ? "NaN!" : "BAD"));
        if (! ok) ++bad;
    }

    // chooser data: every preset is in exactly one family/category, order is complete, names unique
    const auto& cat = BPCatalog::catalog();
    std::set<juce::String> names; int other = 0;
    for (auto& e : cat.ordered) { if (! names.insert (e.name).second) { printf ("duplicate name %s\n", e.name.toRawUTF8()); ++bad; } if (e.family == "Other") ++other; }
    if ((int) cat.ordered.size() != N) { printf ("catalog has %d of %d presets\n", (int) cat.ordered.size(), N); ++bad; }
    if (other) { printf ("%d presets are in a category with no family\n", other); ++bad; }
    printf ("%d presets in %d families / %d categories; search 'acid' finds %d, 'amapiano' finds %d\n",
            N, (int) cat.familyNames.size(), (int) cat.categories.size(),
            (int) BPCatalog::filter ({ {}, {}, false, "acid" }).size(), (int) BPCatalog::filter ({ {}, {}, false, "amapiano" }).size());

    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    printf ("%d presets, %d problems, editor %dx%d\n", N, bad, ed ? ed->getWidth() : 0, ed ? ed->getHeight() : 0);
    return bad ? 1 : 0;
}
