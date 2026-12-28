#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "BuildVersion.h"

namespace ScanWorker
{
  inline int run(const juce::StringArray& args)
  {
    using namespace juce;
    if (args.size() != 4 || args[0] != "--scan-vst3"
        || args[1] != PEDALBOARD_PRODUCT_VERSION_TEXT
        || !File::isAbsolutePath(args[2]) || !File::isAbsolutePath(args[3]))
      return 2;

    #if JUCE_WINDOWS
      SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    #endif
    const File output(args[3]);
    if (output.exists() || !output.getFileName().startsWith("PedalBoardScan-")
        || !output.hasFileExtension("xml"))
      return 2;

    VST3PluginFormat format;
    OwnedArray<PluginDescription> types;
    format.findAllTypesForFile(types, args[2]);
    XmlElement result("SCAN");
    result.setAttribute("version", PEDALBOARD_PRODUCT_VERSION_TEXT);
    result.setAttribute("file", args[2]);
    for (const auto* type : types)
      result.addChildElement(type->createXml().release());
    return result.writeTo(output) ? 0 : 3;
  }
}
