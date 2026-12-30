//	BypassableInstance.cpp - Wrapper class to provide a bypass to
//							 AudioPluginInstance.
//	----------------------------------------------------------------------------
//	This file is part of Pedalboard2, an audio plugin host.
//	Copyright (c) 2011 Niall Moody.
//
//	This program is free software: you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation, either version 3 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License
//	along with this program.  If not, see <http://www.gnu.org/licenses/>.
//	----------------------------------------------------------------------------

#include "BypassableInstance.h"
#include "LogFile.h"
#include <iostream>

namespace
{
  void logAudioBuses(const AudioPluginInstance& plugin, const String& stage)
  {
    String line = "[Audio buses] " + plugin.getName() + " " + stage
      + " inputs=" + String(plugin.getTotalNumInputChannels())
      + " outputs=" + String(plugin.getTotalNumOutputChannels());
    for (const bool input : { true, false })
      for (int i = 0; i < plugin.getBusCount(input); ++i)
      {
        const auto* bus = plugin.getBus(input, i);
        line += String(input ? " in" : " out") + String(i) + "="
          + bus->getLastEnabledLayout().getDescription()
          + (bus->isEnabled() ? " (enabled)" : " (disabled)");
      }
    LogFile::getInstance().logEvent("Pedalboard", line);
    Logger::writeToLog(line);
    std::cout << line.toRawUTF8() << std::endl;
  }
}

auto BypassableInstance::copyBusLayout(AudioPluginInstance& plugin) -> BusesProperties
{
  BusesProperties layout;
  logAudioBuses(plugin, "at wrapper creation");
  if (plugin.getTotalNumInputChannels() == 0 && plugin.getTotalNumOutputChannels() == 0
      && plugin.getBusCount(true) == 1 && plugin.getBusCount(false) == 1)
  {
    auto buses = plugin.getBusesLayout();
    buses.inputBuses.set(0, plugin.getBus(true, 0)->getLastEnabledLayout());
    buses.outputBuses.set(0, plugin.getBus(false, 0)->getLastEnabledLayout());
    const bool enabled = plugin.setBusesLayout(buses);
    logAudioBuses(plugin, enabled ? "enabled main buses" : "main buses rejected");
  }
  for (const auto input : { true, false })
    for (int index = 0; index < plugin.getBusCount(input); ++index)
    {
      const auto* bus = plugin.getBus(input, index);
      layout.addBus(input, bus->getName(), bus->getLastEnabledLayout(), bus->isEnabled());
    }
  return layout;
}

//------------------------------------------------------------------------------
BypassableInstance::BypassableInstance(AudioPluginInstance *plug, bool initiallyBypassed):
AudioPluginInstance(copyBusLayout(*plug)),
plugin(plug),
tempBuffer(2, 4096),
bypass(initiallyBypassed),
bypassRamp(initiallyBypassed ? 1.0f : 0.0f),
midiChannel(0)
{
	jassert(plugin);

	setRateAndBufferSizeDetails(plugin->getSampleRate(), plugin->getBlockSize());
}

//------------------------------------------------------------------------------
BypassableInstance::~BypassableInstance()
{
	delete plugin;
}

//------------------------------------------------------------------------------
void BypassableInstance::setPlayHead(AudioPlayHead* newPlayHead)
{
  // The graph supplies the current playhead at block time, after preparation.
  AudioProcessor::setPlayHead(newPlayHead);
  plugin->setPlayHead(newPlayHead);
}

void BypassableInstance::prepareToPlay(double sampleRate,
									   int estimatedSamplesPerBlock)
{
	int numChannels;

	if(plugin->getNumInputChannels() > plugin->getNumOutputChannels())
		numChannels = plugin->getNumInputChannels();
	else
		numChannels = plugin->getNumOutputChannels();

  if (numChannels == 0)
    logAudioBuses(*plugin, "before prepareToPlay");

	midiCollector.reset(sampleRate);
  fadeRemaining = 0;
  idle = false;

	//Since we only get an estimate of the number of samples per block, multiply
	//that number by 2 to ensure we don't run out of space.
	tempBuffer.setSize(numChannels, (estimatedSamplesPerBlock * 2));

	plugin->setRateAndBufferSizeDetails(sampleRate, estimatedSamplesPerBlock);
	plugin->prepareToPlay(sampleRate, estimatedSamplesPerBlock);
  logAudioBuses(*plugin, "after prepareToPlay");
  refreshReportedLatency();
}

void BypassableInstance::refreshReportedLatency()
{
  const auto latency = jmax(0, plugin->getLatencySamples());
  const auto channels = jmax(getTotalNumInputChannels(), getTotalNumOutputChannels());
  bypassDelay.setSize(channels, latency);
  bypassDelay.clear();
  bypassDelayPosition = 0;
  setLatencySamples(latency);
}

void BypassableInstance::reset()
{
  plugin->reset();
  bypassDelay.clear();
  bypassDelayPosition = 0;
}

//------------------------------------------------------------------------------
void BypassableInstance::releaseResources()
{
	plugin->releaseResources();
}

//------------------------------------------------------------------------------
void BypassableInstance::processBlock(AudioSampleBuffer &buffer,
									  MidiBuffer &midiMessages)
{
	int i, j;
  const bool bypassed = getBypass();
	float rampVal = bypassRamp;
	MidiBuffer tempMidi;
	MidiBuffer::Iterator it(midiMessages);

	jassert(buffer.getNumChannels() <= tempBuffer.getNumChannels());

	//Pass on any MIDI messages received via OSC.
	midiCollector.removeNextBlockOfMessages(tempMidi, buffer.getNumSamples());
  // OSC MIDI bypasses the graph. Give mapped parameter writes a processing
  // block too, since some formats deliver changes during processBlock.
  const bool parameterChanged = parameterPending.exchange(false);
  if (!connected.load() && !oscMidiRoute.load() && !parameterChanged
      && midiMessages.isEmpty() && tempMidi.isEmpty())
  {
    buffer.clear();
    idle = true;
    return;
  }

  const auto wakeStart = idle ? Time::getHighResolutionTicks() : int64(0);
  if (idle)
  {
    // VST3 reset can deactivate the component. Only flush host-owned history.
    bypassDelay.clear();
    bypassDelayPosition = 0;
    fadeRemaining = 128;
    bypassRamp = bypassed ? 1.0f : 0.0f;
    idle = false;
  }

  if(!midiMessages.isEmpty())
	{
		MidiMessage tempMess;
		int tempSample;

		while(it.getNextEvent(tempMess, tempSample))
		{
			//Filter out any messages on the wrong channel.
			if((midiChannel == 0) || (tempMess.getChannel() == midiChannel))
				tempMidi.addEvent(tempMess, tempSample);
		}
	}


	tempBuffer.setSize(buffer.getNumChannels(),
					   buffer.getNumSamples(),
					   false,
					   false,
					   true);

	//Fill out our temporary buffer correctly.
	for(i=0;i<buffer.getNumChannels();++i)
		tempBuffer.copyFrom(i, 0, buffer, i, 0, buffer.getNumSamples());

  // Keep the dry signal time-aligned, even while the plugin is bypassed.
  const auto latency = bypassDelay.getNumSamples();
  if (latency > 0)
  {
    for (int channel = 0; channel < tempBuffer.getNumChannels(); ++channel)
    {
      auto* dry = tempBuffer.getWritePointer(channel);
      auto* delay = bypassDelay.getWritePointer(channel);
      auto position = bypassDelayPosition;
      for (int sample = 0; sample < tempBuffer.getNumSamples(); ++sample)
      {
        std::swap(dry[sample], delay[position]);
        if (++position == latency)
          position = 0;
      }
    }
    bypassDelayPosition = (bypassDelayPosition + tempBuffer.getNumSamples()) % latency;
  }

	//Get the plugin's audio.
	plugin->processBlock(buffer, tempMidi);

	//Add any new midi data to midiMessages.
	if(!tempMidi.isEmpty())
		midiMessages.swapWith(tempMidi);

	//Add the correct (bypassed or un-bypassed) audio back to the buffer.
	for(j=0;j<buffer.getNumChannels();++j)
	{
		const float *origData = tempBuffer.getReadPointer(j);
		float *newData = buffer.getWritePointer(j);

		rampVal = bypassRamp;
		for(i=0;i<buffer.getNumSamples();++i)
		{
			newData[i] = (origData[i] * rampVal) + (newData[i] * (1.0f-rampVal));

			if(bypassed && (rampVal < 1.0f))
			{
				rampVal += 0.001f;
				if(rampVal > 1.0f)
					rampVal = 1.0f;
			}
			else if(!bypassed && (rampVal > 0.0f))
			{
				rampVal -= 0.001f;
				if(rampVal < 0.0f)
					rampVal = 0.0f;
			}
		}
	}
	bypassRamp = rampVal;

  if (fadeRemaining > 0)
  {
    const int count = jmin(fadeRemaining, buffer.getNumSamples());
    buffer.applyGainRamp(0, count, 1.0f - fadeRemaining / 128.0f,
                         1.0f - (fadeRemaining - count) / 128.0f);
    fadeRemaining -= count;
  }
  if (wakeStart != 0)
    wakeMs.store(Time::highResolutionTicksToSeconds(Time::getHighResolutionTicks() - wakeStart) * 1000.0);
}

//------------------------------------------------------------------------------
void BypassableInstance::setBypass(bool val)
{
  bypass.store(val, std::memory_order_relaxed);
}

//------------------------------------------------------------------------------
void BypassableInstance::setMIDIChannel(int val)
{
	midiChannel = val;
}

//------------------------------------------------------------------------------
void BypassableInstance::addMidiMessage(const MidiMessage& message)
{
	if((midiChannel == 0) || (message.getChannel() == midiChannel))
		midiCollector.addMessageToQueue(message);
}
