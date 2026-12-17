#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PresetCatalog.h"
#include "TullyNeon.h"

// The preset chooser: genres on the left, presets on the right, a search box on top, a star to mark favourites.
// It is a plain child component of the editor (no pop-up window), so it behaves the same in every host.
namespace BPUI
{
    namespace Pal = neon::Pal;

    // a star toggle button (favourite)
    class StarButton : public juce::Button
    {
    public:
        StarButton() : juce::Button ("star") { setClickingTogglesState (false); }
        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            auto r = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour ((down ? Pal::glassHi.darker (0.15f) : over ? Pal::glassHi.brighter (0.12f) : Pal::glassHi));
            g.fillRoundedRectangle (r, 8.0f);
            g.setColour (juce::Colours::white.withAlpha (0.10f)); g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
            drawStar (g, r.getCentre(), juce::jmin (r.getWidth(), r.getHeight()) * 0.30f, getToggleState());
        }
        static void drawStar (juce::Graphics& g, juce::Point<float> c, float rad, bool filled)
        {
            juce::Path p;
            p.addStar (c, 5, rad * 0.45f, rad, -juce::MathConstants<float>::halfPi);
            if (filled) { g.setColour (Pal::amber); g.fillPath (p); }
            g.setColour (filled ? Pal::amber : Pal::dim);
            g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    };

    // little arrow button for previous / next
    class ArrowButton : public juce::Button
    {
    public:
        explicit ArrowButton (bool pointsRight) : juce::Button ("arrow"), right (pointsRight) {}
        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            auto r = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour ((down ? Pal::glassHi.darker (0.15f) : over ? Pal::glassHi.brighter (0.12f) : Pal::glassHi));
            g.fillRoundedRectangle (r, 8.0f);
            g.setColour (juce::Colours::white.withAlpha (0.10f)); g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
            const auto c = r.getCentre(); const float s = juce::jmin (r.getWidth(), r.getHeight()) * 0.2f;
            juce::Path p;
            if (right) { p.startNewSubPath (c.x - s * 0.6f, c.y - s * 1.2f); p.lineTo (c.x + s * 0.6f, c.y); p.lineTo (c.x - s * 0.6f, c.y + s * 1.2f); }
            else       { p.startNewSubPath (c.x + s * 0.6f, c.y - s * 1.2f); p.lineTo (c.x - s * 0.6f, c.y); p.lineTo (c.x + s * 0.6f, c.y + s * 1.2f); }
            g.setColour (Pal::text);
            g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    private:
        bool right;
    };

    //==========================================================================
    class PresetBrowser : public juce::Component,
                          private juce::TextEditor::Listener
    {
    public:
        std::function<void (int presetIndex)> onPick;     // user picked (or auditioned) a preset
        std::function<void()> onClose;
        std::function<void()> onScopeChanged;
        std::function<int()> currentPreset;                // which preset is loaded right now

        PresetBrowser()
            : scopeModel (*this), presetModel (*this)
        {
            setWantsKeyboardFocus (true);
            setInterceptsMouseClicks (true, true);

            search.setTextToShowWhenEmpty ("Search by name, genre or feel  (e.g. \"808\", \"acid\", \"warm\")", Pal::dim);
            search.setFont (neon::font (15.0f));
            search.setIndents (12, 0);
            search.setJustification (juce::Justification::centredLeft);
            search.setBorder ({ 0, 0, 0, 0 });
            search.setSelectAllWhenFocused (true);
            search.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
            search.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
            search.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
            search.addListener (this);
            addAndMakeVisible (search);

            closeButton.setButtonText ("Close");
            closeButton.onClick = [this] { if (onClose) onClose(); };
            addAndMakeVisible (closeButton);

            for (auto* l : { &scopeList, &presetList })
            {
                l->setRowHeight (l == &scopeList ? 30 : 50);
                l->setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
                l->setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
                l->getVerticalScrollBar().setAutoHide (true);
                addAndMakeVisible (l);
            }
            scopeList.setModel (&scopeModel);
            presetList.setModel (&presetModel);
            presetList.setMultipleSelectionEnabled (false);
            scopeList.setMultipleSelectionEnabled (false);
        }

        // call when the browser is opened: reload favourites, rebuild lists, scroll to the loaded preset
        void open()
        {
            BPCatalog::Favourites::reload();
            scope = BPCatalog::lastScope();
            search.setText (scope.search, false);
            rebuildScopeRows();
            rebuildPresetRows();
            selectScopeRow();
            scrollToCurrent();
            setVisible (true);
            toFront (true);
            presetList.grabKeyboardFocus();
        }

        void refreshLists()
        {
            presetList.repaint();
            scopeList.updateContent();
            scopeList.repaint();
        }

        //======================================================================
        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colours::black.withAlpha (0.72f));                 // dims the controls behind
            g.setColour (Pal::night1); g.fillRoundedRectangle (panel.toFloat(), 10.0f);
            neon::glassPanel (g, panel.toFloat(), Pal::amber, {}, 10.0f, 1.0f);
            g.setColour (Pal::night0.withAlpha (0.9f));
            g.fillRoundedRectangle (searchBox.toFloat(), 8.0f);
            g.setColour (Pal::edge);
            g.drawRoundedRectangle (searchBox.toFloat().reduced (0.5f), 8.0f, 1.0f);
            // magnifier
            auto m = juce::Rectangle<float> (14, 14).withCentre ({ (float) searchBox.getX() + 0.0f, (float) searchBox.getCentreY() });
            juce::ignoreUnused (m);
            // column titles
            g.setColour (Pal::dim);
            g.setFont (neon::font (11.0f, "Demi Bold").withExtraKerningFactor (0.14f));
            g.drawText ("GENRES", scopeCol.getX() + 14, scopeCol.getY() - 20, 120, 16, juce::Justification::left);
            g.drawText (resultsTitle().toUpperCase(), presetCol.getX() + 4, presetCol.getY() - 20, presetCol.getWidth() - 10, 16, juce::Justification::left);
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.drawRoundedRectangle (scopeCol.toFloat(), 6.0f, 1.0f);
            g.drawRoundedRectangle (presetCol.toFloat(), 6.0f, 1.0f);
            g.setColour (Pal::dim);
            g.setFont (neon::font (12.0f));
            g.drawText ("Click a preset to hear it   |   Up / Down arrows to audition   |   click the star to keep a favourite   |   Esc to close",
                        hintRow, juce::Justification::centredLeft);
        }

        void resized() override
        {
            auto all = getLocalBounds();
            panel = all.withSizeKeepingCentre (juce::jmin (all.getWidth() - 40, 1060), juce::jmin (all.getHeight() - 20, 640));
            auto r = panel.reduced (16, 14);
            auto top = r.removeFromTop (38);
            closeButton.setBounds (top.removeFromRight (84));
            top.removeFromRight (10);
            searchBox = top;
            search.setBounds (top.reduced (2, 2));
            r.removeFromTop (28);                                   // column titles
            hintRow = r.removeFromBottom (22);
            r.removeFromBottom (6);
            scopeCol = r.removeFromLeft (juce::jlimit (190, 250, r.getWidth() / 4));
            r.removeFromLeft (10);
            presetCol = r;
            scopeList.setBounds (scopeCol.reduced (1));
            presetList.setBounds (presetCol.reduced (1));
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (! panel.contains (e.getPosition()) && onClose) onClose();
        }

        bool keyPressed (const juce::KeyPress& k) override
        {
            if (k == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; }
            if (k == juce::KeyPress::returnKey) { if (onClose) onClose(); return true; }
            if (k == juce::KeyPress::upKey || k == juce::KeyPress::downKey)      // arrows work wherever the focus is
            {
                if (! presetList.hasKeyboardFocus (true)) { presetList.grabKeyboardFocus(); return presetList.keyPressed (k); }
            }
            return false;
        }

    private:
        //======================================================================
        struct ScopeRow { enum Kind { All, Favs, Family, Category } kind; juce::String family, category; int count = 0; };
        struct PresetRow { bool header = false; juce::String headerText; int presetIndex = -1; };

        juce::TextEditor search;
        juce::TextButton closeButton;
        juce::ListBox scopeList { "genres" }, presetList { "presets" };
        juce::Rectangle<int> panel, searchBox, scopeCol, presetCol, hintRow;
        BPCatalog::Scope scope;
        std::vector<ScopeRow> scopeRows;
        std::vector<PresetRow> presetRows;
        bool settingSelection = false;
        bool groupedView = true;

        //----------------------------------------------------------------------
        struct ScopeModel : juce::ListBoxModel
        {
            explicit ScopeModel (PresetBrowser& o) : owner (o) {}
            int getNumRows() override { return (int) owner.scopeRows.size(); }
            void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
            {
                if (row < 0 || row >= (int) owner.scopeRows.size()) return;
                const auto& r = owner.scopeRows[(size_t) row];
                auto b = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (4, 1);
                const bool active = selected && owner.search.isEmpty();
                if (active) { g.setColour (Pal::blue.withAlpha (0.85f)); g.fillRoundedRectangle (b, 6.0f); }
                if (r.kind == ScopeRow::Family)
                {
                    g.setColour (active ? juce::Colours::white : Pal::amber);
                    g.setFont (neon::font (11.5f, "Demi Bold").withExtraKerningFactor (0.12f));
                    g.drawText (r.family.toUpperCase(), 14, 0, w - 50, h, juce::Justification::centredLeft);
                }
                else
                {
                    juce::String label = r.kind == ScopeRow::All ? "All presets" : r.kind == ScopeRow::Favs ? "Favourites" : r.category;
                    const int indent = r.kind == ScopeRow::Category ? 26 : r.kind == ScopeRow::Favs ? 34 : 14;
                    g.setColour (active ? juce::Colours::white : Pal::text);
                    g.setFont (neon::font (14.0f, r.kind == ScopeRow::Category ? "Medium" : "Demi Bold"));
                    g.drawText (label, indent, 0, w - indent - 44, h, juce::Justification::centredLeft);
                    if (r.kind == ScopeRow::Favs)
                        BPUI::StarButton::drawStar (g, { 22.0f, (float) h * 0.5f }, 6.0f, true);
                }
                g.setColour (active ? juce::Colours::white.withAlpha (0.85f) : Pal::dim);
                g.setFont (neon::font (12.0f));
                g.drawText (juce::String (r.count), w - 44, 0, 32, h, juce::Justification::centredRight);
            }
            void selectedRowsChanged (int row) override
            {
                if (owner.settingSelection || row < 0 || row >= (int) owner.scopeRows.size()) return;
                owner.chooseScopeRow (owner.scopeRows[(size_t) row]);
            }
            void listBoxItemClicked (int row, const juce::MouseEvent&) override
            {
                if (row >= 0 && row < (int) owner.scopeRows.size())
                {
                    owner.search.setText ({}, false);          // choosing a genre ends a search
                    owner.chooseScopeRow (owner.scopeRows[(size_t) row]);
                    owner.presetList.grabKeyboardFocus();
                }
            }
            PresetBrowser& owner;
        } scopeModel;

        //----------------------------------------------------------------------
        struct PresetModel : juce::ListBoxModel
        {
            explicit PresetModel (PresetBrowser& o) : owner (o) {}
            int getNumRows() override { return (int) owner.presetRows.size(); }
            void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
            {
                if (row < 0 || row >= (int) owner.presetRows.size()) return;
                const auto& r = owner.presetRows[(size_t) row];
                if (r.header)
                {
                    g.setColour (Pal::amber);
                    g.setFont (neon::font (11.5f, "Demi Bold").withExtraKerningFactor (0.14f));
                    g.drawText (r.headerText.toUpperCase(), 14, h - 20, w - 28, 16, juce::Justification::bottomLeft);
                    g.setColour (juce::Colours::white.withAlpha (0.08f));
                    g.fillRect (14, h - 2, w - 28, 1);
                    return;
                }
                const auto& e = BPCatalog::entryFor (r.presetIndex);
                const bool loaded = owner.currentPreset && owner.currentPreset() == r.presetIndex;
                auto b = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (4, 1);
                if (selected) { g.setColour (Pal::blue.withAlpha (0.85f)); g.fillRoundedRectangle (b, 7.0f); }
                else if (loaded) { g.setColour (Pal::amber.withAlpha (0.14f)); g.fillRoundedRectangle (b, 7.0f); }
                if (loaded) { g.setColour (Pal::amber); g.fillRoundedRectangle (b.getX() + 1, b.getY() + 8, 3.0f, b.getHeight() - 16, 1.5f); }
                const int right = w - 46;
                g.setColour (selected ? juce::Colours::white : Pal::text);
                g.setFont (neon::font (15.0f, "Demi Bold"));
                g.drawText (e.name, 16, 6, right - 16 - (owner.groupedView ? 0 : 150), 20, juce::Justification::centredLeft);
                if (! owner.groupedView)
                {
                    g.setColour (selected ? juce::Colours::white.withAlpha (0.85f) : Pal::dim);
                    g.setFont (neon::font (11.5f, "Demi Bold").withExtraKerningFactor (0.08f));
                    g.drawText (e.category, right - 150, 6, 150, 20, juce::Justification::centredRight);
                }
                g.setFont (neon::font (12.5f));
                g.drawText (e.description, 16, 27, right - 16, 18, juce::Justification::centredLeft, true);
                BPUI::StarButton::drawStar (g, { (float) w - 26.0f, (float) h * 0.5f }, 9.0f, BPCatalog::Favourites::isFavourite (e.name));
            }
            void selectedRowsChanged (int row) override
            {
                if (owner.settingSelection || row < 0 || row >= (int) owner.presetRows.size()) return;
                if (owner.presetRows[(size_t) row].header)
                {
                    // headers can't be chosen: move on to the preset below (or above when going up)
                    int next = row + 1;
                    while (next < (int) owner.presetRows.size() && owner.presetRows[(size_t) next].header) ++next;
                    if (next >= (int) owner.presetRows.size()) { next = row - 1; while (next >= 0 && owner.presetRows[(size_t) next].header) --next; }
                    if (next >= 0) owner.presetList.selectRow (next);
                    return;
                }
                if (owner.onPick) owner.onPick (owner.presetRows[(size_t) row].presetIndex);
                owner.presetList.repaint();
            }
            void listBoxItemClicked (int row, const juce::MouseEvent& e) override
            {
                if (row < 0 || row >= (int) owner.presetRows.size() || owner.presetRows[(size_t) row].header) return;
                if (e.x > owner.presetList.getWidth() - 56)           // the star
                {
                    const auto& en = BPCatalog::entryFor (owner.presetRows[(size_t) row].presetIndex);
                    BPCatalog::Favourites::toggle (en.name);
                    owner.refreshLists();
                    if (owner.scope.favouritesOnly) { /* keep the row until the list is rebuilt next time */ }
                    if (owner.onScopeChanged) owner.onScopeChanged();
                }
            }
            void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override
            {
                if (row >= 0 && row < (int) owner.presetRows.size() && ! owner.presetRows[(size_t) row].header && owner.onClose) owner.onClose();
            }
            void returnKeyPressed (int) override { if (owner.onClose) owner.onClose(); }
            PresetBrowser& owner;
        } presetModel;

        //======================================================================
        juce::String resultsTitle() const
        {
            int n = 0;
            for (auto& r : presetRows) if (! r.header) ++n;
            const auto what = scope.describe();
            return what + "  -  " + juce::String (n) + (n == 1 ? " preset" : " presets");
        }

        void rebuildScopeRows()
        {
            scopeRows.clear();
            const auto& cat = BPCatalog::catalog();
            scopeRows.push_back ({ ScopeRow::All, {}, {}, (int) cat.ordered.size() });
            scopeRows.push_back ({ ScopeRow::Favs, {}, {}, BPCatalog::Favourites::count() });
            for (auto& fam : cat.familyNames)
            {
                int total = 0;
                for (auto& c : cat.categories) if (c.family == fam) total += c.count;
                scopeRows.push_back ({ ScopeRow::Family, fam, {}, total });
                for (auto& c : cat.categories)
                    if (c.family == fam) scopeRows.push_back ({ ScopeRow::Category, fam, c.name, c.count });
            }
            scopeList.updateContent();
        }

        void rebuildPresetRows()
        {
            presetRows.clear();
            const auto idx = BPCatalog::filter (scope);
            const bool grouped = scope.search.isEmpty() && scope.category.isEmpty() && ! scope.favouritesOnly;
            groupedView = grouped;
            juce::String lastCat;
            for (int i : idx)
            {
                const auto& e = BPCatalog::entryFor (i);
                if (grouped && e.category != lastCat) { presetRows.push_back ({ true, e.family + "  /  " + e.category, -1 }); lastCat = e.category; }
                presetRows.push_back ({ false, {}, i });
            }
            presetList.updateContent();
            presetList.repaint();
            repaint (panel);
        }

        void selectScopeRow()
        {
            int sel = 0;
            for (size_t i = 0; i < scopeRows.size(); ++i)
            {
                const auto& r = scopeRows[i];
                const bool m = scope.favouritesOnly ? r.kind == ScopeRow::Favs
                             : scope.category.isNotEmpty() ? (r.kind == ScopeRow::Category && r.category == scope.category)
                             : scope.family.isNotEmpty() ? (r.kind == ScopeRow::Family && r.family == scope.family)
                             : r.kind == ScopeRow::All;
                if (m) { sel = (int) i; break; }
            }
            settingSelection = true;
            scopeList.selectRow (sel, false, true);
            settingSelection = false;
        }

        void chooseScopeRow (const ScopeRow& r)
        {
            scope.favouritesOnly = r.kind == ScopeRow::Favs;
            scope.family   = r.kind == ScopeRow::Family || r.kind == ScopeRow::Category ? r.family : juce::String();
            scope.category = r.kind == ScopeRow::Category ? r.category : juce::String();
            scope.search = {};
            commitScope();
        }

        void commitScope()
        {
            BPCatalog::lastScope() = scope;
            rebuildPresetRows();
            scrollToCurrent();
            if (onScopeChanged) onScopeChanged();
        }

        void scrollToCurrent()
        {
            if (! currentPreset) return;
            const int cur = currentPreset();
            for (size_t i = 0; i < presetRows.size(); ++i)
                if (! presetRows[i].header && presetRows[i].presetIndex == cur)
                {
                    settingSelection = true;
                    presetList.selectRow ((int) i, true, true);
                    settingSelection = false;
                    if (auto* vp = presetList.getViewport())      // put it about a third of the way down the list
                        vp->setViewPosition (0, juce::jmax (0, (int) i * presetList.getRowHeight() - presetList.getHeight() / 3));
                    return;
                }
            settingSelection = true;
            presetList.deselectAllRows();
            settingSelection = false;
            presetList.scrollToEnsureRowIsOnscreen (0);
        }

        void textEditorTextChanged (juce::TextEditor&) override
        {
            scope.search = search.getText().trim();
            if (scope.search.isNotEmpty()) { scope.family = {}; scope.category = {}; }
            commitScope();
            scopeList.repaint();
        }
        void textEditorReturnKeyPressed (juce::TextEditor&) override { presetList.grabKeyboardFocus(); if (! presetRows.empty()) presetList.selectRow (presetRows.front().header ? 1 : 0); }
        void textEditorEscapeKeyPressed (juce::TextEditor&) override { if (search.isEmpty()) { if (onClose) onClose(); } else search.setText ({}, true); }

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowser)
    };
}
