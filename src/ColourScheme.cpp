//	ColourScheme.cpp - Singleton struct handling colour schemes.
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

#include "ColourScheme.h"
#include "JuceHelperStuff.h"

using namespace std;

namespace
{
  constexpr auto dialogFaceKey = "Dialog Face";
  constexpr auto tooltipKey = "Tooltip Background";
  const Colour defaultTooltip { 0xfffffce0 };
  constexpr auto pluginTitleKey = "Plugin Title Colour";
}

ColourScheme::DialogPalette ColourScheme::getDialogPalette() const
{
  DialogPalette palette;
  const auto found = colours.find(dialogFaceKey);
  if (found == colours.end())
    return palette;

  const auto face = found->second.withAlpha(1.0f);
  if (face == palette.face)
    return palette;

  palette.face = face;
  const auto dark = face.getPerceivedBrightness() < 0.5f;
  palette.section = face.interpolatedWith(Colours::white, dark ? 0.08f : 0.70f);
  palette.field = dark ? face.interpolatedWith(Colours::black, 0.18f) : Colours::white;
  palette.ink = dark ? Colour(0xffedf4f6) : Colour(0xff172633);
  palette.mutedText = dark ? Colour(0xffb7c8d0) : Colour(0xff405562);
  palette.hint = dark ? Colour(0xffaebfc8) : Colour(0xff506471);
  palette.border = face.interpolatedWith(palette.ink, 0.42f);
  palette.line = face.interpolatedWith(palette.ink, 0.23f);
  palette.hover = palette.section.interpolatedWith(palette.ink, 0.07f);
  palette.selection = palette.field.interpolatedWith(palette.ink, 0.20f);
  palette.accent = dark ? Colour(0xff8cb9d0) : Colour(0xff537f94);
  palette.focus = dark ? Colour(0xff9bd9f4) : Colour(0xff126188);
  palette.scrollTrack = palette.section;
  palette.scrollThumb = face.interpolatedWith(palette.ink, 0.40f);
  palette.scrollThumbActive = face.interpolatedWith(palette.ink, 0.60f);
  palette.meterUnlit = palette.field;
  palette.meterUnlitEdge = palette.line;
  return palette;
}

//------------------------------------------------------------------------------
ColourScheme& ColourScheme::getInstance()
{
	static ColourScheme retval;

	return retval;
}

//------------------------------------------------------------------------------
const StringArray ColourScheme::getPresets() const
{
	int i;
	Array<File> files;
	StringArray retval;
	File settingsDir = JuceHelperStuff::getAppDataFolder();

	settingsDir.findChildFiles(files, File::findFiles, false, L"*.colourscheme");
	for(i=0;i<files.size();++i)
		retval.add(files[i].getFileNameWithoutExtension());

	return retval;
}

//------------------------------------------------------------------------------
void ColourScheme::loadPreset(const String& name)
{
	String filename;
	File settingsDir = JuceHelperStuff::getAppDataFolder();

	filename << name << L".colourscheme";

	File presetFile = settingsDir.getChildFile(filename);

	if(presetFile.existsAsFile())
	{
		auto rootXml = XmlDocument::parse(presetFile);

		if(rootXml)
		{
			if(rootXml->hasTagName("Pedalboard2ColourScheme"))
			{
        // Older presets have no Dialog Face. Use the original light blue default.
        colours[dialogFaceKey] = DialogPalette{}.face;
        colours[tooltipKey] = defaultTooltip;
        colours.erase(pluginTitleKey);
				forEachXmlChildElement(*rootXml, colour)
				{
					if(colour->hasTagName("Colour"))
					{
						String colName;
						String tempstr;

						colName = colour->getStringAttribute("name", "NoName");
						tempstr = colour->getStringAttribute("value", "FFFFFFFF");
						if(colName != L"NoName")
							colours[colName] = Colour(tempstr.getHexValue32());
					}
				}
        colours.emplace(pluginTitleKey, colours[L"Text Colour"]);
				presetName = name;
			}
		}
	}
}

//------------------------------------------------------------------------------
bool ColourScheme::savePreset(const String& name)
{
	String filename;
	map<String, Colour>::iterator it;
	XmlElement rootXml("Pedalboard2ColourScheme");
	File settingsDir = JuceHelperStuff::getAppDataFolder();

	filename << name << L".colourscheme";

	File presetFile = settingsDir.getChildFile(filename);

	for(it=colours.begin();it!=colours.end();++it)
	{
		XmlElement *colour = new XmlElement("Colour");

		colour->setAttribute("name", it->first);
		colour->setAttribute("value", it->second.toString());

		rootXml.addChildElement(colour);
	}

  if (!rootXml.writeToFile(presetFile, ""))
    return false;
  presetName = name;
  return true;
}

//------------------------------------------------------------------------------
bool ColourScheme::doesColoursMatchPreset(const String& name)
{
	String tempstr;
	File presetFile;
	bool retval = true;
	File settingsDir = JuceHelperStuff::getAppDataFolder();

	tempstr << name << L".colourscheme";
	presetFile = settingsDir.getChildFile(tempstr);

	if(presetFile.existsAsFile())
	{
		auto rootXml = XmlDocument::parse(presetFile);

		if(rootXml)
		{
			if(rootXml->hasTagName("Pedalboard2ColourScheme"))
			{
        bool hasDialogFace = false;
        bool hasTooltip = false;
        bool hasPluginTitle = false;
				forEachXmlChildElement(*rootXml, colour)
				{
					if(colour->hasTagName("Colour"))
					{
						String colName;
						String value;

						colName = colour->getStringAttribute("name", "NoName");
						value = colour->getStringAttribute("value", "FFFFFFFF");
            if (colName == dialogFaceKey)
              hasDialogFace = true;
            if (colName == tooltipKey)
              hasTooltip = true;
            if (colName == pluginTitleKey)
              hasPluginTitle = true;

						if(colours[colName] != Colour(value.getHexValue32()))
						{
							retval = false;
							break;
						}
					}
				}
        if (!hasDialogFace && colours[dialogFaceKey] != DialogPalette{}.face)
          retval = false;
        if (!hasTooltip && colours[tooltipKey] != defaultTooltip)
          retval = false;
        if (!hasPluginTitle && colours[pluginTitleKey] != colours[L"Text Colour"])
          retval = false;
				presetName = name;
			}
		}
	}
	else
		retval = false;

	return retval;
}

//------------------------------------------------------------------------------
ColourScheme::ColourScheme()
{
  colours[tooltipKey] = defaultTooltip;
  colours[dialogFaceKey] = DialogPalette{}.face;
	File defaultFile = JuceHelperStuff::getAppDataFolder().getChildFile("default.colourscheme");

	if(defaultFile.existsAsFile())
		loadPreset(L"default");
	else
	{
		presetName = L"default";

		colours[L"Window Background"] = Colour(0xFFEEECE1);
		colours[L"Field Background"] = Colour(Colour(0xFFEEECE1).brighter(0.5f));
		colours[L"Text Colour"] = Colour(0xFF000000);
    colours[pluginTitleKey] = colours[L"Text Colour"];
		colours[L"Plugin Border"] = Colour(0xFFB0B0FF);
		colours[L"Plugin Background"] = Colour(0xFFFFFFFF);
		colours[L"Audio Connection"] = Colour(0xFFFFB512);
		colours[L"Parameter Connection"] = Colour(0xFFFFD3B3).darker(0.25f);
		colours[L"Button Colour"] = Colour(0xFFEEECE1);
		colours[L"Button Highlight"] = Colour(0xB0B0B0FF);
		colours[L"Text Editor Colour"] = Colour(0xFFFFFFFF);
		colours[L"Dialog Inner Background"] = Colour(0xFFFFFFFF);
		colours[L"CPU Meter Colour"] = Colour(0xB0B0B0FF);
		colours[L"Slider Colour"] = Colour(0xFF9A9181);
		colours[L"List Selected Colour"] = Colour(0xFFB0B0FF);
		colours[L"VU Meter Lower Colour"] = Colour(0x7F00BF00);
		colours[L"VU Meter Upper Colour"] = Colour(0x7FFFFF00);
		colours[L"VU Meter Over Colour"] = Colour(0x7FFF0000);
		colours[L"Vector Colour"] = Colour(0x80000000);
		colours[L"Menu Selection Colour"] = Colour(0x40000000);
		colours[L"Waveform Colour"] = Colour(0xFFB0B0FF);
		colours[L"Level Dial Colour"] = Colour(0xFFB0B0FF).darker(0.25f);
		colours[L"Tick Box Colour"] = Colour(0x809A9181);

		savePreset(L"default");
	}
}

//------------------------------------------------------------------------------
ColourScheme::~ColourScheme()
{

}
