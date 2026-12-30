//	ColourScheme.h - Singleton struct handling colour schemes.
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

#ifndef COLOURSCHEME_H_
#define COLOURSCHEME_H_

#include "../JuceLibraryCode/JuceHeader.h"

#include <map>

///	Singleton struct handling colour schemes.
struct ColourScheme
{
  public:
  static Font captionFont(float height);

  static Font valueFont(float height)
  {
   #if JUCE_WINDOWS
    return Font(FontOptions("Consolas", height, Font::plain));
   #else
    return Font(FontOptions(Font::getDefaultMonospacedFontName(), height, Font::plain));
   #endif
  }

  struct DialogPalette
  {
    void applyAlertColours(LookAndFeel& theme) const
    {
      theme.setColour(AlertWindow::backgroundColourId, face);
      theme.setColour(AlertWindow::textColourId, ink);
      theme.setColour(AlertWindow::outlineColourId, border);
    }

    Colour face { 0xffe8f1f4 };
    Colour section { 0xfff8fbfc };
    Colour field { 0xffffffff };
    Colour actionFill { 0xffffdc80 };
    Colour checkmark { 0xff634204 };
    Colour actionInk { 0xff24323c };
    Colour editorFocus { 0xff126188 };
    Colour ink { 0xff172633 };
    Colour mutedText { 0xff405562 };
    Colour hint { 0xff506471 };
    Colour border { 0xff9aafb9 };
    Colour line { 0xffbacbd3 };
    Colour hover { 0xffeaf3f7 };
    Colour selection { 0xffc7dfe9 };
    Colour accent { 0xff537f94 };
    Colour focus { 0xff126188 };
    Colour scrollTrack { 0xffe8eff2 };
    Colour scrollThumb { 0xff8ca4b0 };
    Colour scrollThumbActive { 0xff607e8e };
    Colour meterUnlit { 0xffebeff0 };
    Colour meterUnlitEdge { 0xffcbd9df };
  };

  // The refreshed settings dialogs derive their surfaces and text from Dialog Face.
  DialogPalette getDialogPalette() const;

	///	The map of all the available colours.
	std::map<String, Colour> colours;
	///	The name of the current colour scheme preset.
	String presetName;

	///	Returns the sole instance of the singleton.
	static ColourScheme& getInstance();

	///	Returns a StringArray of all the available colour scheme presets.
	const StringArray getPresets() const;
	///	Loads a colour scheme preset.
	void loadPreset(const String& name);
	///	Saves a colour scheme preset.
	bool savePreset(const String& name);

	///	Returns true if colours == the named preset.
	bool doesColoursMatchPreset(const String& name);
  private:
	///	Constructor.
	ColourScheme();
	///	Destructor.
	~ColourScheme();
};

#endif
