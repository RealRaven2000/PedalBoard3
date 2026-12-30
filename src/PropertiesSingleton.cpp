//	PropertiesSingleton.cpp - Because Jules changed ApplicationProperties to no
//							  longer be a singleton, and that causes big problems.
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

#include "PropertiesSingleton.h"

#include <cassert>

//------------------------------------------------------------------------------
PropertiesSingleton PropertiesSingleton::singletonInstance;

namespace
{
  constexpr auto pluginVariantBlacklistKey = "pluginVariantBlacklist";
  constexpr auto stereoPairKey = "pluginVariantStereoPairs";
  constexpr auto pluginVariantFavoritesKey = "pluginVariantFavorites";

  StringArray readPluginVariants(const char* key)
  {
    StringArray ids;
    if (auto xml = PropertiesSingleton::getInstance().getUserSettings()->getXmlValue(key))
      forEachXmlChildElementWithTagName(*xml, entry, "PLUGIN")
        ids.addIfNotAlreadyThere(entry->getStringAttribute("id"));
    return ids;
  }

  void savePluginVariants(const char* key, const char* tag, const StringArray& ids)
  {
    auto& properties = PropertiesSingleton::getInstance();
    auto* settings = properties.getUserSettings();
    if (ids.isEmpty())
      settings->removeValue(key);
    else
    {
      XmlElement xml(tag);
      for (const auto& id : ids)
        xml.createNewChildElement("PLUGIN")->setAttribute("id", id);
      settings->setValue(key, &xml);
    }
    properties.saveIfNeeded();
  }
}

//------------------------------------------------------------------------------
ApplicationProperties& PropertiesSingleton::getInstance()
{
	return *(singletonInstance.instance);
}

StringArray PropertiesSingleton::getBlacklistedPluginVariants()
{
  return readPluginVariants(pluginVariantBlacklistKey);
}

StringArray PropertiesSingleton::setPluginVariantsBlacklisted(const StringArray& pluginIds,
                                                             bool blacklisted)
{
  auto blacklistIds = getBlacklistedPluginVariants();
  for (const auto& pluginId : pluginIds)
  {
    if (blacklisted)
      blacklistIds.addIfNotAlreadyThere(pluginId);
    else
      blacklistIds.removeString(pluginId);
  }

  savePluginVariants(pluginVariantBlacklistKey, "PLUGINVARIANTBLACKLIST", blacklistIds);
  return blacklistIds;
}

bool PropertiesSingleton::prefersStereoPair(const String& pluginId)
{
  return pluginId.isNotEmpty() && readPluginVariants(stereoPairKey).contains(pluginId);
}

void PropertiesSingleton::setStereoPairPreference(const String& pluginId, bool enabled)
{
  if (pluginId.isEmpty()) return;
  auto ids = readPluginVariants(stereoPairKey);
  if (ids.contains(pluginId) == enabled) return;
  if (enabled)
    ids.add(pluginId);
  else
    ids.removeString(pluginId);
  savePluginVariants(stereoPairKey, "PLUGINVARIANTSTEREOPAIRS", ids);
}

StringArray PropertiesSingleton::getFavoritePluginVariants()
{
  return readPluginVariants(pluginVariantFavoritesKey);
}

ChangeBroadcaster& PropertiesSingleton::getFavoritePluginChanges()
{
  static ChangeBroadcaster changes;
  return changes;
}

String PropertiesSingleton::getFavoriteVariantIdentifier(const PluginDescription& plugin)
{
  // Windows may scan the same file with different path casing. Preserve the
  // format, plug-in name and UID, while normalizing only absolute file paths.
  #if JUCE_WINDOWS
  if (File::isAbsolutePath(plugin.fileOrIdentifier))
  {
    auto normalized = plugin;
    normalized.fileOrIdentifier = plugin.fileOrIdentifier.toLowerCase();
    return normalized.createIdentifierString();
  }
  #endif
  return plugin.createIdentifierString();
}

bool PropertiesSingleton::normalizeFavoritePluginVariants(const Array<PluginDescription>& plugins)
{
  const auto original = getFavoritePluginVariants();
  if (original.isEmpty()) return false;
  auto favorites = original;
  for (const auto& plugin : plugins)
  {
    const auto oldId = plugin.createIdentifierString();
    if (!original.contains(oldId)) continue;
    const auto newId = getFavoriteVariantIdentifier(plugin);
    if (newId == oldId) continue;
    favorites.removeString(oldId);
    favorites.addIfNotAlreadyThere(newId);
  }
  if (favorites == original) return false;
  savePluginVariants(pluginVariantFavoritesKey, "PLUGINVARIANTFAVORITES", favorites);
  getFavoritePluginChanges().sendChangeMessage();
  return true;
}

StringArray PropertiesSingleton::setPluginVariantFavorite(const String& pluginId, bool favorite)
{
  auto ids = getFavoritePluginVariants();
  if (ids.contains(pluginId) == favorite)
    return ids;
  if (favorite)
    ids.addIfNotAlreadyThere(pluginId);
  else
    ids.removeString(pluginId);
  savePluginVariants(pluginVariantFavoritesKey, "PLUGINVARIANTFAVORITES", ids);
  getFavoritePluginChanges().sendChangeMessage();
  return ids;
}

//------------------------------------------------------------------------------
void PropertiesSingleton::killInstance()
{
	assert(singletonInstance.instance != 0);

	if(singletonInstance.instance)
	{
		delete singletonInstance.instance;
		singletonInstance.instance = 0;
	}
}

//------------------------------------------------------------------------------
PropertiesSingleton::PropertiesSingleton():
instance(0)
{
	instance = new ApplicationProperties();
}

//------------------------------------------------------------------------------
PropertiesSingleton::~PropertiesSingleton()
{
	if(instance)
	{
		assert(1);
		delete instance;
	}
}
