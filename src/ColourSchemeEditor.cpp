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
      "Paste colour", "Paste hex colour: RRGGBB or RRGGBBAA (optional #)",
      FlatControlButton::Kind::pasteColour);
    addAndMakeVisible(*pasteButton);
    pasteButton->addListener(this);

    addAndMakeVisible (colourSelector = new ListBox (L"colourSelector", this));
    colourSelector->setName (L"colourSelector");

    addAndMakeVisible (presetSelector = new ComboBox (L"presetSelector"));
    presetSelector->setEditableText (true);
    presetSelector->setJustificationType (Justification::centredLeft);
    presetSelector->setTextWhenNothingSelected (String());
    presetSelector->setTextWhenNoChoicesAvailable (L"(no choices)");
    presetSelector->addListener (this);

    addAndMakeVisible(deleteButton = new FlatControlButton("deleteButton", "Delete selected colour scheme", FlatControlButton::Kind::deletePreset));
    addAndMakeVisible(saveButton = new FlatControlButton("saveButton", "Save current colour scheme", FlatControlButton::Kind::savePreset));
    addAndMakeVisible(newButton = new FlatControlButton("newButton", "New colour scheme", FlatControlButton::Kind::newPreset));


    //[UserPreSize]

  undoButton.reset(new FlatControlButton("undoButton", "Undo all unsaved colour changes",
                                         FlatControlButton::Kind::undoPreset));
  addAndMakeVisible(*undoButton);
  undoButton->addListener(this);
  rememberPreset();
  colourSelector->setOutlineThickness(1);
  colourSelector->setRowHeight(25);
  updateAppearance();

	colourSelector->updateContent();
	colourSelector->selectRow(0);
	colourEditor->setCurrentColour(ColourScheme::getInstance().colours.begin()->second, dontSendNotification);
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
  AlertWindow warning("Colour scheme not saved", "Save current scheme?",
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
    colourSelector->setModel(nullptr);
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
  colourSelector->setBounds(area.removeFromLeft(jmin(215, area.getWidth() / 3)));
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
  colourSelector->updateContent();
  selectedRowsChanged(colourSelector->getSelectedRow());
  updateAppearance();
  sendChangeMessage();
}

//[MiscUserCode] You can add your own definitions of your custom methods or any other code here...

//------------------------------------------------------------------------------
int ColourSchemeEditor::getNumRows()
{
	return ColourScheme::getInstance().colours.size();
}

//------------------------------------------------------------------------------
void ColourSchemeEditor::paintListBoxItem(int rowNumber, Graphics& g, int width, int height, bool rowIsSelected)
{
  const auto& colours = ColourScheme::getInstance().colours;
  if (rowNumber < 0 || rowNumber >= static_cast<int>(colours.size())) return;
  const auto item = std::next(colours.begin(), rowNumber);
  // Keep the original keys in saved colour schemes.
  auto label = item->first;
  if (label == "Field Background")
    label = "Board Background";
  else if (label == "Window Background")
    label = "Menus and Tools";
  const auto swatch = Colours::white.overlaidWith(item->second);
  g.fillAll(swatch);

  const auto brightness = swatch.getPerceivedBrightness();
  const bool lightText = brightness < 0.52f || (item->second.getSaturation() > 0.70f
    && swatch.getSaturation() > 0.40f && brightness < 0.76f);
  const auto ink = lightText ? Colours::white : Colour(0xff172633);
  const auto textBounds = Rectangle<int>(9, 0, width - 18, height);
  g.setFont(Font(14.0f));
  if (lightText)
  {
    g.setColour(Colour(0x90172633));
    g.drawText(label, textBounds.translated(0, 1), Justification::centredLeft);
  }
  g.setColour(ink);
  g.drawText(label, textBounds, Justification::centredLeft);
  if (rowIsSelected)
  {
    Path outline, dashed;
    outline.addRectangle(Rectangle<float>(static_cast<float>(width), static_cast<float>(height)).reduced(2.0f));
    const float dashes[] { 5.0f, 3.0f };
    PathStrokeType(2.0f).createDashedStroke(dashed, outline, dashes, 2);
    g.fillPath(dashed);
  }
}

//------------------------------------------------------------------------------
void ColourSchemeEditor::selectedRowsChanged(int row)
{
  // Commit a pending slider edit to its original swatch before changing rows.
  colourEditor->dispatchPendingMessages();
  editedRow = row;
  const auto& colours = ColourScheme::getInstance().colours;
  if (row >= 0 && row < static_cast<int>(colours.size()))
  {
    colourEditor->setCurrentColour(std::next(colours.begin(), row)->second, dontSendNotification);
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
      AlertWindow::showMessageBox(AlertWindow::WarningIcon, "Paste colour",
                                  "Copy a hex colour such as #EEECE1 or #EEECE180.");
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
      name = "New Colour Scheme";
      for (int suffix = 2; existing.contains(name, true); ++suffix)
        name = "New Colour Scheme " + String(suffix);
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
    AlertWindow warning("Delete colour scheme?",
                        "Permanently delete \"" + name + "\"? This cannot be undone.",
                        AlertWindow::WarningIcon, this);
    warning.addButton("Cancel", 0, KeyPress(KeyPress::escapeKey), KeyPress(KeyPress::returnKey));
    warning.addButton("Delete", 1);
    if (warning.runModalLoop() != 1)
      return;

    const auto file = JuceHelperStuff::getAppDataFolder().getChildFile(name + ".colourscheme");
    if (!file.deleteFile())
    {
      AlertWindow::showMessageBox(AlertWindow::WarningIcon, "Colour scheme", "Could not delete the colour scheme.");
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
    AlertWindow::showMessageBox(AlertWindow::WarningIcon, "Colour scheme", "Enter a valid colour scheme name.");
    return false;
  }
  auto& scheme = ColourScheme::getInstance();
  if (!scheme.savePreset(name))
  {
    AlertWindow::showMessageBox(AlertWindow::WarningIcon, "Colour scheme", "Could not save the colour scheme.");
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
  if (editedRow < 0 || editedRow >= static_cast<int>(colours.size())) return;
  auto item = std::next(colours.begin(), editedRow);
  const auto colour = colourEditor->getCurrentColour();
  if (item->second == colour) return;
  item->second = colour;
  undoButton->setEnabled(colours != savedColours);
  colourSelector->updateContent();
  updateAppearance();
  sendChangeMessage();
}

//------------------------------------------------------------------------------
void ColourSchemeEditor::updateAppearance()
{
  const auto palette = ColourScheme::getInstance().getDialogPalette();
  editorLookAndFeel->setPalette(palette);
  colourSelector->setColour(ListBox::backgroundColourId, palette.field);
  colourSelector->setColour(ListBox::outlineColourId, palette.line);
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
