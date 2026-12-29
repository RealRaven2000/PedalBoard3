//	ApplicationMappingsEditor.cpp - Component used to edit the application
//								  mappings.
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

#include "ApplicationMappingsEditor.h"
#include "LogFile.h"
#include "MidiMappingManager.h"
#include "OscMappingManager.h"

//------------------------------------------------------------------------------
ApplicationMappingsEditor::ApplicationMappingsEditor(ApplicationCommandManager *app,
													 MidiMappingManager *midi,
													 OscMappingManager *osc):
appManager(app),
midiManager(midi),
oscManager(osc)
{
  const auto p = ColourScheme::getInstance().getDialogPalette();
  dialogTheme.setColour(TreeView::backgroundColourId, p.face);
  dialogTheme.setColour(TreeView::linesColourId, p.border);
  dialogTheme.setColour(TreeView::dragAndDropIndicatorColourId, p.focus);
  dialogTheme.setColour(ScrollBar::thumbColourId, p.scrollThumbActive);
  dialogTheme.setColour(ScrollBar::backgroundColourId, p.scrollTrack);
  setLookAndFeel(&dialogTheme);
  mappingsTree = new TreeView();
	mappingsTree->setRootItemVisible(false);
  auto* root = new RootItem(app, midi, osc);
  mappingsTree->setRootItem(root);
  root->populate();
	addAndMakeVisible(mappingsTree);

  resetButton = new MappingButton("Reset to defaults");
	resetButton->setBounds(298, 444, 110, 24);
	resetButton->addListener(this);
	addAndMakeVisible(resetButton);

  setSize(680, 600);
  traceTree("created");
}

void ApplicationMappingsEditor::traceTree(const String& stage) const
{
  const auto* root = mappingsTree->getRootItem();
  String line;
  line << "[Application Mappings] " << stage
       << " categories=" << root->getNumSubItems()
       << " rows=" << mappingsTree->getNumRowsInTree()
       << " tree=" << mappingsTree->getBounds().toString()
       << " showing=" << (mappingsTree->isShowing() ? "yes" : "no");
  LogFile::getInstance().logEvent("Pedalboard", line);
  Logger::outputDebugString(line);
}

//------------------------------------------------------------------------------
ApplicationMappingsEditor::~ApplicationMappingsEditor()
{
	auto* root = mappingsTree->getRootItem();
  auto* settings = PropertiesSingleton::getInstance().getUserSettings();
  for (int i = 0; i < root->getNumSubItems(); ++i)
  {
    auto* category = root->getSubItem(i);
    settings->setValue("applicationMappings.open." + category->getUniqueName(), category->isOpen());
  }
  mappingsTree->deleteRootItem();
	deleteAllChildren();
  setLookAndFeel(nullptr);
}

//------------------------------------------------------------------------------
void ApplicationMappingsEditor::paint(Graphics& g)
{
  if (firstPaint)
  {
    firstPaint = false;
    traceTree("first paint");
  }
  const auto p = ColourScheme::getInstance().getDialogPalette();
  g.fillAll(p.face);
  g.setColour(p.line);
  g.drawHorizontalLine(getHeight() - 54, 0.0f, (float) getWidth());
}

//------------------------------------------------------------------------------
void ApplicationMappingsEditor::resized()
{
  mappingsTree->setBounds(10, 4, getWidth() - 14, getHeight() - 58);
  resetButton->setBounds(getWidth() - 150, getHeight() - 43, 136, 33);
}

//------------------------------------------------------------------------------
void ApplicationMappingsEditor::buttonClicked(Button *button)
{
	int i;

	if(button == resetButton)
	{
		appManager->getKeyMappings()->resetToDefaultMappings();

		for(i=(midiManager->getNumAppMappings()-1);i>=0;--i)
			delete midiManager->getAppMapping(i);

		for(i=(oscManager->getNumAppMappings()-1);i>=0;--i)
			delete oscManager->getAppMapping(i);

		for(i=0;i<mappingsTree->getRootItem()->getNumSubItems();++i)
		{
			auto* category = mappingsTree->getRootItem()->getSubItem(i);
      if (category->isOpen())
        category->itemOpennessChanged(true);
		}
	}
}
