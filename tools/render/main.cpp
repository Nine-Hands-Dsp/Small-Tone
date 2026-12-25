// Captures PNG de la fenetre reelle de Small Tone (meme code que le plugin), pour l'apercu et la notice.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"
using namespace juce;

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const String out = argc > 1 ? argv[1] : ".";
    SmallToneProcessor proc;
    proc.prepareToPlay (48000.0, 256);
    std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
    auto* se = static_cast<SmallToneEditor*> (ed.get());
    std::printf ("taille par defaut : %d x %d\n", ed->getWidth(), ed->getHeight());

    auto pump = [] (int n) { for (int i = 0; i < n; ++i) MessageManager::getInstance()->runDispatchLoopUntil (35); };
    auto set = [&] (const char* id, float v) { if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    auto run = [&] (int blocks) { AudioBuffer<float> b (2, 256); MidiBuffer m; for (int i = 0; i < blocks; ++i) { b.clear(); proc.processBlock (b, m); } };
    auto save = [&] (const String& name, float scale)
    {
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
        File f (out + "/" + name + ".png"); f.deleteFile();
        FileOutputStream os (f); PNGImageFormat().writeImageToStream (img, os);
        std::printf ("%s (%d x %d)\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
    };
    // etat : preset, effet, synchro ; status = texte de la ligne d'etat (vide = barre de presets)
    auto state = [&] (int preset, bool on, bool sync, int glowPc, const String& status)
    {
        proc.setCurrentProgram (preset);
        set ("on", on ? 1.f : 0.f); set ("sync", sync ? 1.f : 0.f);
        se->setGlowPercent (glowPc);
        run (40); pump (6);
        se->flash (status, status.isNotEmpty() ? 60.0 : 0.0);
        se->settleForCapture();
        pump (2);
    };

    // fenetre par defaut (493 px, « 60 % »)
    se->forceRenderScale (2.0f);
    state (1, true, false, 100, {});
    save ("st_default", 2.0f);

    // rendu exact de la pedale seule (1235 x 1800)
    se->setWindowHeight (900);
    se->forceRenderScale (2.0f);
    pump (8);
    const float ex = 1800.0f / (float) ed->getHeight();
    state (1, true, false, 100, {});                         save ("st_exact_on", ex);
    state (0, false, false, 100, {});  set ("depth", 0.f); run (4); pump (3); se->settleForCapture(); pump (2);
                                                             save ("st_exact_bypass", ex);
    state (1, true, true, 100, "Tempo sync  1/4 @ 120 BPM"); save ("st_exact_sync", ex);
    state (1, true, false, 100, "Rate  1.5 Hz");             save ("st_exact_status", ex);
    state (1, true, false, 25, {});                          save ("st_glow_25", ex);
    state (1, true, false, 50, {});                          save ("st_glow_50", ex);
    state (1, true, false, 75, {});                          save ("st_glow_75", ex);
    se->setGlowPercent (100);

    // grande resolution : fenetre a 150 % (1437 px) rendue en 2x (ecran Retina / 4K)
    se->setWindowHeight (stui::heightMax);
    se->forceRenderScale (2.0f);
    pump (8);
    state (1, true, false, 100, {});                         save ("st_hires_on", 2.0f);
    state (1, true, true, 100, "Tempo sync  1/4 @ 120 BPM"); save ("st_hires_sync", 2.0f);

    // menus clic droit (design Octopus, NineHandsMenu.h) : rendu hors ecran avec le meme LookAndFeel que le plugin
    {
        NineHandsMenu::MenuLnf lnf;
        lnf.f = { Typeface::createSystemTypefaceFor (BinaryData::PoppinsRegular_ttf, BinaryData::PoppinsRegular_ttfSize),
                  Typeface::createSystemTypefaceFor (BinaryData::PoppinsMedium_ttf, BinaryData::PoppinsMedium_ttfSize),
                  Typeface::createSystemTypefaceFor (BinaryData::PoppinsBold_ttf, BinaryData::PoppinsBold_ttfSize) };
        struct It { String text; bool sep = false, sub = false, ticked = false, active = true; };
        auto render = [&] (const String& name, const String& title, const String& subtitle, int ico, const std::vector<It>& items, int hiIndex)
        {
            NineHandsMenu::Header hd (lnf.f, ico, Colour (0xffa98bff), title, subtitle);
            int w = 0, h = 0; hd.getIdealSize (w, h);
            const int border = lnf.getPopupMenuBorderSize();
            int totalH = border * 2 + h + 11, maxW = w;
            for (auto& it : items) { int iw, ih; lnf.getIdealPopupMenuItemSize (it.text, it.sep, 0, iw, ih); totalH += ih; maxW = jmax (maxW, iw + (it.sub ? 20 : 0)); }
            maxW += border * 2;
            Image img (Image::ARGB, maxW * 2, totalH * 2, true);
            Graphics g (img); g.addTransform (AffineTransform::scale (2.0f));
            lnf.drawPopupMenuBackground (g, maxW, totalH);
            int y = border;
            hd.setSize (maxW - border * 2, h);
            { Graphics::ScopedSaveState ss (g); g.setOrigin (border, y); hd.paint (g); }
            y += h;
            lnf.drawPopupMenuItem (g, { border, y, maxW - border * 2, 11 }, true, true, false, false, false, {}, {}, nullptr, nullptr); y += 11;
            for (size_t i = 0; i < items.size(); ++i)
            {
                const auto& it = items[i]; int iw, ih; lnf.getIdealPopupMenuItemSize (it.text, it.sep, 0, iw, ih);
                lnf.drawPopupMenuItem (g, { border, y, maxW - border * 2, ih }, it.sep, it.active, (int) i == hiIndex, it.ticked, it.sub, it.text, {}, nullptr, nullptr);
                y += ih;
            }
            File f (out + "/" + name + ".png"); f.deleteFile();
            FileOutputStream os (f); PNGImageFormat().writeImageToStream (img, os);
            std::printf ("%s\n", f.getFullPathName().toRawUTF8());
        };
        render ("st_menu", "Small Tone", "Analog Chorus  v2.3.0", NineHandsMenu::icoPedal,
                { { "Factory Presets", false, true }, { "Load User Preset", false, true }, { "Save User Preset", false, true }, { "", true },
                  { "Settings", false, true }, { "", true }, { "MIDI", false, true }, { "", true },
                  { "Plugin Size", false, true }, { "Glow Intensity", false, true } }, 4);
        render ("st_menu_settings", "Settings", "Sync and Voicing", NineHandsMenu::icoSettings,
                { { "Rate Sync To Host" }, { "Rate Ring Pulses With The LFO", false, false, true }, { "", true },
                  { "Reissue (Default)", false, false, true }, { "Vintage (Faster Clock, Softer Chorus)" }, { "", true },
                  { "Stereo Spread (Right Channel LFO Inverted)" }, { "BBD Hiss (Analog Noise Floor)", false, false, true } }, 4);
        std::vector<It> g;
        for (int pc : { 25, 50, 75, 100 })
            g.push_back ({ String (pc) + " %" + (pc == 100 ? "  (Default)" : ""), false, false, pc == 100 });
        render ("st_menu_glow", "Glow Intensity", "Halo Of The Lights", NineHandsMenu::icoGlow, g, 1);
        render ("st_menu_knob", "Rate", "MIDI: Not Assigned", NineHandsMenu::icoKnob,
                { { "MIDI Learn: Rate" }, { "Clear MIDI: Rate", false, false, false, false }, { "Cancel MIDI Learn", false, false, false, false } }, 0);
    }
    ed.reset();
    return 0;
}
