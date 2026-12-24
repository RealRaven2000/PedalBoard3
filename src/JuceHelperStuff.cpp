//	JuceHelperStuff.cpp - Some useful helper functions.
//	----------------------------------------------------------------------------
//	This file is part of Pedalboard2, an audio plugin host.
//	Copyright (c) 2012 Niall Moody.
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

#include "JuceHelperStuff.h"
#include "Images.h"

//------------------------------------------------------------------------------
Drawable *JuceHelperStuff::loadSVGFromMemory(const void *dataToInitialiseFrom,
											 size_t sizeInBytes)
{
	MemoryBlock memBlock(dataToInitialiseFrom, sizeInBytes);
	XmlDocument doc(memBlock.toString());
	auto svgData = doc.getDocumentElement();

  return svgData ? Drawable::createFromSVG(*svgData).release() : nullptr;
}

//------------------------------------------------------------------------------
class TempDialogWindow : public DialogWindow
{
public:
    TempDialogWindow (const String& title,
                      Component* contentComponent_,
                      Component* componentToCentreAround,
                      const Colour& colour,
                      const bool escapeKeyTriggersCloseButton_,
                      const bool shouldBeResizable,
                      const bool useBottomRightCornerResizer,
					  const bool deleteContent = false)
        : DialogWindow (title, colour, escapeKeyTriggersCloseButton_, true),
		deleteDialog(deleteContent)
    {
        if (! JUCEApplication::isStandaloneApp())
            setAlwaysOnTop (true); // for a plugin, make it always-on-top because the host windows are often top-level

		if(deleteContent)
			setContentOwned (contentComponent_, true);
		else
			setContentNonOwned (contentComponent_, true);
        centreAroundComponent (componentToCentreAround, getWidth(), getHeight());
        setResizable (shouldBeResizable, useBottomRightCornerResizer);
    }

    std::function<bool()> canClose;

    void closeButtonPressed() override
    {
        if (canClose && !canClose())
          return;

        setVisible (false);

		if(deleteDialog)
			delete this;
    }

private:
    JUCE_DECLARE_NON_COPYABLE (TempDialogWindow);

	///	To make sure it's only deleted when it should be.
	bool deleteDialog;
};

//------------------------------------------------------------------------------
int JuceHelperStuff::showModalDialog(const String& dialogTitle,
									 Component *contentComponent,
									 Component *componentToCentreAround,
									 const Colour& backgroundColour,
									 bool escapeKeyTriggersCloseButton,
									 bool shouldBeResizable,
									 bool useBottomRightCornerResizer)
{
	TempDialogWindow dw (dialogTitle, contentComponent, componentToCentreAround,
                         backgroundColour, escapeKeyTriggersCloseButton,
                         shouldBeResizable, useBottomRightCornerResizer);
	dw.setUsingNativeTitleBar(true);
	dw.getPeer()->setIcon(ImageCache::getFromMemory(Images::icon512_png,
													Images::icon512_pngSize));

    return dw.runModalLoop();
}

//------------------------------------------------------------------------------
void JuceHelperStuff::showNonModalDialog(const String& dialogTitle,
										 Component *contentComponent,
										 Component *componentToCentreAround,
										 const Colour& backgroundColour,
										 bool escapeKeyTriggersCloseButton,
										 bool shouldBeResizable,
										 bool useBottomRightCornerResizer,
										 bool stayOnTop,
                     std::function<bool()> canClose)
{
	TempDialogWindow* dw = new TempDialogWindow (dialogTitle, contentComponent, componentToCentreAround,
                                                 backgroundColour, escapeKeyTriggersCloseButton,
                                                 shouldBeResizable, useBottomRightCornerResizer, true);
	dw->setUsingNativeTitleBar(true);

	dw->addToDesktop();
	dw->setVisible(true);
	dw->canClose = std::move(canClose);
  dw->setAlwaysOnTop(stayOnTop);
	dw->getPeer()->setIcon(ImageCache::getFromMemory(Images::icon512_png,
													 Images::icon512_pngSize));
}

//------------------------------------------------------------------------------
File JuceHelperStuff::getProfileFolderOverride()
{
  const auto path = SystemStats::getEnvironmentVariable("PEDALBOARD2_PROFILE_DIR", {});
  return path.isEmpty() ? File() : File::getCurrentWorkingDirectory().getChildFile(path);
}

namespace
{
  constexpr auto profileFolderName = "PedalBoard3";
}

File JuceHelperStuff::getAppDataFolder(bool useApplicationSupport)
{
  const auto profileFolder = getProfileFolderOverride();
  if (profileFolder != File())
    return profileFolder;

#ifdef __APPLE__
  if (useApplicationSupport)
  {
    const auto folder = File::getSpecialLocation(File::userApplicationDataDirectory)
                          .getChildFile("Application Support").getChildFile(profileFolderName);
    folder.createDirectory();
    return folder;
  }
#endif
  return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile(profileFolderName);
}

PropertiesFile::Options JuceHelperStuff::getProfileSettingsOptions()
{
  PropertiesFile::Options options;
  const auto overrideFolder = getProfileFolderOverride();
  options.applicationName = profileFolderName;
  options.filenameSuffix = "Settings";
  options.osxLibrarySubFolder = "Application Support";
  options.folderName = profileFolderName;
  if (overrideFolder != File())
  {
    options.folderName = overrideFolder.getFullPathName();
    // Explicit test profiles may already contain the previous filename.
    // Keep using it unless the new filename exists in that profile.
    if (!overrideFolder.getChildFile("PedalBoard3.Settings").existsAsFile()
        && overrideFolder.getChildFile("Pedalboard2.Settings").existsAsFile())
      options.applicationName = "Pedalboard2";
  }
  options.commonToAllUsers = false;
  options.ignoreCaseOfKeyNames = false;
  options.millisecondsBeforeSaving = 1000;
  options.storageFormat = PropertiesFile::storeAsXML;
  return options;
}
