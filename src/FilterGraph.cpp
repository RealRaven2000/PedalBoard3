/*
  ==============================================================================

   This file is part of the JUCE library - "Jules' Utility Class Extensions"
   Copyright 2004-7 by Raw Material Software ltd.

  ------------------------------------------------------------------------------

   JUCE can be redistributed and/or modified under the terms of the
   GNU General Public License, as published by the Free Software Foundation;
   either version 2 of the License, or (at your option) any later version.

   JUCE is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with JUCE; if not, visit www.gnu.org/licenses or write to the
   Free Software Foundation, Inc., 59 Temple Place, Suite 330,
   Boston, MA 02111-1307 USA

  ------------------------------------------------------------------------------

   If you'd like to release a closed-source product which uses JUCE, commercial
   licenses are also available: visit www.rawmaterialsoftware.com/juce for
   more information.

  ==============================================================================
*/

#include "FilterGraph.h"
#include "InternalFilters.h"
#include "OscMappingManager.h"
#include "BypassableInstance.h"
#include "LogFile.h"
#include "MidiMappingManager.h"
#include "PropertiesSingleton.h"
#include "AudioSingletons.h"

#include <iostream>

using namespace std;

namespace
{
  void logBoardLoad(const String& message)
  {
    const auto line = "[Board load] " + message;
    Logger::writeToLog(line);
    std::cout << line.toRawUTF8() << std::endl;
  }
}


//==============================================================================
FilterConnection::FilterConnection (FilterGraph& owner_)
    : owner (owner_)
{
}

FilterConnection::FilterConnection (const FilterConnection& other)
    : sourceFilterID (other.sourceFilterID),
      sourceChannel (other.sourceChannel),
      destFilterID (other.destFilterID),
      destChannel (other.destChannel),
      owner (other.owner)
{
}

FilterConnection::~FilterConnection()
{
}


//==============================================================================
const int FilterGraph::midiChannelNumber = 0x1000;

FilterGraph::FilterGraph()
    : FileBasedDocument (filenameSuffix,
                         filenameWildcard,
                         "Load a filter graph",
                         "Save a filter graph"),
      lastUID (0)
{
    InternalPluginFormat internalFormat;
  graph.addChangeListener(this);
  graph.setLatencyCompensationEnabled(PropertiesSingleton::getInstance().getUserSettings()
    ->getBoolValue("AutomaticLatencyCompensation", true));
	bool audioInput = PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("AudioInput", true);
	bool midiInput = PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("MidiInput", true);

	if(audioInput)
	{
		addFilter (internalFormat.getDescriptionFor (InternalPluginFormat::audioInputFilter),
				   10.0f, 10.0f);
	}

	if(midiInput)
	{
		addFilter (internalFormat.getDescriptionFor (InternalPluginFormat::midiInputFilter),
				   10.0f, 120.0f);
	}

	addFilter (internalFormat.getDescriptionFor (InternalPluginFormat::audioOutputFilter),
				892.0f, 10.0f);

    setChangedFlag (false);
}

FilterGraph::~FilterGraph()
{
  graph.removeChangeListener(this);
  graph.clear();
}

// Includes bulk replacements from quick unpatch and history, and patch loads.
void FilterGraph::changeListenerCallback(juce::ChangeBroadcaster*)
{
  const auto routes = graph.getConnections();
  for (auto* node : graph.getNodes())
    if (auto* effect = dynamic_cast<BypassableInstance*>(node->getProcessor()))
      effect->setConnected(std::any_of(routes.begin(), routes.end(), [node](const auto& route)
      {
        return route.source.nodeID == node->nodeID || route.destination.nodeID == node->nodeID;
      }));
}

uint32 FilterGraph::getNextUID() throw()
{
    return ++lastUID;
}

//==============================================================================
int FilterGraph::getNumFilters() const throw()
{
    return graph.getNumNodes();
}

const AudioProcessorGraph::Node::Ptr FilterGraph::getNode (const int index) const throw()
{
    return graph.getNode (index);
}

const AudioProcessorGraph::Node::Ptr FilterGraph::getNodeForId (const uint32 uid) const throw()
{
    return graph.getNodeForId (AudioProcessorGraph::NodeID(uid));
}

#include "SessionLog.h"
std::unique_ptr<AudioPluginInstance> FilterGraph::createGraphPlugin(const PluginDescription& description,
                                                                   String& error, bool initiallyBypassed)
{
  const auto sampleRate = graph.getSampleRate() > 0.0 ? graph.getSampleRate() : 44100.0;
  const auto blockSize = graph.getBlockSize() > 0 ? graph.getBlockSize() : 512;
  SessionLog::write("Loading " + description.name + " from " + description.fileOrIdentifier);
  const auto createStart = Time::getMillisecondCounterHiRes();
  auto plugin = AudioPluginFormatManagerSingleton::getInstance()
                  .createPluginInstance(description, sampleRate, blockSize, error);
  const auto createMs = Time::getMillisecondCounterHiRes() - createStart;
  if (LogFile::getInstance().getIsLogging())
    LogFile::getInstance().logEvent("Pedalboard", (plugin ? "Create " : "Failed to create ")
      + description.name + " (ms): " + String(createMs, 3));
  SessionLog::write(plugin ? "Loaded " + description.name : "Failed " + description.name + " " + error);
  if (!plugin || dynamic_cast<AudioProcessorGraph::AudioGraphIOProcessor*>(plugin.get())
              || dynamic_cast<MidiInterceptor*>(plugin.get()) || dynamic_cast<OscInput*>(plugin.get()))
    return plugin;

  auto wrapped = std::make_unique<BypassableInstance>(plugin.get(), initiallyBypassed);
  plugin.release();
  return wrapped;
}

void FilterGraph::addFilter (const PluginDescription* desc, double x, double y)
{
    if (desc != 0)
    {
        String errorMessage;
        const auto addStart = Time::getMillisecondCounterHiRes();
        auto instance = createGraphPlugin(*desc, errorMessage);
        AudioProcessorGraph::Node::Ptr node;
        if (instance)
          node = graph.addNode(std::move(instance));

        if (node)
        {
            if (LogFile::getInstance().getIsLogging())
              LogFile::getInstance().logEvent("Pedalboard", "Add " + desc->name
                + " including creation and graph insertion (ms): "
                + String(Time::getMillisecondCounterHiRes() - addStart, 3));
            node->properties.set ("x", x);
            node->properties.set ("y", y);
            PropertiesSingleton::normalizeFavoritePluginVariants({ *desc });
            // Only fresh additions inherit the default. Patch and history
            // restoration use the individual node's saved port layout.
            const auto variantId = PropertiesSingleton::getFavoriteVariantIdentifier(*desc);
            node->properties.set("pluginFavoriteIdentifier", variantId);
            node->properties.set("forceStereoPair", PropertiesSingleton::prefersStereoPair(variantId));
            changed();
        }
        else
        {
            AlertWindow::showMessageBox (AlertWindow::WarningIcon,
                                         TRANS("Couldn't create filter"),
                                         errorMessage);
        }
    }
}

void FilterGraph::addFilter(AudioPluginInstance *plugin, double x, double y)
{
	if(plugin != 0)
    {
        String errorMessage;

        auto ownedPlugin = std::unique_ptr<AudioPluginInstance>(plugin);
        auto instance = std::make_unique<BypassableInstance>(ownedPlugin.get());
        ownedPlugin.release();
        auto node = graph.addNode(std::move(instance));

        if (node)
        {
            node->properties.set("x", x);
            node->properties.set("y", y);
            changed();
        }
        else
        {
            AlertWindow::showMessageBox(AlertWindow::WarningIcon,
                                        TRANS("Couldn't create filter"),
                                        errorMessage);
        }
    }
}

void FilterGraph::removeFilter (const uint32 id)
{
    //PluginWindow::closeCurrentlyOpenWindowsFor (id);

    if (graph.removeNode (AudioProcessorGraph::NodeID(id)))
        changed();
}

void FilterGraph::disconnectFilter (const uint32 id)
{
    if (graph.disconnectNode (AudioProcessorGraph::NodeID(id)))
        changed();
}

void FilterGraph::removeIllegalConnections()
{
    if (graph.removeIllegalConnections())
        changed();
}

void FilterGraph::setNodePosition (const int nodeId, double x, double y)
{
    const AudioProcessorGraph::Node::Ptr n (graph.getNodeForId (AudioProcessorGraph::NodeID(static_cast<uint32>(nodeId))));

    if (n)
    {
        n->properties.set ("x", jlimit (0.0, 1.0, x));
        n->properties.set ("y", jlimit (0.0, 1.0, y));
    }
}

void FilterGraph::getNodePosition (const int nodeId, double& x, double& y) const
{
    x = y = 0;

    const AudioProcessorGraph::Node::Ptr n (graph.getNodeForId (AudioProcessorGraph::NodeID(static_cast<uint32>(nodeId))));

    if (n)
    {
        //x = n->properties.getDoubleValue ("x");
        x = n->properties.getWithDefault ("x", 0.0);
        //y = n->properties.getDoubleValue ("y");
        y = n->properties.getWithDefault ("y", 0.0);
    }
}

//==============================================================================
namespace
{
  AudioProcessorGraph::Connection makeGraphConnection(uint32 sourceId, int sourceChannel,
                                                      uint32 destinationId, int destinationChannel)
  {
    return {{AudioProcessorGraph::NodeID(sourceId), sourceChannel},
            {AudioProcessorGraph::NodeID(destinationId), destinationChannel}};
  }
}

std::vector<AudioProcessorGraph::Connection> FilterGraph::getConnections() const
{
  return graph.getConnections();
}

bool FilterGraph::hasConnection(uint32 sourceFilterUID, int sourceFilterChannel,
                                uint32 destFilterUID, int destFilterChannel) const throw()
{
  return graph.isConnected(makeGraphConnection(sourceFilterUID, sourceFilterChannel,
                                               destFilterUID, destFilterChannel));
}

bool FilterGraph::canConnect (uint32 sourceFilterUID, int sourceFilterChannel,
                              uint32 destFilterUID, int destFilterChannel) const throw()
{
    return graph.canConnect (makeGraphConnection(sourceFilterUID, sourceFilterChannel, destFilterUID, destFilterChannel));
}

bool FilterGraph::addConnection (uint32 sourceFilterUID, int sourceFilterChannel,
                                 uint32 destFilterUID, int destFilterChannel)
{
    const bool result = graph.addConnection (makeGraphConnection(sourceFilterUID, sourceFilterChannel, destFilterUID, destFilterChannel));

    if (result)
        changed();

    return result;
}

void FilterGraph::removeConnection (const int index)
{
  const auto connections = graph.getConnections();
  if (index >= 0 && static_cast<size_t>(index) < connections.size())
    graph.removeConnection(connections[static_cast<size_t>(index)]);
    changed();
}

void FilterGraph::removeConnection (uint32 sourceFilterUID, int sourceFilterChannel,
                                    uint32 destFilterUID, int destFilterChannel)
{
    if (graph.removeConnection (makeGraphConnection(sourceFilterUID, sourceFilterChannel, destFilterUID, destFilterChannel)))
        changed();
}

void FilterGraph::clear(bool addAudioIn, bool addMidiIn, bool addAudioOut)
{
    InternalPluginFormat internalFormat;

    //PluginWindow::closeAllCurrentlyOpenWindows();

    graph.clear();

	if(addAudioIn)
	{
		addFilter (internalFormat.getDescriptionFor (InternalPluginFormat::audioInputFilter),
				   10.0f, 10.0f);
	}

	if(addMidiIn)
	{
		addFilter (internalFormat.getDescriptionFor (InternalPluginFormat::midiInputFilter),
				   10.0f, 120.0f);
	}

	if(addAudioOut)
	{
		addFilter (internalFormat.getDescriptionFor (InternalPluginFormat::audioOutputFilter),
				   892.0f, 10.0f);
	}

    changed();
}

//==============================================================================
String FilterGraph::getDocumentTitle()
{
    if (! getFile().exists())
        return "Unnamed";

    return getFile().getFileNameWithoutExtension();
}

Result FilterGraph::loadDocument (const File& file)
{
    /*XmlDocument doc (file);
    XmlElement* xml = doc.getDocumentElement();

    if (xml == 0 || ! xml->hasTagName (L"FILTERGRAPH"))
    {
        delete xml;
		return Result::fail("Not a valid filter graph file");
    }

    restoreFromXml (*xml);
    delete xml;*/

	jassert(false);
	return Result::ok();
}

Result FilterGraph::saveDocument (const File& file)
{
    /*XmlElement* xml = createXml();

    String error;

    if (! xml->writeToFile (file, String()))
		return Result::fail("Couldn't write to the file");

    delete xml;*/
	jassert(false); //Pretty sure this is never used, but just to be sure...
	return Result::ok();
}

File FilterGraph::getLastDocumentOpened()
{
    RecentlyOpenedFilesList recentFiles;
    recentFiles.restoreFromString (PropertiesSingleton::getInstance().getUserSettings()->getValue ("recentFilterGraphFiles"));

    return recentFiles.getFile (0);
}

void FilterGraph::setLastDocumentOpened (const File& file)
{
    RecentlyOpenedFilesList recentFiles;
    recentFiles.restoreFromString (PropertiesSingleton::getInstance().getUserSettings()->getValue ("recentFilterGraphFiles"));

    recentFiles.addFile (file);

    PropertiesSingleton::getInstance().getUserSettings()->setValue ("recentFilterGraphFiles", recentFiles.toString());
}

//==============================================================================
XmlElement* FilterGraph::createNodeXml(AudioProcessorGraph::Node* const node,
								 const OscMappingManager& oscManager) throw()
{
    AudioPluginInstance *plugin = dynamic_cast<AudioPluginInstance *>(node->getProcessor());
	BypassableInstance *bypassable = dynamic_cast<BypassableInstance *>(plugin);

    if (plugin == 0)
    {
        jassertfalse;
        return 0;
    }

    XmlElement* e = new XmlElement ("FILTER");
    e->setAttribute("uid", (int) node->nodeID.uid);
    /*e->setAttribute(L"x", node->properties.getDoubleValue("x"));
    e->setAttribute(L"y", node->properties.getDoubleValue("y"));
    e->setAttribute(L"uiLastX", node->properties.getIntValue("uiLastX"));
    e->setAttribute(L"uiLastY", node->properties.getIntValue("uiLastY"));*/
    e->setAttribute("x", (double)node->properties.getWithDefault("x", 0.0));
    e->setAttribute("y", (double)node->properties.getWithDefault("y", 0.0));
    e->setAttribute("uiLastX", (int)node->properties.getWithDefault("uiLastX", 0.0));
    e->setAttribute("uiLastY", (int)node->properties.getWithDefault("uiLastY", 0.0));
    e->setAttribute("windowOpen", (bool)node->properties.getWithDefault("windowOpen", false));
    for (const auto* key : { "revealedInputChannels", "revealedOutputChannels" })
      if (node->properties[key].toString().isNotEmpty())
        e->setAttribute(key, node->properties[key].toString());
    if (static_cast<bool>(node->properties.getWithDefault("forceStereoPair", false)))
      e->setAttribute("forceStereoPair", true);
	e->setAttribute("program", node->getProcessor()->getCurrentProgram());
	if(bypassable)
	{
	  e->setAttribute("bypassed", bypassable->getBypass());
		e->setAttribute("oscMIDIAddress", oscManager.getMIDIProcessorAddress(bypassable));
		e->setAttribute("MIDIChannel", bypassable->getMIDIChannel());
	}

    PluginDescription pd;

    plugin->fillInPluginDescription (pd);

    e->addChildElement (pd.createXml().release());

    XmlElement* state = new XmlElement ("STATE");

    MemoryBlock m;
    node->getProcessor()->getStateInformation (m);
    state->addTextElement (m.toBase64Encoding());
    e->addChildElement (state);

    return e;
}

void FilterGraph::createNodeFromXml(const XmlElement& xml,
									OscMappingManager& oscManager)
{
	String midiAddress;
    String errorMessage;
    PluginDescription pd;
    forEachXmlChildElement (xml, e)
    {
        if (pd.loadFromXml (*e))
            break;
    }

  const auto prefix = "Node " + xml.getStringAttribute("uid") + " " + pd.name
                    + " [" + pd.pluginFormatName + "] ";
  logBoardLoad(prefix + pd.fileOrIdentifier);
  auto instance = createGraphPlugin(pd, errorMessage, xml.getBoolAttribute("bypassed", false));
  if (!instance)
  {
    logBoardLoad(prefix + "FAILED to create plugin: " + errorMessage);
    return;
  }

  const auto uid = AudioProcessorGraph::NodeID(static_cast<uint32>(xml.getIntAttribute("uid")));
  auto node = graph.addNode(std::move(instance), uid);
  if (!node)
  {
    logBoardLoad(prefix + "FAILED to add graph node");
    return;
  }

  auto* bypassable = dynamic_cast<BypassableInstance*>(node->getProcessor());
  PropertiesSingleton::normalizeFavoritePluginVariants({ pd });
  node->properties.set("pluginFavoriteIdentifier", PropertiesSingleton::getFavoriteVariantIdentifier(pd));

  // Selecting a program can reset parameters. Restore the exact saved state last.
  node->getProcessor()->setCurrentProgram(xml.getIntAttribute("program"));
    const XmlElement* const state = xml.getChildByName ("STATE");

    if (state != 0)
    {
        MemoryBlock m;
        if (!m.fromBase64Encoding(state->getAllSubText()))
          logBoardLoad(prefix + "Invalid saved state encoding");

        node->getProcessor()->setStateInformation (m.getData(), m.getSize());
    }

  const auto* processor = node->getProcessor();
  logBoardLoad(prefix + "loaded, inputs=" + String(processor->getTotalNumInputChannels())
               + ", outputs=" + String(processor->getTotalNumOutputChannels()));

    node->properties.set ("x", xml.getDoubleAttribute ("x"));
    node->properties.set ("y", xml.getDoubleAttribute ("y"));
    node->properties.set ("uiLastX", xml.getIntAttribute ("uiLastX"));
    node->properties.set ("uiLastY", xml.getIntAttribute ("uiLastY"));
    node->properties.set ("windowOpen", xml.getIntAttribute ("windowOpen"));
    for (const auto* key : { "revealedInputChannels", "revealedOutputChannels" })
      if (xml.hasAttribute(key))
        node->properties.set(key, xml.getStringAttribute(key));
    node->properties.set("forceStereoPair", xml.getBoolAttribute("forceStereoPair", false));

	midiAddress = xml.getStringAttribute("oscMIDIAddress");
	if(bypassable)
	{
		if(!midiAddress.isEmpty())
			oscManager.registerMIDIProcessor(midiAddress, bypassable);

		bypassable->setMIDIChannel(xml.getIntAttribute("MIDIChannel"));
	}

  if (bypassable != nullptr)
  {
    const ScopedLock lock(graph.getCallbackLock());
    bypassable->refreshReportedLatency();
  }
}

XmlElement* FilterGraph::createXml(const OscMappingManager& oscManager) const
{
    XmlElement* xml = new XmlElement("FILTERGRAPH");

    int i;
    for(i=0;i<graph.getNumNodes();++i)
        xml->addChildElement(createNodeXml(graph.getNode(i), oscManager));

    for (const auto& connection : graph.getConnections())
    {
        XmlElement* e = new XmlElement ("CONNECTION");

        e->setAttribute ("srcFilter", (int) connection.source.nodeID.uid);
        e->setAttribute ("srcChannel", connection.source.channelIndex);
        e->setAttribute ("dstFilter", (int) connection.destination.nodeID.uid);
        e->setAttribute ("dstChannel", connection.destination.channelIndex);

        xml->addChildElement (e);
    }

    return xml;
}

void FilterGraph::restoreFromXml(const XmlElement& xml,
								 OscMappingManager& oscManager)
{
  StringArray formats;
  for (auto* format : AudioPluginFormatManagerSingleton::getInstance().getFormats())
    formats.add(format->getName());
  logBoardLoad("Registered formats: " + formats.joinIntoString(", "));
  clear(false, false, false);

    forEachXmlChildElementWithTagName (xml, e, "FILTER")
    {
        createNodeFromXml (*e, oscManager);
        changed();
    }

  int savedConnections = 0;
  forEachXmlChildElementWithTagName (xml, e2, "CONNECTION")
  {
    ++savedConnections;
    const auto source = static_cast<uint32>(e2->getIntAttribute("srcFilter"));
    const auto dest = static_cast<uint32>(e2->getIntAttribute("dstFilter"));
    const int out = e2->getIntAttribute("srcChannel");
    const int in = e2->getIntAttribute("dstChannel");
    if (!addConnection(source, out, dest, in))
    {
      String reason;
      if (!getNodeForId(source)) reason += " missing source";
      if (!getNodeForId(dest)) reason += " missing destination";
      if (reason.isEmpty()) reason = " graph rejected connection";
      logBoardLoad("FAILED " + String(source) + ":" + String(out) + " -> "
                   + String(dest) + ":" + String(in) + reason);
    }
  }

  graph.removeIllegalConnections();
  logBoardLoad("Restored " + String(graph.getNumNodes()) + " nodes, "
               + String(static_cast<int>(graph.getConnections().size())) + "/"
               + String(savedConnections) + " connections");
}
