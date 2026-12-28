#pragma once

#include "JuceHelperStuff.h"
#if JUCE_WINDOWS
  #include <process.h>
#else
  #include <unistd.h>
#endif

namespace SessionLog
{
  inline juce::File path()
  {
    return JuceHelperStuff::getAppDataFolder().getChildFile("PluginScan.log");
  }

  inline void write(const juce::String& message)
  {
    static juce::FileLogger logger(path(), "PedalBoard3 diagnostics", 2 * 1024 * 1024);
    #if JUCE_WINDOWS
      const auto pid = _getpid();
    #else
      const auto pid = getpid();
    #endif
    logger.logMessage(juce::Time::getCurrentTime().toISO8601(true)
      + "  PID " + juce::String(pid) + "  " + message);
  }
}
