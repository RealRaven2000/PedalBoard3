#pragma once

#include "../JuceLibraryCode/JuceHeader.h"

// Interactive star controls in the selector.
class FavoriteStarButton final : public Button
{
public:
  explicit FavoriteStarButton(const String& name, bool frameOnHover = false);
  void paintButton(Graphics&, bool highlighted, bool down) override;

private:
  bool frameOnHover;
};

// A passive marker for favorited graph nodes, sharing the selector's SVG glyph.
void drawFavoriteStarIndicator(Graphics&, Rectangle<float> bounds);
void drawFavoriteStarGlyph(Graphics&, Rectangle<float> bounds, bool active, Colour ink);

CallOutBox& launchPluginSelector(Array<PluginDescription> plugins,
                               Rectangle<int> screenAnchor,
                               std::function<void(const PluginDescription&)> selected,
                               std::function<void()> dismissed,
                               std::function<void()> favoritesChanged);
