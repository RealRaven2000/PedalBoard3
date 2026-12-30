/*
  ==============================================================================

  This is an automatically generated file created by the Jucer!

  Creation date:  19 Oct 2012 11:10:47am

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

#include "MainPanel.h"
#include "PropertiesSingleton.h"
#include "ColourScheme.h"
#include "App.h"

//[/Headers]

#include "PreferencesDialog.h"


//[MiscUserDefs] You can add your own user definitions and misc code here...
//[/MiscUserDefs]

//==============================================================================
PreferencesDialog::PreferencesDialog (MainPanel *panel, const String& port, const String& multicastAddress)
    : oscPortLabel (0),
      oscPortEditor (0),
      oscLabel (0),
      oscMulticastLabel (0),
      oscMulticastEditor (0),
      multicastHintLabel (0),
      ioOptionsLabel (0),
      audioInputButton (0),
      midiInputButton (0),
      oscInputButton (0),
      otherLabel (0),
      mappingsWindowButton (0),
      loopPatchesButton (0),
      windowsOnTopButton (0),
      ignorePinNamesButton (0),
      midiLabel (0),
      midiProgramChangeButton (0),
      mmcTransportButton (0),
      useTrayIconButton (0),
      startInTrayButton (0),
      fixedSizeButton (0),
      pdlAudioSettingsButton (0)
{
    addAndMakeVisible (oscPortLabel = new Label (L"oscPortLabel",
                                                 L"OSC Port:"));
    oscPortLabel->setFont (Font (15.0000f, Font::plain));
    oscPortLabel->setJustificationType (Justification::centredLeft);
    oscPortLabel->setEditable (false, false, false);
    oscPortLabel->setColour (TextEditor::textColourId, Colours::black);
    oscPortLabel->setColour (TextEditor::backgroundColourId, Colour (0x0));

    addAndMakeVisible (oscPortEditor = new TextEditor (L"oscPortEditor"));
    oscPortEditor->setMultiLine (false);
    oscPortEditor->setReturnKeyStartsNewLine (false);
    oscPortEditor->setReadOnly (false);
    oscPortEditor->setScrollbarsShown (true);
    oscPortEditor->setCaretVisible (true);
    oscPortEditor->setPopupMenuEnabled (true);
    oscPortEditor->setText (L"5678");

    addAndMakeVisible (oscLabel = new Label (L"oscLabel",
                                             L"Open Sound Control Options"));
    oscLabel->setFont (Font (15.0000f, Font::bold));
    oscLabel->setJustificationType (Justification::centredLeft);
    oscLabel->setEditable (false, false, false);
    oscLabel->setColour (TextEditor::textColourId, Colours::black);
    oscLabel->setColour (TextEditor::backgroundColourId, Colour (0x0));

    addAndMakeVisible (oscMulticastLabel = new Label (L"oscMulticastLabel",
                                                      L"OSC Multicast Address:"));
    oscMulticastLabel->setFont (Font (15.0000f, Font::plain));
    oscMulticastLabel->setJustificationType (Justification::centredLeft);
    oscMulticastLabel->setEditable (false, false, false);
    oscMulticastLabel->setColour (TextEditor::textColourId, Colours::black);
    oscMulticastLabel->setColour (TextEditor::backgroundColourId, Colour (0x0));

    addAndMakeVisible (oscMulticastEditor = new TextEditor (L"oscMulticastEditor"));
    oscMulticastEditor->setMultiLine (false);
    oscMulticastEditor->setReturnKeyStartsNewLine (false);
    oscMulticastEditor->setReadOnly (false);
    oscMulticastEditor->setScrollbarsShown (true);
    oscMulticastEditor->setCaretVisible (true);
    oscMulticastEditor->setPopupMenuEnabled (true);
    oscMulticastEditor->setText (String());

    addAndMakeVisible (multicastHintLabel = new Label (L"multicastHintLabel",
                                                       L"(leave blank for a one-to-one connection)"));
    multicastHintLabel->setFont (Font (15.0000f, Font::plain));
    multicastHintLabel->setJustificationType (Justification::centredLeft);
    multicastHintLabel->setEditable (false, false, false);
    multicastHintLabel->setColour (Label::textColourId, Colour (0x80000000));
    multicastHintLabel->setColour (TextEditor::textColourId, Colours::black);
    multicastHintLabel->setColour (TextEditor::backgroundColourId, Colour (0x0));

    addAndMakeVisible (ioOptionsLabel = new Label (L"ioOptionsLabel",
                                                   L"Visible I/O Nodes"));
    ioOptionsLabel->setFont (Font (15.0000f, Font::bold));
    ioOptionsLabel->setJustificationType (Justification::centredLeft);
    ioOptionsLabel->setEditable (false, false, false);
    ioOptionsLabel->setColour (TextEditor::textColourId, Colours::black);
    ioOptionsLabel->setColour (TextEditor::backgroundColourId, Colour (0x0));

    addAndMakeVisible (audioInputButton = new ToggleButton (L"audioInputButton"));
    audioInputButton->setButtonText (L"Audio Input");
    audioInputButton->addListener (this);
    audioInputButton->setToggleState (true, false);

    addAndMakeVisible (midiInputButton = new ToggleButton (L"midiInputButton"));
    midiInputButton->setButtonText (L"Midi Input");
    midiInputButton->addListener (this);
    midiInputButton->setToggleState (true, false);

    addAndMakeVisible (oscInputButton = new ToggleButton (L"oscInputButton"));
    oscInputButton->setButtonText (L"OSC Input");
    oscInputButton->addListener (this);
    oscInputButton->setToggleState (true, false);

    addAndMakeVisible (otherLabel = new Label (L"otherLabel",
                                               L"Other Options"));
    otherLabel->setFont (Font (15.0000f, Font::bold));
    otherLabel->setJustificationType (Justification::centredLeft);
    otherLabel->setEditable (false, false, false);
    otherLabel->setColour (TextEditor::textColourId, Colours::black);
    otherLabel->setColour (TextEditor::backgroundColourId, Colour (0x0));

    addAndMakeVisible (mappingsWindowButton = new ToggleButton (L"mappingsWindowButton"));
    mappingsWindowButton->setButtonText (L"Open mappings window on successful param connection");
    mappingsWindowButton->addListener (this);
    mappingsWindowButton->setToggleState (true, false);

    addAndMakeVisible (loopPatchesButton = new ToggleButton (L"loopPatchesButton"));
    loopPatchesButton->setButtonText (L"Loop next/prev patch action");
    loopPatchesButton->addListener (this);
    loopPatchesButton->setToggleState (true, false);

    addAndMakeVisible (windowsOnTopButton = new ToggleButton (L"windowsOnTopButton"));
    windowsOnTopButton->setButtonText (L"Set plugin windows Always On Top");
    windowsOnTopButton->addListener (this);

    addAndMakeVisible (ignorePinNamesButton = new ToggleButton (L"ignorePinNamesButton"));
    ignorePinNamesButton->setButtonText (L"Ignore plugin pin names");
    ignorePinNamesButton->addListener (this);

    addAndMakeVisible (midiLabel = new Label (L"midiLabel",
                                              L"Midi Options"));
    midiLabel->setFont (Font (15.0000f, Font::bold));
    midiLabel->setJustificationType (Justification::centredLeft);
    midiLabel->setEditable (false, false, false);
    midiLabel->setColour (TextEditor::textColourId, Colours::black);
    midiLabel->setColour (TextEditor::backgroundColourId, Colour (0x0));

    addAndMakeVisible (midiProgramChangeButton = new ToggleButton (L"midiProgramChangeButton"));
    midiProgramChangeButton->setButtonText (L"Program Change messages switch patches");
    midiProgramChangeButton->addListener (this);

    addAndMakeVisible (mmcTransportButton = new ToggleButton (L"mmcTransportButton"));
    mmcTransportButton->setButtonText (L"Main transport responds to MMC");
    mmcTransportButton->addListener (this);

    addAndMakeVisible (useTrayIconButton = new ToggleButton (L"useTrayIconButton"));
    useTrayIconButton->setButtonText (L"Display tray icon (not OSX)");
    useTrayIconButton->addListener (this);

    addAndMakeVisible (startInTrayButton = new ToggleButton (L"startInTrayButton"));
    startInTrayButton->setButtonText (L"Start in tray (not OSX)");
    startInTrayButton->addListener (this);

    addAndMakeVisible (fixedSizeButton = new ToggleButton (L"fixedSizeButton"));
    fixedSizeButton->setButtonText (L"Force fixed-size plugin windows");
    fixedSizeButton->addListener (this);
    fixedSizeButton->setToggleState (true, false);

    addAndMakeVisible (pdlAudioSettingsButton = new ToggleButton (L"pdlAudioSettingsButton"));
    pdlAudioSettingsButton->setButtonText (L"Save audio settings in .pdl files");
    pdlAudioSettingsButton->addListener (this);


    //[UserPreSize]

	bool useTrayIcon;

	mainPanel = panel;
	currentPort = port;
	currentMulticast = multicastAddress;

	oscPortEditor->setText(currentPort);
	oscMulticastEditor->setText(currentMulticast);

	oscPortEditor->addListener(this);
	oscMulticastEditor->addListener(this);

	audioInputButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("AudioInput", true), false);
	midiInputButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("MidiInput", true), false);
	oscInputButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("OscInput", true), false);

	midiProgramChangeButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("midiProgramChange", false), false);
	mmcTransportButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("mmcTransport", false), false);

	mappingsWindowButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("AutoMappingsWindow", true), false);
	loopPatchesButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("LoopPatches", true), false);
	windowsOnTopButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("WindowsOnTop", false), false);
	ignorePinNamesButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("IgnorePinNames", false), false);
  addAndMakeVisible(selectorStatusButton);
  selectorStatusButton.setToggleState(PropertiesSingleton::getInstance().getUserSettings()
    ->getBoolValue("PluginChooserStatusBar", false), dontSendNotification);
  selectorStatusButton.onClick = [this]
  {
    auto& properties = PropertiesSingleton::getInstance();
    properties.getUserSettings()->setValue("PluginChooserStatusBar", selectorStatusButton.getToggleState());
    properties.saveIfNeeded();
  };
  addAndMakeVisible(latencyCompensationButton);
  latencyCompensationButton.setToggleState(PropertiesSingleton::getInstance().getUserSettings()
    ->getBoolValue("AutomaticLatencyCompensation", true), dontSendNotification);
  latencyCompensationButton.setTooltip("Align parallel audio paths using plugin-reported latency.");
  latencyCompensationButton.onClick = [this]
  {
    mainPanel->setLatencyCompensationEnabled(latencyCompensationButton.getToggleState());
  };

	fixedSizeButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("fixedSizeWindows", true), false);

	pdlAudioSettingsButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("pdlAudioSettings", false), false);

#ifndef __APPLE__
	useTrayIcon = PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("useTrayIcon", false);
	useTrayIconButton->setToggleState(useTrayIcon, false);
	if(useTrayIcon)
		startInTrayButton->setToggleState(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("startInTray", false), false);
	else
	{
		startInTrayButton->setToggleState(false, false);
		startInTrayButton->setEnabled(false);
	}
#else
	useTrayIconButton->setEnabled(false);
	startInTrayButton->setEnabled(false);
#endif

    //[/UserPreSize]

    setSize (820, 456);


    //[Constructor] You can add your own custom stuff here..
  oscLabel->setText("Open Sound Control (OSC)", dontSendNotification);
  oscPortLabel->setText("Port", dontSendNotification);
  oscMulticastLabel->setText("Multicast address", dontSendNotification);
  multicastHintLabel->setText("Leave blank for one-to-one connection.", dontSendNotification);
  ioOptionsLabel->setText("Visible Endpoints", dontSendNotification);
  midiLabel->setText("MIDI & patches", dontSendNotification);
  otherLabel->setText("Plug-in workflow", dontSendNotification);
  midiInputButton->setButtonText("MIDI Input");
  midiProgramChangeButton->setButtonText("Program Change switches patches");
  loopPatchesButton->setButtonText("Loop next/previous patch action");
  mappingsWindowButton->setButtonText("Open mappings after parameter connection");
  windowsOnTopButton->setButtonText("Keep plug-in windows on top");
  fixedSizeButton->setButtonText("Force fixed-size plug-in windows");
  ignorePinNamesButton->setButtonText("Ignore plug-in pin names");
  useTrayIconButton->setButtonText("Display tray icon (not macOS)");
  startInTrayButton->setButtonText("Start in tray (not macOS)");
  addAndMakeVisible(audioSectionLabel);
  addAndMakeVisible(applicationSectionLabel);
  const auto palette = ColourScheme::getInstance().getDialogPalette();
  for (auto* heading : { oscLabel, ioOptionsLabel, midiLabel, otherLabel,
                        &audioSectionLabel, &applicationSectionLabel })
  {
    heading->setFont(ColourScheme::captionFont(20.0f));
    heading->setJustificationType(Justification::centredLeft);
    heading->setColour(Label::textColourId, palette.ink);
  }
  for (auto* label : { oscPortLabel, oscMulticastLabel })
    label->setColour(Label::textColourId, palette.ink);
  multicastHintLabel->setFont(Font(12.0f));
  multicastHintLabel->setColour(Label::textColourId, palette.hint);
  for (auto* editor : { oscPortEditor, oscMulticastEditor })
  {
    editor->setColour(TextEditor::textColourId, palette.ink);
    editor->applyFontToAllText(Font(15.0f));
    editor->setIndents(8, 5);
  }
  int focusOrder = 1;
  for (auto* control : std::initializer_list<Component*> {
         oscPortEditor, oscMulticastEditor, audioInputButton, midiInputButton,
         oscInputButton, midiProgramChangeButton, mmcTransportButton, loopPatchesButton,
         mappingsWindowButton, windowsOnTopButton, fixedSizeButton, ignorePinNamesButton,
         &selectorStatusButton, &latencyCompensationButton, pdlAudioSettingsButton,
         useTrayIconButton, startInTrayButton })
    control->setExplicitFocusOrder(focusOrder++);
  resized();
    //[/Constructor]
}

PreferencesDialog::~PreferencesDialog()
{
    //[Destructor_pre]. You can add your own custom destruction code here..
    //[/Destructor_pre]

    deleteAndZero (oscPortLabel);
    deleteAndZero (oscPortEditor);
    deleteAndZero (oscLabel);
    deleteAndZero (oscMulticastLabel);
    deleteAndZero (oscMulticastEditor);
    deleteAndZero (multicastHintLabel);
    deleteAndZero (ioOptionsLabel);
    deleteAndZero (audioInputButton);
    deleteAndZero (midiInputButton);
    deleteAndZero (oscInputButton);
    deleteAndZero (otherLabel);
    deleteAndZero (mappingsWindowButton);
    deleteAndZero (loopPatchesButton);
    deleteAndZero (windowsOnTopButton);
    deleteAndZero (ignorePinNamesButton);
    deleteAndZero (midiLabel);
    deleteAndZero (midiProgramChangeButton);
    deleteAndZero (mmcTransportButton);
    deleteAndZero (useTrayIconButton);
    deleteAndZero (startInTrayButton);
    deleteAndZero (fixedSizeButton);
    deleteAndZero (pdlAudioSettingsButton);


    //[Destructor]. You can add your own custom destruction code here..
    //[/Destructor]
}

//==============================================================================
void PreferencesDialog::paint (Graphics& g)
{
  const auto palette = ColourScheme::getInstance().getDialogPalette();
  g.fillAll(palette.face);
  for (const auto& section : sectionBounds)
  {
    const auto bounds = section.toFloat().reduced(0.5f);
    g.setColour(palette.section);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(palette.line);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
  }
}

void PreferencesDialog::resized()
{
  auto right = getLocalBounds().reduced(16);
  auto left = right.removeFromLeft((right.getWidth() - 14) / 2);
  right.removeFromLeft(14);

  sectionBounds[0] = left.removeFromTop(138);
  left.removeFromTop(12);
  sectionBounds[1] = left.removeFromTop(130);
  left.removeFromTop(12);
  sectionBounds[2] = left.removeFromTop(130);
  sectionBounds[3] = right.removeFromTop(184);
  right.removeFromTop(12);
  sectionBounds[4] = right.removeFromTop(104);
  right.removeFromTop(12);
  sectionBounds[5] = right.removeFromTop(104);

  auto sectionContent = [&](int index, Label& heading)
  {
    auto content = sectionBounds[index].reduced(12, 10);
    heading.setBounds(content.removeFromTop(22));
    content.removeFromTop(5);
    return content;
  };

  auto osc = sectionContent(0, *oscLabel);
  auto portRow = osc.removeFromTop(30);
  oscPortLabel->setBounds(portRow.removeFromLeft(140));
  oscPortEditor->setBounds(portRow.removeFromLeft(95));
  osc.removeFromTop(6);
  auto multicastRow = osc.removeFromTop(30);
  oscMulticastLabel->setBounds(multicastRow.removeFromLeft(140));
  oscMulticastEditor->setBounds(multicastRow);
  osc.removeFromTop(5);
  osc.removeFromLeft(140);
  multicastHintLabel->setBounds(osc);

  auto layoutOptions = [&](int index, Label& heading,
                           std::initializer_list<ToggleButton*> buttons)
  {
    auto area = sectionContent(index, heading);
    for (auto* button : buttons)
      button->setBounds(area.removeFromTop(27));
  };
  layoutOptions(1, *ioOptionsLabel, { audioInputButton, midiInputButton, oscInputButton });
  layoutOptions(2, *midiLabel, { midiProgramChangeButton, mmcTransportButton, loopPatchesButton });
  layoutOptions(3, *otherLabel, { mappingsWindowButton, windowsOnTopButton, fixedSizeButton,
                                  ignorePinNamesButton, &selectorStatusButton });
  layoutOptions(4, audioSectionLabel, { &latencyCompensationButton, pdlAudioSettingsButton });
  layoutOptions(5, applicationSectionLabel, { useTrayIconButton, startInTrayButton });
}

void PreferencesDialog::buttonClicked (Button* buttonThatWasClicked)
{
    //[UserbuttonClicked_Pre]
    //[/UserbuttonClicked_Pre]

    if (buttonThatWasClicked == audioInputButton)
    {
        //[UserButtonCode_audioInputButton] -- add your button handler code here..

		mainPanel->enableAudioInput(audioInputButton->getToggleState());

        //[/UserButtonCode_audioInputButton]
    }
    else if (buttonThatWasClicked == midiInputButton)
    {
        //[UserButtonCode_midiInputButton] -- add your button handler code here..

		mainPanel->enableMidiInput(midiInputButton->getToggleState());

        //[/UserButtonCode_midiInputButton]
    }
    else if (buttonThatWasClicked == oscInputButton)
    {
        //[UserButtonCode_oscInputButton] -- add your button handler code here..

		mainPanel->enableOscInput(oscInputButton->getToggleState());

        //[/UserButtonCode_oscInputButton]
    }
    else if (buttonThatWasClicked == mappingsWindowButton)
    {
        //[UserButtonCode_mappingsWindowButton] -- add your button handler code here..

		mainPanel->setAutoMappingsWindow(mappingsWindowButton->getToggleState());

        //[/UserButtonCode_mappingsWindowButton]
    }
    else if (buttonThatWasClicked == loopPatchesButton)
    {
        //[UserButtonCode_loopPatchesButton] -- add your button handler code here..

		PropertiesSingleton::getInstance().getUserSettings()->setValue("LoopPatches",
																	   loopPatchesButton->getToggleState());

        //[/UserButtonCode_loopPatchesButton]
    }
    else if (buttonThatWasClicked == windowsOnTopButton)
    {
        //[UserButtonCode_windowsOnTopButton] -- add your button handler code here..

		PropertiesSingleton::getInstance().getUserSettings()->setValue("WindowsOnTop",
																	   windowsOnTopButton->getToggleState());

        //[/UserButtonCode_windowsOnTopButton]
    }
    else if (buttonThatWasClicked == ignorePinNamesButton)
    {
        //[UserButtonCode_ignorePinNamesButton] -- add your button handler code here..

		PropertiesSingleton::getInstance().getUserSettings()->setValue("IgnorePinNames",
																	   ignorePinNamesButton->getToggleState());

        //[/UserButtonCode_ignorePinNamesButton]
    }
    else if (buttonThatWasClicked == midiProgramChangeButton)
    {
        //[UserButtonCode_midiProgramChangeButton] -- add your button handler code here..

		PropertiesSingleton::getInstance().getUserSettings()->setValue("midiProgramChange",
																	   midiProgramChangeButton->getToggleState());

        //[/UserButtonCode_midiProgramChangeButton]
    }
    else if (buttonThatWasClicked == mmcTransportButton)
    {
        //[UserButtonCode_mmcTransportButton] -- add your button handler code here..

		PropertiesSingleton::getInstance().getUserSettings()->setValue("mmcTransport",
																	   mmcTransportButton->getToggleState());

        //[/UserButtonCode_mmcTransportButton]
    }
    else if (buttonThatWasClicked == useTrayIconButton)
    {
        //[UserButtonCode_useTrayIconButton] -- add your button handler code here..

		((App *)JUCEApplication::getInstance())->showTrayIcon(useTrayIconButton->getToggleState());
		if(useTrayIconButton->getToggleState())
			startInTrayButton->setEnabled(true);
		else
		{
			startInTrayButton->setToggleState(false, false);
			startInTrayButton->setEnabled(false);
		}

		PropertiesSingleton::getInstance().getUserSettings()->setValue("useTrayIcon",
																	   useTrayIconButton->getToggleState());

        //[/UserButtonCode_useTrayIconButton]
    }
    else if (buttonThatWasClicked == startInTrayButton)
    {
        //[UserButtonCode_startInTrayButton] -- add your button handler code here..

		PropertiesSingleton::getInstance().getUserSettings()->setValue("startInTray",
																	   startInTrayButton->getToggleState());

        //[/UserButtonCode_startInTrayButton]
    }
    else if (buttonThatWasClicked == fixedSizeButton)
    {
        //[UserButtonCode_fixedSizeButton] -- add your button handler code here..

		PropertiesSingleton::getInstance().getUserSettings()->setValue("fixedSizeWindows",
																	   fixedSizeButton->getToggleState());

        //[/UserButtonCode_fixedSizeButton]
    }
    else if (buttonThatWasClicked == pdlAudioSettingsButton)
    {
        //[UserButtonCode_pdlAudioSettingsButton] -- add your button handler code here..

		PropertiesSingleton::getInstance().getUserSettings()->setValue("pdlAudioSettings",
																	   pdlAudioSettingsButton->getToggleState());

        //[/UserButtonCode_pdlAudioSettingsButton]
    }

    //[UserbuttonClicked_Post]
    //[/UserbuttonClicked_Post]
}



//[MiscUserCode] You can add your own definitions of your custom methods or any other code here...

//------------------------------------------------------------------------------
void PreferencesDialog::textEditorReturnKeyPressed(TextEditor &editor)
{
	if(editor.getName() == "oscPortEditor")
	{
		currentPort = editor.getText();
		mainPanel->setSocketPort(currentPort);
	}
	else if(editor.getName() == "oscMulticastEditor")
	{
		currentMulticast = editor.getText();
		mainPanel->setSocketMulticast(currentMulticast);
	}
}

//------------------------------------------------------------------------------
void PreferencesDialog::textEditorEscapeKeyPressed(TextEditor &editor)
{
	if(editor.getName() == "oscPortEditor")
		editor.setText(currentPort, false);
	else if(editor.getName() == "oscMulticastEditor")
		editor.setText(currentMulticast, false);
}

//------------------------------------------------------------------------------
void PreferencesDialog::textEditorFocusLost(TextEditor &editor)
{
	if(editor.getName() == "oscPortEditor")
	{
		currentPort = editor.getText();
		mainPanel->setSocketPort(currentPort);
	}
	else if(editor.getName() == "oscMulticastEditor")
	{
		currentMulticast = editor.getText();
		mainPanel->setSocketMulticast(currentMulticast);
	}
}

//[/MiscUserCode]


//==============================================================================
#if 0
/*  -- Jucer information section --

    This is where the Jucer puts all of its metadata, so don't change anything in here!

BEGIN_JUCER_METADATA

<JUCER_COMPONENT documentType="Component" className="PreferencesDialog" componentName=""
                 parentClasses="public Component, public TextEditor::Listener"
                 constructorParams="MainPanel *panel, const String&amp; port, const String&amp; multicastAddress"
                 variableInitialisers="" snapPixels="8" snapActive="1" snapShown="1"
                 overlayOpacity="0.330000013" fixedSize="0" initialWidth="560"
                 initialHeight="530">
  <BACKGROUND backgroundColour="ffeeece1">
    <RECT pos="12 132 24M 82" fill="solid: ffffffff" hasStroke="1" stroke="1, mitered, butt"
          strokeColour="solid: 40000000"/>
  </BACKGROUND>
  <LABEL name="oscPortLabel" id="25a7e3b1bb323992" memberName="oscPortLabel"
         virtualName="" explicitFocusOrder="0" pos="8 40 72 24" edTextCol="ff000000"
         edBkgCol="0" labelText="OSC Port:" editableSingleClick="0" editableDoubleClick="0"
         focusDiscardsChanges="0" fontname="Default font" fontsize="15"
         bold="0" italic="0" justification="33"/>
  <TEXTEDITOR name="oscPortEditor" id="134f9867ca7a8638" memberName="oscPortEditor"
              virtualName="" explicitFocusOrder="0" pos="80 40 64 24" initialText="5678"
              multiline="0" retKeyStartsLine="0" readonly="0" scrollbars="1"
              caret="1" popupmenu="1"/>
  <LABEL name="oscLabel" id="b47f1edc63447709" memberName="oscLabel" virtualName=""
         explicitFocusOrder="0" pos="0 8 208 24" edTextCol="ff000000"
         edBkgCol="0" labelText="Open Sound Control Options" editableSingleClick="0"
         editableDoubleClick="0" focusDiscardsChanges="0" fontname="Default font"
         fontsize="15" bold="1" italic="0" justification="33"/>
  <LABEL name="oscMulticastLabel" id="591f82ca7e2ff8d" memberName="oscMulticastLabel"
         virtualName="" explicitFocusOrder="0" pos="8 72 160 24" edTextCol="ff000000"
         edBkgCol="0" labelText="OSC Multicast Address:" editableSingleClick="0"
         editableDoubleClick="0" focusDiscardsChanges="0" fontname="Default font"
         fontsize="15" bold="0" italic="0" justification="33"/>
  <TEXTEDITOR name="oscMulticastEditor" id="1f35983ab3efaf2b" memberName="oscMulticastEditor"
              virtualName="" explicitFocusOrder="0" pos="168 72 112 24" initialText=""
              multiline="0" retKeyStartsLine="0" readonly="0" scrollbars="1"
              caret="1" popupmenu="1"/>
  <LABEL name="multicastHintLabel" id="b799cdf5320811b0" memberName="multicastHintLabel"
         virtualName="" explicitFocusOrder="0" pos="280 72 272 24" textCol="80000000"
         edTextCol="ff000000" edBkgCol="0" labelText="(leave blank for a one-to-one connection)"
         editableSingleClick="0" editableDoubleClick="0" focusDiscardsChanges="0"
         fontname="Default font" fontsize="15" bold="0" italic="0" justification="33"/>
  <LABEL name="ioOptionsLabel" id="2926986b1304b84f" memberName="ioOptionsLabel"
         virtualName="" explicitFocusOrder="0" pos="0 104 136 24" edTextCol="ff000000"
         edBkgCol="0" labelText="Visible I/O Nodes" editableSingleClick="0"
         editableDoubleClick="0" focusDiscardsChanges="0" fontname="Default font"
         fontsize="15" bold="1" italic="0" justification="33"/>
  <TOGGLEBUTTON name="audioInputButton" id="aa35f82f890421a3" memberName="audioInputButton"
                virtualName="" explicitFocusOrder="0" pos="16 136 96 24" buttonText="Audio Input"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="1"/>
  <TOGGLEBUTTON name="midiInputButton" id="8018f8e307323ec8" memberName="midiInputButton"
                virtualName="" explicitFocusOrder="0" pos="16 160 88 24" buttonText="Midi Input"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="1"/>
  <TOGGLEBUTTON name="oscInputButton" id="55b04d19b16b9942" memberName="oscInputButton"
                virtualName="" explicitFocusOrder="0" pos="16 184 88 24" buttonText="OSC Input"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="1"/>
  <LABEL name="otherLabel" id="202db8c3e9a34bc7" memberName="otherLabel"
         virtualName="" explicitFocusOrder="0" pos="0 304 150 24" edTextCol="ff000000"
         edBkgCol="0" labelText="Other Options" editableSingleClick="0"
         editableDoubleClick="0" focusDiscardsChanges="0" fontname="Default font"
         fontsize="15" bold="1" italic="0" justification="33"/>
  <TOGGLEBUTTON name="mappingsWindowButton" id="e72a3b9c5addc0c7" memberName="mappingsWindowButton"
                virtualName="" explicitFocusOrder="0" pos="16 328 376 24" buttonText="Open mappings window on successful param connection"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="1"/>
  <TOGGLEBUTTON name="loopPatchesButton" id="aef1fb50754f52b7" memberName="loopPatchesButton"
                virtualName="" explicitFocusOrder="0" pos="16 352 208 24" buttonText="Loop next/prev patch action"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="1"/>
  <TOGGLEBUTTON name="windowsOnTopButton" id="9ecea969a24ce2a2" memberName="windowsOnTopButton"
                virtualName="" explicitFocusOrder="0" pos="16 376 256 24" buttonText="Set plugin windows Always On Top"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="0"/>
  <TOGGLEBUTTON name="ignorePinNamesButton" id="431bd0e29682e3d8" memberName="ignorePinNamesButton"
                virtualName="" explicitFocusOrder="0" pos="16 400 176 24" buttonText="Ignore plugin pin names"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="0"/>
  <LABEL name="midiLabel" id="f7b44c527444165d" memberName="midiLabel"
         virtualName="" explicitFocusOrder="0" pos="0 224 104 24" edTextCol="ff000000"
         edBkgCol="0" labelText="Midi Options" editableSingleClick="0"
         editableDoubleClick="0" focusDiscardsChanges="0" fontname="Default font"
         fontsize="15" bold="1" italic="0" justification="33"/>
  <TOGGLEBUTTON name="midiProgramChangeButton" id="42be78a2253f0618" memberName="midiProgramChangeButton"
                virtualName="" explicitFocusOrder="0" pos="16 248 288 24" buttonText="Program Change messages switch patches"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="0"/>
  <TOGGLEBUTTON name="mmcTransportButton" id="75d98d256ceb308a" memberName="mmcTransportButton"
                virtualName="" explicitFocusOrder="0" pos="16 272 232 24" buttonText="Main transport responds to MMC"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="0"/>
  <TOGGLEBUTTON name="useTrayIconButton" id="84259dceb70b80e0" memberName="useTrayIconButton"
                virtualName="" explicitFocusOrder="0" pos="16 424 200 24" buttonText="Display tray icon (not OSX)"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="0"/>
  <TOGGLEBUTTON name="startInTrayButton" id="94a617ed323eb91" memberName="startInTrayButton"
                virtualName="" explicitFocusOrder="0" pos="16 448 168 24" buttonText="Start in tray (not OSX)"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="0"/>
  <TOGGLEBUTTON name="fixedSizeButton" id="fe165d18d64b3d8" memberName="fixedSizeButton"
                virtualName="" explicitFocusOrder="0" pos="16 472 224 24" buttonText="Force fixed-size plugin windows"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="1"/>
  <TOGGLEBUTTON name="pdlAudioSettingsButton" id="42de854235eeaedc" memberName="pdlAudioSettingsButton"
                virtualName="" explicitFocusOrder="0" pos="16 496 224 24" buttonText="Save audio settings in .pdl files"
                connectedEdges="0" needsCallback="1" radioGroupId="0" state="0"/>
</JUCER_COMPONENT>

END_JUCER_METADATA
*/
#endif
