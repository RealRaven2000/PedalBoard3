//	PluginComponent.cpp - Component representing a plugin/filter in the
//						  PluginField.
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

#include "PedalboardProcessors.h"
#include "PropertiesSingleton.h"
#include "BypassableInstance.h"
#include "JuceHelperStuff.h"
#include "PluginComponent.h"
#include "LogFile.h"
#include "PluginSelector.h"
#include "MappingsDialog.h"
#include "ColourScheme.h"
#include "PluginField.h"
#include "PresetBar.h"
#include "Vectors.h"
#include "Images.h"
#include "FlatControls.h"

using namespace std;

namespace
{
  constexpr int stereoHandleInset = 18;
  constexpr int stereoLabelSpace = 20;
  constexpr int portMenuWidth = 62;

  class PortMenuLink final : public TextButton
  {
  public:
    explicit PortMenuLink(bool output)
      : TextButton({}, output ? "Show or hide additional audio outputs"
                             : "Show or hide additional audio inputs"), rightAligned(output)
    {
      setMouseCursor(MouseCursor::PointingHandCursor);
    }

    void paintButton(Graphics& g, bool highlighted, bool down) override
    {
      Font font(12.0f, Font::plain);
      font.setUnderline(highlighted || down || hasKeyboardFocus(true));
      g.setFont(font);
      g.setColour(ColourScheme::getInstance().colours[L"Text Colour"]);
      g.drawText(getButtonText(), getLocalBounds(), rightAligned
        ? Justification::centredRight : Justification::centredLeft);
    }

  private:
    bool rightAligned;
  };

  Path routingGlyph(const char* svgData)
  {
    const auto svg = XmlDocument::parse(String(svgData));
    const auto* path = svg != nullptr ? svg->getChildByName("path") : nullptr;
    return path != nullptr ? Drawable::parseSVGPath(path->getStringAttribute("d")) : Path {};
  }

  void drawInsertGlyph(Graphics& g, Rectangle<float> bounds)
  {
    static const Path glyph = routingGlyph(Vectors::pedalboard3_insert_glyph_svg);
    g.fillPath(glyph, AffineTransform::translation(bounds.getX(), bounds.getY()));
  }

  void drawUndoGlyph(Graphics& g, Rectangle<float> bounds)
  {
    static const Path glyph = routingGlyph(Vectors::pedalboard3_undo_glyph_svg);
    g.fillPath(glyph, AffineTransform::translation(bounds.getX(), bounds.getY()));
  }

  String compactPortName(String name)
  {
    const std::pair<String, String> abbreviations[] { { "Stereo", "ST" }, { "Left", "L" }, { "Right", "R" } };
    for (const auto& abbreviation : abbreviations)
      for (int position = name.indexOfWholeWordIgnoreCase(abbreviation.first); position >= 0;
           position = name.indexOfWholeWordIgnoreCase(abbreviation.first))
        name = name.replaceSection(position, abbreviation.first.length(), abbreviation.second);
    return name;
  }
}

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
String PluginComponent::portName(bool output, int channel) const
{
  const auto* processor = node->getProcessor();
  if (useSpeakerNames)
  {
    int busIndex = -1;
    const int offset = processor->getOffsetInBusBufferForAbsoluteChannelIndex(!output, channel, busIndex);
    if (offset >= 0)
    {
      const auto* bus = processor->getBus(!output, busIndex);
      const auto& layout = bus->getCurrentLayout();
      if (layout.size() > 1)
      {
        const auto type = layout.getTypeOfChannel(offset);
        const auto speaker = AudioChannelSet::getAbbreviatedChannelTypeName(type);
        if (type < AudioChannelSet::discreteChannel0 && speaker.isNotEmpty())
          return speaker;

        return bus->getName() + " " + String(offset + 1);
      }
    }
  }

  return output ? processor->getOutputChannelName(channel)
                : processor->getInputChannelName(channel);
}

class NiallsGenericEditor : public GenericAudioProcessorEditor
{
  public:
	///	Constructor.
	NiallsGenericEditor(AudioProcessor * const owner):
	GenericAudioProcessorEditor(owner)
	{
		
	};

	///	Fill the background the correct colour.
	void paint(Graphics& g)
	{
		g.fillAll(ColourScheme::getInstance().colours[L"Window Background"]);
	};
};

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
PluginComponent::PluginComponent(AudioProcessorGraph::Node *n):
Component(),
//plugin(p),
titleLabel(nullptr),
editButton(0),
mappingsButton(0),
bypassButton(0),
deleteButton(0),
node(n),
pluginWindow(0),
beingDragged(false),
dragX(0),
dragY(0)
{
	BypassableInstance *bypassable = dynamic_cast<BypassableInstance *>(node->getProcessor());
	PedalboardProcessor *proc = 0;

	if(bypassable)
	{
		proc = dynamic_cast<PedalboardProcessor *>(bypassable->getPlugin());
    useSpeakerNames = bypassable->getPlugin()->getPluginDescription().pluginFormatName == "VST3";
    favoriteVariantId = node->properties["pluginFavoriteIdentifier"].toString();
    if (favoriteVariantId.isEmpty())
    {
      const auto description = bypassable->getPlugin()->getPluginDescription();
      PropertiesSingleton::normalizeFavoritePluginVariants({ description });
      favoriteVariantId = PropertiesSingleton::getFavoriteVariantIdentifier(description);
    }
	}

	pluginName = node->getProcessor()->getName();
  forceStereoPair = static_cast<bool>(node->properties.getWithDefault("forceStereoPair", false));
	findStereoPorts();
  compactPorts = proc == nullptr;
  const auto readPorts = [this](const char* property)
  {
    Array<int> result;
    for (const auto& token : StringArray::fromTokens(node->properties[property].toString(), ",", ""))
      if (token.isNotEmpty() && token.containsOnly("0123456789"))
        result.addIfNotAlreadyThere(token.getIntValue());
    return result;
  };
  revealedInputs = readPorts("revealedInputChannels");
  revealedOutputs = readPorts("revealedOutputChannels");
  updatePortVisibility();

  titleLabel = new Label("titleLabel", pluginName);
  titleLabel->setFont(ColourScheme::captionFont(21.4f));
  titleLabel->setBorderSize(BorderSize<int>(0, 5, 0, 5));
  determineSize();

	titleLabel->setBounds(5, 0, getWidth()-10, 22);
	titleLabel->setInterceptsMouseClicks(false, false);
	titleLabel->addListener(this);
	addAndMakeVisible(titleLabel);

	if((pluginName != "Audio Input") &&
	   (!pluginName.equalsIgnoreCase("MIDI Input")) &&
	   (pluginName != "Audio Output") &&
	   (pluginName != "OSC Input"))
	{
		std::unique_ptr<Drawable> closeUp(JuceHelperStuff::loadSVGFromMemory(Vectors::closefilterbutton_svg,
																		   Vectors::closefilterbutton_svgSize));
		std::unique_ptr<Drawable> closeOver(JuceHelperStuff::loadSVGFromMemory(Vectors::closefilterbuttonover_svg,
																			 Vectors::closefilterbuttonover_svgSize));
		std::unique_ptr<Drawable> closeDown(JuceHelperStuff::loadSVGFromMemory(Vectors::closefilterbuttondown_svg,
																			 Vectors::closefilterbuttondown_svgSize));

		//So the audio I/O etc. don't get their titles squeezed by the
		//non-existent close button.
		titleLabel->setBounds(5, 0, getWidth()-17, 22);

    editButton = new FlatControlButton("e", "Open plugin editor", FlatControlButton::Kind::edit);
		editButton->addListener(this);
		addAndMakeVisible(editButton);

    mappingsButton = new FlatControlButton("m", "Open mappings editor", FlatControlButton::Kind::midi);
		mappingsButton->addListener(this);
		addAndMakeVisible(mappingsButton);

    if (getAudioChannelCount(true) > 0)
    {
      exchangeLeftButton = new FlatControlButton("ExchangeLeft", "Exchange with upstream plugin", FlatControlButton::Kind::exchangeLeft);
      exchangeRightButton = new FlatControlButton("ExchangeRight", "Exchange with downstream plugin", FlatControlButton::Kind::exchangeRight);
      for (auto* button : { exchangeLeftButton, exchangeRightButton })
      {
        button->addListener(this);
        addChildComponent(button);
      }
    }

    bypassButton = new FlatControlButton("BypassFilterButton", "Bypass plugin", FlatControlButton::Kind::bypass);
		bypassButton->setClickingTogglesState(true);
    bypassButton->setToggleState(bypassable != nullptr && bypassable->getBypass(), dontSendNotification);
		bypassButton->addListener(this);
		addAndMakeVisible(bypassButton);

		deleteButton = new DrawableButton("DeleteFilterButton",
										  DrawableButton::ImageRaw);
		deleteButton->setImages(closeUp.get(), closeOver.get(), closeDown.get());
		deleteButton->setEdgeIndent(0);
		deleteButton->setBounds(getWidth()-17, 5, 12, 12);
		deleteButton->addListener(this);
		addAndMakeVisible(deleteButton);

    if (favoriteVariantId.isNotEmpty())
      refreshFavorite(PropertiesSingleton::getFavoritePluginVariants());
	}

	if(proc)
	{
		int tempint;
		processorControls = proc->getControls();
		Point<int> compSize = proc->getSize();

		tempint = (getWidth()/2)-(compSize.getX()/2);
		processorControls->setTopLeftPosition(tempint, portTop() - 1);
		addAndMakeVisible(processorControls);
	}

	createPins();
  if (hasAdditionalPorts(false))
  {
    inputPortMenu = new PortMenuLink(false);
    inputPortMenu->onClick = [this] { showPortMenu(false); };
    addAndMakeVisible(inputPortMenu);
  }
  if (hasAdditionalPorts(true))
  {
    outputPortMenu = new PortMenuLink(true);
    outputPortMenu->onClick = [this] { showPortMenu(true); };
    addAndMakeVisible(outputPortMenu);
  }
  layoutControls();

	if(node->properties.getWithDefault("windowOpen", false))
		buttonClicked(editButton);
}

//------------------------------------------------------------------------------
PluginComponent::~PluginComponent()
{
	deleteAllChildren();
	if(pluginWindow)
		delete pluginWindow;
}

//------------------------------------------------------------------------------
void PluginComponent::paint(Graphics& g)
{
	int i;
	map<String, Colour>& colours = ColourScheme::getInstance().colours;

	//Draw slight black outline.
	g.setColour(Colours::black);
	g.drawRoundedRectangle(1.0f,
						   1.0f,
						   (float)getWidth()-2.0f,
						   (float)getHeight()-2.0f,
						   5.0f,
						   1.0f);

	//Fill Component background.
	g.setColour(colours[L"Plugin Background"]);
	g.fillRoundedRectangle(2.0f,
						   2.0f,
						   (float)getWidth()-4.0f,
						   (float)getHeight()-4.0f,
						   5.0f);

	//Fill Component outline and text background.
	g.setColour(colours[L"Plugin Border"]);
	g.drawRoundedRectangle(3.0f,
						   3.0f,
						   (float)getWidth()-6.0f,
						   (float)getHeight()-6.0f,
						   5.0f,
						   4.0f);
	g.fillRoundedRectangle(1.0f,
						   1.0f,
						   (float)getWidth()-2.0f,
						   16.0f,
						   5.0f);
	g.fillRect(1.0f, 16.0f, (float)getWidth()-2.0f, 5.0f);
  if (isFavorite)
    drawFavoriteStarIndicator(g, Rectangle<float>(3.0f, 1.0f, 19.0f, 19.0f));

	//Draw the plugin name.
	g.setColour(colours[L"Text Colour"]);
	//nameText.draw(g);

	//Draw the input channels.
	for(i=0;i<inputText.size();++i)
		inputText[i]->draw(g);

	//Draw the output channels.
	for(i=0;i<outputText.size();++i)
		outputText[i]->draw(g);

  // Paint selection before the child pins so their outlines stay visible.
  auto* field = findParentComponentOfClass<PluginField>();
  if (field != nullptr && (layoutSelected || exchangeHighlighted))
  {
    Path outline, dashed;
    outline.addRoundedRectangle(getLocalBounds().toFloat().reduced(3.0f), 5.0f);
    const float dashes[] { 7.0f, 4.0f };
    PathStrokeType(3.0f).createDashedStroke(dashed, outline, dashes, 2);
    g.setColour(exchangeHighlighted
      ? colours[L"Plugin Background"].contrasting(Colour(0xff4736a0), 0.55f)
      : colours[L"Text Colour"]);
    if (!exchangeHighlighted && field->getFocusedPlugin() == this)
      g.strokePath(outline, PathStrokeType(3.0f));
    else
      g.fillPath(dashed);
  }
}

//------------------------------------------------------------------------------
void PluginComponent::moved()
{
	sendChangeMessage();
}

void PluginComponent::setLayoutSelected(bool selected)
{
  if (layoutSelected == selected) return;
  layoutSelected = selected;
  repaint();
}

void PluginComponent::setExchangeHighlighted(bool highlighted)
{
  if (exchangeHighlighted == highlighted) return;
  exchangeHighlighted = highlighted;
  repaint();
}

void PluginComponent::updateExchangeControls()
{
  auto* field = findParentComponentOfClass<PluginField>();
  if (field == nullptr || exchangeLeftButton == nullptr) return;
  for (const bool upstream : { true, false })
  {
    auto* button = upstream ? exchangeLeftButton : exchangeRightButton;
    const auto* neighbour = field->getExchangeNeighbour(*this, upstream);
    button->setVisible(neighbour != nullptr);
    if (neighbour != nullptr)
      button->setTooltip("Exchange with " + neighbour->getUserName());
  }
}

//------------------------------------------------------------------------------
void PluginComponent::timerUpdate()
{
	BypassableInstance *bypassable = dynamic_cast<BypassableInstance *>(node->getProcessor());

  if (bypassable != nullptr)
  {
    const auto elapsed = bypassable->takeWakeMs();
    if (elapsed >= 0 && LogFile::getInstance().getIsLogging())
      LogFile::getInstance().logEvent("Pedalboard", node->getProcessor()->getName()
        + " first block after idle (ms): " + String(elapsed, 3));
  }

  if (bypassable != nullptr && bypassButton != nullptr)
  {
    const bool bypassed = bypassable->getBypass();
    if (bypassButton->getToggleState() != bypassed)
    {
      bypassButton->setToggleState(bypassed, dontSendNotification);
      if (auto* field = findParentComponentOfClass<PluginField>())
        field->sendChangeMessage();
    }
  }
}

void PluginComponent::refreshFavorite(const StringArray& favorites)
{
  const bool favorite = favoriteVariantId.isNotEmpty() && favorites.contains(favoriteVariantId);
  if (favorite == isFavorite) return;
  isFavorite = favorite;
  if (isFavorite)
    titleLabel->setBounds(23, 0, getWidth() - 40, 22);
  else
    titleLabel->setBounds(5, 0, getWidth() - 17, 22);
  repaint(0, 0, getWidth(), 21);
}

//------------------------------------------------------------------------------
void PluginComponent::mouseDown(const MouseEvent& e)
{
  auto* field = findParentComponentOfClass<PluginField>();
  if (e.mods.isPopupMenu())
  {
    if (e.source.isTouch()) return;
    if (!isLayoutSelected() && field != nullptr) field->clearPluginSelection();
    showPluginMenu();
    return;
  }
  const auto handle = getRoutingHandleAt(e.getPosition(), e.source.isTouch());
  if (handle != noRoutingHandle)
  {
    if (e.mods.isLeftButtonDown())
    {
      field->clearPluginSelection();
      if (handle >= 0)
      {
        routingMouseDown = true;
        field->beginStereoDrag(*this, handle, e.source.isTouch());
      }
      else
        unpatchMouseDown = field->canQuickUnpatch(*this) || field->canUndoQuickUnpatch(*this);
    }
    return;
  }
  if (e.mods.isLeftButtonDown())
  {
    if (e.mods.isShiftDown())
    {
      const bool wasFocused = field && field->getFocusedPlugin() == this;
      setLayoutSelected(!isLayoutSelected());
      if (field && (isLayoutSelected() || wasFocused))
        field->focusPlugin(isLayoutSelected() ? this : nullptr);
      return;
    }
    if (!isLayoutSelected() && field != nullptr)
    {
      field->clearPluginSelection();
      setLayoutSelected(true);
    }
    if (field) field->focusPlugin(this);
  }
	if(e.y < 21 && e.mods.isLeftButtonDown())
	{
		if(e.getNumberOfClicks() == 2)
			titleLabel->showEditor();
		else
		{
			beginDragAutoRepeat(30);
			beingDragged = true;
			dragX = e.getPosition().getX();
			dragY = e.getPosition().getY();
			toFront(true);
      if (field != nullptr)
        field->beginPluginDrag(*this);
		}
	}
}

//------------------------------------------------------------------------------
void PluginComponent::mouseDrag(const MouseEvent& e)
{
	if (routingMouseDown)
	{
		auto* field = findParentComponentOfClass<PluginField>();
		const auto event = e.getEventRelativeTo(field);
		field->dragConnection(event.x, event.y);
		return;
	}
	if(beingDragged)
	{
    if (auto* viewport = findParentComponentOfClass<Viewport>())
    {
      const auto event = e.getEventRelativeTo(viewport);
      viewport->autoScroll(event.x, event.y, 20, 4);
    }
    if (auto* field = findParentComponentOfClass<PluginField>())
    {
      const auto event = e.getEventRelativeTo(field);
      field->movePluginDrag({ event.x - dragX, event.y - dragY });
    }
	}
}

//------------------------------------------------------------------------------
void PluginComponent::mouseUp(const MouseEvent& e)
{
	if (unpatchMouseDown)
	{
		unpatchMouseDown = false;
		if (getRoutingHandleAt(e.getPosition(), e.source.isTouch()) == insertHandle)
			findParentComponentOfClass<PluginField>()->quickUnpatch(*this);
	}
	if (routingMouseDown)
	{
		routingMouseDown = false;
		auto* field = findParentComponentOfClass<PluginField>();
		const auto event = e.getEventRelativeTo(field);
		field->releaseConnection(event.x, event.y);
	}
  if (beingDragged)
    if (auto* field = findParentComponentOfClass<PluginField>())
      field->endPluginDrag();
	beingDragged = false;
}

void PluginComponent::mouseEnter(const MouseEvent& e)
{
  mouseMove(e);
}

void PluginComponent::mouseMove(const MouseEvent& e)
{
  const bool hovered = getRoutingHandleAt(e.getPosition()) == insertHandle;
  if (hovered != insertHandleHovered)
  {
    insertHandleHovered = hovered;
    repaint();
  }
}

void PluginComponent::mouseExit(const MouseEvent&)
{
  if (insertHandleHovered)
  {
    insertHandleHovered = false;
    repaint();
  }
}

//------------------------------------------------------------------------------
void PluginComponent::buttonClicked(Button *button)
{
  if (button != nullptr && (button == exchangeLeftButton || button == exchangeRightButton))
  {
    if (auto* field = findParentComponentOfClass<PluginField>())
      field->exchangePlugin(*this, button == exchangeLeftButton);
    return;
  }
  if (!isLayoutSelected())
    if (auto* field = findParentComponentOfClass<PluginField>())
      field->clearPluginSelection();
  if (button == editButton)
  {
    if (pluginWindow == nullptr)
    {
      auto* processor = node->getProcessor();
      auto* plugin = dynamic_cast<AudioPluginInstance*>(processor);
      if (auto* bypassable = dynamic_cast<BypassableInstance*>(processor))
        plugin = bypassable->getPlugin();

      const bool isVst3 = plugin != nullptr && plugin->getPluginDescription().pluginFormatName == "VST3";
      auto* editor = (plugin != nullptr ? plugin : processor)->createEditorAndMakeActive();
      const bool useNativeContent = isVst3 && editor != nullptr;
      if (editor == nullptr)
        editor = new NiallsGenericEditor(processor);

      editor->setName(processor->getName());
      setWindow(new PluginEditorWindow(editor, this, useNativeContent));
    }

    pluginWindow->toFront(true);
  }
	else if(button == mappingsButton)
		openMappingsWindow();
	else if(button == bypassButton)
	{
		BypassableInstance *bypassable = dynamic_cast<BypassableInstance *>(node->getProcessor());

    if (bypassable != nullptr)
    {
      const bool bypass = bypassButton->getToggleState();
      if (bypass == bypassable->getBypass()) return;
      bypassable->setBypass(bypass);
      if (auto* field = findParentComponentOfClass<PluginField>())
        field->recordPluginChange(node->nodeID.uid, bypass ? "Bypass Plugin" : "Enable Plugin", true,
          [bypass](PluginComponent& plugin, bool redo)
          {
            if (auto* proc = dynamic_cast<BypassableInstance*>(plugin.node->getProcessor()))
              proc->setBypass(redo ? bypass : !bypass);
            plugin.repaint();
          });
    }
	}
	else if(button == deleteButton)
	{
		PluginField *parent = dynamic_cast<PluginField *>(getParentComponent());

		if(pluginWindow)
			pluginWindow->closeButtonPressed();

		if(parent)
			parent->removePlugin(*this);
		//else
			//????

		delete this;
	}
}

void PluginComponent::buttonStateChanged(Button* button)
{
  if (button != nullptr && (button == exchangeLeftButton || button == exchangeRightButton))
    if (auto* field = findParentComponentOfClass<PluginField>())
      field->exchangeButtonState(*this, button->isEnabled() && button->isDown());
}

//------------------------------------------------------------------------------
void PluginComponent::labelTextChanged(Label *label)
{
	PluginField *parent = dynamic_cast<PluginField *>(getParentComponent());

	pluginName = label->getText();

  if (parent)
    parent->updateProcessorName(node->nodeID.uid, pluginName);

	//Reset the Component's size/layout.
	determineSize(true);
  layoutControls();
	sendChangeMessage();
}

//------------------------------------------------------------------------------
void PluginComponent::setUserName(const String& val)
{
	titleLabel->setText(val, sendNotification);
}

//------------------------------------------------------------------------------
void PluginComponent::setWindow(PluginEditorWindow *val)
{
	pluginWindow = val;
	if(pluginWindow)
		node->properties.set("windowOpen", true);
	else
		node->properties.set("windowOpen", false);
}

//------------------------------------------------------------------------------
void PluginComponent::saveWindowState()
{
	if(pluginWindow)
	{
		node->properties.set("uiLastX", pluginWindow->getX());
		node->properties.set("uiLastY", pluginWindow->getY());
		node->properties.set("windowOpen", true);
	}
	else
		node->properties.set("windowOpen", false);
}

//------------------------------------------------------------------------------
void PluginComponent::openMappingsWindow()
{
	String tempstr;
	PluginField *parent = dynamic_cast<PluginField *>(getParentComponent());
	MappingsDialog dlg(parent->getMidiManager(),
					   parent->getOscManager(),
					   node,
					   parent->getMappingsForPlugin(node->nodeID.uid),
					   parent);

	tempstr << node->getProcessor()->getName() << " Mappings";
	JuceHelperStuff::showModalDialog(tempstr,
									 &dlg,
									 getParentComponent(),
									 Colour(0xFFEEECE1),
									 false,
									 true);
}

//------------------------------------------------------------------------------
void PluginComponent::cacheCurrentPreset()
{
	MemoryBlock *preset = new MemoryBlock();

	node->getProcessor()->getCurrentProgramStateInformation(*preset);

	cachedPresets.insert(make_pair(node->getProcessor()->getCurrentProgram(),
								   shared_ptr<MemoryBlock>(preset)));
}

//------------------------------------------------------------------------------
void PluginComponent::getCachedPreset(int index, MemoryBlock& memBlock)
{
	map<int, shared_ptr<MemoryBlock> >::iterator it;

	it = cachedPresets.find(index);

	//Make sure the cached preset actually exists.
	if(it != cachedPresets.end())
	{
		it->second->swapWith(memBlock);
		cachedPresets.erase(it);
	}
}

//------------------------------------------------------------------------------
int PluginComponent::getAudioChannelCount(bool output) const
{
  const auto* processor = node->getProcessor();
  return output ? processor->getTotalNumOutputChannels() : processor->getTotalNumInputChannels();
}

int PluginComponent::getVisibleAudioChannelCount(bool output) const
{
  return (output ? visibleOutputs : visibleInputs).size();
}

bool PluginComponent::hasAdditionalPorts(bool output) const
{
  return compactPorts && getAudioChannelCount(output) > 2;
}

bool PluginComponent::isPortVisible(bool output, int channel) const
{
  return (output ? visibleOutputs : visibleInputs).contains(channel);
}

bool PluginComponent::isStereoPortVisible(const StereoPort& port) const
{
  return isPortVisible(port.output, port.left) && isPortVisible(port.output, port.right);
}

Array<int> PluginComponent::requiredPorts(bool output) const
{
  Array<int> result;
  const auto count = getAudioChannelCount(output);
  if (!hasAdditionalPorts(output))
  {
    for (int i = 0; i < count; ++i) result.add(i);
    return result;
  }
  const auto main = getMainStereoPort(output);
  if (main >= 0)
  {
    const auto& port = stereoPorts[static_cast<size_t>(main)];
    result.add(port.left);
    result.add(port.right);
  }
  else
  {
    // A wide, discrete bus has no declared stereo pair, but its first
    // two channels are still accessible in the compact view.
    for (int i = 0; i < jmin(2, count); ++i) result.add(i);
  }
  for (const auto channel : output ? connectedOutputs : connectedInputs)
    if (channel >= 0 && channel < count) result.addIfNotAlreadyThere(channel);
  for (const auto& port : stereoPorts)
    if (port.output == output && (result.contains(port.left) || result.contains(port.right)))
    {
      result.addIfNotAlreadyThere(port.left);
      result.addIfNotAlreadyThere(port.right);
    }
  return result;
}

void PluginComponent::updateConnectedPorts(const std::vector<AudioProcessorGraph::Connection>& connections)
{
  connectedInputs.clear();
  connectedOutputs.clear();
  for (const auto& connection : connections)
  {
    if (connection.source.nodeID == node->nodeID
        && connection.source.channelIndex != AudioProcessorGraph::midiChannelIndex)
      connectedOutputs.addIfNotAlreadyThere(connection.source.channelIndex);
    if (connection.destination.nodeID == node->nodeID
        && connection.destination.channelIndex != AudioProcessorGraph::midiChannelIndex)
      connectedInputs.addIfNotAlreadyThere(connection.destination.channelIndex);
  }
  updatePortVisibility();
}

void PluginComponent::updatePortVisibility(bool forceLayout)
{
  const auto visible = [&](bool output)
  {
    auto channels = requiredPorts(output);
    const auto count = getAudioChannelCount(output);
    for (const auto channel : output ? revealedOutputs : revealedInputs)
      if (channel >= 0 && channel < count) channels.addIfNotAlreadyThere(channel);
    for (const auto& port : stereoPorts)
      if (port.output == output && (channels.contains(port.left) || channels.contains(port.right)))
      {
        channels.addIfNotAlreadyThere(port.left);
        channels.addIfNotAlreadyThere(port.right);
      }
    channels.sort();
    return channels;
  };
  auto inputs = visible(false), outputs = visible(true);
  if (!forceLayout && inputs == visibleInputs && outputs == visibleOutputs) return;
  visibleInputs = std::move(inputs);
  visibleOutputs = std::move(outputs);
  if (titleLabel != nullptr)
  {
    determineSize();
    layoutControls();
    sendChangeMessage();
    repaint();
  }
}

bool PluginComponent::canForceStereoPair() const
{
  if (forceStereoPair) return true;
  for (const bool output : { false, true })
  {
    if (getAudioChannelCount(output) < 2) continue;
    const auto port = getMainStereoPort(output);
    if (port < 0 || stereoPorts[static_cast<size_t>(port)].left != 0
                 || stereoPorts[static_cast<size_t>(port)].right != 1)
      return true;
  }
  return false;
}

void PluginComponent::setForceStereoPair(bool enabled)
{
  if (forceStereoPair == enabled) return;
  if (auto* field = findParentComponentOfClass<PluginField>())
    field->recordPluginChange(node->nodeID.uid, "Stereo Pair Display", false,
      [enabled](PluginComponent& plugin, bool redo) { plugin.setForceStereoPair(redo ? enabled : !enabled); });
  PropertiesSingleton::setStereoPairPreference(favoriteVariantId, enabled);
  forceStereoPair = enabled;
  node->properties.set("forceStereoPair", enabled);
  findStereoPorts();
  updatePortVisibility(true);
}

void PluginComponent::addForceStereoItem(PopupMenu& menu)
{
  const auto safe = Component::SafePointer<PluginComponent>(this);
  menu.addItem(PopupMenu::Item("Treat channels 1+2 as stereo")
    .setTicked(forceStereoPair)
    .setAction([safe]()
    {
      if (auto* plugin = safe.getComponent())
        plugin->setForceStereoPair(!plugin->forceStereoPair);
    }));
}

void PluginComponent::showPluginMenu()
{
  PopupMenu menu;
  if (auto* bypassable = dynamic_cast<BypassableInstance*>(node->getProcessor()))
  {
    const auto samples = bypassable->getLatencySamples();
    const auto rate = bypassable->getSampleRate();
    auto label = String("Latency: ") + String(samples) + " samples";
    if (rate > 0.0)
      label += " (" + String(1000.0 * samples / rate, 2) + " ms)";
    menu.addItem(1, label, false);
  }
  if (canForceStereoPair())
    addForceStereoItem(menu);
  if (menu.getNumItems() == 0) return;
  menu.showMenuAsync(PopupMenu::Options());
}

void PluginComponent::setRevealedPorts(bool output, Array<int> channels)
{
  auto& revealed = output ? revealedOutputs : revealedInputs;
  if (revealed == channels) return;
  if (auto* field = findParentComponentOfClass<PluginField>())
    field->recordPluginChange(node->nodeID.uid, "Port Visibility", false,
      [output, before = revealed, after = channels](PluginComponent& plugin, bool redo)
      {
        plugin.setRevealedPorts(output, redo ? after : before);
      });
  revealed = std::move(channels);
  StringArray values;
  for (const auto channel : revealed) values.add(String(channel));
  node->properties.set(output ? "revealedOutputChannels" : "revealedInputChannels",
                       values.joinIntoString(","));
  updatePortVisibility();
}

void PluginComponent::showPortMenu(bool output)
{
  if (!isLayoutSelected())
    if (auto* field = findParentComponentOfClass<PluginField>())
      field->clearPluginSelection();
  const auto* processor = node->getProcessor();
  const auto count = getAudioChannelCount(output);
  const auto required = requiredPorts(output);
  const auto safe = Component::SafePointer<PluginComponent>(this);
  PopupMenu menu;
  menu.addItem(PopupMenu::Item("Show all").setAction([safe, output, count]()
  {
    if (auto* plugin = safe.getComponent())
    {
      Array<int> channels;
      for (int i = 0; i < count; ++i) channels.add(i);
      plugin->setRevealedPorts(output, std::move(channels));
    }
  }));
  menu.addItem(PopupMenu::Item("Hide unused").setAction([safe, output]()
  {
    if (auto* plugin = safe.getComponent()) plugin->setRevealedPorts(output, {});
  }));
  menu.addSeparator();
  if (canForceStereoPair())
  {
    addForceStereoItem(menu);
    menu.addSeparator();
  }
  Array<int> listed;
  for (int channel = 0; channel < count; ++channel)
  {
    if (listed.contains(channel)) continue;
    Array<int> ports { channel };
    for (const auto& port : stereoPorts)
      if (port.output == output && (port.left == channel || port.right == channel))
      {
        ports = { port.left, port.right };
        break;
      }
    for (const auto port : ports) listed.addIfNotAlreadyThere(port);
    const auto name = compactPortName(useSpeakerNames && ports.size() == 1 ? portName(output, channel)
      : output ? processor->getOutputChannelName(channel) : processor->getInputChannelName(channel));
    const auto numbers = ports.size() == 2 ? String(ports[0] + 1) + "-" + String(ports[1] + 1)
                                          : String(channel + 1);
    const auto label = name.isEmpty() ? (output ? "Output " : "Input ") + numbers
                                     : name + " (" + numbers + ")";
    const auto locked = std::any_of(ports.begin(), ports.end(),
      [&](int i) { return required.contains(i); });
    const auto shown = isPortVisible(output, channel);
    menu.addItem(PopupMenu::Item(label).setTicked(shown).setEnabled(!locked)
      .setAction([safe, output, shown, ports]()
      {
        if (auto* plugin = safe.getComponent())
        {
          auto channels = output ? plugin->revealedOutputs : plugin->revealedInputs;
          for (const auto port : ports)
            if (shown) channels.removeFirstMatchingValue(port);
            else channels.addIfNotAlreadyThere(port);
          plugin->setRevealedPorts(output, std::move(channels));
        }
      }));
  }
  menu.showMenuAsync(PopupMenu::Options().withTargetComponent(output ? outputPortMenu : inputPortMenu));
}

void PluginComponent::layoutControls()
{
  if (isFavorite)
    titleLabel->setBounds(23, 0, getWidth() - 40, 22);
  else
    titleLabel->setBounds(5, 0, getWidth() - (deleteButton ? 17 : 10), 22);
  if (deleteButton) deleteButton->setBounds(getWidth() - 17, 5, 12, 12);
  if (editButton) editButton->setBounds(8, getHeight() - 34, 26, 26);
  if (mappingsButton)
    mappingsButton->setBounds(exchangeLeftButton ? 36 : (getWidth() - 26) / 2,
                              getHeight() - 34, 26, 26);
  if (exchangeLeftButton) exchangeLeftButton->setBounds(64, getHeight() - 34, 22, 26);
  if (exchangeRightButton) exchangeRightButton->setBounds(88, getHeight() - 34, 22, 26);
  if (bypassButton) bypassButton->setBounds(getWidth() - 34, getHeight() - 34, 26, 26);
  if (processorControls != nullptr)
    processorControls->setTopLeftPosition((getWidth() - processorControls->getWidth()) / 2, portTop() - 1);

  for (const bool output : { false, true })
  {
    auto& pins = output ? outputPins : inputPins;
    const auto x = output ? getWidth() - 5 : -5;
    auto y = portTop();
    for (int i = 0; i < pins.size(); ++i)
    {
      auto* pin = pins[i];
      const auto shown = isPortVisible(output, i);
      pin->setVisible(shown);
      if (shown)
      {
        pin->setTopLeftPosition(x, y);
        y += 12;
      }
    }
    for (auto* pin : paramPins)
      if (pin->getDirection() == output)
      {
        pin->setTopLeftPosition(x, y);
        y += 12;
      }
    if (auto* button = output ? outputPortMenu : inputPortMenu)
    {
      const auto hidden = getAudioChannelCount(output) - getVisibleAudioChannelCount(output);
      button->setButtonText(String(output ? "Out" : "In") +
                            (hidden > 0 ? " +" + String(hidden) : " ..."));
      button->setBounds(output ? getWidth() - portMenuWidth - 10 : 10,
                        getHeight() - (editButton != nullptr ? 50 : 22),
                        portMenuWidth, 16);
    }
  }
}

void PluginComponent::determineSize(bool onlyUpdateWidth)
{
	int i;
	//float l, r, t, b;
	Rectangle<float> bounds;
	float nameWidth;
	float inputWidth = 0.0f;
	float outputWidth = 0.0f;
	int w = 150;
	int h = 100;
	float x;
	float y = 15.0f;
	int numInputPins = 0;
	int numOutputPins = 0;
	PedalboardProcessor *proc = 0;
  const auto titleFont = titleLabel->getFont();
	AudioProcessor *plugin = node->getProcessor();
	BypassableInstance *bypassable = dynamic_cast<BypassableInstance *>(plugin);
	bool ignorePinNames = PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("IgnorePinNames", false);

	if(bypassable)
		proc = dynamic_cast<PedalboardProcessor *>(bypassable->getPlugin());

	nameText.clear();

	//Determine plugin name bounds.
	nameText.addLineOfText(titleFont, pluginName, 10.0f, y);
	//nameText.getBoundingBox(0, -1, l, t, r, b, true);
	bounds = nameText.getBoundingBox(0, -1, true);
	nameWidth = bounds.getWidth();

	//Add on space for the close button if necessary.
	if((pluginName != "Audio Input") &&
	   (!pluginName.equalsIgnoreCase("MIDI Input")) &&
	   (pluginName != "Audio Output") &&
	   (pluginName != "OSC Input"))
	{
		nameWidth += 20.0f;
	}
	else
		nameWidth += 4.0f;
  if (favoriteVariantId.isNotEmpty()) nameWidth += 19.0f;

	inputText.clear();
	outputText.clear();

  const auto inputHandleSpace = std::any_of(stereoPorts.begin(), stereoPorts.end(),
    [this](const StereoPort& port) { return !port.output && isStereoPortVisible(port); }) ? stereoLabelSpace : 0;
  const auto outputHandleSpace = std::any_of(stereoPorts.begin(), stereoPorts.end(),
    [this](const StereoPort& port) { return port.output && isStereoPortVisible(port); }) ? stereoLabelSpace : 0;

	if(!proc)
	{
		//Determine plugin input channel name bounds.
		y = static_cast<float>(portTop() + 10);
    const Font tempFont(12.0f);

		for(i=0;i<plugin->getNumInputChannels();++i)
		{
      if (!isPortVisible(false, i)) continue;
			if(!ignorePinNames)
			{
				GlyphArrangement *g = new GlyphArrangement;

				g->addLineOfText(tempFont, compactPortName(portName(false, i)), 10.0f, y);
				bounds = g->getBoundingBox(0, -1, true);

				inputText.add(g);

				if(bounds.getWidth() > inputWidth)
					inputWidth = bounds.getWidth();
			}
			else
			{
				String tempstr;
				GlyphArrangement *g = new GlyphArrangement;

				tempstr << L"Input " << i+1;
				g->addLineOfText(tempFont, tempstr, 10.0f, y);
				bounds = g->getBoundingBox(0, -1, true);

				inputText.add(g);

				if(bounds.getWidth() > inputWidth)
					inputWidth = bounds.getWidth();
			}

			y += 12.0f;
			++numInputPins;
		}

		//Add input parameter/midi name.
		if((plugin->acceptsMidi() ||
		   (plugin->getNumInputChannels() > 0) ||
		   (plugin->getNumOutputChannels() > 0)) &&
		   ((pluginName != "Audio Input") && (pluginName != "Audio Output")))
		{
			//if(!ignorePinNames)
			{
				GlyphArrangement *g = new GlyphArrangement;

				g->addLineOfText(tempFont, "param", 10.0f, y);
				bounds = g->getBoundingBox(0, -1, true);

				inputText.add(g);

				if(bounds.getWidth() > inputWidth)
					inputWidth = bounds.getWidth();
			}

			y += 12.0f;
			++numInputPins;
		}

		//Determine plugin output channel name bounds.
		y = static_cast<float>(portTop() + 10);
		for(i=0;i<plugin->getNumOutputChannels();++i)
		{
      if (!isPortVisible(true, i)) continue;
			if(!ignorePinNames)
			{
				GlyphArrangement *g = new GlyphArrangement;

				g->addLineOfText(tempFont,
								 compactPortName(portName(true, i)),
								 0.0f,//(inputWidth + 20.0f),
								 y);
				bounds = g->getBoundingBox(0, -1, true);

				outputText.add(g);

				if(bounds.getWidth() > outputWidth)
					outputWidth = bounds.getWidth();
			}
			else
			{
				String tempstr;
				GlyphArrangement *g = new GlyphArrangement;

				tempstr << L"Output " << i+1;
				g->addLineOfText(tempFont,
								 tempstr,
								 0.0f,//(inputWidth + 20.0f),
								 y);
				bounds = g->getBoundingBox(0, -1, true);

				outputText.add(g);

				if(bounds.getWidth() > outputWidth)
					outputWidth = bounds.getWidth();
			}

			y += 12.0f;
			++numOutputPins;
		}

		//Add output parameter/midi name.
		if(plugin->producesMidi() || (plugin->getName() == "OSC Input"))
		{
			//if(!ignorePinNames)
			{
				GlyphArrangement *g = new GlyphArrangement;

				g->addLineOfText(tempFont,
								 "param",
								 0.0f,//(inputWidth + 20.0f),
								 y);
				bounds = g->getBoundingBox(0, -1, true);

				outputText.add(g);

				if(bounds.getWidth() > outputWidth)
					outputWidth = bounds.getWidth();
			}

			y += 12.0f;
			++numOutputPins;
		}

    const auto inputColumnWidth = hasAdditionalPorts(false)
      ? jmax(inputWidth, static_cast<float>(portMenuWidth)) : inputWidth;
    const auto outputColumnWidth = hasAdditionalPorts(true)
      ? jmax(outputWidth, static_cast<float>(portMenuWidth)) : outputWidth;
		const auto handleSpace = inputHandleSpace + outputHandleSpace;
		if(nameWidth > (inputColumnWidth + outputColumnWidth + 30.0f + handleSpace))
			w = (int)(nameWidth + 12.0f);
		else
			w = (int)(inputColumnWidth + outputColumnWidth + 30.0f + handleSpace);

    if (hasInsertHandle() && compactPorts && !inputText.isEmpty() && !outputText.isEmpty())
    {
      const auto firstInputWidth = inputText[0]->getBoundingBox(0, -1, true).getWidth();
      const auto firstOutputWidth = outputText[0]->getBoundingBox(0, -1, true).getWidth();
      w = jmax(w, roundToInt(std::ceil(firstInputWidth + firstOutputWidth + 38.0f + handleSpace)));
    }
    if (pluginName != "Audio Input" && !pluginName.equalsIgnoreCase("MIDI Input")
        && pluginName != "Audio Output" && pluginName != "OSC Input")
      w = jmax(w, 146);

    // Reserve room beside the edge pins for the grouped stereo connectors.
    for (auto* text : inputText)
      text->moveRangeOfGlyphs(0, -1, static_cast<float>(inputHandleSpace), 0.0f);

    for (auto* text : outputText)
    {
      const auto labelRight = outputHandleSpace != 0
        ? text->getBoundingBox(0, -1, true).getRight() : outputWidth;
      x = w - labelRight - 10.0f - outputHandleSpace;
      text->moveRangeOfGlyphs(0, -1, x, 0.0f);
    }

    h = jmax(numInputPins * 13 + (hasAdditionalPorts(false) ? 20 : 0),
             numOutputPins * 13 + (hasAdditionalPorts(true) ? 20 : 0));

		if((pluginName != "Audio Input") &&
		   (!pluginName.equalsIgnoreCase("MIDI Input")) &&
		   (pluginName != "Audio Output") &&
		   (pluginName != "OSC Input"))
		{
			h += 60;
		}
		else
			h += 34;
	}
	else
	{
		Point<int> compSize = proc->getSize();

		const auto controlsWidth = compSize.getX() + 24.0f + 2 * jmax(inputHandleSpace, outputHandleSpace);
		if(nameWidth > controlsWidth)
			w = (int)(nameWidth + 20.0f);
		else
			w = static_cast<int>(controlsWidth);
		w = jmax(w, 146);
		
		h = compSize.getY() + 52;
	}

	h += portTop() - 25;
	if(onlyUpdateWidth)
		setSize(w, getHeight());
	else
		setSize(w, h);
}

//------------------------------------------------------------------------------
void PluginComponent::findStereoPorts()
{
  auto* processor = node->getProcessor();
  stereoPorts.clear();

  for (const bool output : { false, true })
  {
    for (int index = 0; index < processor->getBusCount(!output); ++index)
    {
      const auto* bus = processor->getBus(!output, index);
      if (bus->getCurrentLayout() == AudioChannelSet::stereo())
        stereoPorts.push_back({ output, bus->getChannelIndexInProcessBlockBuffer(0),
                                bus->getChannelIndexInProcessBlockBuffer(1), index == 0 });
    }
    if (forceStereoPair && getAudioChannelCount(output) >= 2)
    {
      // Avoid duplicate or overlapping handles when a reported stereo bus
      // includes either of the first two channels.
      stereoPorts.erase(std::remove_if(stereoPorts.begin(), stereoPorts.end(),
        [output](const StereoPort& port)
        {
          return port.output == output && (port.left < 2 || port.right < 2);
        }), stereoPorts.end());
      for (auto& port : stereoPorts)
        if (port.output == output) port.main = false;
      stereoPorts.push_back({ output, 0, 1, true });
    }
  }
}

int PluginComponent::getMainStereoPort(bool output) const
{
  for (size_t i = 0; i < stereoPorts.size(); ++i)
    if (stereoPorts[i].output == output && stereoPorts[i].main)
      return static_cast<int>(i);
  return noRoutingHandle;
}

bool PluginComponent::hasInsertHandle() const
{
  const auto eligible = [&](bool output)
  {
    const auto* bus = getNode()->getProcessor()->getBus(!output, 0);
    return getMainStereoPort(output) >= 0 || (bus != nullptr && bus->getNumberOfChannels() == 1);
  };
  return eligible(false) && eligible(true);
}

Point<int> PluginComponent::getRoutingHandleCentre(int index) const
{
  if (index == insertHandle)
  {
    auto x = getWidth() / 2;
    if (compactPorts && !inputText.isEmpty() && !outputText.isEmpty())
    {
      const auto left = roundToInt(std::ceil(inputText[0]->getBoundingBox(0, -1, true).getRight() + 8.0f));
      const auto right = roundToInt(std::floor(outputText[0]->getBoundingBox(0, -1, true).getX() - 8.0f));
      if (left <= right) x = jlimit(left, right, x);
    }
    return { x, 26 };
  }

  const auto& port = stereoPorts[static_cast<size_t>(index)];
  const auto x = port.output ? getWidth() - stereoHandleInset : stereoHandleInset;
  const auto& pins = port.output ? outputPins : inputPins;
  const auto y = (pins[port.left]->getBounds().getCentreY()
                  + pins[port.right]->getBounds().getCentreY()) / 2;
  return { x, y };
}

int PluginComponent::getRoutingHandleAt(Point<int> position, bool touch) const
{
  if (touch && position.y < 21) return noRoutingHandle;
  const auto radius = touch ? 14 : 8;
  int closest = noRoutingHandle;
  auto closestDistance = radius + 1;
  const auto check = [&](int handle)
  {
    const auto distance = getRoutingHandleCentre(handle).getDistanceFrom(position);
    if (distance <= radius && distance < closestDistance)
    {
      closest = handle;
      closestDistance = distance;
    }
  };
  if (hasInsertHandle()) check(insertHandle);
  for (size_t i = 0; i < stereoPorts.size(); ++i)
    if (isStereoPortVisible(stereoPorts[i])) check(static_cast<int>(i));
  return closest;
}

void PluginComponent::paintOverChildren(Graphics& g)
{
  auto* field = findParentComponentOfClass<PluginField>();
  if (field == nullptr)
    return;

  using Highlight = PluginField::RoutingHighlight;
  const auto drawHandle = [&](int index)
  {
    const auto state = field->getRoutingHighlight(*this, index);
    const auto centre = getRoutingHandleCentre(index).toFloat();
    const auto bounds = Rectangle<float>(14.0f, 14.0f).withCentre(centre);
    if (index == insertHandle && field->canUndoQuickUnpatch(*this))
    {
      g.setColour(insertHandleHovered ? Colour(0xffe8790d) : Colour(0xffffc471));
      g.fillEllipse(bounds);
      g.setColour(Colour(0xffb86610));
      g.drawEllipse(bounds, 1.0f);
      g.setColour(insertHandleHovered ? Colours::white : Colour(0xff663506));
      drawUndoGlyph(g, bounds);
      return;
    }
    if (index == insertHandle && field->canQuickUnpatch(*this))
    {
      const auto red = Colour(0xffb82538);
      g.setColour(insertHandleHovered ? Colour(0xffed91b8) : Colour(0xfff7d5e4));
      g.fillEllipse(bounds);
      g.setColour(insertHandleHovered ? red : Colour(0xffc17fa0));
      g.drawEllipse(bounds, 1.0f);
      const auto x = centre.x, y = centre.y;
      if (insertHandleHovered)
      {
        g.drawEllipse(bounds.expanded(2.0f), 1.2f);
        g.drawLine(x - 2.5f, y - 2.5f, x + 2.5f, y + 2.5f, 1.2f);
        g.drawLine(x - 2.5f, y + 2.5f, x + 2.5f, y - 2.5f, 1.2f);
      }
      else
      {
        g.setColour(Colour(0xff8d4b69));
        drawInsertGlyph(g, bounds);
      }
      return;
    }
    const bool active = state == Highlight::available || state == Highlight::hovered;
    const bool idle = state == Highlight::idle;
    if (index != insertHandle)
    {
      const auto green = Colour(0xff317950);
      g.setColour(state == Highlight::hovered ? green : state == Highlight::connected
        ? Colour(0xffb7ead0) : Colour(0xffe0f7e9));
      g.fillEllipse(bounds);
      g.setColour(Colour(0xff62a881));
      g.drawEllipse(bounds, 1.0f);
      if (active) g.drawEllipse(bounds.expanded(2.0f), 1.0f);
      g.setColour(state == Highlight::hovered ? Colours::white : green);
      g.drawHorizontalLine(roundToInt(centre.y) - 1, centre.x - 3.0f, centre.x + 3.0f);
      g.drawHorizontalLine(roundToInt(centre.y) + 1, centre.x - 3.0f, centre.x + 3.0f);
      return;
    }
    const auto accent = PluginField::insertAccent();
    const auto outline = accent.darker(0.65f);
    g.setColour(idle ? Colours::lightgrey.withAlpha(0.45f)
                     : (state == Highlight::hovered
                          ? accent : accent.withAlpha(0.35f)));
    g.fillEllipse(bounds);
    g.setColour(idle ? Colours::grey : outline);
    if (idle)
    {
      Path circle, dots;
      circle.addEllipse(bounds);
      const float dash[] { 1.0f, 1.4f };
      PathStrokeType(1.0f).createDashedStroke(dots, circle, dash, 2);
      g.fillPath(dots);
    }
    else
    {
      g.drawEllipse(bounds, 1.0f);
      if (active)
        g.drawEllipse(bounds.expanded(2.0f), 1.0f);
    }

    if (active)
      g.setColour(state == Highlight::hovered ? Colours::white : Colours::lightgrey);
    if (idle) g.setColour(Colour(0xff707070));
    drawInsertGlyph(g, bounds);
  };

  for (size_t i = 0; i < stereoPorts.size(); ++i)
    if (isStereoPortVisible(stereoPorts[i]))
      drawHandle(static_cast<int>(i));
  if (hasInsertHandle())
    drawHandle(insertHandle);
}

void PluginComponent::createPins()
{
	int i;
	int y;
	PluginPinComponent *pin;
	AudioProcessor *plugin = node->getProcessor();
	const uint32 uid = node->nodeID.uid;

	y = portTop();
	for(i=0;i<plugin->getNumInputChannels();++i)
	{
		Point<int> pinPos;

		pin = new PluginPinComponent(false, uid, i, false);
		pin->setTooltip(portName(false, i));
		pinPos.setXY(-5, y);
		pin->setTopLeftPosition(pinPos.getX(), pinPos.getY());
		addAndMakeVisible(pin);

		inputPins.add(pin);

		y += 12;
	}

	if((plugin->acceptsMidi() ||
	    (plugin->getNumInputChannels() > 0) ||
	    (plugin->getNumOutputChannels() > 0)) &&
	   ((pluginName != "Audio Input") && (pluginName != "Audio Output")))
	{
		Point<int> pinPos;

		pin = new PluginPinComponent(false, uid, AudioProcessorGraph::midiChannelIndex, true);
		pinPos.setXY(-5, y);
		pin->setTopLeftPosition(pinPos.getX(), pinPos.getY());
		addAndMakeVisible(pin);

		paramPins.add(pin);

		y += 12;
	}

	y = portTop();
	for(i=0;i<plugin->getNumOutputChannels();++i)
	{
		Point<int> pinPos;

		pin = new PluginPinComponent(true, uid, i, false);
		pin->setTooltip(portName(true, i));
		pinPos.setXY(getWidth()-5, y);
		pin->setTopLeftPosition(pinPos.getX(), pinPos.getY());
		addAndMakeVisible(pin);

		outputPins.add(pin);

		y += 12;
	}

	if(plugin->producesMidi() || (plugin->getName() == "OSC Input"))
	{
		Point<int> pinPos;

		pin = new PluginPinComponent(true, uid, AudioProcessorGraph::midiChannelIndex, true);
		pinPos.setXY(getWidth()-5, y);
		pin->setTopLeftPosition(pinPos.getX(), pinPos.getY());
		addAndMakeVisible(pin);

		paramPins.add(pin);

		y += 12;
	}
}

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
PluginPinComponent::PluginPinComponent(bool dir, uint32 id, int chan, bool param):
Component(),
direction(dir),
uid(id),
channel(chan),
parameterPin(param)
{
	setSize(10, 12);
}

//------------------------------------------------------------------------------
PluginPinComponent::~PluginPinComponent()
{
	
}

//------------------------------------------------------------------------------
void PluginPinComponent::paint(Graphics& g)
{
	const float w = (float)getWidth()-2;
	const float h = (float)getHeight()-2;

	if(!parameterPin)
	{
    const auto* field = findParentComponentOfClass<PluginField>();
    const auto accent = field != nullptr ? field->getPinColour(*this)
      : ColourScheme::getInstance().colours[L"Audio Connection"];
		g.setColour(accent);
		g.fillEllipse(1, 1, w, h);
		g.setColour(accent.darker(0.65f));
		g.drawEllipse(1, 1, w, h, 1.0f);
		return;
	}
	g.setColour(ColourScheme::getInstance().colours[L"Parameter Connection"]);
	g.fillEllipse(1, 1, w, h);
	g.setColour(Colours::black);
	g.drawEllipse(1, 1, w, h, 1.0f);
}

bool PluginPinComponent::hitTest(int x, int y)
{
  return parameterPin || Point<int>(x, y).getDistanceFrom(getLocalBounds().getCentre()) <= 6;
}

void PluginPinComponent::mouseEnter(const MouseEvent&)
{
  if (auto* field = findParentComponentOfClass<PluginField>())
    field->repaint();
}

void PluginPinComponent::mouseExit(const MouseEvent& e)
{
  mouseEnter(e);
}

//------------------------------------------------------------------------------
void PluginPinComponent::mouseDown(const MouseEvent& e)
{
  if (auto* field = findParentComponentOfClass<PluginField>())
    field->clearPluginSelection();
	if(direction && e.mods.isLeftButtonDown())
	{
		PluginField *field = findParentComponentOfClass<PluginField>();

		field->addConnection(this, (e.mods.isShiftDown() && !parameterPin));
	}
}

//------------------------------------------------------------------------------
void PluginPinComponent::mouseDrag(const MouseEvent& e)
{
	PluginField *field = findParentComponentOfClass<PluginField>();
	MouseEvent e2 = e.getEventRelativeTo(field);

	//field->dragConnection(e2.x+5, e2.y+6);
	field->dragConnection(e2.x, e2.y);
}

//------------------------------------------------------------------------------
void PluginPinComponent::mouseUp(const MouseEvent& e)
{
	auto* field = findParentComponentOfClass<PluginField>();
	const auto event = e.getEventRelativeTo(field);
	field->releaseConnection(event.x, event.y);
}

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
PluginEditorWindow::PluginEditorWindow(AudioProcessorEditor* editor,
                                       PluginComponent* c, bool useNativeContent):
DocumentWindow(c->getUserName(),
			   ColourScheme::getInstance().colours[L"Window Background"],
			   DocumentWindow::minimiseButton|DocumentWindow::maximiseButton|DocumentWindow::closeButton),
component(c)
{
	centreWithSize(400, 300);
	
  if (!useNativeContent)
    setResizeLimits(396, 32, 10000, 10000);
	setUsingNativeTitleBar(true);
  if (useNativeContent)
    setContentOwned(editor, true);
  else
    setContentOwned(new EditorWrapper(editor, c), true);
	setAlwaysOnTop(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("WindowsOnTop", false));
	//setDropShadowEnabled(false);
	//Fix for my favourite synth being unable to handle being resizable :(
	if((!useNativeContent || editor->isResizable()) &&
     (c->getNode()->getProcessor()->getName() != "VAZPlusVSTi") &&
	   !PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("fixedSizeWindows", true))
	{
/*#ifdef __APPLE__
		//Most OSX AudioUnits/VSTs do not like being put in resizable windows, so
		//we only put our internal processors in them.
		PedalboardProcessor *p = dynamic_cast<PedalboardProcessor *>(editor->getAudioProcessor());
		if(p)
#endif*/
		setResizable(true, false);
	}

  const auto& properties = component->getNode()->properties;
  const int x = properties.getWithDefault("uiLastX", getX());
  const int y = properties.getWithDefault("uiLastY", getY());
  JuceHelperStuff::restoreWindowBounds(*this, *c, getBounds().withPosition(x, y));
  setVisible(true);
	getPeer()->setIcon(ImageCache::getFromMemory(Images::icon512_png,
												 Images::icon512_pngSize));
}

//------------------------------------------------------------------------------
PluginEditorWindow::~PluginEditorWindow()
{
  if (auto* editor = dynamic_cast<AudioProcessorEditor*>(getContentComponent()))
    editor->processor.editorBeingDeleted(editor);

	component->getNode()->properties.set("uiLastX", getX());
	component->getNode()->properties.set("uiLastY", getY());
}

//------------------------------------------------------------------------------
void PluginEditorWindow::closeButtonPressed()
{
	component->setWindow(0);
    delete this;
}

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
PluginEditorWindow::EditorWrapper::EditorWrapper(AudioProcessorEditor *ed,
												 PluginComponent *comp):
editor(ed),
component(comp)
{
	presetBar = new PresetBar(component);

	presetBar->setBounds(0, 0, 396, 32);
	addAndMakeVisible(presetBar);

	editor->setTopLeftPosition(0, 32);
	addAndMakeVisible(editor);

	if(editor->getWidth() < 396)
		setSize(396, 32 + editor->getHeight());
	else
		setSize(editor->getWidth(), 32 + editor->getHeight());
}

//------------------------------------------------------------------------------
PluginEditorWindow::EditorWrapper::~EditorWrapper()
{
  editor->processor.editorBeingDeleted(editor);
	deleteAllChildren();
}

//------------------------------------------------------------------------------
void PluginEditorWindow::EditorWrapper::resized()
{
	presetBar->setSize(getWidth(), 32);
	editor->setSize(getWidth(), getHeight()-32);
}

//------------------------------------------------------------------------------
void PluginEditorWindow::EditorWrapper::childBoundsChanged(Component *child)
{
	if(child == editor)
	{
		if(editor->getWidth() < 396)
			setSize(396, 32 + editor->getHeight());
		else
			setSize(editor->getWidth(), 32 + editor->getHeight());
	}
}

//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
PluginConnection::PluginConnection(PluginPinComponent *s,
								   PluginPinComponent *d,
								   bool allOutputs):
Component(),
source(s),
selected(false),
representsAllOutputs(allOutputs)
{
	if(source)
	{
		Point<int> tempPoint(source->getX()+5, source->getY()+6);
		PluginField *field = source->findParentComponentOfClass<PluginField>();

		tempPoint = field->getLocalPoint(source->getParentComponent(), tempPoint);
		setTopLeftPosition(tempPoint.getX(), tempPoint.getY());

		((PluginComponent *)source->getParentComponent())->addChangeListener(this);

		paramCon = source->getParameterPin();
	}

	if(d)
		setDestination(d);
	else
		destination = 0;
}

//------------------------------------------------------------------------------
PluginConnection::~PluginConnection()
{
  stopTimer();
	if(source)
	{
		PluginComponent *sourceComp = dynamic_cast<PluginComponent *>(source->getParentComponent());
		if(sourceComp)
			sourceComp->removeChangeListener(this);
	}
	if(destination)
	{
		PluginComponent *destComp = dynamic_cast<PluginComponent *>(destination->getParentComponent());
		if(destComp)
			destComp->removeChangeListener(this);
	}
}

//------------------------------------------------------------------------------
void PluginConnection::paint(Graphics& g)
{
  auto tempCol = getCableColour();
	const auto* field = findParentComponentOfClass<PluginField>();
	const bool highlighted = field != nullptr && field->isCableHighlighted(*this);
	const bool insertCable = highlighted && field->isInsertCable(*this);
	if (insertCable)
		tempCol = PluginField::insertAccent();

	if(representsAllOutputs)
	{
		g.setColour(Colours::red);
		g.strokePath(drawnCurve, PathStrokeType(4.0f));
	}
	else
	{
		g.setColour(highlighted ? tempCol.darker(0.85f) : Colours::black);
		g.strokePath(drawnCurve, PathStrokeType(highlighted ? 2.5f : 1.0f));
	}

	if(highlighted)
		g.setColour(insertCable ? tempCol : tempCol.darker(0.52f));
	else if(selected)
		g.setColour(tempCol.brighter(0.75f));
	else
		g.setColour(tempCol);
	g.fillPath(drawnCurve);
	if (hoverGrab != 0 && !paramCon && !rerouting)
		paintGrabGrip(g, tempCol);
}

Colour PluginConnection::getCableColour() const
{
  if (paramCon)
    return ColourScheme::getInstance().colours[L"Parameter Connection"];
  return routingColour.isTransparent()
    ? ColourScheme::getInstance().colours[L"Audio Connection"] : routingColour;
}

void PluginConnection::setRoutingColour(Colour colour)
{
  if (routingColour == colour) return;
  routingColour = colour;
  repaint();
}

void PluginConnection::paintGrabGrip(Graphics& graphics, Colour cableColour) const
{
  const auto width = jlimit(6.0f, 25.0f, cableLength * 0.7f);
  const auto height = cableLength < 16.0f ? 9.0f : 12.0f;
  const auto margin = jmin(cableLength * 0.5f, width * 0.5f + 2.0f);
  const auto distance = jlimit(margin, cableLength - margin, hoverDistance);
  const auto centre = centreLine.getPointAlongPath(distance);
  const auto tangent = centreLine.getPointAlongPath(jmin(cableLength, distance + 2.0f))
                     - centreLine.getPointAlongPath(jmax(0.0f, distance - 2.0f));
  const auto angle = std::atan2(tangent.y, tangent.x);
  const auto fixedSide = hoverGrab < 0 ? 1.0f : -1.0f;
  const auto shade = cableColour.darker(0.78f);
  const auto marker = Rectangle<float>(-width * 0.5f, -height * 0.5f, width, height);

  const Graphics::ScopedSaveState saved(graphics);
  graphics.addTransform(AffineTransform::rotation(angle).translated(centre.x, centre.y));
  graphics.setColour(cableColour.brighter(0.40f));
  graphics.fillRoundedRectangle(marker, 2.8f);
  graphics.setColour(shade);
  graphics.drawRoundedRectangle(marker, 2.8f, 1.0f);

  const bool showDirection = !isMouseButtonDown();
  const auto ridgeCentre = showDirection && width < 21.0f ? -fixedSide * jmin(1.5f, width * 0.2f) : 0.0f;
  const int ridges = width >= 21.0f ? 3 : (width >= 13.0f ? 2 : 1);
  for (int ridge = 0; ridge < ridges; ++ridge)
  {
    const auto x = ridgeCentre + (ridge - (ridges - 1) * 0.5f) * 3.0f;
    graphics.drawLine(x, -height * 0.22f, x, height * 0.22f, 1.0f);
  }

  if (showDirection)
  {
    const auto arrowTip = fixedSide * (width * 0.5f - jmin(2.0f, width * 0.23f));
    const auto arrowBase = arrowTip - fixedSide * jmin(4.5f, width * 0.25f);
    const auto arrowHalfHeight = jmin(2.7f, width * 0.28f);
    Path arrow;
    arrow.addTriangle(arrowBase, -arrowHalfHeight, arrowTip, 0.0f, arrowBase, arrowHalfHeight);
    graphics.fillPath(arrow);
  }
}

//------------------------------------------------------------------------------
void PluginConnection::mouseDown(const MouseEvent& e)
{
  stopTimer();
  auto* field = findParentComponentOfClass<PluginField>();
  if (field == nullptr || destination == nullptr) return;
  if (e.mods.isPopupMenu())
  {
    mayReroute = false;
    field->showCableMenu(*this, e.getScreenPosition());
    return;
  }
  if (!e.mods.isLeftButtonDown())
    return;
  field->clearPluginSelection();
  if (e.mods.isCtrlDown())
  {
    field->raiseCable(*this);
    return;
  }
  stereoGrab = e.mods.isShiftDown();
  const auto grab = grabEndAt(distanceAlongCable(e.position));
  grabOutput = grab < 0;
  mayReroute = grab != 0;
  if (mayReroute && e.source.isTouch())
  {
    touchMenuPosition = e.getScreenPosition();
    startTimer(500);
  }
  repaint();
  if (!mayReroute)
  {
    selected = !selected;
    repaint();
  }
}

void PluginConnection::timerCallback()
{
  stopTimer();
  if (!mayReroute || rerouting || !isMouseButtonDown()) return;
  mayReroute = false;
  if (auto* field = findParentComponentOfClass<PluginField>())
    field->showCableMenu(*this, touchMenuPosition);
}

void PluginConnection::mouseMove(const MouseEvent& e)
{
  hoverDistance = distanceAlongCable(e.position);
  hoverGrab = grabEndAt(hoverDistance);
  repaint();
}

float PluginConnection::distanceAlongCable(Point<float> point) const
{
  Point<float> nearest;
  return centreLine.getNearestPoint(point, nearest);
}

int PluginConnection::grabEndAt(float distanceFromSource) const
{
  if (paramCon || destination == nullptr || cableLength <= 0.0f)
    return 0;

  const auto midpoint = cableLength * 0.5f;
  if (distanceFromSource == midpoint)
    return sourceIsOnLeft ? -1 : 1;
  return distanceFromSource < midpoint ? -1 : 1;
}

void PluginConnection::mouseExit(const MouseEvent&)
{
  hoverGrab = 0;
  repaint();
}

void PluginConnection::mouseDrag(const MouseEvent& e)
{
  if (!mayReroute || (e.source.isTouch() ? e.getDistanceFromDragStart() < 6
                                         : !e.mouseWasDraggedSinceMouseDown()))
    return;
  stopTimer();
  auto* field = findParentComponentOfClass<PluginField>();
  if (!rerouting)
  {
    rerouting = field->beginCableDrag(*this, grabOutput, stereoGrab, e.source.isTouch());
    if (!rerouting)
    {
      mayReroute = false;
      return;
    }
    hoverGrab = 0;
    repaint();
  }
  const auto event = e.getEventRelativeTo(field);
  field->dragConnection(event.x, event.y);
}

void PluginConnection::mouseUp(const MouseEvent& e)
{
  stopTimer();
  if (rerouting)
  {
    rerouting = mayReroute = false;
    auto* field = findParentComponentOfClass<PluginField>();
    const auto event = e.getEventRelativeTo(field);
    field->releaseConnection(event.x, event.y);
    return;
  }
  if (mayReroute)
  {
    mayReroute = false;
    if (e.source.isTouch() && e.getLengthOfMousePress() >= 500 && e.getDistanceFromDragStart() < 6)
    {
      if (auto* field = findParentComponentOfClass<PluginField>())
        field->showCableMenu(*this, touchMenuPosition);
      return;
    }
    if (e.getDistanceFromDragStart() < 6)
    {
      if (auto* field = findParentComponentOfClass<PluginField>()) field->raiseCable(*this);
      selected = !selected;
      repaint();
    }
  }
  mouseMove(e);
}

AudioProcessorGraph::Connection PluginConnection::getGraphConnection() const
{
  return { { AudioProcessorGraph::NodeID(source->getUid()), source->getChannel() },
           { AudioProcessorGraph::NodeID(destination->getUid()), destination->getChannel() } };
}

//------------------------------------------------------------------------------
bool PluginConnection::hitTest(int x, int y)
{
  if (destination == nullptr)
    return false;

  const Point<int> pointer(x, y);
  if (!drawnCurve.contains(static_cast<float>(x), static_cast<float>(y)))
  {
    if (paramCon || cableLength <= 0.0f) return false;
    Point<float> nearest;
    centreLine.getNearestPoint(pointer.toFloat(), nearest);
    if (nearest.getDistanceFrom(pointer.toFloat()) > 6.0f) return false;
  }
  const auto from = getLocalPoint(source, source->getLocalBounds().getCentre());
  const auto to = getLocalPoint(destination, destination->getLocalBounds().getCentre());
  const auto clearance = jmin(7.0f, from.toFloat().getDistanceFrom(to.toFloat()) * 0.25f);
  return pointer.toFloat().getDistanceFrom(from.toFloat()) > clearance
      && pointer.toFloat().getDistanceFrom(to.toFloat()) > clearance;
}

//------------------------------------------------------------------------------
void PluginConnection::changeListenerCallback(ChangeBroadcaster *changedObject)
{
	Component *field = getParentComponent();

  // Completed audio connections are routed together by PluginField.
	if(source && destination && paramCon && field != nullptr)
	{
		Point<int> sourcePoint(source->getX()+5, source->getY()+6);
		Point<int> destPoint(destination->getX()+5, destination->getY()+6);
		sourcePoint = field->getLocalPoint(source->getParentComponent(), sourcePoint);
		destPoint = field->getLocalPoint(destination->getParentComponent(), destPoint);

		updateBounds(sourcePoint.getX(),
					 sourcePoint.getY(),
					 destPoint.getX(),
					 destPoint.getY());
	}
}

//------------------------------------------------------------------------------
void PluginConnection::drag(int x, int y)
{
	Component *field = getParentComponent();

	if(source)
	{
		Point<int> sourcePoint(source->getX()+5, source->getY()+6);
		sourcePoint = field->getLocalPoint(source->getParentComponent(), sourcePoint);

		updateBounds(sourcePoint.getX(), sourcePoint.getY(), x, y);
	}
}

//------------------------------------------------------------------------------
void PluginConnection::setDestination(PluginPinComponent *d)
{
	PluginField *field = source->findParentComponentOfClass<PluginField>();

	destination = d;
	if(destination)
		((PluginComponent *)destination->getParentComponent())->addChangeListener(this);

	if(source && destination)
	{
		Point<int> sourcePoint(source->getX()+5, source->getY()+6);
		Point<int> destPoint(destination->getX()+5, destination->getY()+6);
		sourcePoint = field->getLocalPoint(source->getParentComponent(), sourcePoint);
		destPoint = field->getLocalPoint(destination->getParentComponent(), destPoint);

		updateBounds(sourcePoint.getX(), sourcePoint.getY(), destPoint.getX(), destPoint.getY());
	}
}

//------------------------------------------------------------------------------
void PluginConnection::setRepresentsAllOutputs(bool val)
{
	representsAllOutputs = val;
}

//------------------------------------------------------------------------------
void PluginConnection::updateBounds(int sX, int sY, int dX, int dY)
{
  Path path;
  const auto centreX = (sX + dX) * 0.5f;
  path.startNewSubPath(static_cast<float>(sX), static_cast<float>(sY));
  path.cubicTo(centreX, static_cast<float>(sY), centreX, static_cast<float>(dY),
               static_cast<float>(dX), static_cast<float>(dY));
  setRoutedPath(path, sX <= dX);
}

void PluginConnection::setRoutedPath(const Path& path, bool sourceOnLeft)
{
  const auto bounds = path.getBounds().getSmallestIntegerContainer().expanded(16);
  centreLine = path;
  centreLine.applyTransform(AffineTransform::translation(
    static_cast<float>(-bounds.getX()), static_cast<float>(-bounds.getY())));
  cableLength = centreLine.getLength();
  sourceIsOnLeft = sourceOnLeft;
  PathStrokeType(9.0f, PathStrokeType::mitered, PathStrokeType::rounded).createStrokedPath(drawnCurve, centreLine);
  setBounds(bounds);
  repaint();
}
