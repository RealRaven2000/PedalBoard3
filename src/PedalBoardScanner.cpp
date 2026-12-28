#include <windows.h>
#include "ScanWorker.h"

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
  juce::ScopedJuceInitialiser_GUI initialise;
  return ScanWorker::run(juce::JUCEApplicationBase::getCommandLineParameterArray());
}
