//	PluginField.cpp - Field representing the signal path through the app.
//	----------------------------------------------------------------------------
//	This file is part of Pedalboard2, an audio plugin host.
//	Copyright (c) 2009 Niall Moody.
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

#include "PluginField.h"
#include "CableRouting.h"
#include "ExchangeRouting.h"
#include "FilterGraph.h"
#include "PluginComponent.h"
#include "PluginSelector.h"
#include "Mapping.h"
#include "LogFile.h"
#include "InternalFilters.h"
#include "PropertiesSingleton.h"
#include "ColourScheme.h"
#include "MainTransport.h"
#include "PedalboardProcessors.h"
#include "BypassableInstance.h"
#include "AudioSingletons.h"

#include "NiallsOSCLib/OSCMessage.h"
#include "NiallsOSCLib/OSCBundle.h"

#include <functional>
#include <cmath>
#include <set>
#include <tuple>

using namespace std;

//------------------------------------------------------------------------------
PluginField::PluginField(FilterGraph *filterGraph,
						 KnownPluginList *list,
						 ApplicationCommandManager *appManager):
signalPath(filterGraph),
pluginList(list),
midiManager(appManager),
oscManager(appManager),
draggingConnection(0),
tempo(120.0),
displayDoubleClickMessage(true)
{
	int i;

	soundSteps = PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("SoundSteps", false);
	audioInputEnabled = PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("AudioInput", true);
	midiInputEnabled = PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("MidiInput", true);
	oscInputEnabled = PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("OscInput", true);

	autoMappingsWindow = PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("AutoMappingsWindow", true);

	//Inform the signal path about our AudioPlayHead.
  signalPath->getGraph().setPlayHead(&playHead);

	//Add OSC input.
	if(oscInputEnabled)
	{
		OscInput p;
		PluginDescription desc;

        p.fillInPluginDescription(desc);

		signalPath->addFilter(&desc, 10, 215);
	}

	//Setup gui.
  PropertiesSingleton::normalizeFavoritePluginVariants(pluginList->getTypes());
	for(i=0;i<signalPath->getNumFilters();++i)
		addFilter(i);

	//Add MidiInterceptor.
	if(midiInputEnabled)
	{
		MidiInterceptor p;
		PluginDescription desc;

        p.fillInPluginDescription(desc);

		signalPath->addFilter(&desc, 100, 100);

		//And connect it up to the midi input.
		{
			uint32 midiInput = 0;
			uint32 midiInterceptor = 0;

			for(i=0;i<signalPath->getNumFilters();++i)
			{
				if(signalPath->getNode(i)->getProcessor()->getName().equalsIgnoreCase("MIDI Input"))
					midiInput = signalPath->getNode(i)->nodeID.uid;
				else if(signalPath->getNode(i)->getProcessor()->getName() == "Midi Interceptor")
				{
					midiInterceptor = signalPath->getNode(i)->nodeID.uid;
					dynamic_cast<MidiInterceptor *>(signalPath->getNode(i)->getProcessor())->setManager(&midiManager);
				}
			}
			signalPath->addConnection(midiInput,
									  AudioProcessorGraph::midiChannelIndex,
									  midiInterceptor,
									  AudioProcessorGraph::midiChannelIndex);
		}
	}

	setWantsKeyboardFocus(true);

	startTimer(50);
}

//------------------------------------------------------------------------------
PluginField::~PluginField()
{
  dismissPluginSelector();
	int i;
	multimap<uint32, Mapping *>::iterator it;

	//If we don't do this, the connections will try to contact their pins, which
	//may have already been deleted.
	for(i=(getNumChildComponents()-1);i>=0;--i)
	{
		PluginConnection *connection = dynamic_cast<PluginConnection *>(getChildComponent(i));
		
		if(connection)
		{
			removeChildComponent(connection);
			delete connection;
		}
	}

	for(it=mappings.begin();it!=mappings.end();++it)
		delete it->second;

	deleteAllChildren();
  cancelPendingUpdate();
}

//------------------------------------------------------------------------------
void PluginField::paint(Graphics& g)
{
	g.fillAll(ColourScheme::getInstance().colours[L"Field Background"]);

	if(displayDoubleClickMessage)
	{
		g.setColour(ColourScheme::getInstance().colours[L"Text Colour"].withAlpha(0.5f));
		g.drawText("<double-click to add processor>",
				   400,
				   230,
				   300,
				   30,
				   Justification(Justification::centredLeft),
				   false);
	}
}

//------------------------------------------------------------------------------
void PluginField::mouseDown(const MouseEvent& e)
{
  if (auto* pin = dynamic_cast<PluginPinComponent*>(getPinAt(e.x, e.y)))
  {
    clearPluginSelection();
    if (pin->getDirection() && e.mods.isLeftButtonDown())
      addConnection(pin, e.mods.isShiftDown() && !pin->getParameterPin());
    return;
  }
  clearPluginSelection();
  if (e.mods.isLeftButtonDown() && e.getNumberOfClicks() == 1)
  {
    rubberBandActive = true;
    selectionAnchor = e.getPosition();
    selectionBounds = {};
    beginDragAutoRepeat(30);
    return;
  }
  if (e.getNumberOfClicks() != 2 || !e.mods.isLeftButtonDown())
    return;

  auto plugins = pluginList->getTypes();
  if (PropertiesSingleton::normalizeFavoritePluginVariants(plugins)) refreshPluginFavorites();
  const auto blacklist = PropertiesSingleton::getBlacklistedPluginVariants();
  plugins.removeIf([&blacklist](const PluginDescription& plugin)
  {
    return blacklist.contains(plugin.createIdentifierString());
  });

  dismissPluginSelector();
  class PendingNode : public Component
  {
  public:
    void paint(Graphics& g) override
    {
      auto bounds = getLocalBounds().toFloat().reduced(1.0f);
      Path silhouette;
      silhouette.addRoundedRectangle(bounds, 5.0f);
      silhouette.startNewSubPath(bounds.getX(), 20.0f);
      silhouette.lineTo(bounds.getRight(), 20.0f);
      Path outline;
      const float dashes[] = { 5.0f, 3.0f };
      PathStrokeType(1.5f).createDashedStroke(outline, silhouette, dashes, 2);
      g.setColour(Colour(0xff777777));
      g.fillPath(outline);
    }
  };
  auto* placeholder = new PendingNode;
  placeholder->setInterceptsMouseClicks(false, false);
  placeholder->setBounds(e.x, e.y, 150, 76);
  addAndMakeVisible(placeholder);
  placeholder->toFront(false);
  pendingPluginNode = placeholder;
  Component::SafePointer<Component> pending(placeholder);
  Component::SafePointer<PluginField> field(this);
  const auto position = e.getPosition();
  activePluginSelector = &launchPluginSelector(std::move(plugins), localAreaToGlobal(placeholder->getBounds()),
    [field, pending, position](const PluginDescription& plugin) mutable
    {
      if (field == nullptr || pending == nullptr) return;
      delete pending.getComponent();
      if (PropertiesSingleton::getBlacklistedPluginVariants().contains(plugin.createIdentifierString()))
        return;
      const auto previousCount = field->signalPath->getNumFilters();
      field->signalPath->addFilter(&plugin, position.x, position.y);
      if (field->signalPath->getNumFilters() > previousCount)
      {
        field->addNewPlugin(field->signalPath->getNumFilters() - 1);
        field->clearDoubleClickMessage();
      }
    },
    [pending] { if (pending != nullptr) delete pending.getComponent(); },
    [field]() mutable { if (field != nullptr) field->refreshPluginFavorites(); });
}

void PluginField::dismissPluginSelector()
{
  if (activePluginSelector != nullptr) activePluginSelector->dismiss();
  activePluginSelector = nullptr;
  if (pendingPluginNode != nullptr) delete pendingPluginNode.getComponent();
}

void PluginField::refreshPluginFavorites()
{
  const auto favorites = PropertiesSingleton::getFavoritePluginVariants();
  for (auto* child : getChildren())
    if (auto* plugin = dynamic_cast<PluginComponent*>(child)) plugin->refreshFavorite(favorites);
}

void PluginField::mouseDrag(const MouseEvent& e)
{
  if (rubberBandActive)
  {
    if (auto* viewport = findParentComponentOfClass<Viewport>())
    {
      const auto event = e.getEventRelativeTo(viewport);
      viewport->autoScroll(event.x, event.y, 20, 4);
    }
    updateRubberBand(e.getEventRelativeTo(this).getPosition());
    return;
  }
  dragConnection(e.x, e.y);
}

void PluginField::mouseUp(const MouseEvent& e)
{
  if (rubberBandActive)
  {
    if (e.mouseWasDraggedSinceMouseDown()) updateRubberBand(e.getPosition());
    rubberBandActive = false;
    selectionBounds = {};
    repaint();
    return;
  }
  releaseConnection(e.x, e.y);
}

bool PluginField::keyPressed(const KeyPress& key)
{
  if (key == KeyPress::escapeKey && (routingActive || draggingConnection != nullptr))
  {
    cancelRoutingDrag();
    return true;
  }
  if (key == KeyPress::escapeKey)
  {
    clearPluginSelection();
    return true;
  }
  return false;
}

//------------------------------------------------------------------------------
void PluginField::changeListenerCallback(ChangeBroadcaster *source)
{
	PluginComponent *pluginComp = dynamic_cast<PluginComponent *>(source);

	if(pluginComp)
	{
    triggerAsyncUpdate();
		repaint();
	}
}

void PluginField::resizeToFitPlugins()
{
  Point<int> extent;
  for (auto* child : getChildren())
    if (auto* plugin = dynamic_cast<PluginComponent*>(child))
      if (plugin->isVisible())
      {
        extent.x = jmax(extent.x, plugin->getRight());
        extent.y = jmax(extent.y, plugin->getBottom());
      }

  auto available = Point<int>(getWidth(), getHeight());
  if (auto* viewport = findParentComponentOfClass<Viewport>())
  {
    available = { viewport->getWidth(), viewport->getHeight() };
    const auto bar = viewport->getScrollBarThickness();
    // Account for the space occupied by a necessary scrollbar. Merely filling
    // the viewport must never make the other scrollbar appear.
    const bool horizontal = extent.x > available.x;
    const bool vertical = extent.y > available.y;
    const bool showHorizontal = horizontal || (vertical && extent.x > available.x - bar);
    const bool showVertical = vertical || (horizontal && extent.y > available.y - bar);
    if (showVertical) available.x = jmax(0, available.x - bar);
    if (showHorizontal) available.y = jmax(0, available.y - bar);
    // Clamp against the new scroll range before shrinking the component.
    // Otherwise an old negative origin can make JUCE reserve both bars.
    const auto position = viewport->getViewPosition();
    viewport->setViewPosition(jlimit(0, jmax(0, extent.x - available.x), position.x),
                              jlimit(0, jmax(0, extent.y - available.y), position.y));
  }
  setSize(jmax(extent.x, available.x), jmax(extent.y, available.y));
}

//------------------------------------------------------------------------------
void PluginField::timerCallback()
{
  if (exchangeHighlightUntil > 0.0 && Time::getMillisecondCounterHiRes() >= exchangeHighlightUntil)
    clearExchangeHighlight();
	int i;

	for(i=0;i<getNumChildComponents();++i)
	{
		PluginComponent *comp = dynamic_cast<PluginComponent *>(getChildComponent(i));

		if(comp)
			comp->timerUpdate();
	}
}

//------------------------------------------------------------------------------
bool PluginField::isInterestedInFileDrag(const StringArray& files)
{
	int i;
	bool retval = false;

	for(i=0;i<files.size();++i)
	{
		//If they're plugins.
#ifdef WIN32
		if(files[i].endsWith(".dll"))
		{
			retval = true;
			break;
		}
#elif defined(__APPLE__)
		if(files[i].endsWith(".vst") || files[i].endsWith(".component"))
		{
			retval = true;
			break;
		}
#endif
		//If they're sound files.
		else if(files[i].endsWith(".wav") ||
				files[i].endsWith(".aif") ||
				files[i].endsWith(".aiff") ||
				files[i].endsWith(".ogg")||
				files[i].endsWith(".flac")||
				files[i].endsWith(".wma"))
		{
			retval = true;
			break;
		}
	}

	return retval;
}

//------------------------------------------------------------------------------
void PluginField::filesDropped(const StringArray& files, int x, int y)
{
	int i;
	bool soundsInArray = false;
	bool pluginsInArray = false;
	OwnedArray<PluginDescription> foundPlugins;

	for(i=0;i<files.size();++i)
	{
		//If they're plugins.
#ifdef WIN32
		if(files[i].endsWith(".dll"))
			pluginsInArray = true;
#elif defined(__APPLE__)
		if(files[i].endsWith(".vst") || files[i].endsWith(".component"))
			pluginsInArray = true;
#endif
		//If they're sound files.
		else if(files[i].endsWith(".wav") ||
				files[i].endsWith(".aif") ||
				files[i].endsWith(".aiff") ||
				files[i].endsWith(".ogg")||
				files[i].endsWith(".flac")||
				files[i].endsWith(".wma"))
		{
			soundsInArray = true;
		}
	}

	if(pluginsInArray)
	{
		pluginList->scanAndAddDragAndDroppedFiles(AudioPluginFormatManagerSingleton::getInstance(),
												  files,
												  foundPlugins);

		for(i=0;i<foundPlugins.size();++i)
		{
			int pluginIndex = signalPath->getNumFilters()-1;

			signalPath->addFilter(foundPlugins[i],
								  (double)x,
								  (double)y);

			//Make sure the plugin got created before we add a component for it.
			if((signalPath->getNumFilters()-1) > pluginIndex)
			{
				pluginIndex = signalPath->getNumFilters()-1;

				addNewPlugin(pluginIndex);
			}

			x += 100;
			y += 100;
		}
	}

	if(soundsInArray)
	{
		for(i=0;i<files.size();++i)
		{
			int pluginIndex = signalPath->getNumFilters()-1;

			signalPath->addFilter(new FilePlayerProcessor(File(files[i])),
								  (double)x,
								  (double)y);

			//Make sure the plugin got created before we add a component for it.
			if((signalPath->getNumFilters()-1) > pluginIndex)
			{
				pluginIndex = signalPath->getNumFilters()-1;

				addNewPlugin(pluginIndex);

				clearDoubleClickMessage();
			}
		}
	}
}

//------------------------------------------------------------------------------
Optional<AudioPlayHead::PositionInfo> PluginField::BoardPlayHead::getPosition() const
{
  PositionInfo result;
  result.setBpm(bpm.load(std::memory_order_relaxed));
  result.setTimeInSamples(0);
  result.setTimeSignature(TimeSignature { 4, 4 });
  result.setTimeInSeconds(0.0);
  result.setEditOriginTime(0.0);
  result.setPpqPosition(0.0);
  result.setPpqPositionOfLastBarStart(0.0);
  result.setIsPlaying(MainTransport::getInstance()->getState());
  return result;
}

//------------------------------------------------------------------------------
void PluginField::enableAudioInput(bool val)
{
  if (val != audioInputEnabled) history.clear();
	int i;

	audioInputEnabled = val;

	if(!val)
	{
		//Delete the filter(s) in the signal path.
		for(i=(signalPath->getNumFilters()-1);i>=0;--i)
		{
			if(signalPath->getNode(i)->getProcessor()->getName() == "Audio Input")
				deleteFilter(signalPath->getNode(i));
		}

		//Delete the associated "Audio Input" PluginComponent(s).
		for(i=(getNumChildComponents()-1);i>=0;--i)
		{
			PluginComponent *comp = dynamic_cast<PluginComponent *>(getChildComponent(i));

			if(comp)
			{
				if(comp->getNode()->getProcessor()->getName() == "Audio Input")
					delete removeChildComponent(i);
			}
		}
	}
	else
	{
		InternalPluginFormat internalFormat;

		//Add the filter to the signal path.
		signalPath->addFilter(internalFormat.getDescriptionFor(InternalPluginFormat::audioInputFilter),
				              10.0f, 10.0f);

		//Add the associated PluginComponent.
		addFilter(signalPath->getNumFilters()-1);
	}
}

//------------------------------------------------------------------------------
void PluginField::enableMidiInput(bool val)
{
  if (val != midiInputEnabled) history.clear();
	int i;
	AudioProcessorGraph::Node *tempNode = 0;
	multimap<uint32, Mapping *>::iterator it;

	midiInputEnabled = val;

	if(!val)
	{
		//Delete mappings.
		for(it=mappings.begin();it!=mappings.end();)
		{
			MidiMapping *midiMapping = dynamic_cast<MidiMapping *>(it->second);

			if(midiMapping)
			{
				delete it->second;
				mappings.erase(it++);
			}
			else
				++it;
		}

		//Midi Input filter.
		{
			//Delete filter.
			for(i=(signalPath->getNumFilters()-1);i>=0;--i)
			{
				if(signalPath->getNode(i)->getProcessor()->getName().equalsIgnoreCase("MIDI Input"))
				{
					tempNode = signalPath->getNode(i);
					deleteFilter(tempNode);
				}
			}

			//Delete PluginComponent.
			for(i=(getNumChildComponents()-1);i>=0;--i)
			{
				PluginComponent *comp = dynamic_cast<PluginComponent *>(getChildComponent(i));

				if(comp)
				{
					if(comp->getNode() == tempNode)
						delete removeChildComponent(i);
				}
			}
		}
		//Midi Interceptor filter.
		{
			//Delete filter.
			for(i=(signalPath->getNumFilters()-1);i>=0;--i)
			{
				if(signalPath->getNode(i)->getProcessor()->getName() == "Midi Interceptor")
					deleteFilter(signalPath->getNode(i));
			}
		}
	}
	else
	{
		InternalPluginFormat internalFormat;

		//Add the filter to the signal path.
		signalPath->addFilter(internalFormat.getDescriptionFor(InternalPluginFormat::midiInputFilter),
				              10.0f, 120.0f);

		//Add the associated PluginComponent.
		addFilter(signalPath->getNumFilters()-1);

		//Add the Midi Interceptor too.
		{
			MidiInterceptor p;
			PluginDescription desc;

			p.fillInPluginDescription(desc);

			signalPath->addFilter(&desc, 100, 100);

			//And connect it up to the midi input.
			{
				uint32 midiInput = 0;
				uint32 midiInterceptor = 0;

				for(i=0;i<signalPath->getNumFilters();++i)
				{
					if(signalPath->getNode(i)->getProcessor()->getName().equalsIgnoreCase("MIDI Input"))
						midiInput = signalPath->getNode(i)->nodeID.uid;
					else if(signalPath->getNode(i)->getProcessor()->getName() == "Midi Interceptor")
					{
						midiInterceptor = signalPath->getNode(i)->nodeID.uid;
						dynamic_cast<MidiInterceptor *>(signalPath->getNode(i)->getProcessor())->setManager(&midiManager);
					}
				}
				signalPath->addConnection(midiInput,
										  AudioProcessorGraph::midiChannelIndex,
										  midiInterceptor,
										  AudioProcessorGraph::midiChannelIndex);
			}
		}
	}
}

//------------------------------------------------------------------------------
void PluginField::enableOscInput(bool val)
{
  if (val != oscInputEnabled) history.clear();
	int i;
	multimap<uint32, Mapping *>::iterator it;
	AudioProcessorGraph::Node *tempNode = 0;

	oscInputEnabled = val;

	if(!val)
	{
		//Delete mappings.
		for(it=mappings.begin();it!=mappings.end();)
		{
			OscMapping *oscMapping = dynamic_cast<OscMapping *>(it->second);

			if(oscMapping)
			{
				delete it->second;
				mappings.erase(it++);
			}
			else
				++it;
		}

		//Delete filter.
		for(i=(signalPath->getNumFilters()-1);i>=0;--i)
		{
			if(signalPath->getNode(i)->getProcessor()->getName() == "OSC Input")
			{
				tempNode = signalPath->getNode(i);
				deleteFilter(tempNode);
			}
		}

		//Delete PluginComponent.
		for(i=(getNumChildComponents()-1);i>=0;--i)
		{
			PluginComponent *comp = dynamic_cast<PluginComponent *>(getChildComponent(i));

			if(comp)
			{
				if(comp->getNode() == tempNode)
					delete removeChildComponent(i);
			}
		}
	}
	else
	{
		OscInput p;
		PluginDescription desc;

        p.fillInPluginDescription(desc);

		signalPath->addFilter(&desc, 10, 215);

		addFilter(signalPath->getNumFilters()-1);
	}
}

//------------------------------------------------------------------------------
void PluginField::setAutoMappingsWindow(bool val)
{
	autoMappingsWindow = val;
}

//------------------------------------------------------------------------------
void PluginField::setTempo(double val)
{
  // The text editor also sends intermediate values while the field is empty.
  if (std::isfinite(val) && val > 0.0)
    tempo.store(val, std::memory_order_relaxed);
}

//------------------------------------------------------------------------------
void PluginField::addFilter(int index, bool broadcastChangeMessage)
{
	int x, y;
	PluginComponent *plugin;
	AudioProcessorGraph::Node *node;

	if (index >= 0 && index < signalPath->getNumFilters())
	{
		node = signalPath->getNode(index);

		if(node->getProcessor()->getName() != "Midi Interceptor")
		{
			//Make sure the plugin knows about the AudioPlayHead.
      node->getProcessor()->setPlayHead(&playHead);

			plugin = new PluginComponent(node);
      plugin->updateConnectedPorts(signalPath->getConnections());
			x = signalPath->getNode(index)->properties.getWithDefault("x", 0);
			y = signalPath->getNode(index)->properties.getWithDefault("y", 0);
			plugin->setTopLeftPosition(x, y);
			plugin->addChangeListener(this);
			addAndMakeVisible(plugin);

			if(LogFile::getInstance().getIsLogging())
			{
				String tempstr;

				tempstr << "Added plugin to signal path: " << node->getProcessor()->getName();
				LogFile::getInstance().logEvent("Pedalboard", tempstr);
			}

			//To make sure the plugin field bounds are correct.
			changeListenerCallback(plugin);

			if(broadcastChangeMessage)
				sendChangeMessage();
		}
	}
}

//------------------------------------------------------------------------------
void PluginField::deleteFilter(AudioProcessorGraph::Node *node)
{
  clearQuickUnpatchUndo();
  deferCableRouting = false;
	cancelRoutingDrag();
	int i;
	PluginConnection *connection;
	const uint32 uid = node->nodeID.uid;
	multimap<uint32, Mapping *>::iterator it;
	String pluginName = node->getProcessor()->getName();

	//Disconnect any PluginConnections.
	for(i=getNumChildComponents();i>=0;--i)
	{
		connection = dynamic_cast<PluginConnection *>(getChildComponent(i));

		if(connection)
		{
			const PluginPinComponent *src = connection->getSource();
			const PluginPinComponent *dest = connection->getDestination();
			uint32 srcId, destId;

			//Had a crash here once, where dest was 0. Not exactly sure why that
			//happened, but the following will at least prevent it happening
			//again...
			if(src)
				srcId = src->getUid();
			else
				srcId = 4294967295u;
			if(dest)
				destId = dest->getUid();
			else
				destId = 4294967295u;

			if((uid == srcId) || (uid == destId))
			{
				removeChildComponent(connection);
				delete connection;
			}
		}
	}

	//Delete any associated mappings.
	for(it=mappings.lower_bound(uid);
		it!=mappings.upper_bound(uid);
		++it)
	{
		delete it->second;
	}
	mappings.erase(uid);
  userNames.erase(uid);

	//Unregister the filter from wanting MIDI over OSC.
	{
		BypassableInstance *proc = dynamic_cast<BypassableInstance *>(node->getProcessor());

		if(proc)
			oscManager.unregisterMIDIProcessor(proc);
	}

	signalPath->disconnectFilter(uid);
	signalPath->removeFilter(uid);

	if(LogFile::getInstance().getIsLogging())
	{
		String tempstr;

		tempstr << "Deleted plugin from signal path: " << pluginName;
		LogFile::getInstance().logEvent("Pedalboard", tempstr);
	}

	sendChangeMessage();
}

//------------------------------------------------------------------------------
void PluginField::updateProcessorName(uint32 id, const String& val)
{
	userNames[id] = val;
}

//------------------------------------------------------------------------------
namespace
{
  using Graph = AudioProcessorGraph;

  class CableMenuCaption final : public PopupMenu::CustomComponent
  {
  public:
      CableMenuCaption(String source, String destination)
        : CustomComponent(false), sourceName(std::move(source)), destinationName(std::move(destination)) {}

    void getIdealSize(int& width, int& height) override
    {
        const auto font = ColourScheme::captionFont(17.1f);
        width = jmax(190, GlyphArrangement::getStringWidthInt(font, sourceName) + GlyphArrangement::getStringWidthInt(font, destinationName)
                          + arrowWidth + 20);
      height = 22;
    }

    void paint(Graphics& g) override
    {
      g.fillAll(Colour(0xff5140ac));
      g.setColour(Colours::white);
        const auto font = ColourScheme::captionFont(17.1f);
        g.setFont(font);
        auto bounds = getLocalBounds().reduced(10, 0);
        const int sourceWidth = GlyphArrangement::getStringWidthInt(font, sourceName);
        const int destinationWidth = GlyphArrangement::getStringWidthInt(font, destinationName);
        const int available = jmax(0, bounds.getWidth() - arrowWidth);
        const int sourceSpace = jmin(sourceWidth, roundToInt(float(available) * sourceWidth
          / jmax(1, sourceWidth + destinationWidth)));
        g.drawFittedText(sourceName, bounds.removeFromLeft(sourceSpace), Justification::centredLeft, 1);

        const auto arrow = bounds.removeFromLeft(arrowWidth).toFloat().withSizeKeepingCentre(12.0f, 9.0f);
        Path symbol;
        symbol.startNewSubPath(arrow.getX(), arrow.getCentreY());
        symbol.lineTo(arrow.getRight(), arrow.getCentreY());
        symbol.startNewSubPath(arrow.getRight() - 4.5f, arrow.getY());
        symbol.lineTo(arrow.getRight(), arrow.getCentreY());
        symbol.lineTo(arrow.getRight() - 4.5f, arrow.getBottom());
        g.strokePath(symbol, PathStrokeType(1.6f, PathStrokeType::curved, PathStrokeType::rounded));

        g.drawFittedText(destinationName, bounds, Justification::centredLeft, 1);
    }

  private:
      static constexpr int arrowWidth = 24;
      String sourceName, destinationName;
  };

  std::vector<Graph::Connection> connectStereo(Graph::NodeID sourceId, const PluginComponent::StereoPort& source,
                                               Graph::NodeID destId, const PluginComponent::StereoPort& destination)
  {
    return { { { sourceId, source.left }, { destId, destination.left } },
             { { sourceId, source.right }, { destId, destination.right } } };
  }
}

PluginComponent* PluginField::findPlugin(AudioProcessorGraph::NodeID id) const
{
  for (auto* child : getChildren())
    if (auto* plugin = dynamic_cast<PluginComponent*>(child))
      if (plugin->getNode()->nodeID == id)
        return plugin;
  return nullptr;
}

Point<int> PluginField::portCentre(AudioProcessorGraph::NodeAndChannel endpoint, bool output) const
{
  if (auto* plugin = findPlugin(endpoint.nodeID))
    if (auto* pin = output ? plugin->getOutputPin(endpoint.channelIndex) : plugin->getInputPin(endpoint.channelIndex))
      return getLocalPoint(pin, pin->getLocalBounds().getCentre());
  return {};
}

PluginField::Route PluginField::stereoRouteFor(const Connection& connection, bool fromOutput) const
{
  const auto anchor = fromOutput ? connection.source : connection.destination;
  const auto peer = fromOutput ? connection.destination : connection.source;
  const auto* anchorPlugin = findPlugin(anchor.nodeID);
  const auto* peerPlugin = findPlugin(peer.nodeID);
  if (anchorPlugin == nullptr || peerPlugin == nullptr)
    return {};

  const auto matchingPair = [](const PluginComponent& plugin, bool output, int channel)
  {
    const auto& ports = plugin.getStereoPorts();
    return std::find_if(ports.begin(), ports.end(), [=](const PluginComponent::StereoPort& port)
    {
      return port.output == output && (port.left == channel || port.right == channel);
    });
  };

  const auto anchorPair = matchingPair(*anchorPlugin, fromOutput, anchor.channelIndex);
  if (anchorPair == anchorPlugin->getStereoPorts().end())
    return {};

  const auto anchorIsLeft = anchor.channelIndex == anchorPair->left;
  const auto companionChannel = anchorIsLeft ? anchorPair->right : anchorPair->left;
  const auto pairWith = [&](const Connection& companion) -> Route
  {
    return anchorIsLeft ? Route { connection, companion } : Route { companion, connection };
  };

  const auto peerPair = matchingPair(*peerPlugin, !fromOutput, peer.channelIndex);
  if (peerPair != peerPlugin->getStereoPorts().end())
  {
    const Graph::NodeAndChannel otherAnchor { anchor.nodeID, companionChannel };
    const Graph::NodeAndChannel otherPeer { peer.nodeID, peer.channelIndex == peerPair->left ? peerPair->right : peerPair->left };
    const Connection companion = fromOutput ? Connection { otherAnchor, otherPeer }
                                            : Connection { otherPeer, otherAnchor };
    return signalPath->getGraph().isConnected(companion) ? pairWith(companion) : Route {};
  }

  // Some plug-ins expose the two channels as separate mono ports. Use the existing
  // cables when the other channel has exactly one route to a distinct pin on that node.
  Route route;
  for (const auto& candidate : signalPath->getConnections())
  {
    const auto candidateAnchor = fromOutput ? candidate.source : candidate.destination;
    const auto candidatePeer = fromOutput ? candidate.destination : candidate.source;
    if (candidateAnchor.nodeID != anchor.nodeID || candidateAnchor.channelIndex != companionChannel
        || candidatePeer.nodeID != peer.nodeID || candidatePeer.channelIndex == peer.channelIndex)
      continue;
    if (!route.empty() || matchingPair(*peerPlugin, !fromOutput, candidatePeer.channelIndex) != peerPlugin->getStereoPorts().end())
      return {};
    route = pairWith(candidate);
  }
  return route;
}

PluginField::Route PluginField::stereoRouteFor(const Connection& connection) const
{
  auto route = stereoRouteFor(connection, true);
  return route.empty() ? stereoRouteFor(connection, false) : route;
}

void PluginField::beginStereoDrag(PluginComponent& plugin, int port, bool touch)
{
  cancelRoutingDrag();
  routingTouch = touch;
  stereoStart = &plugin;
  stereoStartPort = port;
  const auto& pair = plugin.getStereoPorts()[static_cast<size_t>(port)];
  for (int child = getNumChildComponents(); --child >= 0;)
  {
    const auto* cable = dynamic_cast<PluginConnection*>(getChildComponent(child));
    if (cable == nullptr || cable->getParameterConnection() || cable->getDestination() == nullptr)
      continue;

    const auto connection = cable->getGraphConnection();
    const auto endpoint = pair.output ? connection.source : connection.destination;
    if (endpoint.nodeID != plugin.getNode()->nodeID
        || (endpoint.channelIndex != pair.left && endpoint.channelIndex != pair.right))
      continue;

    handleInsertRoute = stereoRouteFor(connection, pair.output);
    if (!handleInsertRoute.empty())
      break;
  }
  routePointer = routeAnchor = getLocalPoint(&plugin, plugin.getRoutingHandleCentre(port));
  routingActive = true;
  grabKeyboardFocus();
  repaint();
}

bool PluginField::beginCableDrag(PluginConnection& cable, bool fromOutput, bool stereo, bool touch)
{
  cancelRoutingDrag();
  const auto connection = cable.getGraphConnection();
  originalRoute = stereo ? stereoRouteFor(connection) : Route { connection };
  if (originalRoute.empty())
    return false;

  routingTouch = touch;
  insertShift = ModifierKeys::getCurrentModifiersRealtime().isShiftDown();
  looseOutput = fromOutput;
  const auto fixedEnd = [&](const Connection& edge)
  {
    return portCentre(fromOutput ? edge.destination : edge.source, !fromOutput);
  };
  routeAnchor = fixedEnd(originalRoute.front());
  if (originalRoute.size() == 2)
    routeAnchor = (routeAnchor + fixedEnd(originalRoute.back())) / 2;
  routePointer = getMouseXYRelative();
  routingActive = true;
  grabKeyboardFocus();
  repaint();
  return true;
}

namespace
{
  ExchangeRouting::Ports exchangePorts(const PluginComponent&);
}

PluginField::Route PluginField::makeRoutingDrop(const PluginComponent& plugin, int port) const
{
  const auto id = plugin.getNode()->nodeID;
  if (port == PluginComponent::insertHandle)
  {
    const auto& route = routeToReplace(port);
    const auto ports = exchangePorts(plugin);
    if (!ports.valid() || route.empty() || route.front().source.nodeID == id
        || route.front().destination.nodeID == id)
      return {};

    if (route.size() == 1)
    {
      const auto& lead = route.front();
      const auto connections = signalPath->getConnections();
      const bool stereo = ports.input.right >= 0 && ports.output.right >= 0;
      const int preferred = stereo && insertShift ? 1 : 0;
      for (int attempt = 0; attempt < (stereo ? 2 : 1); ++attempt)
      {
        const int side = preferred ^ attempt;
        const Graph::NodeAndChannel input { id, ports.input.channel(side) };
        const Graph::NodeAndChannel output { id, ports.output.channel(side) };
        const bool occupied = std::any_of(connections.begin(), connections.end(),
          [&](const Connection& edge) { return edge.destination == input || edge.source == output; });
        if (!occupied)
          return { { lead.source, input }, { output, lead.destination } };
      }
      return {};
    }

    if (route.size() != 2 || ports.input.right < 0 || ports.output.right < 0)
      return {};

    const auto& input = plugin.getStereoPorts()[static_cast<size_t>(plugin.getMainStereoPort(false))];
    const auto& output = plugin.getStereoPorts()[static_cast<size_t>(plugin.getMainStereoPort(true))];
    return { { route[0].source, { id, input.left } },
             { route[1].source, { id, input.right } },
             { { id, output.left }, route[0].destination },
             { { id, output.right }, route[1].destination } };
  }

  if (port < 0)
    return {};

  const auto& target = plugin.getStereoPorts()[static_cast<size_t>(port)];
  if (auto* start = stereoStart.getComponent())
  {
    const auto& source = start->getStereoPorts()[static_cast<size_t>(stereoStartPort)];
    if (source.output == target.output)
      return {};

    const auto startId = start->getNode()->nodeID;
    return source.output ? connectStereo(startId, source, id, target)
                         : connectStereo(id, target, startId, source);
  }

  if (originalRoute.size() != 2 || target.output != looseOutput)
    return {};

  auto route = originalRoute;
  if (looseOutput)
  {
    route[0].source = { id, target.left };
    route[1].source = { id, target.right };
  }
  else
  {
    route[0].destination = { id, target.left };
    route[1].destination = { id, target.right };
  }
  return route;
}

const PluginField::Route& PluginField::routeToReplace(int port) const
{
  return port == PluginComponent::insertHandle && (stereoStart.getComponent() != nullptr || draggingConnection != nullptr)
       ? handleInsertRoute : originalRoute;
}

PluginField::RoutingHighlight PluginField::getRoutingHighlight(const PluginComponent& plugin, int port) const
{
  if (routingActive || (draggingConnection != nullptr && !handleInsertRoute.empty()
                        && port == PluginComponent::insertHandle))
  {
    if (stereoStart.getComponent() == &plugin && stereoStartPort == port)
      return RoutingHighlight::hovered;

    const auto edit = makeRoutingDrop(plugin, port);
    if (!edit.empty() && signalPath->getGraph().canReplaceConnections(routeToReplace(port), edit))
      return plugin.getRoutingHandleAt(plugin.getLocalPoint(this, routePointer), routingTouch) == port
           ? RoutingHighlight::hovered : RoutingHighlight::available;
  }

  if (port < 0)
    return RoutingHighlight::idle;

  const auto& pair = plugin.getStereoPorts()[static_cast<size_t>(port)];
  for (const auto& connection : signalPath->getConnections())
  {
    const auto endpoint = pair.output ? connection.source : connection.destination;
    if (endpoint.nodeID == plugin.getNode()->nodeID && endpoint.channelIndex == pair.left
        && !stereoRouteFor(connection, pair.output).empty())
      return RoutingHighlight::connected;
  }
  return RoutingHighlight::idle;
}

bool PluginField::isCableHighlighted(const PluginConnection& cable) const
{
  if (!routingActive || cable.getParameterConnection() || cable.getDestination() == nullptr)
    return false;

  const auto connection = cable.getGraphConnection();
  if (!handleInsertRoute.empty())
    return std::find(handleInsertRoute.begin(), handleInsertRoute.end(), connection) != handleInsertRoute.end();
  if (auto* start = stereoStart.getComponent())
  {
    const auto& pair = start->getStereoPorts()[static_cast<size_t>(stereoStartPort)];
    const auto endpoint = pair.output ? connection.source : connection.destination;
    return endpoint.nodeID == start->getNode()->nodeID
        && (endpoint.channelIndex == pair.left || endpoint.channelIndex == pair.right);
  }

  return std::find(originalRoute.begin(), originalRoute.end(), connection) != originalRoute.end();
}

bool PluginField::isInsertCable(const PluginConnection& cable) const
{
  if (!routingActive || cable.getParameterConnection() || cable.getDestination() == nullptr)
    return false;

  const auto& route = routeToReplace(PluginComponent::insertHandle);
  return route.size() == 2 && std::find(route.begin(), route.end(), cable.getGraphConnection()) != route.end();
}

PluginField::RoutingEdit PluginField::makeQuickUnpatchEdit(const PluginComponent& plugin) const
{
  if (routingActive || draggingConnection != nullptr)
    return {};

  RoutingEdit edit;
  const auto connected = [&](const Connection& edge) { return signalPath->getGraph().isConnected(edge); };
  if (!ExchangeRouting::unpatch(plugin.getNode()->nodeID, exchangePorts(plugin),
                                signalPath->getConnections(), edit, connected))
    return {};
  if (!signalPath->getGraph().canReplaceConnections(edit.removed, edit.added))
    return {};
  return edit;
}

bool PluginField::canQuickUnpatch(const PluginComponent& plugin) const
{
  return !makeQuickUnpatchEdit(plugin).removed.empty();
}

bool PluginField::canUndoQuickUnpatch(const PluginComponent& plugin) const
{
  return !routingActive && draggingConnection == nullptr && unpatchUndo.plugin.getComponent() == &plugin
      && signalPath->getConnections() == unpatchUndo.expectedConnections;
}

void PluginField::clearQuickUnpatchUndo()
{
  if (auto* plugin = unpatchUndo.plugin.getComponent())
    plugin->repaint();
  unpatchUndo = {};
}

bool PluginField::quickUnpatch(PluginComponent& plugin)
{
  const auto started = Time::getMillisecondCounterHiRes();
  const auto pluginName = plugin.getNode()->getProcessor()->getName();
  if (canUndoQuickUnpatch(plugin))
  {
    // applyRoutingEdit clears the stored undo. Copy the inverse before using it.
    const auto edit = unpatchUndo.edit;
    if (!applyRoutingEdit(edit.removed, edit.added, "Repatch Plugin")) return false;
    if (LogFile::getInstance().getIsLogging())
      LogFile::getInstance().logEvent("Pedalboard", "Repatched " + pluginName + " into the audio route (ms): "
        + String(Time::getMillisecondCounterHiRes() - started, 3));
    repaint();
    return true;
  }
  const auto edit = makeQuickUnpatchEdit(plugin);
  if (edit.removed.empty() || !applyRoutingEdit(edit.removed, edit.added, "Unpatch Plugin"))
    return false;
  // Only remove direct connections that Quick Unpatch actually added.
  // A pre-existing direct connection must survive the inverse edit.
  unpatchUndo = { &plugin, { edit.added, edit.removed }, signalPath->getConnections() };
  if (LogFile::getInstance().getIsLogging())
    LogFile::getInstance().logEvent("Pedalboard", "Unpatched " + pluginName + " from the audio route (ms): "
      + String(Time::getMillisecondCounterHiRes() - started, 3));
  repaint();
  return true;
}

namespace
{
  ExchangeRouting::Ports exchangePorts(const PluginComponent& plugin)
  {
    const auto mainBus = [&](bool output) -> ExchangeRouting::Bus
    {
      const auto index = plugin.getMainStereoPort(output);
      if (index >= 0)
      {
        const auto& port = plugin.getStereoPorts()[static_cast<size_t>(index)];
        return { port.left, port.right };
      }
      const auto* bus = plugin.getNode()->getProcessor()->getBus(!output, 0);
      if (bus != nullptr && bus->getNumberOfChannels() == 1)
        return { bus->getChannelIndexInProcessBlockBuffer(0), -1 };
      return {};
    };
    return { mainBus(false), mainBus(true) };
  }
}

PluginField::RoutingEdit PluginField::makeExchangeEdit(const PluginComponent& first,
                                                      const PluginComponent& second,
                                                      const Route& connections) const
{
  RoutingEdit edit;
  if (!ExchangeRouting::plan(first.getNode()->nodeID, exchangePorts(first),
                             second.getNode()->nodeID, exchangePorts(second), connections, edit)
      || !signalPath->getGraph().canReplaceConnections(edit.removed, edit.added))
    return {};
  return edit;
}

PluginField::ExchangePlan PluginField::makeExchangePlan(const PluginComponent& plugin, bool upstream) const
{
  const auto ports = exchangePorts(plugin);
  if (!ports.valid()) return {};
  const auto id = plugin.getNode()->nodeID;
  const auto port = upstream ? ports.input : ports.output;
  const auto connections = signalPath->getConnections();
  std::vector<PluginComponent*> candidates;
  for (const auto& edge : connections)
  {
    const auto anchor = upstream ? edge.destination : edge.source;
    if (anchor.nodeID != id || port.side(anchor.channelIndex) < 0) continue;
    const auto peer = upstream ? edge.source : edge.destination;
    auto* neighbour = findPlugin(peer.nodeID);
    if (neighbour == nullptr || neighbour == &plugin
        || std::find(candidates.begin(), candidates.end(), neighbour) != candidates.end()) continue;

    const auto peerPorts = exchangePorts(*neighbour);
    const auto peerPort = upstream ? peerPorts.output : peerPorts.input;
    if (peerPorts.valid() && peerPort.side(peer.channelIndex) >= 0) candidates.push_back(neighbour);
  }

  const auto centre = plugin.getBounds().getCentre().toFloat();
  const auto preference = [&](const PluginComponent* candidate)
  {
    const auto delta = candidate->getBounds().getCentre().toFloat() - centre;
    const auto x = std::abs(delta.x), y = std::abs(delta.y);
    const auto angle = x != 0.0f || y != 0.0f ? std::atan2(y, x) : MathConstants<float>::halfPi;
    return std::make_tuple(angle, std::hypot(x, y), candidate->getNode()->nodeID.uid);
  };
  std::sort(candidates.begin(), candidates.end(), [&](const auto* a, const auto* b)
  {
    return preference(a) < preference(b);
  });
  for (auto* neighbour : candidates)
  {
    auto edit = upstream ? makeExchangeEdit(*neighbour, plugin, connections)
                         : makeExchangeEdit(plugin, *neighbour, connections);
    if (!edit.removed.empty()) return { neighbour, std::move(edit) };
  }
  return {};
}

PluginComponent* PluginField::getExchangeNeighbour(const PluginComponent& plugin, bool upstream) const
{
  return makeExchangePlan(plugin, upstream).neighbour;
}

void PluginField::clearExchangeHighlight()
{
  if (auto* plugin = highlightedExchangePlugin.getComponent()) plugin->setExchangeHighlighted(false);
  highlightedExchangePlugin = nullptr;
  exchangeHighlightUntil = 0.0;
}

void PluginField::showExchangeHighlight(PluginComponent& plugin, double durationMs)
{
  if (highlightedExchangePlugin.getComponent() != &plugin) clearExchangeHighlight();
  highlightedExchangePlugin = &plugin;
  plugin.setExchangeHighlighted(true);
  exchangeHighlightUntil = durationMs > 0.0 ? Time::getMillisecondCounterHiRes() + durationMs : 0.0;
}

void PluginField::exchangeButtonState(PluginComponent& plugin, bool pressed)
{
  if (pressed)
    showExchangeHighlight(plugin, 0.0);
  else if (highlightedExchangePlugin.getComponent() == &plugin && exchangeHighlightUntil == 0.0)
    showExchangeHighlight(plugin, 300.0);
}

bool PluginField::exchangePlugin(PluginComponent& plugin, bool upstream)
{
  if (routingActive || draggingConnection != nullptr || !draggedPlugins.empty()) return false;
  const auto plan = makeExchangePlan(plugin, upstream);
  if (plan.neighbour == nullptr) return false;
  auto& neighbour = *plan.neighbour;
  if (!applyRoutingEdit(plan.edit.removed, plan.edit.added, "Exchange Plugins",
        { { plugin.getNode()->nodeID.uid, plugin.getPosition(), neighbour.getPosition() },
          { neighbour.getNode()->nodeID.uid, neighbour.getPosition(), plugin.getPosition() } }))
    return false;
  showExchangeHighlight(plugin, 1200.0);
  plugin.toFront(false);
  triggerAsyncUpdate();
  if (LogFile::getInstance().getIsLogging())
    LogFile::getInstance().logEvent("Pedalboard", "Exchanged " + plugin.getUserName() + " and " + neighbour.getUserName() + ".");
  return true;
}

void PluginField::paintOverChildren(Graphics& graphics)
{
  if (hoveredLayout >= 0)
  {
    const float dashes[] { 6.0f, 4.0f };
    for (const auto& target : layoutTargets(hoveredLayout))
    {
      auto bounds = target.component->getBounds().withPosition(target.position).toFloat().reduced(1.5f);
      Path outline, dashed;
      outline.addRoundedRectangle(bounds, 5.0f);
      graphics.setColour(Colour(0x3000e2e8));
      graphics.fillPath(outline);
      PathStrokeType(2.0f).createDashedStroke(dashed, outline, dashes, 2);
      graphics.setColour(Colour(0xff00616b));
      graphics.fillPath(dashed);
    }
  }
  if (rubberBandActive && !selectionBounds.isEmpty())
  {
    Path outline, dashed;
    outline.addRectangle(selectionBounds.toFloat());
    const float dashes[] { 5.0f, 3.0f };
    PathStrokeType(1.0f).createDashedStroke(dashed, outline, dashes, 2);
    graphics.setColour(ColourScheme::getInstance().colours[L"Field Background"].contrasting());
    graphics.fillPath(dashed);
    return;
  }
  const auto accent = ColourScheme::getInstance().colours[L"Audio Connection"];
  if ((draggingConnection != nullptr && !handleInsertRoute.empty()) || originalRoute.size() == 1)
  {
    if (auto* plugin = dynamic_cast<PluginComponent*>(getPinAt(routePointer.x, routePointer.y)))
      if (getRoutingHighlight(*plugin, PluginComponent::insertHandle) == RoutingHighlight::hovered)
      {
        const auto edit = makeRoutingDrop(*plugin, PluginComponent::insertHandle);
        const bool fromOutput = draggingConnection != nullptr || looseOutput;
        const auto drawRing = [&](PluginPinComponent* pin, bool receiving)
        {
          if (pin == nullptr) return;
          graphics.setColour(receiving ? Colours::white : Colour(0xffffad55));
          graphics.drawEllipse(getLocalArea(pin, pin->getLocalBounds()).toFloat().expanded(2.0f),
                               receiving ? 2.0f : 1.0f);
        };
        drawRing(plugin->getInputPin(edit.front().destination.channelIndex), fromOutput);
        drawRing(plugin->getOutputPin(edit.back().source.channelIndex), !fromOutput);
      }
  }
  if (routingActive && routePointer != routeAnchor)
  {
    auto endpoint = routePointer;
    auto previewColour = accent.darker(0.65f);
    if (auto* plugin = dynamic_cast<PluginComponent*>(getPinAt(endpoint.x, endpoint.y)))
    {
      const auto handle = plugin->getRoutingHandleAt(plugin->getLocalPoint(this, endpoint), routingTouch);
      if (handle != PluginComponent::noRoutingHandle && !makeRoutingDrop(*plugin, handle).empty()
          && getRoutingHighlight(*plugin, handle) == RoutingHighlight::hovered)
      {
        endpoint = getLocalPoint(plugin, plugin->getRoutingHandleCentre(handle));
        if (handle == PluginComponent::insertHandle)
          previewColour = insertAccent().darker(0.35f);
      }
    }
    Path preview, dashed;
    preview.startNewSubPath(routeAnchor.toFloat());
    const auto midX = (routeAnchor.x + endpoint.x) * 0.5f;
    preview.cubicTo(midX, static_cast<float>(routeAnchor.y), midX, static_cast<float>(endpoint.y),
                    static_cast<float>(endpoint.x), static_cast<float>(endpoint.y));
    const float dashes[] { 5.0f, 3.0f };
    PathStrokeType(2.0f).createDashedStroke(dashed, preview, dashes, 2);
    graphics.setColour(previewColour);
    graphics.fillPath(dashed);
  }

  const auto mouse = getMouseXYRelative();
  if (auto* pin = dynamic_cast<PluginPinComponent*>(getPinAt(mouse.x, mouse.y)))
  {
    if (pin->getParameterPin())
      return;
    // Stereo edits advertise only their grouped targets.
    if (routingActive && (stereoStart.getComponent() != nullptr || originalRoute.size() != 1))
      return;
    const auto centre = getLocalPoint(pin, pin->getLocalBounds().getCentre()).toFloat();
    const auto bounds = Rectangle<float>(11.0f, 11.0f).withCentre(centre);
    graphics.setColour(accent.brighter(0.35f));
    graphics.fillEllipse(bounds);
    graphics.setColour(accent.darker(0.65f));
    graphics.drawEllipse(bounds, 1.0f);
    graphics.drawEllipse(bounds.expanded(2.0f), 1.0f);
  }
}

void PluginField::cancelRoutingDrag()
{
  delete draggingConnection;
  draggingConnection = nullptr;
  stereoStart = nullptr;
  stereoStartPort = -1;
  originalRoute.clear();
  handleInsertRoute.clear();
  routingActive = false;
  routingTouch = false;
  repaint();
}

bool PluginField::applyRoutingEdit(const Route& removed, const Route& added,
                                   String name, std::vector<LayoutMove> moves)
{
  if (moves.empty() && std::is_permutation(removed.begin(), removed.end(), added.begin(), added.end()))
    return false;
  BoardEdit edit;
  edit.name = name.isNotEmpty() ? name : removed.empty() ? "Connect Cable"
            : added.empty() ? "Disconnect Cable" : "Reroute Cable";
  edit.graph = edit.cables = { removed, added };
  edit.moves = std::move(moves);
  if (!replay(edit, true)) return false;
  record(std::move(edit));
  return true;
}

void PluginField::addConnection(PluginPinComponent* source, bool connectAll)
{
  cancelRoutingDrag();
  // A pin drag normally adds a connection. Only an Insert drop replaces
  // the existing lead, and only when its destination is unambiguous.
  if (!connectAll && !source->getParameterPin())
  {
    const Graph::NodeAndChannel output { Graph::NodeID(source->getUid()), source->getChannel() };
    for (const auto& edge : signalPath->getConnections())
    {
      if (!(edge.source == output)) continue;
      if (!handleInsertRoute.empty())
      {
        handleInsertRoute.clear();
        break;
      }
      handleInsertRoute.push_back(edge);
    }
    routeAnchor = routePointer = getLocalPoint(source, source->getLocalBounds().getCentre());
  }
  draggingConnection = new PluginConnection(source, nullptr, connectAll);
  draggingConnection->setSize(10, 12);
  addAndMakeVisible(draggingConnection);
  grabKeyboardFocus();
}

bool PluginField::keyStateChanged(bool)
{
  if ((routingActive && originalRoute.size() == 1) || handleInsertRoute.size() == 1)
  {
    insertShift = ModifierKeys::getCurrentModifiers().isShiftDown();
    repaint();
  }
  return false;
}

void PluginField::dragConnection(int x, int y)
{
  if (routingActive)
  {
    insertShift = ModifierKeys::getCurrentModifiersRealtime().isShiftDown();
    routePointer = { x, y };
    repaint();
  }
  else if (draggingConnection != nullptr)
  {
    auto position = Point<int>(x, y);
    if (!handleInsertRoute.empty())
    {
      routePointer = position;
      insertShift = ModifierKeys::getCurrentModifiersRealtime().isShiftDown();
      repaint();
    }
    if (auto* pin = dynamic_cast<PluginPinComponent*>(getPinAt(x, y)))
      if (!pin->getDirection() && pin->getParameterPin() == draggingConnection->getParameterConnection())
        position = getLocalPoint(pin, pin->getLocalBounds().getCentre());

    draggingConnection->drag(position.x, position.y);
  }
}

void PluginField::releaseConnection(int x, int y)
{
  if (!routingActive && draggingConnection == nullptr)
    return;

  auto* target = getPinAt(x, y);
  auto* pin = dynamic_cast<PluginPinComponent*>(target);
  if (routingActive)
  {
    insertShift = ModifierKeys::getCurrentModifiersRealtime().isShiftDown();
    Route added;
    auto handle = PluginComponent::noRoutingHandle;
    if (auto* plugin = dynamic_cast<PluginComponent*>(target))
    {
      handle = plugin->getRoutingHandleAt(plugin->getLocalPoint(this, Point<int>(x, y)), routingTouch);
      added = makeRoutingDrop(*plugin, handle);
    }
    else if (pin != nullptr && originalRoute.size() == 1 && !pin->getParameterPin()
             && pin->getDirection() == looseOutput)
    {
      const Graph::NodeAndChannel endpoint { Graph::NodeID(pin->getUid()), pin->getChannel() };
      const auto& original = originalRoute.front();
      added.push_back(looseOutput ? Connection { endpoint, original.destination }
                                 : Connection { original.source, endpoint });
    }

    const auto& removed = routeToReplace(handle);
    const bool committed = (!added.empty() || (target == this && !originalRoute.empty()))
                        && applyRoutingEdit(removed, added, handle == PluginComponent::insertHandle ? "Insert Plugin" : "");
    if (handle == PluginComponent::insertHandle && LogFile::getInstance().getIsLogging())
    {
      const auto& name = static_cast<PluginComponent*>(target)->getUserName();
      if (committed)
        LogFile::getInstance().logEvent("Pedalboard", "Inserted " + name + " into the audio route.");
      else
        LogFile::getInstance().logEvent("Pedalboard", "Could not insert " + name + (removed.empty()
          ? ": no complete stereo route was found at the dragged end."
          : ": the existing route or one of the proposed connections is invalid."));
    }
    cancelRoutingDrag();
    return;
  }

  if (!handleInsertRoute.empty())
  {
    if (auto* plugin = dynamic_cast<PluginComponent*>(target))
    {
      const auto handle = plugin->getRoutingHandleAt(plugin->getLocalPoint(this, Point<int>(x, y)), routingTouch);
      if (handle == PluginComponent::insertHandle)
      {
        insertShift = ModifierKeys::getCurrentModifiersRealtime().isShiftDown();
        const auto added = makeRoutingDrop(*plugin, handle);
        if (!added.empty())
          applyRoutingEdit(handleInsertRoute, added, "Insert Plugin");
        cancelRoutingDrag();
        return;
      }
    }
  }

  const auto* source = draggingConnection->getSource();
  if (pin == nullptr || pin->getDirection() || source->getParameterPin() != pin->getParameterPin())
  {
    cancelRoutingDrag();
    return;
  }

  const auto before = signalPath->getConnections();
  const bool audioGraphConnected = signalPath->addConnection(source->getUid(), source->getChannel(),
                                                             pin->getUid(), pin->getChannel());
  // Parameter mappings can exist independently of a processor's MIDI audio-graph ports.
  bool duplicate = false;
  if (!audioGraphConnected && pin->getParameterPin())
    for (auto* child : getChildren())
      if (auto* cable = dynamic_cast<PluginConnection*>(child))
        if (cable->getSource() == source && cable->getDestination() == pin) duplicate = true;
  if (audioGraphConnected || (pin->getParameterPin() && !duplicate))
  {
    if (audioGraphConnected) clearQuickUnpatchUndo();
    auto* connection = draggingConnection;
    draggingConnection = nullptr;
    connection->setDestination(pin);
    if (connection->getRepresentsAllOutputs())
    {
      connectAll(connection);
      connection->setRepresentsAllOutputs(false);
    }
    BoardEdit edit;
    edit.name = "Connect Cable";
    for (const auto& edge : signalPath->getConnections())
      if (std::find(before.begin(), before.end(), edge) == before.end())
        edit.graph.added.push_back(edge);
    edit.cables.added = edit.graph.added;
    if (!audioGraphConnected) edit.cables.added.push_back(connection->getGraphConnection());
    record(std::move(edit));
    if (pin->getParameterPin() && autoMappingsWindow)
      static_cast<PluginComponent*>(pin->getParentComponent())->openMappingsWindow();
    moveConnectionsBehind();
  }
  cancelRoutingDrag();
}

//------------------------------------------------------------------------------
void PluginField::deleteConnection()
{
  cancelRoutingDrag();
  BoardEdit edit;
  edit.name = "Disconnect Cables";
  const auto graph = signalPath->getConnections();
  for (auto* child : getChildren())
    if (auto* cable = dynamic_cast<PluginConnection*>(child))
      if (cable->getSelected() && cable->getDestination())
      {
        const auto edge = cable->getGraphConnection();
        edit.cables.removed.push_back(edge);
        if (std::find(graph.begin(), graph.end(), edge) != graph.end())
          edit.graph.removed.push_back(edge);
      }
  if (!edit.cables.removed.empty() && replay(edit, true))
    record(std::move(edit));
}

void PluginField::enableMidiForNode(AudioProcessorGraph::Node *node, bool val)
{
	int i;
	AudioProcessorGraph::Node *midiInput = 0;

	//Find the Midi Input node.
	for(i=0;i<signalPath->getNumFilters();++i)
	{
		midiInput = signalPath->getNode(i);

		if(midiInput->getProcessor()->getName().equalsIgnoreCase("MIDI Input"))
			break;
	}
	//Just in case.
	if(midiInput)
	{
		if(!midiInput->getProcessor()->getName().equalsIgnoreCase("MIDI Input"))
			return;
	}
	else
		return;

  const Connection edge { { midiInput->nodeID, Graph::midiChannelIndex },
                          { node->nodeID, Graph::midiChannelIndex } };
  BoardEdit edit;
  edit.name = val ? "Disable MIDI Input" : "Enable MIDI Input";
  (val ? edit.graph.removed : edit.graph.added).push_back(edge);
  if (replay(edit, true)) record(std::move(edit));
}

//------------------------------------------------------------------------------
bool PluginField::getMidiEnabledForNode(AudioProcessorGraph::Node *node) const
{
	int i;
	AudioProcessorGraph::Node *midiInput = 0;

	//Find the Midi Input node.
	for(i=0;i<signalPath->getNumFilters();++i)
	{
		midiInput = signalPath->getNode(i);

		if(midiInput->getProcessor()->getName().equalsIgnoreCase("MIDI Input"))
			break;
		else
			midiInput = 0;
	}

	if(!midiInput)
		return false;
	else
		return signalPath->hasConnection(midiInput->nodeID.uid,
												AudioProcessorGraph::midiChannelIndex,
												node->nodeID.uid,
												AudioProcessorGraph::midiChannelIndex);
}

//------------------------------------------------------------------------------
void PluginField::addMapping(Mapping *mapping)
{
	mappings.insert(make_pair(mapping->getPluginId(), mapping));
	sendChangeMessage();
}

//------------------------------------------------------------------------------
void PluginField::removeMapping(Mapping *mapping)
{
	multimap<uint32, Mapping *>::iterator it;

	for(it=mappings.begin();it!=mappings.end();++it)
	{
		if(it->second == mapping)
		{
			delete it->second;
			mappings.erase(it);
			break;
		}
	}
	sendChangeMessage();
}

//------------------------------------------------------------------------------
Array<Mapping *> PluginField::getMappingsForPlugin(uint32 id)
{
	Array<Mapping *> retval;
	multimap<uint32, Mapping *>::iterator it;

	for(it=mappings.lower_bound(id);
		it!=mappings.upper_bound(id);
		++it)
	{
		retval.add(it->second);
	}

	return retval;
}

//------------------------------------------------------------------------------
void PluginField::socketDataArrived(char *data, int32 dataSize)
{
	if(OSC::Bundle::isBundle(data, dataSize))
	{
		OSC::Bundle bundle(data, dataSize);

		handleOscBundle(&bundle);
	}
	else if(OSC::Message::isMessage(data, dataSize))
	{
		OSC::Message message(data, dataSize);

		oscManager.messageReceived(&message);
	}
}

//------------------------------------------------------------------------------
XmlElement *PluginField::getXml() const
{
	int i;
	map<uint32, String>::const_iterator it2;
	multimap<uint32, Mapping *>::const_iterator it;
	XmlElement *retval = new XmlElement("Patch");
	XmlElement *mappingsXml = new XmlElement("Mappings");
	XmlElement *userNamesXml = new XmlElement("UserNames");

	//Update saved window positions.
	for(i=0;i<getNumChildComponents();++i)
	{
		PluginComponent *plugin = dynamic_cast<PluginComponent *>(getChildComponent(i));

		if(plugin)
			plugin->saveWindowState();
	}

	//Set the patch tempo.
  retval->setAttribute("tempo", getTempo());

	//Add FilterGraph.
	retval->addChildElement(signalPath->createXml(oscManager));

	//Add Mappings.
	for(it=mappings.begin();it!=mappings.end();++it)
		mappingsXml->addChildElement(it->second->getXml());
	retval->addChildElement(mappingsXml);

	//Add user names.
	for(it2=userNames.begin();it2!=userNames.end();++it2)
	{
		XmlElement *nameXml = new XmlElement("Name");

		nameXml->setAttribute("id", (int)it2->first);
		nameXml->setAttribute("val", it2->second);

		userNamesXml->addChildElement(nameXml);
	}
	retval->addChildElement(userNamesXml);

	return retval;
}

#ifdef __APPLE__
struct NodeAndId
{
	AudioProcessorGraph::Node *node;
	uint32 id;
};
#endif

//------------------------------------------------------------------------------
void PluginField::restoreMappings(XmlElement* mappingsXml)
{
  if (!mappingsXml) return;
  forEachXmlChildElement(*mappingsXml, e)
  {
    if (e->hasTagName("MidiMapping"))
    {
      auto* mapping = new MidiMapping(&midiManager, signalPath, e);
      midiManager.registerMapping(mapping->getCc(), mapping);
      mappings.emplace(mapping->getPluginId(), mapping);
    }
    else if (e->hasTagName("OscMapping"))
    {
      auto* mapping = new OscMapping(&oscManager, signalPath, e);
      oscManager.registerMapping(mapping->getAddress(), mapping);
      mappings.emplace(mapping->getPluginId(), mapping);
    }
  }
}

void PluginField::loadFromXml(XmlElement *patch)
{
  clearExchangeHighlight();
  clearQuickUnpatchUndo();
  history.clear();
  clearPluginSelection();
  draggedPlugins.clear();
  deferCableRouting = false;
  dismissPluginSelector();
	int i, j;
	Array<uint32> paramConnections;

	//Delete all the filter and connection components.
	{
		//If we don't do this, the connections will try to contact their pins, which
		//may have already been deleted.
		for(i=(getNumChildComponents()-1);i>=0;--i)
		{
			PluginConnection *connection = dynamic_cast<PluginConnection *>(getChildComponent(i));
		
			if(connection)
			{
				removeChildComponent(connection);
				delete connection;
			}
		}
	}
	deleteAllChildren();
	repaint();

	//Wipe userNames.
	userNames.clear();

	//Clear and possibly load the signal path.
	clearMappings();
	if(patch)
	{
    setTempo(patch->getDoubleAttribute("tempo", 120.0));

		signalPath->clear(false, false, false);
		signalPath->restoreFromXml(*(patch->getChildByName("FILTERGRAPH")),
								   oscManager);
	}
	else
		signalPath->clear(audioInputEnabled, midiInputEnabled);

	//Add the filter components.
	for(i=0;i<signalPath->getNumFilters();++i)
		addFilter(i, false);

  Logger::writeToLog("[Board load] Finished creating port labels and node components");

	//Update any plugin names.
	{
		XmlElement *userNamesXml = patch->getChildByName("UserNames");

		if(userNamesXml)
		{
			forEachXmlChildElement(*userNamesXml, e)
			{
				if(e->hasTagName("Name"))
				{
					uint32 id = e->getIntAttribute("id");
					String name = e->getStringAttribute("val");

					for(i=0;i<getNumChildComponents();++i)
					{
						PluginComponent *pluginComp = dynamic_cast<PluginComponent *>(getChildComponent(i));

						if(pluginComp)
						{
							if(pluginComp->getNode()->nodeID.uid == id)
							{
								pluginComp->setUserName(name);
								userNames[id] = name;
								break;
							}
						}
					}
				}
			}
		}
	}

	//Add the audio/midi connections.
	{
#ifndef __APPLE__ //Stupid gcc...
		struct NodeAndId
		{
			AudioProcessorGraph::Node *node;
			uint32 id;
		};
#endif
		Array<NodeAndId> tempNodes;
		
		//Stick all the nodes and their ids in an array.
		for(i=0;i<signalPath->getNumFilters();++i)
		{
			NodeAndId n;

			n.node = signalPath->getNode(i);
			n.id = n.node->nodeID.uid;
			tempNodes.add(n);
		}

		//Add the audio/midi connections.
		for (const auto& connection : signalPath->getConnections())
		{
			AudioProcessorGraph::Node *sourceNode = 0;
			AudioProcessorGraph::Node *destNode = 0;
			PluginComponent *sourceComp = 0;
			PluginComponent *destComp = 0;
			PluginPinComponent *sourcePin;
			PluginPinComponent *destPin;

			//Fill out sourceNode and destNode.
			for(j=0;j<tempNodes.size();++j)
			{
				if(tempNodes[j].id == connection.source.nodeID.uid)
					sourceNode = tempNodes[j].node;
				else if(tempNodes[j].id == connection.destination.nodeID.uid)
					destNode = tempNodes[j].node;
			}

			if(!sourceNode || !destNode)
			{
				jassertfalse;
				continue;
			}
			else if(destNode->getProcessor()->getName() == "Midi Interceptor")
				continue;

			//Now get the source and destination components.
			for(j=0;j<getNumChildComponents();++j)
			{
				PluginComponent *pluginComp = dynamic_cast<PluginComponent *>(getChildComponent(j));

				if(pluginComp)
				{
					if(pluginComp->getNode() == sourceNode)
						sourceComp = pluginComp;
					else if(pluginComp->getNode() == destNode)
						destComp = pluginComp;
				}
			}

			if(!sourceComp || !destComp)
			{
				jassertfalse;
				continue;
			}

			if((connection.source.channelIndex == connection.destination.channelIndex) &&
			   (connection.source.channelIndex == AudioProcessorGraph::midiChannelIndex))
			{
				sourcePin = sourceComp->getParamPin(0);
				destPin = destComp->getParamPin(0);

				paramConnections.add(connection.destination.nodeID.uid);
			}
			else
			{
				sourcePin = sourceComp->getOutputPin(connection.source.channelIndex);
				destPin = destComp->getInputPin(connection.destination.channelIndex);
			}

			if(!sourcePin || !destPin)
			{
				jassertfalse;
				continue;
			}

			addAndMakeVisible(new PluginConnection(sourcePin, destPin));
		}
	}

  restoreMappings(patch->getChildByName("Mappings"));

	//Connect the Midi Interceptor to the MidiMappingManager.
	if(midiInputEnabled)
	{
		MidiInterceptor *interceptor = 0;

		for(i=0;i<signalPath->getNumFilters();++i)
		{
			interceptor = dynamic_cast<MidiInterceptor *>(signalPath->getNode(i)->getProcessor());

			if(interceptor)
			{
				interceptor->setManager(&midiManager);
				break;
			}
		}
	}

	//Add in any parameter mapping connections.
	{
		multimap<uint32, Mapping *>::iterator it;
		PluginPinComponent *midiInput = 0;
		PluginPinComponent *oscInput = 0;

		//Get the Midi Input and OSC Input pins.
		for(i=0;i<getNumChildComponents();++i)
		{
			PluginComponent *comp = dynamic_cast<PluginComponent *>(getChildComponent(i));

			if(comp)
			{
				String tempstr = comp->getNode()->getProcessor()->getName();

				if(tempstr.equalsIgnoreCase("MIDI Input"))
					midiInput = comp->getParamPin(0);
				else if(tempstr == "OSC Input")
					oscInput = comp->getParamPin(0);
			}
		}

		/*jassert(midiInput);
		jassert(oscInput);*/

		if(midiInputEnabled && midiInput)
		{
			//Add a connection for each Midi mapping, checking that we don't already
			//have an identical one.
			for(it=mappings.begin();it!=mappings.end();++it)
			{
				MidiMapping *midiMapping = dynamic_cast<MidiMapping *>(it->second);

				if(midiMapping)
				{
					uint32 uid = midiMapping->getPluginId();

					if(!paramConnections.contains(uid))
					{
						//Find the PluginComponent matching this uid.
						for(i=0;i<getNumChildComponents();++i)
						{
							PluginComponent *comp = dynamic_cast<PluginComponent *>(getChildComponent(i));

							if(comp)
							{
								if(comp->getNode()->nodeID.uid == uid)
								{
									PluginPinComponent *paramInput = 0;

									for(j=0;j<comp->getNumParamPins();++j)
									{
										if(!comp->getParamPin(j)->getDirection())
										{
											paramInput = comp->getParamPin(j);
											break;
										}
									}

									jassert(paramInput);

									addAndMakeVisible(new PluginConnection(midiInput,
																		   paramInput));
									paramConnections.add(uid);

									break;
								}
							}
						}
					}
				}
			}
		}

		if(oscInputEnabled && oscInput)
		{
			//Ditto for the osc mappings.
			paramConnections.clear();
			for(it=mappings.begin();it!=mappings.end();++it)
			{
				OscMapping *oscMapping = dynamic_cast<OscMapping *>(it->second);

				if(oscMapping)
				{
					uint32 uid = oscMapping->getPluginId();

					if(!paramConnections.contains(uid))
					{
						//Find the PluginComponent matching this uid.
						for(i=0;i<getNumChildComponents();++i)
						{
							PluginComponent *comp = dynamic_cast<PluginComponent *>(getChildComponent(i));

							if(comp)
							{
								if(comp->getNode()->nodeID.uid == uid)
								{
									PluginPinComponent *paramInput = 0;

									for(j=0;j<comp->getNumParamPins();++j)
									{
										if(!comp->getParamPin(j)->getDirection())
										{
											paramInput = comp->getParamPin(j);
											break;
										}
									}

									jassert(paramInput);

									addAndMakeVisible(new PluginConnection(oscInput,
																		   paramInput));
									paramConnections.add(uid);

									break;
								}
							}
						}
					}
				}
			}
		}
	}

	//Make sure any disabled inputs/outputs don't get accidentally re-enabled.
	if(!audioInputEnabled)
		enableAudioInput(audioInputEnabled);
	if(!midiInputEnabled)
		enableMidiInput(midiInputEnabled);
	if(!oscInputEnabled)
		enableOscInput(oscInputEnabled);
	
	moveConnectionsBehind();
	repaint();
}

//------------------------------------------------------------------------------
void PluginField::clear()
{
  clearExchangeHighlight();
  clearQuickUnpatchUndo();
  history.clear();
  clearPluginSelection();
  draggedPlugins.clear();
  deferCableRouting = false;
  dismissPluginSelector();
	cancelRoutingDrag();
	int i;

	//Delete all the filter and connection components.
	{
		//If we don't do this, the connections will try to contact their pins, which
		//may have already been deleted.
		for(i=(getNumChildComponents()-1);i>=0;--i)
		{
			PluginConnection *connection = dynamic_cast<PluginConnection *>(getChildComponent(i));
		
			if(connection)
			{
				removeChildComponent(connection);
				delete connection;
			}
		}
	}
	deleteAllChildren();
	repaint();

	//Wipe userNames.
	userNames.clear();

	//Clear any mappings.
	clearMappings();

	//Clear the signal path.
	signalPath->clear(audioInputEnabled, midiInputEnabled);

	//Add OSC input.
	if(oscInputEnabled)
	{
		OscInput p;
		PluginDescription desc;

        p.fillInPluginDescription(desc);

		signalPath->addFilter(&desc, 10, 215);
	}

	//Setup gui.
	for(i=0;i<signalPath->getNumFilters();++i)
		addFilter(i);

	//Add MidiInterceptor.
	if(midiInputEnabled)
	{
		MidiInterceptor p;
		PluginDescription desc;

        p.fillInPluginDescription(desc);

		signalPath->addFilter(&desc, 100, 100);

		//And connect it up to the midi input.
		{
			uint32 midiInput = 0;
			uint32 midiInterceptor = 0;

			for(i=0;i<signalPath->getNumFilters();++i)
			{
				if(signalPath->getNode(i)->getProcessor()->getName().equalsIgnoreCase("MIDI Input"))
					midiInput = signalPath->getNode(i)->nodeID.uid;
				else if(signalPath->getNode(i)->getProcessor()->getName() == "Midi Interceptor")
				{
					midiInterceptor = signalPath->getNode(i)->nodeID.uid;
					dynamic_cast<MidiInterceptor *>(signalPath->getNode(i)->getProcessor())->setManager(&midiManager);
				}
			}
			signalPath->addConnection(midiInput,
									  AudioProcessorGraph::midiChannelIndex,
									  midiInterceptor,
									  AudioProcessorGraph::midiChannelIndex);
		}
	}

	repaint();
}

//------------------------------------------------------------------------------
void PluginField::clearDoubleClickMessage()
{
	displayDoubleClickMessage = false;
	repaint();
}

//------------------------------------------------------------------------------
void PluginField::clearMappings()
{
	multimap<uint32, Mapping *>::iterator it;

	for(it=mappings.begin();it!=mappings.end();++it)
		delete it->second;

	mappings.clear();
}

//------------------------------------------------------------------------------
void PluginField::handleOscBundle(OSC::Bundle *bundle)
{
	int i;

	for(i=0;i<bundle->getNumBundles();++i)
		handleOscBundle(bundle->getBundle(i));

	for(i=0;i<bundle->getNumMessages();++i)
		oscManager.messageReceived(bundle->getMessage(i));
		//handleOscMessage(bundle->getMessage(i));
}

//------------------------------------------------------------------------------
/*void PluginField::handleOscMessage(OSC::Message *message)
{
	oscManager.messageReceived(message);
}*/

//------------------------------------------------------------------------------
void PluginField::moveConnectionsBehind()
{
  const auto children = getChildren();
  for (int i = children.size(); --i >= 0;)
    if (auto* connection = dynamic_cast<PluginConnection*>(children[i]))
      connection->toBack();
  triggerAsyncUpdate();
}

void PluginField::raiseCable(PluginConnection& cable)
{
  if (!cable.getParameterConnection() && cable.getDestination() != nullptr)
  {
    const auto pair = stereoRouteFor(cable.getGraphConnection());
    const auto children = getChildren();
    for (auto* child : children)
      if (auto* sibling = dynamic_cast<PluginConnection*>(child))
        if (sibling != &cable && !sibling->getParameterConnection() && sibling->getDestination() != nullptr
            && std::find(pair.begin(), pair.end(), sibling->getGraphConnection()) != pair.end())
          sibling->toFront(false);
  }
  cable.toFront(false);
  moveConnectionsBehind();
  repaint();
}

void PluginField::showCableMenu(PluginConnection& cable, Point<int> screenPosition)
{
  if (cable.getParameterConnection() || cable.getDestination() == nullptr) return;
  const auto connection = cable.getGraphConnection();
  auto* source = findPlugin(connection.source.nodeID);
  auto* destination = findPlugin(connection.destination.nodeID);
  if (source == nullptr || destination == nullptr) return;

  const auto pair = stereoRouteFor(connection);
  Route left, right;
  const auto channelSide = [](const PluginComponent& plugin, bool output, int channel)
  {
    for (const auto& port : plugin.getStereoPorts())
      if (port.output == output)
      {
        if (port.left == channel) return 0;
        if (port.right == channel) return 1;
      }
    return -1;
  };
  int side = channelSide(*source, true, connection.source.channelIndex);
  if (side < 0) side = channelSide(*destination, false, connection.destination.channelIndex);
  if (pair.size() == 2)
  {
    left = { pair[0] };
    right = { pair[1] };
  }
  else if (side == 1)
    right = { connection };
  else
    left = { connection };

  PopupMenu menu;
  menu.addCustomItem(100, std::make_unique<CableMenuCaption>(source->getUserName(),
                                                          destination->getUserName()));
  if (side >= 0 || !pair.empty())
  {
    menu.addItem(1, "Disconnect stereo pair", pair.size() == 2);
    menu.addItem(2, "Disconnect left channel", !left.empty());
    menu.addItem(3, "Disconnect right channel", !right.empty());
  }
  else
    menu.addItem(2, "Disconnect cable");

  const auto expected = signalPath->getConnections();
  Component::SafePointer<PluginField> safe(this);
  menu.showMenuAsync(PopupMenu::Options().withTargetScreenArea({ screenPosition.x, screenPosition.y, 1, 1 })
    .withStandardItemHeight(26).withDeletionCheck(cable),
    [safe, pair, left, right, expected](int result)
    {
      auto* field = safe.getComponent();
      if (field == nullptr || field->signalPath->getConnections() != expected) return;
      const auto removed = result == 1 ? pair : result == 2 ? left : result == 3 ? right : Route {};
      if (!removed.empty()) field->applyRoutingEdit(removed, {});
    });
}

void PluginField::childrenChanged()
{
  triggerAsyncUpdate();
}

void PluginField::handleAsyncUpdate()
{
  if (!deferCableRouting)
    refreshCableRouting();
  else
    resizeToFitPlugins();
}

int PluginField::selectedPluginCount()
{
  int count = 0;
  for (auto* child : getChildren())
    if (auto* plugin = dynamic_cast<PluginComponent*>(child))
      if (plugin->isVisible() && plugin->isLayoutSelected()) ++count;
  return count;
}

std::vector<PluginField::DraggedPlugin> PluginField::layoutTargets(int action)
{
  std::vector<DraggedPlugin> targets;
  if (action < 0 || action >= actionCount || routingActive || !draggedPlugins.empty())
    return targets;

  const bool vertical = (action >= topEdge && action <= bottomEdge) || action == verticalGaps;
  const bool distribute = action >= horizontalGaps;
  int start = getWidth() + getHeight(), end = 0, occupied = 0;
  for (auto* child : getChildren())
    if (auto* plugin = dynamic_cast<PluginComponent*>(child))
      if (plugin->isVisible() && plugin->isLayoutSelected())
      {
        targets.push_back({ plugin, plugin->getPosition() });
        start = jmin(start, vertical ? plugin->getY() : plugin->getX());
        end = jmax(end, vertical ? plugin->getBottom() : plugin->getRight());
        occupied += vertical ? plugin->getHeight() : plugin->getWidth();
      }

  if (targets.size() < (distribute ? 3u : 2u)) return {};
  if (!distribute)
    if (auto* anchor = getFocusedPlugin())
    {
      start = vertical ? anchor->getY() : anchor->getX();
      end = vertical ? anchor->getBottom() : anchor->getRight();
    }

  if (distribute)
    std::stable_sort(targets.begin(), targets.end(), [vertical](const DraggedPlugin& a, const DraggedPlugin& b)
    {
      return vertical ? a.position.y < b.position.y : a.position.x < b.position.x;
    });

  // Round cumulative gaps so fractional pixels never shift the far endpoint.
  const double gap = double(end - start - occupied) / double(targets.size() - 1);
  int cursor = start;
  for (size_t i = 0; i < targets.size(); ++i)
  {
    auto& target = targets[i];
    const int size = vertical ? target.component->getHeight() : target.component->getWidth();
    auto& coordinate = vertical ? target.position.y : target.position.x;
    if (distribute)
    {
      if (i > 0 && i + 1 < targets.size())
        coordinate = jmax(0, cursor + roundToInt(gap * i));
      cursor += size;
    }
    else
      coordinate = jmax(0, start + (end - start - size) * (action % 3) / 2);
  }
  return targets;
}

void PluginField::previewLayout(int action)
{
  if (hoveredLayout == action) return;
  hoveredLayout = action;
  repaint();
}

void PluginField::applyLayout(int action)
{
  previewLayout(-1);
  auto targets = layoutTargets(action);
  BoardEdit edit;
  edit.name = action >= horizontalGaps ? "Distribute Plugins" : "Align Plugins";
  edit.sound = false;
  for (auto& target : targets)
    if (target.position != target.component->getPosition())
      edit.moves.push_back({ target.component->getNode()->nodeID.uid, target.component->getPosition(), target.position });
  if (edit.moves.empty()) return;
  applyMoves(edit.moves, true);
  record(std::move(edit));
}

void PluginField::beginPluginDrag(PluginComponent& plugin)
{
  if (!plugin.isLayoutSelected())
  {
    clearPluginSelection();
    plugin.setLayoutSelected(true);
  }
  draggedPlugins.clear();
  dragOrigin = groupTopLeft = plugin.getPosition();
  std::set<uint32> ids;
  for (auto* child : getChildren())
    if (auto* member = dynamic_cast<PluginComponent*>(child))
      if (member->isLayoutSelected())
      {
        draggedPlugins.push_back({ member, member->getPosition() });
        groupTopLeft.x = jmin(groupTopLeft.x, member->getX());
        groupTopLeft.y = jmin(groupTopLeft.y, member->getY());
        ids.insert(member->getNode()->nodeID.uid);
      }
  deferCableRouting = true;
  for (auto* child : getChildren())
    if (auto* cable = dynamic_cast<PluginConnection*>(child))
      if (cable->getDestination() != nullptr
          && (ids.count(cable->getSource()->getUid()) || ids.count(cable->getDestination()->getUid())))
      {
        deferCableRouting = false;
        break;
      }
}

void PluginField::movePluginDrag(Point<int> position)
{
  auto delta = position - dragOrigin;
  // Clamp the whole selection at the top and left edges of the canvas.
  // Every member must receive the same translation.
  delta.x = jmax(delta.x, -groupTopLeft.x);
  delta.y = jmax(delta.y, -groupTopLeft.y);
  for (const auto& member : draggedPlugins)
    if (auto* plugin = member.component.getComponent())
    {
      const auto destination = member.position + delta;
      if (plugin->getPosition() == destination) continue;
      plugin->setTopLeftPosition(destination);
      plugin->getNode()->properties.set("x", destination.x);
      plugin->getNode()->properties.set("y", destination.y);
    }
}

void PluginField::endPluginDrag()
{
  BoardEdit edit;
  edit.name = draggedPlugins.size() == 1 ? "Move Plugin" : "Move Plugins";
  edit.sound = false;
  for (auto& member : draggedPlugins)
    if (auto* plugin = member.component.getComponent())
      if (plugin->getPosition() != member.position)
        edit.moves.push_back({ plugin->getNode()->nodeID.uid, member.position, plugin->getPosition() });
  if (!edit.moves.empty()) record(std::move(edit));
  draggedPlugins.clear();
  deferCableRouting = false;
  triggerAsyncUpdate();
}

// The canvas owns keyboard input. Keep its command target across toolbar clicks.
PluginComponent* PluginField::getFocusedPlugin() const
{
  auto* plugin = focusedPlugin.getComponent();
  return plugin && plugin->getParentComponent() == this && plugin->isVisible()
      && plugin->isLayoutSelected() ? plugin : nullptr;
}

void PluginField::focusPlugin(PluginComponent* plugin)
{
  if (auto* previous = focusedPlugin.getComponent()) previous->repaint();
  focusedPlugin = plugin;
  if (plugin)
  {
    plugin->repaint();
    grabKeyboardFocus();
  }
}

void PluginField::clearPluginSelection()
{
  focusPlugin(nullptr);
  bandOrder.clear();
  rubberBandActive = false;
  selectionBounds = {};
  for (auto* child : getChildren())
    if (auto* plugin = dynamic_cast<PluginComponent*>(child))
      plugin->setLayoutSelected(false);
  repaint();
}

void PluginField::updateRubberBand(Point<int> position)
{
  selectionBounds = Rectangle<int>(selectionAnchor, position);
  for (auto* child : getChildren())
    if (auto* plugin = dynamic_cast<PluginComponent*>(child))
    {
      const bool selected = plugin->isVisible() && selectionBounds.intersects(plugin->getBounds());
      if (selected && !plugin->isLayoutSelected()) bandOrder.emplace_back(plugin);
      plugin->setLayoutSelected(selected);
    }

  // Retracing the band restores the last remaining plugin in entry order.
  bandOrder.erase(std::remove_if(bandOrder.begin(), bandOrder.end(), [](const auto& member)
  {
    return !member.getComponent() || !member->isLayoutSelected();
  }), bandOrder.end());
  auto* last = bandOrder.empty() ? nullptr : bandOrder.back().getComponent();
  if (focusedPlugin.getComponent() != last) focusPlugin(last);
  repaint();
}

Colour PluginField::getPinColour(const PluginPinComponent& pin) const
{
  for (int i = getNumChildComponents(); --i >= 0;)
    if (const auto* cable = dynamic_cast<PluginConnection*>(getChildComponent(i)))
      if (cable->getDestination() != nullptr && !cable->getParameterConnection()
          && (cable->getSource() == &pin || cable->getDestination() == &pin))
        return cable->getCableColour();
  return ColourScheme::getInstance().colours[L"Audio Connection"];
}

void PluginField::refreshCableRouting()
{
  struct CableGroup
  {
    std::vector<PluginConnection*> cables;
    std::vector<CableRouting::Endpoints> endpoints;
    uint32 source = 0, destination = 0;
    int outputPort = 0, path = -1;
    CableRouting::Trace trace;
    int hidden = 0;
  };

  std::vector<PluginConnection*> cables;
  std::vector<Rectangle<float>> obstacles;
  const auto connections = signalPath->getConnections();
  if (unpatchUndo.plugin.getComponent() != nullptr && connections != unpatchUndo.expectedConnections)
    clearQuickUnpatchUndo();
  for (auto* child : getChildren())
  {
    if (auto* plugin = dynamic_cast<PluginComponent*>(child))
    {
      plugin->updateConnectedPorts(connections);
      obstacles.push_back(plugin->getBounds().toFloat());
    }
    else if (auto* cable = dynamic_cast<PluginConnection*>(child))
    {
      if (cable->getDestination() == nullptr || cable->getParameterConnection()) continue;
      if (cable->routingOrder == 0) cable->routingOrder = nextCableOrder++;
      cables.push_back(cable);
    }
  }
  resizeToFitPlugins();
  auto area = getLocalBounds().toFloat();
  for (const auto& obstacle : obstacles)
    area = area.getUnion(obstacle.expanded(100.0f));
  std::sort(cables.begin(), cables.end(), [](const auto* a, const auto* b)
  {
    return a->routingOrder < b->routingOrder;
  });

  std::vector<CableGroup> groups;
  std::set<PluginConnection*> grouped;
  const auto getEndpoints = [this](const PluginConnection& cable)
  {
    const auto* from = cable.getSource();
    const auto* to = cable.getDestination();
    return CableRouting::Endpoints {
      getLocalPoint(from, from->getLocalBounds().getCentre()).toFloat(),
      getLocalPoint(to, to->getLocalBounds().getCentre()).toFloat()
    };
  };
  for (auto* cable : cables)
  {
    if (!grouped.insert(cable).second) continue;
    const auto connection = cable->getGraphConnection();
    CableGroup group;
    group.source = connection.source.nodeID.uid;
    group.destination = connection.destination.nodeID.uid;
    group.outputPort = connection.source.channelIndex;
    group.cables.push_back(cable);
    group.endpoints.push_back(getEndpoints(*cable));

    if (const auto* plugin = findPlugin(connection.source.nodeID))
      for (const auto& port : plugin->getStereoPorts())
        if (port.output && (port.left == group.outputPort || port.right == group.outputPort))
        {
          group.outputPort = port.left;
          break;
        }

    // Use the same stereo grouping as Shift-drag, including plugins
    // exposing the two destination channels as separate mono ports.
    const auto stereo = stereoRouteFor(connection, true);
    if (stereo.size() == 2)
    {
      const auto companion = stereo.front() == connection ? stereo.back() : stereo.front();
      const auto found = std::find_if(cables.begin(), cables.end(), [&](const auto* candidate)
      {
        return candidate->getGraphConnection() == companion;
      });
      if (found != cables.end() && grouped.insert(*found).second)
      {
        group.cables.push_back(*found);
        group.endpoints.push_back(getEndpoints(**found));
      }
    }
    groups.push_back(std::move(group));
  }

  // Allow routing clearance near outermost plugins. Cable bounds do not
  // enlarge the scrollable field.
  area = Rectangle<float>(0.0f, 0.0f, area.getRight(), area.getBottom());
  for (auto& group : groups)
  {
    const auto install = [&](size_t index, const Path& path)
    {
      const auto& endpoints = group.endpoints[index];
      auto* cable = group.cables[index];
      cable->setRoutedPath(path, endpoints.start.x <= endpoints.end.x);
    };
    const bool crossed = group.endpoints.size() == 2
      && (group.endpoints[0].start.y - group.endpoints[1].start.y)
       * (group.endpoints[0].end.y - group.endpoints[1].end.y) < 0.0f;
    if (crossed)
    {
      // Cross-wired stereo channels retain their common hue, while their
      // individual geometry makes the crossed endpoints visible.
      for (size_t i = 0; i < group.endpoints.size(); ++i)
      {
        auto result = CableRouting::plan({ group.endpoints[i] }, obstacles, area);
        if (i == 0) group.trace = std::move(result.centre);
        group.hidden = jmax(group.hidden, result.hidden);
        install(i, result.paths.front());
      }
    }
    else
    {
      auto result = CableRouting::plan(group.endpoints, obstacles, area);
      group.trace = std::move(result.centre);
      group.hidden = result.hidden;
      for (size_t i = 0; i < group.cables.size(); ++i)
        install(i, result.paths[i]);
    }
  }

  // Follow the established signal path before assigning hues to additional
  // branches. At a merge the first path through the processor remains in use.
  const Colour palette[] { Colour(0xfff9ec3b), Colour(0xff427dd2), Colour(0xffc95f9e),
                           Colour(0xffe88a42), Colour(0xff9d80da) };
  std::vector<Colour> pathColours;
  const auto baseColour = ColourScheme::getInstance().colours[L"Audio Connection"];
  const auto nextColour = [&]()
  {
    for (const auto colour : palette)
      if (colour != baseColour
          && std::find(pathColours.begin(), pathColours.end(), colour) == pathColours.end())
        return colour;
    return palette[pathColours.size() % 5];
  };
  const auto createPath = [&](Colour colour)
  {
    pathColours.push_back(colour);
    return static_cast<int>(pathColours.size() - 1);
  };

  std::map<uint32, std::vector<CableGroup*>> outgoing;
  std::set<uint32> incoming;
  for (auto& group : groups)
  {
    outgoing[group.source].push_back(&group);
    incoming.insert(group.destination);
  }

  // Prefer a branch that reaches the actual audio output. Among such
  // branches, choose the longest processing chain, regardless of layout.
  // A monitoring chain with no audio output must not take the main hue.
  std::map<uint32, int> outputDepth;
  std::set<uint32> visiting;
  std::function<int(uint32)> depthToOutput = [&](uint32 id)
  {
    const auto cached = outputDepth.find(id);
    if (cached != outputDepth.end()) return cached->second;
    if (!visiting.insert(id).second) return -1;
    int depth = -1;
    if (const auto* plugin = findPlugin(Graph::NodeID(id)))
      if (const auto* io = dynamic_cast<const Graph::AudioGraphIOProcessor*>(plugin->getNode()->getProcessor()))
        if (io->getType() == Graph::AudioGraphIOProcessor::audioOutputNode)
          depth = 0;
    const auto children = outgoing.find(id);
    if (children != outgoing.end())
      for (const auto* child : children->second)
      {
        const auto downstream = depthToOutput(child->destination);
        if (downstream >= 0)
          depth = jmax(depth, downstream + 1);
      }
    visiting.erase(id);
    outputDepth[id] = depth;
    return depth;
  };
  for (const auto& group : groups)
  {
    depthToOutput(group.source);
    depthToOutput(group.destination);
  }
  for (auto& entry : outgoing)
    std::stable_sort(entry.second.begin(), entry.second.end(), [&](const auto* a, const auto* b)
    {
      return outputDepth.at(a->destination) > outputDepth.at(b->destination);
    });

  std::set<uint32> established;
  std::function<void(uint32, int)> follow = [&](uint32 id, int path)
  {
    if (!established.insert(id).second) return;
    std::set<int> usedPorts;
    const auto children = outgoing.find(id);
    if (children != outgoing.end())
      for (auto* group : children->second)
      {
        group->path = usedPorts.insert(group->outputPort).second ? path : createPath(nextColour());
        follow(group->destination, group->path);
      }
  };
  std::vector<uint32> roots;
  for (const auto& group : groups)
    if (incoming.count(group.source) == 0
        && std::find(roots.begin(), roots.end(), group.source) == roots.end())
      roots.push_back(group.source);
  std::stable_sort(roots.begin(), roots.end(), [&](uint32 a, uint32 b)
  {
    return outputDepth.at(a) > outputDepth.at(b);
  });
  int primaryPath = -1;
  for (const auto root : roots)
  {
    const auto path = createPath(Colour());
    if (primaryPath < 0 && outputDepth.at(root) >= 0) primaryPath = path;
    follow(root, path);
  }
  for (const auto& group : groups)
    if (established.count(group.source) == 0)
      follow(group.source, createPath(Colour()));

  // A hidden or overlapping path may need a distinct hue, but changing its
  // colour must not change its geometry or break continuity through plugins.
  for (const auto& group : groups)
    if (group.path != primaryPath && group.hidden > 2
        && pathColours[static_cast<size_t>(group.path)].isTransparent())
      pathColours[static_cast<size_t>(group.path)] = nextColour();
  for (size_t i = 0; i < groups.size(); ++i)
    for (size_t j = i + 1; j < groups.size(); ++j)
    {
      const auto& a = groups[i];
      const auto& b = groups[j];
      auto& colourA = pathColours[static_cast<size_t>(a.path)];
      auto& colourB = pathColours[static_cast<size_t>(b.path)];
      if (a.path == b.path || colourA != colourB) continue;
      const bool sharedStart = a.source == b.source && a.outputPort == b.outputPort;
      const bool sharedEnd = std::any_of(a.cables.begin(), a.cables.end(), [&](const auto* first)
      {
        return std::any_of(b.cables.begin(), b.cables.end(), [&](const auto* second)
        {
          return first->getDestination() == second->getDestination();
        });
      });
      if (CableRouting::sustainedOverlap(a.trace, b.trace, sharedStart, sharedEnd)
          || CableRouting::sustainedOverlap(b.trace, a.trace, sharedStart, sharedEnd))
      {
        if (b.path == primaryPath)
          colourA = nextColour();
        else
          colourB = nextColour();
      }
    }
  for (const auto& group : groups)
    for (auto* cable : group.cables)
      cable->setRoutingColour(pathColours[static_cast<size_t>(group.path)]);
  for (auto* child : getChildren())
    if (auto* plugin = dynamic_cast<PluginComponent*>(child)) plugin->updateExchangeControls();
  repaint();
}

Component* PluginField::getPinAt(int x, int y)
{
  const Point<int> position(x, y);
  for (int i = getNumChildComponents(); --i >= 0;)
  {
    auto* plugin = dynamic_cast<PluginComponent*>(getChildComponent(i));
    if (plugin == nullptr || !plugin->isVisible())
      continue;

    // During a touch stereo drag, give the enlarged grouped targets priority
    // over the small individual pins next to them.
    if (routingActive && routingTouch && (stereoStart.getComponent() != nullptr || originalRoute.size() == 2)
        && plugin->getBounds().contains(position)
        && plugin->getRoutingHandleAt(plugin->getLocalPoint(this, position), true) != PluginComponent::noRoutingHandle)
      return plugin;

    const auto testPins = [&](int count, PluginPinComponent* (PluginComponent::*getPin)(int)) -> PluginPinComponent*
    {
      for (int channel = 0; channel < count; ++channel)
      {
        auto* pin = (plugin->*getPin)(channel);
        if (pin == nullptr || !pin->isVisible()) continue;
        const auto centre = getLocalPoint(pin, pin->getLocalBounds().getCentre());
        if (centre.getDistanceFrom(position) <= 6)
          return pin;
      }
      return nullptr;
    };
    if (auto* pin = testPins(plugin->getNumInputPins(), &PluginComponent::getInputPin))
      return pin;
    if (auto* pin = testPins(plugin->getNumOutputPins(), &PluginComponent::getOutputPin))
      return pin;
    if (auto* pin = testPins(plugin->getNumParamPins(), &PluginComponent::getParamPin))
      return pin;
    if (plugin->getBounds().contains(position))
      return plugin;
  }
  return getLocalBounds().contains(position) ? this : nullptr;
}

//------------------------------------------------------------------------------
void PluginField::connectAll(PluginConnection *connection)
{
	PluginComponent *source = dynamic_cast<PluginComponent *>(connection->getSource()->getParentComponent());
	PluginComponent *dest = dynamic_cast<PluginComponent *>(connection->getDestination()->getParentComponent());

	if(source && dest)
	{
		int left, right;
		int numSources = source->getNumOutputPins();
		int numDests = dest->getNumInputPins();
		PluginPinComponent *sourcePin;
		PluginPinComponent *destPin;

		for(left=0;left<numSources;++left)
		{
			if(source->getOutputPin(left) == connection->getSource())
			{
				++left;
				break;
			}
		}
		for(right=0;right<numDests;++right)
		{
			if(dest->getInputPin(right) == connection->getDestination())
			{
				++right;
				break;
			}
		}

		while (left < numSources && right < numDests)
		{
      while (left < numSources && !source->getOutputPin(left)->isVisible()) ++left;
      while (right < numDests && !dest->getInputPin(right)->isVisible()) ++right;
      if (left >= numSources || right >= numDests) break;
      sourcePin = source->getOutputPin(left++);
      destPin = dest->getInputPin(right++);
			if(signalPath->addConnection(sourcePin->getUid(),
									  sourcePin->getChannel(),
									  destPin->getUid(),
									  destPin->getChannel()))
				addAndMakeVisible(new PluginConnection(sourcePin, destPin));
		}
	}
}

void PluginField::record(BoardEdit edit)
{
  if (replaying) return;
  history.push(std::move(edit));
  sendChangeMessage();
}

void PluginField::recordPluginChange(uint32 id, String label, bool sound, PluginChange change)
{
  BoardEdit edit;
  edit.name = label;
  edit.sound = sound;
  edit.pluginId = id;
  edit.change = std::move(change);
  record(std::move(edit));
}

bool PluginField::canStep(bool redo) const
{
  return !replaying && draggedPlugins.empty() && !routingActive && !draggingConnection
      && !rubberBandActive && history.available(redo);
}

String PluginField::historyLabel(bool redo) const
{
  String label = redo ? "Redo" : "Undo";
  const auto range = history.next(redo, soundSteps);
  if (range.first == range.end) return label;
  label << " " << history[range.first].name;
  const auto extras = range.end - range.first - 1;
  if (extras != 0)
    label << " (includes " << int(extras) << (extras == 1 ? " layout change)" : " layout changes)");
  return label;
}

void PluginField::toggleSoundSteps()
{
  soundSteps = !soundSteps;
  PropertiesSingleton::getInstance().getUserSettings()->setValue("SoundSteps", soundSteps);
}

void PluginField::stepHistory(bool redo)
{
  if (!canStep(redo)) return;
  const ScopedValueSetter<bool> guard(replaying, true);
  clearExchangeHighlight();
  previewLayout(-1);
  if (history.step(redo, soundSteps, [this](BoardEdit& edit, bool forward) { return replay(edit, forward); }))
    sendChangeMessage();
  else
    AlertWindow::showMessageBoxAsync(AlertWindow::WarningIcon, "Cannot " + historyLabel(redo),
                                    "A plug-in or connection could not be restored.");
}

void PluginField::applyMoves(const std::vector<LayoutMove>& moves, bool forward)
{
  const ScopedValueSetter<bool> guard(deferCableRouting, true);
  for (const auto& move : moves)
    if (auto* plugin = findPlugin(Graph::NodeID(move.id)))
    {
      const auto position = forward ? move.after : move.before;
      plugin->setTopLeftPosition(position);
      plugin->getNode()->properties.set("x", position.x);
      plugin->getNode()->properties.set("y", position.y);
    }
  triggerAsyncUpdate();
}

void PluginField::addNewPlugin(int index)
{
  addFilter(index, false);
  BoardEdit edit;
  edit.name = "Add Plugin";
  edit.pluginId = signalPath->getNode(index)->nodeID.uid;
  edit.insertion = true;
  record(std::move(edit));
}

void PluginField::saveMapping(BoardEdit& edit, Mapping& mapping)
{
  if (!edit.savedMappings) edit.savedMappings.reset(new XmlElement("Mappings"));
  edit.savedMappings->addChildElement(mapping.getXml());
}

// Capture only the departing node. In particular undoing an addition must
// preserve the plugin settings the musician changed after adding it.
bool PluginField::capturePlugin(BoardEdit& edit, PluginComponent& plugin)
{
  auto* node = plugin.getNode();
  edit.plugin.reset(FilterGraph::createNodeXml(node, oscManager));
  if (!edit.plugin) return false;
  edit.pluginId = node->nodeID.uid;
  const auto name = userNames.find(edit.pluginId);
  edit.userName = name == userNames.end() ? String() : name->second;
  edit.savedMappings.reset();
  for (auto* mapping : getMappingsForPlugin(edit.pluginId)) saveMapping(edit, *mapping);
  edit.graph.added.clear();
  edit.cables.added.clear();
  for (const auto& edge : signalPath->getConnections())
    if (edge.source.nodeID == node->nodeID || edge.destination.nodeID == node->nodeID)
      edit.graph.added.push_back(edge);
  for (auto* child : getChildren())
    if (auto* cable = dynamic_cast<PluginConnection*>(child))
      if (cable->getDestination() && (cable->getSource()->getUid() == edit.pluginId
                                   || cable->getDestination()->getUid() == edit.pluginId))
        edit.cables.added.push_back(cable->getGraphConnection());
  return true;
}

void PluginField::removePlugin(PluginComponent& plugin)
{
  BoardEdit edit;
  const auto removeStart = Time::getMillisecondCounterHiRes();
  const auto name = plugin.getNode()->getProcessor()->getName();
  edit.name = "Delete Plugin";
  if (capturePlugin(edit, plugin)) record(std::move(edit));
  else history.clear();
  deleteFilter(plugin.getNode());
  if (LogFile::getInstance().getIsLogging())
    LogFile::getInstance().logEvent("Pedalboard", "Remove " + name
      + " including undo capture (ms): " + String(Time::getMillisecondCounterHiRes() - removeStart, 3));
}

bool PluginField::restorePlugin(BoardEdit& edit)
{
  if (!edit.plugin || signalPath->getNodeForId(edit.pluginId)) return false;
  signalPath->createNodeFromXml(*edit.plugin, oscManager);
  auto node = signalPath->getNodeForId(edit.pluginId);
  if (!node) return false;
  if (!edit.graph.added.empty() && !signalPath->getGraph().replaceConnections({}, edit.graph.added))
  {
    if (auto* proc = dynamic_cast<BypassableInstance*>(node->getProcessor()))
      oscManager.unregisterMIDIProcessor(proc);
    signalPath->removeFilter(edit.pluginId);
    return false;
  }
  // JUCE keeps nodes sorted by ID. Restoring an older ID can insert it
  // before a surviving node, even when the most recent addition was undone.
  addFilter(signalPath->getGraph().getNodes().indexOf(node.get()), false);
  if (edit.userName.isNotEmpty())
  {
    userNames[edit.pluginId] = edit.userName;
    if (auto* plugin = findPlugin(node->nodeID)) plugin->setUserName(edit.userName);
  }
  restoreMappings(edit.savedMappings.get());
  updateCables({}, edit.cables.added);
  clearDoubleClickMessage();
  edit.plugin.reset();
  edit.savedMappings.reset();
  signalPath->changed();
  return true;
}

void PluginField::removeCableMappings(BoardEdit& edit, const Connection& edge)
{
  auto source = signalPath->getNodeForId(edge.source.nodeID.uid);
  if (!source) return;
  const auto name = source->getProcessor()->getName();
  auto range = mappings.equal_range(edge.destination.nodeID.uid);
  for (auto it = range.first; it != range.second;)
  {
    auto* mapping = it->second;
    if ((name.equalsIgnoreCase("MIDI Input") && dynamic_cast<MidiMapping*>(mapping))
        || (name == "OSC Input" && dynamic_cast<OscMapping*>(mapping)))
    {
      saveMapping(edit, *mapping);
      delete mapping;
      it = mappings.erase(it);
    }
    else ++it;
  }
}

// Parameter cables may exist without a corresponding audio graph edge.
void PluginField::updateCables(const Route& removed, const Route& added)
{
  for (int i = getNumChildComponents(); --i >= 0;)
    if (auto* cable = dynamic_cast<PluginConnection*>(getChildComponent(i)))
      if (cable->getDestination() != nullptr
          && std::find(removed.begin(), removed.end(), cable->getGraphConnection()) != removed.end())
        delete cable;

  for (const auto& edge : added)
  {
    auto* source = findPlugin(edge.source.nodeID);
    auto* destination = findPlugin(edge.destination.nodeID);
    if (!source || !destination) continue;
    const bool param = edge.source.channelIndex == Graph::midiChannelIndex;
    auto* out = param ? source->getParamPin(source->getNumParamPins() - 1) : source->getOutputPin(edge.source.channelIndex);
    auto* in = param ? destination->getParamPin(0) : destination->getInputPin(edge.destination.channelIndex);
    if (out && in) addAndMakeVisible(new PluginConnection(out, in));
  }
  moveConnectionsBehind();
}

bool PluginField::replay(BoardEdit& edit, bool redo)
{
  for (const auto& move : edit.moves)
    if (!findPlugin(Graph::NodeID(move.id))) return false;

  if (edit.change)
  {
    auto* plugin = findPlugin(Graph::NodeID(edit.pluginId));
    if (!plugin) return false;
    edit.change(*plugin, redo);
    return true;
  }
  if (edit.pluginId != 0)
  {
    clearQuickUnpatchUndo();
    if (redo == edit.insertion) return restorePlugin(edit);
    auto node = signalPath->getNodeForId(edit.pluginId);
    auto* plugin = findPlugin(Graph::NodeID(edit.pluginId));
    if (!node || !plugin || !capturePlugin(edit, *plugin)) return false;
    deleteFilter(node);
    delete plugin;
    return true;
  }

  if (edit.sound)
  {
    const auto& removed = redo ? edit.graph.removed : edit.graph.added;
    const auto& added = redo ? edit.graph.added : edit.graph.removed;
    if ((!removed.empty() || !added.empty()) && !signalPath->getGraph().replaceConnections(removed, added))
      return false;
    clearQuickUnpatchUndo();
    const auto& disconnect = redo ? edit.cables.removed : edit.cables.added;
    const auto& connect = redo ? edit.cables.added : edit.cables.removed;
    restoreMappings(edit.savedMappings.get());
    edit.savedMappings.reset();
    for (const auto& edge : disconnect)
      if (edge.source.channelIndex == Graph::midiChannelIndex) removeCableMappings(edit, edge);
    updateCables(disconnect, connect);
    signalPath->changed();
  }
  if (!edit.moves.empty()) applyMoves(edit.moves, redo);
  return true;
}
