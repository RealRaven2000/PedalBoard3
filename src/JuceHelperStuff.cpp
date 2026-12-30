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
#include "EditorPlacement.h"
#include "PropertiesSingleton.h"
#include "Images.h"

void JuceHelperStuff::restoreWindowBounds(Component& window, Component& owner,
                                         Rectangle<int> bounds, bool fitToDisplay)
{
  const auto& displays = Desktop::getInstance().getDisplays();
  const auto frame = window.getPeer()->getFrameSizeIfPresent();
  const int frameTop = frame && frame->getTop() > 0 ? frame->getTop() : 32;
  for (const auto& display : displays.displays)
  {
    auto area = display.userBounds.getLargestIntegerWithin();
    if (EditorPlacement::hasReachableCaption(bounds.getX(), bounds.getY(), bounds.getWidth(),
          frameTop, area.getX(), area.getY(), area.getRight(), area.getBottom()))
    {
      if (fitToDisplay)
      {
        if (frame)
          frame->subtractFrom(area);
        bounds = bounds.constrainedWithin(area);
      }
      window.setBounds(bounds);
      return;
    }
  }

  // Keep fixed-size plug-in editors intact even on a smaller replacement screen.
  if (const auto* display = displays.getDisplayForRect(owner.getTopLevelComponent()->getScreenBounds()))
  {
    auto area = display->userBounds.getLargestIntegerWithin();
    if (frame)
      frame->subtractFrom(area);
    else
      area.removeFromTop(frameTop);
    if (fitToDisplay)
      bounds = bounds.constrainedWithin(area);
    window.setBounds(area.getX() + jmax(0, (area.getWidth() - bounds.getWidth()) / 2),
                     area.getY() + jmax(0, (area.getHeight() - bounds.getHeight()) / 2),
                     bounds.getWidth(), bounds.getHeight());
  }
}

//------------------------------------------------------------------------------
Drawable *JuceHelperStuff::loadSVGFromMemory(const void *dataToInitialiseFrom,
											 size_t sizeInBytes)
{
	return Drawable::createFromSVGString(MemoryBlock(dataToInitialiseFrom, sizeInBytes).toString()).release();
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
        : DialogWindow (title, colour, escapeKeyTriggersCloseButton_, !deleteContent),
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
									 bool useBottomRightCornerResizer,
                   const String& boundsKey)
{
	TempDialogWindow dw (dialogTitle, contentComponent, componentToCentreAround,
                         backgroundColour, escapeKeyTriggersCloseButton,
                         shouldBeResizable, useBottomRightCornerResizer);
	dw.setUsingNativeTitleBar(true);
  if (shouldBeResizable)
    useSoftwareRendererForResize(dw);
	dw.getPeer()->setIcon(ImageCache::getFromMemory(Images::icon512_png,
													Images::icon512_pngSize));

  if (boundsKey.isEmpty() || componentToCentreAround == nullptr)
    return dw.runModalLoop();

  auto* settings = PropertiesSingleton::getInstance().getUserSettings();
  const auto saved = Rectangle<int>::fromString(settings->getValue(boundsKey));
  if (!saved.isEmpty())
    restoreWindowBounds(dw, *componentToCentreAround, saved, true);
  else if (const auto* display = Desktop::getInstance().getDisplays().getDisplayForRect(
             componentToCentreAround->getScreenBounds()))
  {
    auto area = display->userBounds.getLargestIntegerWithin();
    if (const auto frame = dw.getPeer()->getFrameSizeIfPresent())
      frame->subtractFrom(area);
    else
      area.removeFromTop(36);

    const int top = componentToCentreAround->getScreenY() + 40;
    if (top > area.getY() && top + 320 <= area.getBottom())
      area.removeFromTop(top - area.getY());

    dw.setBounds(area.withSizeKeepingCentre(dw.getWidth(), dw.getHeight()).constrainedWithin(area));
  }

  const int result = dw.runModalLoop();
  settings->setValue(boundsKey, dw.getBounds().toString());
  return result;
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
                     std::function<bool()> canClose, const String& boundsKey)
{
	TempDialogWindow* dw = new TempDialogWindow (dialogTitle, contentComponent, componentToCentreAround,
                                                 backgroundColour, escapeKeyTriggersCloseButton,
                                                 shouldBeResizable, useBottomRightCornerResizer, true);
  dw->setAssociatedComponent(componentToCentreAround);
	dw->setUsingNativeTitleBar(true);

	dw->addToDesktop();
  if (shouldBeResizable)
    useSoftwareRendererForResize(*dw);

  if (boundsKey.isNotEmpty())
  {
    auto* settings = PropertiesSingleton::getInstance().getUserSettings();
    const auto saved = Rectangle<int>::fromString(settings->getValue(boundsKey));
    dw->setResizeLimits(480, 360, 32768, 32768);
    if (saved.getWidth() >= 480 && saved.getHeight() >= 360)
      restoreWindowBounds(*dw, *componentToCentreAround, saved, true);
    canClose = [dw, settings, boundsKey, confirm = std::move(canClose)]
    {
      if (confirm && !confirm())
        return false;
      settings->setValue(boundsKey, dw->getBounds().toString());
      return true;
    };
  }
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
