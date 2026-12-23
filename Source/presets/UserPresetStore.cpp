// =============================================================================
//  EHOMUNIZAM – Magnetic Drum Echo
//  Source/presets/UserPresetStore.cpp
// =============================================================================
#include "UserPresetStore.h"

namespace eho::presets
{
    namespace
    {
        const juce::Identifier kRootType  { "EHOMUNIZAM_USER_PRESETS" };
        const juce::Identifier kSlotType  { "SLOT" };
        const juce::Identifier kParamType { "PARAM" };
        const juce::Identifier kVersion   { "version" };
        const juce::Identifier kIndex     { "index" };
        const juce::Identifier kName      { "name" };
        const juce::Identifier kSaved     { "saved" };
        const juce::Identifier kId        { "id" };
        const juce::Identifier kValue     { "value" };
    }

    UserPresetStore::UserPresetStore (juce::AudioProcessorValueTreeState& s) : state (s)
    {
        reload();
    }

    juce::File UserPresetStore::getFile()
    {
       #if JUCE_MAC
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Application Support/EHOMUNIZAM/UserPresets.xml");
       #else
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("EHOMUNIZAM/UserPresets.xml");
       #endif
    }

    void UserPresetStore::reload()
    {
        root = juce::ValueTree (kRootType);
        root.setProperty (kVersion, kFormatVersion, nullptr);

        const auto file = getFile();
        if (file.existsAsFile())
            if (auto xml = juce::XmlDocument::parse (file))
                if (xml->hasTagName (kRootType.toString()))
                    root = juce::ValueTree::fromXml (*xml);

        sendChangeMessage();
    }

    juce::ValueTree UserPresetStore::slotTree (int slot) const
    {
        for (int i = 0; i < root.getNumChildren(); ++i)
        {
            auto c = root.getChild (i);
            if (c.hasType (kSlotType) && (int) c.getProperty (kIndex, -1) == slot)
                return c;
        }
        return {};
    }

    bool UserPresetStore::isOccupied (int slot) const        { return slotTree (slot).isValid(); }
    juce::String UserPresetStore::getName (int slot) const   { return slotTree (slot).getProperty (kName, "").toString(); }
    juce::String UserPresetStore::getTimeStamp (int slot) const { return slotTree (slot).getProperty (kSaved, "").toString(); }

    bool UserPresetStore::save (int slot, const juce::String& name)
    {
        if (! juce::isPositiveAndBelow (slot, kNumSlots))
            return false;

        reload();   // keep slots saved by other instances
        if (auto old = slotTree (slot); old.isValid())
            root.removeChild (old, nullptr);

        juce::ValueTree s (kSlotType);
        s.setProperty (kIndex, slot, nullptr);
        s.setProperty (kName, name.trim().isEmpty() ? "User " + juce::String (slot + 1) : name.trim().substring (0, 48), nullptr);
        s.setProperty (kSaved, juce::Time::getCurrentTime().toISO8601 (true), nullptr);

        for (auto* p : state.processor.getParameters())
            if (auto* withId = dynamic_cast<juce::RangedAudioParameter*> (p))
            {
                juce::ValueTree v (kParamType);
                v.setProperty (kId, withId->getParameterID(), nullptr);
                v.setProperty (kValue, withId->convertFrom0to1 (withId->getValue()), nullptr);   // plain value
                s.appendChild (v, nullptr);
            }

        root.appendChild (s, nullptr);
        current = slot;
        const bool ok = write();
        sendChangeMessage();
        return ok;
    }

    bool UserPresetStore::load (int slot)
    {
        reload();
        const auto s = slotTree (slot);
        if (! s.isValid())
            return false;

        for (int i = 0; i < s.getNumChildren(); ++i)
        {
            const auto v = s.getChild (i);
            if (auto* p = state.getParameter (v.getProperty (kId).toString()))
            {
                // parameters that only steer the plugin's environment are not recalled
                const auto id = p->getParameterID();
                if (id == "shake" || id == "random_go")
                    continue;
                p->beginChangeGesture();
                p->setValueNotifyingHost (p->convertTo0to1 ((float) v.getProperty (kValue)));
                p->endChangeGesture();
            }
        }
        current = slot;
        sendChangeMessage();
        return true;
    }

    bool UserPresetStore::rename (int slot, const juce::String& newName)
    {
        reload();
        auto s = slotTree (slot);
        if (! s.isValid() || newName.trim().isEmpty())
            return false;
        s.setProperty (kName, newName.trim().substring (0, 48), nullptr);
        const bool ok = write();
        sendChangeMessage();
        return ok;
    }

    bool UserPresetStore::clear (int slot)
    {
        reload();
        auto s = slotTree (slot);
        if (! s.isValid())
            return false;
        root.removeChild (s, nullptr);
        if (current == slot) current = -1;
        const bool ok = write();
        sendChangeMessage();
        return ok;
    }

    bool UserPresetStore::write()
    {
        const auto file = getFile();
        if (file.getParentDirectory().createDirectory().failed())
            return false;

        root.setProperty (kVersion, kFormatVersion, nullptr);
        auto xml = root.createXml();
        if (xml == nullptr)
            return false;

        // atomic write: a crash while saving can never leave a half-written file
        juce::TemporaryFile temp (file);
        if (! xml->writeTo (temp.getFile()))
            return false;
        return temp.overwriteTargetFileWithTemporary();
    }
}
