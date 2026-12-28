//	PluginField.h - Field representing the signal path through the app.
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

#ifndef PLUGINFIELD_H_
#define PLUGINFIELD_H_

#include "../JuceLibraryCode/JuceHeader.h"
#include "MidiMappingManager.h"
#include "OscMappingManager.h"

#include <map>
#include <functional>
#include "BoardHistory.h"

class Mapping;
class FilterGraph;
class PluginConnection;
class PluginPinComponent;
class PluginComponent;

namespace OSC
{
class Message;
class Bundle;
};

///	Field representing the signal path through the app.
/*!
	It's a ChangeBroadcaster, and broadcasts a change message whenever
	something changes (i.e. so MainPanel can call FileBaseDocument::changed()
	accordingly).
 */
class PluginField : public Component,
					public ChangeBroadcaster,
					public ChangeListener,
					public FileDragAndDropTarget,
					public Timer,
          private AsyncUpdater
{
  public:
	///	Constructor.
	PluginField(FilterGraph *filterGraph,
				KnownPluginList *list,
				ApplicationCommandManager *appManager);
	///	Destructor.
	~PluginField();

	///	Fills in the background.
	void paint(Graphics& g);

	///	Used to add plugins with a double-click.
	void mouseDown(const MouseEvent& e);
	void mouseDrag(const MouseEvent&) override;
	void mouseUp(const MouseEvent&) override;
	void mouseMove(const MouseEvent&) override { repaint(); }
	void paintOverChildren(Graphics&) override;
	bool keyPressed(const KeyPress&) override;
  bool keyStateChanged(bool) override;
	void beginStereoDrag(PluginComponent&, int port, bool touch = false);
	bool beginCableDrag(PluginConnection&, bool fromOutput, bool stereo, bool touch = false);
	void raiseCable(PluginConnection&);
  void showCableMenu(PluginConnection&, Point<int> screenPosition);
  PluginComponent* getExchangeNeighbour(const PluginComponent&, bool upstream) const;
  bool exchangePlugin(PluginComponent&, bool upstream);
  void exchangeButtonState(PluginComponent&, bool pressed);
  enum LayoutAction { leftEdge, centreX, rightEdge, topEdge, centreY, bottomEdge,
                      horizontalGaps, verticalGaps, actionCount };
  int selectedPluginCount();
  void previewLayout(int action);
  void applyLayout(int action);
  bool canStep(bool redo) const;
  void stepHistory(bool redo);
  String historyLabel(bool redo) const;
  bool usesSoundSteps() const { return soundSteps; }
  void toggleSoundSteps();
  using PluginChange = std::function<void(PluginComponent&, bool)>;
  void recordPluginChange(uint32 id, String label, bool sound, PluginChange);
  void beginPluginDrag(PluginComponent&);
  void movePluginDrag(Point<int> position);
  void endPluginDrag();
  void clearPluginSelection();
  void focusPlugin(PluginComponent*);
  PluginComponent* getFocusedPlugin() const;
  void resizeToFitPlugins();
  Colour getPinColour(const PluginPinComponent&) const;
	enum class RoutingHighlight { idle, connected, available, hovered };
	RoutingHighlight getRoutingHighlight(const PluginComponent&, int port) const;
	bool isCableHighlighted(const PluginConnection&) const;
	bool isInsertCable(const PluginConnection&) const;
	static Colour insertAccent() { return Colour(0xffbd4d14); }
	bool canQuickUnpatch(const PluginComponent&) const;
	bool canUndoQuickUnpatch(const PluginComponent&) const;
	bool quickUnpatch(PluginComponent&);

	///	So we're informed when PluginComponents are moved around, and can update our bounds accordingly.
	void changeListenerCallback(ChangeBroadcaster *source);

	///	Used to periodically update PluginComponents etc.
	void timerCallback();

	///	Used to accept dragged plugin files.
	bool isInterestedInFileDrag(const StringArray& files);
	///	Used to accept dragged plugin files.
	void filesDropped(const StringArray& files, int x, int y);

	///	Enables/disables the audio input.
	void enableAudioInput(bool val);
	///	Enables/disables the MIDI input.
	void enableMidiInput(bool val);
	///	Enables/disables the OSC input.
	void enableOscInput(bool val);

	///	Sets whether to automatically open the mappings window or not.
	void setAutoMappingsWindow(bool val);

	///	Sets the current tempo.
	void setTempo(double val);
	///	Returns the current tempo.
  double getTempo() const { return tempo.load(std::memory_order_relaxed); }

	///	Adds a filter to the field.
	/*!
		\param index The index of the filter in the FilterGraph.
	 */
	void addFilter(int index, bool broadcastChangeMessage = true);
	///	Deletes a filter from the field.
	void removePlugin(PluginComponent&);

	///	Lets us know the user's edited a processor name.
	void updateProcessorName(uint32 id, const String& val);

	///	Returns the FilterGraph.
	FilterGraph *getFilterGraph() {return signalPath;};

	///	Adds a connection to the field.
	void addConnection(PluginPinComponent *source, bool connectAll);
	///	Drags a connection between plugins.
	void dragConnection(int x, int y);
	///	Makes a connection between two plugins, or deletes it.
	void releaseConnection(int x, int y);
	///	Deletes any selected connections.
	void deleteConnection();

	///	Enables/disables the Midi Input->plugin connection for the passed-in Node.
	void enableMidiForNode(AudioProcessorGraph::Node *node, bool val);
	///	Returns true if the Node has a Midi Input->plugin connection.
	bool getMidiEnabledForNode(AudioProcessorGraph::Node *node) const;

	///	Adds a Mapping.
	void addMapping(Mapping *mapping);
	///	Removes a Mapping.
	/*!
		Also deletes mapping.
	 */
	void removeMapping(Mapping *mapping);
	///	Returns an Array of all the Mappings for the passed-in plugin id.
	Array<Mapping *> getMappingsForPlugin(uint32 id);

	///	Returns the MidiMappingManager;
	MidiMappingManager *getMidiManager() {return &midiManager;};
	///	Returns the OscMappingManager;
	OscMappingManager *getOscManager() {return &oscManager;};

	///	Called when the app receives data on its OSC port.
	void socketDataArrived(char *data, int32 dataSize);

	///	Returns the XML for the current patch.
	XmlElement *getXml() const;
	///	Loads a new patch from an XmlElement.
	void loadFromXml(XmlElement *patch);

	///	Clears the field.
	void clear();

	///	Clears the 'double-click...' message.
	void clearDoubleClickMessage();
  void refreshPluginFavorites();

	juce_UseDebuggingNewOperator
  private:
  void childrenChanged() override;
  void handleAsyncUpdate() override;
  void refreshCableRouting();
  void updateRubberBand(Point<int>);
  Point<int> selectionAnchor;
  Rectangle<int> selectionBounds;
  bool rubberBandActive = false;
  struct DraggedPlugin
  {
    Component::SafePointer<PluginComponent> component;
    Point<int> position;
  };
  std::vector<DraggedPlugin> draggedPlugins;
  std::vector<DraggedPlugin> layoutTargets(int action);
  struct LayoutMove
  {
    uint32 id;
    Point<int> before, after;
  };
  std::vector<Component::SafePointer<PluginComponent>> bandOrder;
  Component::SafePointer<PluginComponent> focusedPlugin;
  int hoveredLayout = -1;
  Point<int> dragOrigin, groupTopLeft;
  bool deferCableRouting = false;
  Component::SafePointer<PluginComponent> highlightedExchangePlugin;
  double exchangeHighlightUntil = 0.0;
  void showExchangeHighlight(PluginComponent&, double durationMs);
  void clearExchangeHighlight();
  uint64 nextCableOrder = 1;
  void dismissPluginSelector();
  Component::SafePointer<CallOutBox> activePluginSelector;
  Component::SafePointer<Component> pendingPluginNode;
	///	Helper method. Clears mappings.
	void clearMappings();
	///	Helper method. Handles a single OSC bundle.
	void handleOscBundle(OSC::Bundle *bundle);
	///	Helper method. Handles a single OSC message.
	//void handleOscMessage(OSC::Message *message);

	///	Helper method. Makes sure PluginConnections are always behing PluginComponents.
	void moveConnectionsBehind();
	///	Used to find whether a Plugin Connection has been dragged to a PluginPinComponent.
	Component *getPinAt(const int x, const int y);

	///	Helper method. Connects all outputs from a source to all inputs of a destination.
	void connectAll(PluginConnection *connection);
	using Connection = AudioProcessorGraph::Connection;
	using Route = std::vector<Connection>;
	struct RoutingEdit { Route removed, added; };
  struct BoardEdit
  {
    String name;
    bool sound = true;
    std::vector<LayoutMove> moves;
    RoutingEdit graph, cables;
    uint32 pluginId = 0;
    PluginChange change;
    bool insertion = false;
    std::unique_ptr<XmlElement> plugin, savedMappings;
    String userName;
  };
  BoardHistory<BoardEdit> history;
  bool soundSteps = false, replaying = false;
  void record(BoardEdit);
  bool replay(BoardEdit&, bool redo);
  void addNewPlugin(int index);
  void deleteFilter(AudioProcessorGraph::Node*);
  bool capturePlugin(BoardEdit&, PluginComponent&);
  bool restorePlugin(BoardEdit&);
  void restoreMappings(XmlElement*);
  void saveMapping(BoardEdit&, Mapping&);
  void removeCableMappings(BoardEdit&, const Connection&);
  void updateCables(const Route& removed, const Route& added);
  void applyMoves(const std::vector<LayoutMove>&, bool forward);
  struct ExchangePlan
  {
    PluginComponent* neighbour = nullptr;
    RoutingEdit edit;
  };
  ExchangePlan makeExchangePlan(const PluginComponent&, bool upstream) const;
  RoutingEdit makeExchangeEdit(const PluginComponent& first, const PluginComponent& second,
                               const Route& connections) const;
  struct QuickUnpatchUndo
  {
    Component::SafePointer<PluginComponent> plugin;
    RoutingEdit edit;
    Route expectedConnections;
  };
  QuickUnpatchUndo unpatchUndo;
  void clearQuickUnpatchUndo();
	RoutingEdit makeQuickUnpatchEdit(const PluginComponent&) const;
	Route makeRoutingDrop(const PluginComponent&, int port) const;
	const Route& routeToReplace(int port) const;
	PluginComponent* findPlugin(AudioProcessorGraph::NodeID) const;
	void cancelRoutingDrag();
	bool applyRoutingEdit(const Route& removed, const Route& added,
                        String name = {}, std::vector<LayoutMove> moves = {});
	Route stereoRouteFor(const Connection&, bool fromOutput) const;
  Route stereoRouteFor(const Connection&) const;
	Point<int> portCentre(AudioProcessorGraph::NodeAndChannel, bool output) const;
	Point<int> routePointer, routeAnchor;
  bool insertShift = false;
	Route originalRoute;
	Route handleInsertRoute;
	Component::SafePointer<PluginComponent> stereoStart;
	int stereoStartPort = -1;
	bool routingActive = false, looseOutput = false, routingTouch = false;

	///	The signal path itself.
	FilterGraph *signalPath;
	///	The list of possible plugins.
	KnownPluginList *pluginList;
	///	The mappings for this field.
	std::multimap<uint32, Mapping *> mappings;
	///	The manager for any MidiMappings.
	MidiMappingManager midiManager;
	///	The manager for any OscMappings.
	OscMappingManager oscManager;

	///	Any user-edited processor names.
	std::map<uint32, String> userNames;

	///	Temporary PluginConnection for dragging.
	PluginConnection *draggingConnection;

	///	The current tempo in bpm.
  std::atomic<double> tempo;

  // Component and AudioPlayHead both define getPosition() with different return types.
  struct BoardPlayHead final : AudioPlayHead
  {
    explicit BoardPlayHead(const std::atomic<double>& currentTempo) : bpm(currentTempo) {}
    Optional<PositionInfo> getPosition() const override;
    const std::atomic<double>& bpm;
  };

  BoardPlayHead playHead { tempo };

	///	Whether to display the 'double-click...' message or not.
	bool displayDoubleClickMessage;

	///	Whether the audio input is enabled or not.
	bool audioInputEnabled;
	///	Whether the MIDI input is enabled or not.
	bool midiInputEnabled;
	///	Whether the OSC input is enabled or not.
	bool oscInputEnabled;

	///	Whether to open the mappings window when a param connection is made.
	bool autoMappingsWindow;
};

#endif
