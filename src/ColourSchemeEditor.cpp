/*
  ==============================================================================

  This is an automatically generated file created by the Jucer!

  Creation date:  12 Nov 2011 4:51:55pm

  Be careful when adding custom code to these files, as only the code within
  the "//[xyz]" and "//[/xyz]" sections will be retained when the file is loaded
  and re-saved.

  Jucer version: 1.12

  ------------------------------------------------------------------------------

  The Jucer is part of the JUCE library - "Jules' Utility Class Extensions"
  Copyright 2004-6 by Raw Material Software ltd.

  ==============================================================================
*/

//[Headers] You can add your own extra header files here...

#include "ColourScheme.h"
#include "FlatControls.h"
#include "PropertiesSingleton.h"
#include "JuceHelperStuff.h"

//[/Headers]

#include "ColourSchemeEditor.h"


//[MiscUserDefs] You can add your own user definitions and misc code here...

using namespace std;

#include "AlertTheme.h"

class ColourSchemeEditor::EditorLookAndFeel final : public AlertTheme<LookAndFeel_V4>
{
public:
  Font getLabelFont(Label& label) override
  {
    if (label.findParentComponentOfClass<ColourSelector>() != nullptr)
    {
      const auto font = ::ColourScheme::valueFont(16.0f);
      return label.findParentComponentOfClass<Slider>() != nullptr ? font : font.boldened();
    }
    return AlertTheme<LookAndFeel_V4>::getLabelFont(label);
  }

  void drawTreeviewPlusMinusBox(Graphics& g, const Rectangle<float>& area,
                                Colour, bool open, bool hover) override
  {
    const auto box = area.withSizeKeepingCentre(13.0f, 13.0f).toNearestInt().withX(3);
    g.setColour(hover ? palette.selection : palette.field);
    g.fillRect(box);
    g.setColour(hover ? palette.focus : palette.accent);
    g.drawRect(box);
    g.setColour(palette.ink);
    g.fillRect(box.getCentreX() - 4, box.getCentreY(), 9, 1);
    if (!open)
      g.fillRect(box.getCentreX(), box.getCentreY() - 4, 1, 9);
  }

  void setPalette(const ::ColourScheme::DialogPalette& newPalette)
  {
    palette = newPalette;
    palette.applyAlertColours(*this);
    setColour(PopupMenu::backgroundColourId, palette.field);
    setColour(PopupMenu::textColourId, palette.ink);
    setColour(PopupMenu::highlightedBackgroundColourId, palette.selection);
    setColour(PopupMenu::highlightedTextColourId, palette.ink);
    setColour(TextEditor::backgroundColourId, palette.field);
    setColour(TextEditor::textColourId, palette.ink);
    setColour(TextEditor::outlineColourId, palette.border);
    setColour(TextEditor::focusedOutlineColourId, palette.editorFocus);
    setColour(TextEditor::highlightColourId, palette.selection);
    setColour(TextEditor::highlightedTextColourId, palette.ink);
    setColour(Slider::textBoxBackgroundColourId, palette.field);
    setColour(Slider::textBoxTextColourId, palette.ink);
    setColour(Slider::textBoxOutlineColourId, palette.border);
    setColour(Slider::textBoxHighlightColourId, palette.selection);
    setColour(Label::textColourId, palette.ink);
    // JUCE copies the editable label's colours into the active hex editor.
    setColour(Label::textWhenEditingColourId, palette.ink);
    setColour(Label::backgroundWhenEditingColourId, palette.field);
    setColour(CaretComponent::caretColourId, palette.ink);
    setColour(ComboBox::backgroundColourId, palette.field);
    setColour(ComboBox::textColourId, palette.ink);
    setColour(ComboBox::outlineColourId, palette.border);
    setColour(ComboBox::focusedOutlineColourId, palette.focus);
    setColour(ComboBox::arrowColourId, palette.mutedText);
    setColour(ScrollBar::thumbColourId, palette.scrollThumb);
  }

  int getDefaultScrollbarWidth() override { return 11; }
  int getSliderThumbRadius(Slider&) override { return 7; }
  Font getComboBoxFont(ComboBox&) override { return Font(15.0f); }

  void drawLinearSlider(Graphics& g, int x, int y, int width, int height,
                        float sliderPos, float minPos, float maxPos,
                        Slider::SliderStyle style, Slider& slider) override
  {
    if (style != Slider::LinearHorizontal)
    {
      LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos,
                                      minPos, maxPos, style, slider);
      return;
    }
    const auto centre = static_cast<float>(y) + height * 0.5f;
    const auto track = Rectangle<float>(static_cast<float>(x), centre - 3.0f,
                                        static_cast<float>(width), 6.0f);
    g.setColour(palette.scrollTrack.interpolatedWith(palette.border, 0.35f));
    g.fillRoundedRectangle(track, 2.0f);
    g.setColour(palette.accent);
    g.fillRoundedRectangle(track.withWidth(jlimit(0.0f, track.getWidth(), sliderPos - track.getX())), 2.0f);
    const auto thumb = Rectangle<float>(14.0f, 14.0f).withCentre({ sliderPos, centre });
    g.setColour(palette.field);
    g.fillRoundedRectangle(thumb, 3.0f);
    g.setColour(slider.hasKeyboardFocus(true) ? palette.focus : palette.accent);
    g.drawRoundedRectangle(thumb.reduced(0.5f), 3.0f, 1.0f);
  }

private:
  ::ColourScheme::DialogPalette palette;
};

//[/MiscUserDefs]

//==============================================================================
ColourSchemeEditor::ColourSchemeEditor ()
    : colourEditor (0),
      colourSelector (0),
      presetSelector (0),
      deleteButton (0),
      saveButton (0),
      newButton (0)
{
    editorLookAndFeel = std::make_unique<EditorLookAndFeel>();
    editorLookAndFeel->setPalette(ColourScheme::getInstance().getDialogPalette());
    setLookAndFeel(editorLookAndFeel.get());

    addAndMakeVisible (colourEditor = new ColourSelector (ColourSelector::showAlphaChannel | ColourSelector::showColourAtTop
      | ColourSelector::showSliders | ColourSelector::showColourspace | ColourSelector::flatLayout
      | ColourSelector::alphaLast, 0));
    colourEditor->setName (L"colourEditor");
    pasteButton = std::make_unique<FlatControlButton>(
      "Paste color", "Paste hex color: RRGGBB or RRGGBBAA (optional #)",
      FlatControlButton::Kind::pasteColour);
    addAndMakeVisible(*pasteButton);
    pasteButton->addListener(this);

    addAndMakeVisible (colourSelector = new TreeView());
    colourSelector->setName (L"colourSelector");

    addAndMakeVisible (presetSelector = new ComboBox (L"presetSelector"));
    presetSelector->setEditableText (true);
    presetSelector->setJustificationType (Justification::centredLeft);
    presetSelector->setTextWhenNothingSelected (String());
    presetSelector->setTextWhenNoChoicesAvailable (L"(no choices)");
    presetSelector->addListener (this);

    addAndMakeVisible(deleteButton = new FlatControlButton("deleteButton", "Delete selected color scheme", FlatControlButton::Kind::deletePreset));
    addAndMakeVisible(saveButton = new FlatControlButton("saveButton", "Save current color scheme", FlatControlButton::Kind::savePreset));
    addAndMakeVisible(newButton = new FlatControlButton("newButton", "New color scheme", FlatControlButton::Kind::newPreset));


    //[UserPreSize]

  undoButton.reset(new FlatControlButton("undoButton", "Undo all unsaved color changes",
                                         FlatControlButton::Kind::undoPreset));
  addAndMakeVisible(*undoButton);
  undoButton->addListener(this);
  rememberPreset();
  colourSelector->setRootItemVisible(false);
  // JUCE indents headings once and swatches twice. Reserve one extra step for the gap.
  colourSelector->setIndentSize(16);
  updateAppearance();
  buildColorTree();
	colourEditor->addChangeListener(this);

	//Fill out the preset combo box.
	int i;
	Array<File> presets;
	File settingsDir = JuceHelperStuff::getAppDataFolder();

	settingsDir.findChildFiles(presets, File::findFiles, false, L"*.colourscheme");
	for(i=0;i<presets.size();++i)
	{
		String tempstr = presets[i].getFileNameWithoutExtension();

		presetSelector->addItem(tempstr, i+1);
		if(tempstr == ColourScheme::getInstance().presetName)
			presetSelector->setSelectedId(i+1, true);
	}

	newButton->addListener(this);
	saveButton->addListener(this);
	deleteButton->addListener(this);

    //[/UserPreSize]

    setSize (680, 500);
    deleteButton->setEnabled(presetSelector->getNumItems() > 1);


    //[Constructor] You can add your own custom stuff here..
    //[/Constructor]
}

bool ColourSchemeEditor::confirmClose()
{
  colourEditor->dispatchPendingMessages();
  const auto name = presetSelector->getText().trim();
  if (ColourScheme::getInstance().doesColoursMatchPreset(name))
    return true;

  // Keep the alert in the editor's own component hierarchy until the user decides.
  AlertWindow warning("Color scheme not saved", "Save current scheme?",
                      AlertWindow::WarningIcon, this);
  warning.addButton("Yes", 1, KeyPress(KeyPress::returnKey));
  warning.addButton("No", 0, KeyPress(KeyPress::escapeKey));
  addChildComponent(warning);
  warning.centreWithSize(warning.getWidth(), warning.getHeight());
  return warning.runModalLoop() != 1 || saveScheme(name);
}

ColourSchemeEditor::~ColourSchemeEditor()
{
    //[Destructor_pre]. You can add your own custom destruction code here..
    //Save the selected preset to the properties file.
  PropertiesSingleton::getInstance().getUserSettings()->setValue("colourScheme",
    ColourScheme::getInstance().presetName);

    //[/Destructor_pre]

    colourEditor->removeChangeListener(this);
  auto* root = colourSelector->getRootItem();
  auto* settings = PropertiesSingleton::getInstance().getUserSettings();
  for (int i = 0; i < root->getNumSubItems(); ++i)
  {
    auto* group = root->getSubItem(i);
    settings->setValue("colourScheme.open." + group->getUniqueName(), group->isOpen());
  }
  colourSelector->deleteRootItem();
    deleteAndZero (colourEditor);
    deleteAndZero (colourSelector);
    deleteAndZero (presetSelector);
    deleteAndZero (deleteButton);
    deleteAndZero (saveButton);
    deleteAndZero (newButton);
    setLookAndFeel(nullptr);


    //[Destructor]. You can add your own custom destruction code here..
    //[/Destructor]
}

//==============================================================================
void ColourSchemeEditor::paint (Graphics& g)
{
  g.fillAll(ColourScheme::getInstance().getDialogPalette().face);
}

void ColourSchemeEditor::resized()
{
  auto area = getLocalBounds().reduced(14);
  auto toolbar = area.removeFromTop(32);
  saveButton->setBounds(toolbar.removeFromRight(32));
  toolbar.removeFromRight(7);
  deleteButton->setBounds(toolbar.removeFromRight(32));
  toolbar.removeFromRight(7);
  newButton->setBounds(toolbar.removeFromRight(32));
  toolbar.removeFromRight(7);
  undoButton->setBounds(toolbar.removeFromRight(32));
  toolbar.removeFromRight(7);
  presetSelector->setBounds(toolbar);
  area.removeFromTop(10);
  colourSelector->setBounds(area.removeFromLeft(jmin(250, area.getWidth() / 2)));
  area.removeFromLeft(14);
  colourEditor->setBounds(area);
  pasteButton->setBounds(area.getX() + 8, area.getY() + 2, 32, 32);
}

void ColourSchemeEditor::comboBoxChanged(ComboBox* changed)
{
  if (changed != presetSelector) return;
  colourEditor->dispatchPendingMessages();
  auto& scheme = ColourScheme::getInstance();
  const auto name = presetSelector->getText();
  if (!scheme.getPresets().contains(name)) return;
  scheme.loadPreset(name);
  rememberPreset();
  deleteButton->setEnabled(presetSelector->getNumItems() > 1);
  refreshPalette();
}

void ColourSchemeEditor::rememberPreset()
{
  savedColours = ColourScheme::getInstance().colours;
  undoButton->setEnabled(false);
}

void ColourSchemeEditor::refreshPalette()
{
  selectColor(editedKey);
  colourSelector->repaint();
  updateAppearance();
  sendChangeMessage();
}

//[MiscUserCode] You can add your own definitions of your custom methods or any other code here...

//------------------------------------------------------------------------------
struct ColourSchemeEditor::ColorItem final : TreeViewItem
{
  ColourSchemeEditor& owner;
  String key, label;

  ColorItem(ColourSchemeEditor& editor, String id, String text = {})
    : owner(editor), key(id), label(text) {}

  String getUniqueName() const override { return key; }
  bool mightContainSubItems() override { return label.isEmpty(); }
  bool canBeSelected() const override { return label.isNotEmpty(); }
  int getItemHeight() const override { return label.isEmpty() ? 28 : 25; }

  void itemClicked(const MouseEvent&) override
  {
    if (label.isEmpty()) setOpen(!isOpen());
  }

  void itemSelectionChanged(bool selected) override
  {
    if (selected && canBeSelected()) owner.selectColor(key);
  }

  void paintItem(Graphics& g, int width, int height) override
  {
    const auto& scheme = ColourScheme::getInstance();
    const auto palette = scheme.getDialogPalette();
    if (label.isEmpty())
    {
      g.setColour(palette.focus);
      g.setFont(ColourScheme::captionFont(20.0f));
      const int gap = owner.colourSelector->getIndentSize();
      g.drawText(key, gap, 0, width - gap, height, Justification::centredLeft);
      return;
    }
    const auto item = scheme.colours.find(key);
    if (item == scheme.colours.end()) return;
    if (isSelected()) g.fillAll(palette.selection);
    const Rectangle<float> sample(0.5f, (height - 16) * 0.5f, 30.0f, 16.0f);
    g.setColour(Colours::white.overlaidWith(item->second));
    g.fillRoundedRectangle(sample, 4.0f);
    g.setColour(palette.ink.withAlpha(0.25f));
    g.drawRoundedRectangle(sample, 4.0f, 1.0f);
    g.setColour(palette.ink);
    g.setFont(14.0f);
    g.drawText(label, 38, 0, width - 40, height, Justification::centredLeft);
  }
};

void ColourSchemeEditor::buildColorTree()
{
  auto* root = new ColorItem(*this, "Colors");
  colourSelector->setRootItem(root);
  auto* settings = PropertiesSingleton::getInstance().getUserSettings();
  const auto& colors = ColourScheme::getInstance().colours;
  ColorItem* first = nullptr;
  auto addGroup = [&](String title, std::initializer_list<std::pair<String, String>> entries)
  {
    auto* group = new ColorItem(*this, title);
    root->addSubItem(group);
    group->setOpen(settings->getBoolValue("colourScheme.open." + title, true));
    for (const auto& entry : entries)
    {
      if (colors.count(entry.first) == 0) continue;
      auto* row = new ColorItem(*this, entry.first, entry.second);
      group->addSubItem(row);
      if (first == nullptr && group->isOpen()) first = row;
    }
  };
  addGroup("Board & Connections", {
    {"Field Background", "Board Background"}, {"Audio Connection", "Audio Connection"},
    {"Parameter Connection", "Parameter Connection"}
  });
  addGroup("Plugins", {
    {"Plugin Background", "Plugin Background"}, {"Plugin Title Colour", "Plugin Title"},
    {"Plugin Border", "Plugin Border"}
  });
  addGroup("Windows & Dialogs", {
    {"Window Background", "Menus and Tools"}, {"Dialog Face", "Dialog Face"},
    {"Dialog Inner Background", "Dialog Inner Background"}, {"Text Colour", "Text"},
    {"Text Editor Colour", "Text Editor Background"}, {"List Selected Colour", "List Selection"},
    {"Menu Selection Colour", "Menu Selection"}, {"Tooltip Background", "Tooltip Background"}
  });
  addGroup("Buttons & Controls", {
    {"Button Colour", "Button"}, {"Button Highlight", "Button Highlight"},
    {"Accent Colour", "Accent"}, {"Active Checkmark Colour", "Active Checkmark"},
    {"Slider Colour", "Slider"}, {"Level Dial Colour", "Level Dial"}
  });
  addGroup("Meters & Displays", {
    {"CPU Meter Colour", "CPU Meter"}, {"VU Meter Lower Colour", "VU Meter Lower"},
    {"VU Meter Upper Colour", "VU Meter Upper"}, {"VU Meter Over Colour", "VU Meter Over"},
    {"Waveform Colour", "Waveform"}, {"Vector Colour", "Vector"}
  });
  root->setOpen(true);
  if (first != nullptr) first->setSelected(true, true);
  else selectColor({});
}

void ColourSchemeEditor::selectColor(const String& key)
{
  colourEditor->dispatchPendingMessages();
  editedKey = key;
  const auto& colors = ColourScheme::getInstance().colours;
  const auto item = colors.find(key);
  colourEditor->setEnabled(item != colors.end());
  pasteButton->setEnabled(item != colors.end());
  if (item != colors.end())
  {
    colourEditor->setCurrentColour(item->second, dontSendNotification);
    updatePasteInk();
  }
}

void ColourSchemeEditor::updatePasteInk()
{
  // Match ColourSelector's hex label, including its treatment of translucent swatches.
  const auto ink = Colours::white.overlaidWith(colourEditor->getCurrentColour()).contrasting();
  pasteButton->setColour(TextButton::textColourOffId, ink);
  pasteButton->repaint();
}

//------------------------------------------------------------------------------
void ColourSchemeEditor::buttonClicked(Button* button)
{
  colourEditor->dispatchPendingMessages();
  if (button == pasteButton.get())
  {
    auto hex = SystemClipboard::getTextFromClipboard().trim();
    if (hex.startsWithChar('#'))
      hex = hex.substring(1);

    if ((hex.length() != 6 && hex.length() != 8) || !hex.containsOnly("0123456789abcdefABCDEF"))
    {
      AlertWindow::showMessageBox(AlertWindow::WarningIcon, "Paste color",
                                  "Copy a hex color such as #EEECE1 or #EEECE180.");
      return;
    }

    // Convert clipboard RGBA to JUCE's packed ARGB value.
    const auto alpha = hex.length() == 8 ? hex.substring(6) : String("FF");
    colourEditor->setCurrentColour(Colour((alpha + hex.substring(0, 6)).getHexValue32()),
                                    sendNotificationSync);
    return;
  }
  auto& scheme = ColourScheme::getInstance();
  if (button == undoButton.get())
  {
    scheme.colours = savedColours;
    undoButton->setEnabled(false);
    refreshPalette();
    return;
  }
  auto name = presetSelector->getText().trim();
  const auto existing = scheme.getPresets();
  if (button == newButton)
  {
    if (name.isEmpty() || existing.contains(name, true))
    {
      name = "New Color Scheme";
      for (int suffix = 2; existing.contains(name, true); ++suffix)
        name = "New Color Scheme " + String(suffix);
    }
    saveScheme(name);
    return;
  }
  if (button == saveButton)
  {
    saveScheme(name);
    return;
  }
  if (button == deleteButton && existing.size() > 1 && existing.contains(name))
  {
    AlertWindow warning("Delete color scheme?",
                        "Permanently delete \"" + name + "\"? This cannot be undone.",
                        AlertWindow::WarningIcon, this);
    warning.addButton("Cancel", 0, KeyPress(KeyPress::escapeKey), KeyPress(KeyPress::returnKey));
    warning.addButton("Delete", 1);
    if (warning.runModalLoop() != 1)
      return;

    const auto file = JuceHelperStuff::getAppDataFolder().getChildFile(name + ".colourscheme");
    if (!file.deleteFile())
    {
      AlertWindow::showMessageBox(AlertWindow::WarningIcon, "Color scheme", "Could not delete the color scheme.");
      return;
    }
    const auto remaining = scheme.getPresets();
    presetSelector->clear(dontSendNotification);
    for (int i = 0; i < remaining.size(); ++i)
      presetSelector->addItem(remaining[i], i + 1);
    presetSelector->setSelectedId(1, sendNotificationSync);
    deleteButton->setEnabled(remaining.size() > 1);
  }
}

bool ColourSchemeEditor::saveScheme(const String& name)
{
  if (name.isEmpty() || name != File::createLegalFileName(name))
  {
    AlertWindow::showMessageBox(AlertWindow::WarningIcon, "Color scheme", "Enter a valid color scheme name.");
    return false;
  }
  auto& scheme = ColourScheme::getInstance();
  if (!scheme.savePreset(name))
  {
    AlertWindow::showMessageBox(AlertWindow::WarningIcon, "Color scheme", "Could not save the color scheme.");
    return false;
  }
  const auto presets = scheme.getPresets();
  presetSelector->clear(dontSendNotification);
  for (int i = 0; i < presets.size(); ++i)
    presetSelector->addItem(presets[i], i + 1);
  presetSelector->setText(name, dontSendNotification);
  rememberPreset();
  deleteButton->setEnabled(presets.size() > 1);
  return true;
}

//------------------------------------------------------------------------------
void ColourSchemeEditor::changeListenerCallback(ChangeBroadcaster* source)
{
  if (source != colourEditor) return;
  auto& colours = ColourScheme::getInstance().colours;
  auto item = colours.find(editedKey);
  if (item == colours.end()) return;
  const auto colour = colourEditor->getCurrentColour();
  if (item->second == colour) return;
  item->second = colour;
  undoButton->setEnabled(colours != savedColours);
  colourSelector->repaint();
  updateAppearance();
  sendChangeMessage();
}

//------------------------------------------------------------------------------
void ColourSchemeEditor::updateAppearance()
{
  const auto palette = ColourScheme::getInstance().getDialogPalette();
  editorLookAndFeel->setPalette(palette);
  colourSelector->setColour(TreeView::backgroundColourId, palette.field);
  colourSelector->setColour(TreeView::linesColourId, palette.line);
  colourEditor->setColour(ColourSelector::backgroundColourId, palette.face);
  colourEditor->setColour(ColourSelector::labelTextColourId, palette.ink);
  colourEditor->setColour(ColourSelector::panelColourId, palette.section);
  colourEditor->setColour(ColourSelector::outlineColourId, palette.line);
  presetSelector->setColour(ComboBox::backgroundColourId, palette.field);
  presetSelector->setColour(ComboBox::textColourId, palette.ink);
  presetSelector->setColour(ComboBox::outlineColourId, palette.border);
  presetSelector->setColour(ComboBox::focusedOutlineColourId, palette.focus);
  presetSelector->setColour(ComboBox::arrowColourId, palette.mutedText);
  for (auto* child : colourEditor->getChildren())
    if (auto* slider = dynamic_cast<Slider*>(child))
    {
      slider->setColour(Slider::textBoxBackgroundColourId, palette.field);
      slider->setColour(Slider::textBoxTextColourId, palette.ink);
      slider->setColour(Slider::textBoxOutlineColourId, palette.border);
      slider->setColour(Slider::textBoxHighlightColourId, palette.selection);
      slider->repaint();
    }
  undoButton->repaint();
  updatePasteInk();
  newButton->repaint();
  saveButton->repaint();
  deleteButton->repaint();
  repaint();
}

//[/MiscUserCode]


//==============================================================================
#if 0
/*  -- Jucer information section --

    This is where the Jucer puts all of its metadata, so don't change anything in here!

BEGIN_JUCER_METADATA

<JUCER_COMPONENT documentType="Component" className="ColourSchemeEditor" componentName=""
                 parentClasses="public Component, public ListBoxModel, public Button::Listener, public ChangeListener, public ChangeBroadcaster"
                 constructorParams="" variableInitialisers="" snapPixels="8" snapActive="1"
                 snapShown="1" overlayOpacity="0.330000013" fixedSize="0" initialWidth="550"
                 initialHeight="375">
  <BACKGROUND backgroundColour="ffeeece1"/>
  <GENERICCOMPONENT name="colourEditor" id="76f6a0998cb5fd5a" memberName="colourEditor"
                    virtualName="" explicitFocusOrder="0" pos="192 40 200M 48M" class="ColourSelector"
                    params="ColourSelector::showAlphaChannel|ColourSelector::showColourAtTop|ColourSelector::showSliders|ColourSelector::showColourspace, 0"/>
  <GENERICCOMPONENT name="colourSelector" id="b04a23ed5df37b97" memberName="colourSelector"
                    virtualName="" explicitFocusOrder="0" pos="8 40 176 48M" class="ListBox"
                    params="L&quot;colourSelector&quot;, this"/>
  <COMBOBOX name="presetSelector" id="e3904e7675c2dda5" memberName="presetSelector"
            virtualName="" explicitFocusOrder="0" pos="8 8 106M 24" editable="1"
            layout="33" items="" textWhenNonSelected="" textWhenNoItems="(no choices)"/>
  <GENERICCOMPONENT name="deleteButton" id="c95b5e735fa3fb80" memberName="deleteButton"
                    virtualName="" explicitFocusOrder="0" pos="32R 8 24 24" class="DrawableButton"
                    params="L&quot;deleteButton&quot;, DrawableButton::ImageOnButtonBackground"/>
  <GENERICCOMPONENT name="saveButton" id="dff06a6e15c27b5f" memberName="saveButton"
                    virtualName="" explicitFocusOrder="0" pos="62R 8 24 24" class="DrawableButton"
                    params="L&quot;saveButton&quot;, DrawableButton::ImageOnButtonBackground"/>
  <GENERICCOMPONENT name="newButton" id="71d36375f7c39432" memberName="newButton"
                    virtualName="" explicitFocusOrder="0" pos="92R 8 24 24" class="DrawableButton"
                    params="L&quot;newButton&quot;, DrawableButton::ImageOnButtonBackground"/>
</JUCER_COMPONENT>

END_JUCER_METADATA
*/
#endif
