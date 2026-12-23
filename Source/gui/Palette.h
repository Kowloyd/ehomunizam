// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/gui/Palette.h
//
//  "Instrument panel" palette (v0.2): warm sheet-metal frame, dark bronze
//  painted module plates, cream meter faces, chrome hardware, amber jewel
//  lamps. Taken from the reference photo of a vintage measurement console.
// =============================================================================
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace eho::gui::colours
{
    // ---- sheet-metal frame ---------------------------------------------------
    inline const juce::Colour frame          { 0xff6f6158 };
    inline const juce::Colour frameLight     { 0xff9c8a7c };
    inline const juce::Colour frameDark      { 0xff433933 };

    // ---- painted module plates (dark bronze) -----------------------------------
    inline const juce::Colour plate          { 0xff3b2c25 };
    inline const juce::Colour plateLight     { 0xff6b4633 };   // warm light from the upper right
    inline const juce::Colour plateDark      { 0xff241a16 };

    // ---- text / engraving ---------------------------------------------------------
    inline const juce::Colour engraving      { 0xffece3d1 };
    inline const juce::Colour engravingDim   { 0xffbfae97 };

    // ---- instruments ---------------------------------------------------------------
    inline const juce::Colour meterFace      { 0xffefe7d6 };
    inline const juce::Colour meterInk       { 0xff1e1a17 };
    inline const juce::Colour redZone        { 0xffa8402a };
    inline const juce::Colour bezel          { 0xff141110 };

    // ---- hardware -------------------------------------------------------------------
    inline const juce::Colour chromeLight    { 0xfff2f2ee };
    inline const juce::Colour chromeMid      { 0xffa9a7a2 };
    inline const juce::Colour chromeDark     { 0xff4c4a47 };
    inline const juce::Colour knobBlack      { 0xff151413 };
    inline const juce::Colour aluminium      { 0xffd4d4d0 };

    // ---- lamps ------------------------------------------------------------------------
    inline const juce::Colour amber          { 0xffe8962e };
    inline const juce::Colour amberLit       { 0xffffc766 };
    inline const juce::Colour amberOff       { 0xff5e3416 };

    // ---- misc ------------------------------------------------------------------------------
    inline const juce::Colour disabled       { 0xff5a4f48 };
}
