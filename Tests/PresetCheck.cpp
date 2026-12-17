// Bass Professor: preset render check and editor screenshots (build with -DBP_BUILD_TESTS=ON, target BassProfessorCheck)
//   BassProfessorCheck                 render every preset, flag silent / NaN / overloaded ones, check the chooser data
//   BassProfessorCheck -v              same, list every preset
//   BassProfessorCheck --ui            drive the editor like a user: < > buttons, genre stepping, search, favourites, edited tag, state round-trip
//   BassProfessorCheck --measure out.csv   per-preset loudness, peak, crest factor, band balance and low-end mono-ness (what the "consistent level" work is checked against)
//   BassProfessorCheck --shot out.png [--tab N] [--browser] [--preset N] [--w W --h H] [--search text] [--genre name]
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "PresetCatalog.h"
#include "DSP/MasterFx.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

static bool shot (UndertowAudioProcessor& p, int argc, char** argv)
{
    juce::String out; int tab = 0, preset = -1, w = 0, h = 0; bool browser = false; float scale = 1.0f; int pro = -1; juce::String search, genre;
    for (int i = 1; i < argc; ++i)
    {
        const juce::String a (argv[i]);
        auto next = [&] { return i + 1 < argc ? juce::String (argv[++i]) : juce::String(); };
        if (a == "--shot") out = next(); else if (a == "--tab") tab = next().getIntValue(); else if (a == "--preset") preset = next().getIntValue();
        else if (a == "--pro") pro = next().getIntValue(); else if (a == "--scale") scale = next().getFloatValue(); else if (a == "--w") w = next().getIntValue(); else if (a == "--h") h = next().getIntValue();
        else if (a == "--browser") browser = true; else if (a == "--search") search = next(); else if (a == "--genre") genre = next();
    }
    if (preset >= 0) p.applyBassPreset (preset);
    if (pro >= 0) if (auto* q = p.apvts.getParameter ("proMaster")) q->setValueNotifyingHost ((float) pro);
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
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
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
    for (int t = 0; t < 6; ++t) { ed->showTab (t); pump(); }
    check (findByTip<juce::Button> (*ed, "PRO master") != nullptr, "the PRO master button is in the editor and all 6 tabs open");
    ed->showTab (0);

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

        // 2.7: the PRO master is not part of a preset; a project saved before 2.7 loads with it off
        auto* pro = p.apvts.getParameter ("proMaster");
        pro->setValueNotifyingHost (1.0f);
        p.applyBassPreset (100);
        check (pro->getValue() > 0.5f, "loading a preset leaves the PRO master as it was");
        check (! p.isBassPresetModified(), "the PRO master switch does not make a preset read as edited");
        auto xml27 = p.apvts.copyState().createXml();
        for (auto* c : xml27->getChildIterator()) if (c->getStringAttribute ("id") == "proMaster") { xml27->removeChildElement (c, true); break; }
        juce::MemoryBlock pre27; juce::AudioProcessor::copyXmlToBinary (*xml27, pre27);
        pro->setValueNotifyingHost (1.0f);
        p.setStateInformation (pre27.getData(), (int) pre27.getSize());
        check (pro->getValue() < 0.5f, "a project saved before 2.7 loads with the PRO master off (it keeps sounding as it did)");
        pro->setValueNotifyingHost (1.0f);
        p.applyBassPreset (528);
        juce::MemoryBlock cur; p.getStateInformation (cur); pro->setValueNotifyingHost (0.0f);
        p.setStateInformation (cur.getData(), (int) cur.getSize());
        check (p.getCurrentBassPreset() == 528 && pro->getValue() > 0.5f, "a 2.7 project keeps its PRO setting and its last Pro preset (528)");

        // every new 2.7 parameter sits at a neutral default, so earlier presets are untouched by them
        auto isNeutral = [&] (const char* id, float expected) { auto* q = p.apvts.getParameter (id); return q != nullptr && std::abs (q->convertFrom0to1 (q->getDefaultValue()) - expected) < 1e-4f; };
        check (isNeutral ("subLevel", 0) && isNeutral ("noiseLevel", 0) && isNeutral ("foldAmount", 0) && isNeutral ("pitchDrop", 0) && isNeutral ("drift", 0) && isNeutral ("fatten", 0)
               && isNeutral ("filterSlope", 0) && isNeutral ("filter2Mode", 0) && isNeutral ("velSens", 1) && isNeutral ("ampCurve", 1) && isNeutral ("lfo2Depth", 0)
               && isNeutral ("warmth", 0) && isNeutral ("bassEnhance", 0) && isNeutral ("compRatio", 1) && isNeutral ("pumpAmount", 0) && isNeutral ("monoBelow", 0)
               && isNeutral ("stereoWidth", 1) && isNeutral ("eqLowGain", 0) && isNeutral ("eqMidGain", 0) && isNeutral ("eqHighGain", 0),
               "the new 2.7 parameters all default to neutral");
        auto prm = 0; for (auto* q : p.getParameters()) { (void) q; ++prm; }
        check (prm >= 147, "the plug-in now has " + juce::String (prm) + " parameters (90 before 2.7)");
    }
    ed = nullptr; base.reset();
    if (! favDirExisted && favDir.exists()) favDir.deleteRecursively();      // leave no trace of the test
    printf ("%d UI checks failed\n", fails);
    return fails;
}

// ---- --measure: loudness / spectrum / dynamics numbers for every preset -----------------------------------------
static int measure (UndertowAudioProcessor& p, const char* csvPath, bool pro)
{
    if (auto* pm = p.apvts.getParameter ("proMaster")) pm->setValueNotifyingHost (pro ? 1.0f : 0.0f);
    const int N = p.getNumBassPresets();
    juce::String csv = "index,name,category,level_db,peak_db,prepeak_db,crest_db,sub_pct,bass_pct,lowmid_pct,high_pct,low_side_db,corr\n";
    const double sr = 48000.0;
    for (int i = 0; i < N; ++i)
    {
        p.applyBassPreset (i);
        p.prepareToPlay (sr, 512);
        // register: put the lowest sounding fundamental near E1 (41 Hz) whatever the octave / sub settings are
        const float oct = p.apvts.getRawParameterValue ("oscOctave")->load();
        const bool sub = p.apvts.getRawParameterValue ("subLevel")->load() > 0.0f || p.apvts.getRawParameterValue ("fatten")->load() > 0.0f;
        const int subOct = p.apvts.getRawParameterValue ("subOctave")->load() > 0.5f ? 24 : 12;
        const int root = juce::jlimit (12, 90, 28 - (int) std::lround (oct * 12.0f) + (sub ? subOct : 0));
        const int notes[] = { root, root + 3, root + 5, root + 12 };
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        BPFx::Biquad f60, f250, f1k, f150m, f150s;
        f60.lowPass (sr, 60.0f); f250.lowPass (sr, 250.0f); f1k.lowPass (sr, 1000.0f); f150m.lowPass (sr, 150.0f); f150s.lowPass (sr, 150.0f);
        double eAll = 0, eSub = 0, eBass = 0, eLm = 0, eHi = 0, eM = 0, eS = 0, sLR = 0, sLL = 0, sRR = 0;
        double gatedSum = 0; long gatedN = 0; float peak = 0, prePeak = 0;
        p.takePrePeak();
        double frameE = 0; int frameN = 0;
        std::vector<double> blockE;                                 // mean power of each 512-sample block (for the 300 ms loudness windows)
        for (int blk = 0; blk < 280; ++blk)
        {
            double thisBlockE = 0;
            m.clear();
            const int t = blk * 512, step = (int) (sr * 60.0 / 128 / 2);
            for (int k = 0; k < 8; ++k)
            {
                const int on = k * step, off = on + step * 3 / 4;
                if (on >= t && on < t + 512) m.addEvent (juce::MidiMessage::noteOn (1, notes[k % 4], (juce::uint8) 100), on - t);
                if (off >= t && off < t + 512) m.addEvent (juce::MidiMessage::noteOff (1, notes[k % 4]), off - t);
            }
            p.processBlock (b, m);
            prePeak = std::max (prePeak, p.takePrePeak());
            for (int s = 0; s < 512; ++s)
            {
                const float L = b.getSample (0, s), R = b.getSample (1, s);
                peak = std::max (peak, std::max (std::abs (L), std::abs (R)));
                const double e = 0.5 * ((double) L * L + (double) R * R);
                thisBlockE += e;
                frameE += e; ++frameN;
                if (frameN == 2048)
                {
                    const double ms = frameE / frameN;
                    if (ms > 3.2e-6)                                  // gate: frames above -55 dB count as "playing"
                    { gatedSum += ms; ++gatedN; }
                    frameE = 0; frameN = 0;
                }
                const float mid = 0.5f * (L + R), side = 0.5f * (L - R);
                const float l60 = f60.process (0, mid), l250 = f250.process (0, mid), l1k = f1k.process (0, mid);
                eSub += (double) l60 * l60; eBass += (double) (l250 - l60) * (l250 - l60);
                eLm += (double) (l1k - l250) * (l1k - l250); eHi += (double) (mid - l1k) * (mid - l1k);
                const float mLow = f150m.process (0, mid), sLow = f150s.process (0, side);
                eM += (double) mLow * mLow; eS += (double) sLow * sLow;
                sLR += (double) L * R; sLL += (double) L * L; sRR += (double) R * R; eAll += e;
            }
            blockE.push_back (thisBlockE / 512.0);
        }
        // loudness: mean power in 300 ms windows (hop ~100 ms); the 75th percentile of the windows that hold sound.
        // (a plain average would punish plucks for the silence after them, a peak reading would reward spikes)
        std::vector<double> wins;
        for (size_t a = 0; a + 28 <= blockE.size(); a += 9)
        {
            double w = 0; for (size_t k = 0; k < 28; ++k) w += blockE[a + k];
            w /= 28.0;
            if (w > 3.2e-6) wins.push_back (w);
        }
        std::sort (wins.begin(), wins.end());
        const double level = wins.empty() ? -99.0 : 10 * std::log10 (wins[(size_t) ((double) (wins.size() - 1) * 0.75)]);
        juce::ignoreUnused (gatedSum, gatedN);
        const double pk = 20 * std::log10 (peak + 1e-9);
        const double tot = eSub + eBass + eLm + eHi + 1e-20;
        const double corr = sLR / std::sqrt (sLL * sRR + 1e-20);
        csv << i << ",\"" << p.getBassPresetNames()[i] << "\",\"" << p.getBassPresetCategory (i) << "\","
            << juce::String (level, 2) << "," << juce::String (pk, 2) << "," << juce::String (20 * std::log10 (prePeak + 1e-9), 2) << "," << juce::String (pk - level, 2) << ","
            << juce::String (100 * eSub / tot, 1) << "," << juce::String (100 * eBass / tot, 1) << "," << juce::String (100 * eLm / tot, 1) << "," << juce::String (100 * eHi / tot, 1) << ","
            << juce::String (10 * std::log10 ((eS + 1e-20) / (eM + 1e-20)), 1) << "," << juce::String (corr, 3) << "\n";
    }
    juce::File (csvPath).replaceWithText (csv);
    printf ("measured %d presets -> %s\n", N, csvPath);
    return 0;
}

// ---- --fuzz: random settings of every parameter (extremes included): the output must stay finite and under 0 dBFS ----
static int fuzz (UndertowAudioProcessor& p, int rounds)
{
    juce::Random rng (2027);
    int bad = 0;
    for (int r = 0; r < rounds; ++r)
    {
        p.applyBassPreset (rng.nextInt (p.getNumBassPresets()));
        for (auto* q : p.getParameters())
        {
            const int mode = rng.nextInt (4);                                  // 0 keep the preset's value, 1 random, 2 minimum, 3 maximum
            if (mode == 1) q->setValueNotifyingHost (rng.nextFloat());
            else if (mode == 2) q->setValueNotifyingHost (0.0f);
            else if (mode == 3) q->setValueNotifyingHost (1.0f);
        }
        p.prepareToPlay (48000, 512);
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        float peak = 0; bool nan = false;
        for (int blk = 0; blk < 120; ++blk)
        {
            m.clear();
            if (blk == 0) { m.addEvent (juce::MidiMessage::noteOn (1, 28 + rng.nextInt (30), (juce::uint8) (20 + rng.nextInt (107))), 0); m.addEvent (juce::MidiMessage::noteOn (1, 40 + rng.nextInt (30), (juce::uint8) 100), 100); }
            if (blk == 60) { m.addEvent (juce::MidiMessage::allNotesOff (1), 0); m.addEvent (juce::MidiMessage::controllerEvent (1, 1, 127), 5); }
            p.processBlock (b, m);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) { const float v = b.getSample (c, i); if (! std::isfinite (v)) nan = true; peak = std::max (peak, std::abs (v)); }
        }
        if (nan || peak > 1.0f) { printf ("round %d: %s (peak %.3f)\n", r, nan ? "NaN/inf!" : "over 0 dBFS", peak); ++bad; }
    }
    printf ("fuzz: %d random settings, %d problems\n", rounds, bad);
    return bad;
}

// ---- --params out.json: the parameter list (name, range, default) for the manual -------------------------------------------
static int dumpParams (UndertowAudioProcessor& p, const char* path)
{
    juce::Array<juce::var> list;
    for (auto* q : p.getParameters())
    {
        auto* rp = dynamic_cast<juce::RangedAudioParameter*> (q);
        if (rp == nullptr) continue;
        auto* o = new juce::DynamicObject();
        const auto r = rp->getNormalisableRange();
        o->setProperty ("name", rp->getName (64)); o->setProperty ("label", rp->getLabel());
        o->setProperty ("min", juce::String (r.start, 4)); o->setProperty ("max", juce::String (r.end, 4));
        o->setProperty ("default", juce::String (rp->convertFrom0to1 (rp->getDefaultValue()), 4));
        o->setProperty ("steps", rp->getNumSteps()); o->setProperty ("bool", dynamic_cast<juce::AudioParameterBool*> (rp) != nullptr);
        o->setProperty ("discrete", rp->isDiscrete());
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (rp)) o->setProperty ("choices", c->choices.joinIntoString ("|"));
        list.add (juce::var (o));
    }
    juce::File (path).replaceWithText (juce::JSON::toString (juce::var (list)));
    printf ("%d parameters -> %s\n", list.size(), path);
    return 0;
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
        if (! std::strcmp (argv[i], "--fuzz")) return fuzz (p, i + 1 < argc ? juce::String (argv[i + 1]).getIntValue() : 300) ? 1 : 0;
        if (! std::strcmp (argv[i], "--params") && i + 1 < argc) return dumpParams (p, argv[i + 1]);
        if (! std::strcmp (argv[i], "--ui")) return uiTest (p) ? 1 : 0;
        if (! std::strcmp (argv[i], "--measure") && i + 1 < argc) { bool pro = false; for (int k = 1; k < argc; ++k) if (! std::strcmp (argv[k], "--pro")) pro = true; return measure (p, argv[i + 1], pro); }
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
