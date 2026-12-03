#pragma once
#include <JuceHeader.h>

// Parameter snapshot + user preset file support for Retro Verb RM.
//
// A ParameterSnapshot is a plain map of parameter ID -> plain value
// for every APVTS parameter EXCEPT the factory preset selector. It is
// used for two things:
//  - the A/B comparison slots (held by the processor, persisted in
//    the DAW state as JSON strings), and
//  - user preset files: one JSON file per preset in
//    userApplicationDataDirectory / "keiso" / "Retro Verb RM" /
//    "User Presets" / <sanitised name>.json
//
// All functions here run on the message thread (or a test thread);
// nothing in this header is called from the audio thread.
namespace rvrm
{

struct ParameterSnapshot
{
    bool initialised = false;
    std::map<juce::String, float> values;

    bool operator== (const ParameterSnapshot& other) const
    {
        return initialised == other.initialised && values == other.values;
    }
    bool operator!= (const ParameterSnapshot& other) const { return ! (*this == other); }
};

// --- Serialisation (JSON) -------------------------------------------------

inline juce::var snapshotToVar (const ParameterSnapshot& snapshot)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty ("initialised", snapshot.initialised);
    auto* vals = new juce::DynamicObject();
    for (const auto& [id, value] : snapshot.values)
        vals->setProperty (juce::Identifier (id), value);
    obj->setProperty ("values", juce::var (vals));
    return juce::var (obj);
}

inline ParameterSnapshot snapshotFromVar (const juce::var& v)
{
    ParameterSnapshot snapshot;
    if (auto* obj = v.getDynamicObject())
    {
        snapshot.initialised = (bool) obj->getProperty ("initialised");
        if (auto* vals = obj->getProperty ("values").getDynamicObject())
        {
            for (const auto& prop : vals->getProperties())
                snapshot.values[prop.name.toString()] = (float) prop.value;
        }
    }
    return snapshot;
}

inline juce::String snapshotToJSONString (const ParameterSnapshot& snapshot)
{
    return juce::JSON::toString (snapshotToVar (snapshot), true);
}

inline ParameterSnapshot snapshotFromJSONString (const juce::String& text)
{
    if (text.isEmpty())
        return {};
    return snapshotFromVar (juce::JSON::parse (text));
}

// --- User preset files ----------------------------------------------------

inline juce::File getUserPresetDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
             .getChildFile ("keiso")
             .getChildFile ("Retro Verb RM")
             .getChildFile ("User Presets");
}

// Keep the file name safe on every OS while leaving ordinary names
// (including Japanese) readable: strip path separators and control
// characters, collapse leading/trailing dots and spaces.
inline juce::String sanitiseUserPresetName (const juce::String& rawName)
{
    auto name = rawName.trim();
    name = name.replaceCharacters ("/\\:*?\"<>|", "---------");
    juce::String cleaned;
    for (auto c : name)
        if (c >= 32 && c != 127)
            cleaned += c;
    while (cleaned.startsWithChar ('.') || cleaned.startsWithChar (' '))
        cleaned = cleaned.substring (1);
    while (cleaned.endsWithChar ('.') || cleaned.endsWithChar (' '))
        cleaned = cleaned.dropLastCharacters (1);
    return cleaned;
}

// Directory-taking overloads (the no-directory versions below use the
// standard user preset directory; the overloads exist so tests can
// work in a temporary directory).
inline juce::File getUserPresetFile (const juce::String& name, const juce::File& directory)
{
    return directory.getChildFile (sanitiseUserPresetName (name) + ".json");
}

inline juce::File getUserPresetFile (const juce::String& name)
{
    return getUserPresetFile (name, getUserPresetDirectory());
}

inline juce::StringArray listUserPresetNames (const juce::File& directory)
{
    juce::StringArray names;
    if (directory.isDirectory())
    {
        for (const auto& file : directory.findChildFiles (juce::File::findFiles, false, "*.json"))
            names.add (file.getFileNameWithoutExtension());
    }
    names.sortNatural();
    return names;
}

inline juce::StringArray listUserPresetNames()
{
    return listUserPresetNames (getUserPresetDirectory());
}

inline bool userPresetExists (const juce::String& name, const juce::File& directory)
{
    return getUserPresetFile (name, directory).existsAsFile();
}

inline bool userPresetExists (const juce::String& name)
{
    return userPresetExists (name, getUserPresetDirectory());
}

inline bool saveUserPreset (const juce::String& name, const ParameterSnapshot& snapshot,
                            const juce::File& directory)
{
    const auto cleanName = sanitiseUserPresetName (name);
    if (cleanName.isEmpty() || ! snapshot.initialised)
        return false;

    auto* root = new juce::DynamicObject();
    root->setProperty ("format", "RetroVerbRMUserPreset");
    root->setProperty ("version", 1);
    root->setProperty ("name", cleanName);
    root->setProperty ("snapshot", snapshotToVar (snapshot));
    const auto text = juce::JSON::toString (juce::var (root));

    const auto file = getUserPresetFile (cleanName, directory);
    if (file.getParentDirectory().createDirectory().failed())
        return false;
    return file.replaceWithText (text);
}

inline bool saveUserPreset (const juce::String& name, const ParameterSnapshot& snapshot)
{
    return saveUserPreset (name, snapshot, getUserPresetDirectory());
}

inline bool loadUserPreset (const juce::String& name, ParameterSnapshot& outSnapshot,
                            const juce::File& directory)
{
    const auto file = getUserPresetFile (name, directory);
    if (! file.existsAsFile())
        return false;
    const auto parsed = juce::JSON::parse (file.loadFileAsString());
    if (auto* obj = parsed.getDynamicObject())
    {
        if (! obj->hasProperty ("snapshot"))
            return false;
        outSnapshot = snapshotFromVar (obj->getProperty ("snapshot"));
        return outSnapshot.initialised;
    }
    return false;
}

inline bool loadUserPreset (const juce::String& name, ParameterSnapshot& outSnapshot)
{
    return loadUserPreset (name, outSnapshot, getUserPresetDirectory());
}

inline bool deleteUserPreset (const juce::String& name, const juce::File& directory)
{
    const auto file = getUserPresetFile (name, directory);
    return file.existsAsFile() && file.deleteFile();
}

inline bool deleteUserPreset (const juce::String& name)
{
    return deleteUserPreset (name, getUserPresetDirectory());
}

} // namespace rvrm
