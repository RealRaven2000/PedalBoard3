/*
  ==============================================================================

  This is an automatically generated file created by the Jucer!

  Creation date:  26 Nov 2011 3:32:09pm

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
#include "App.h"
#include "Images.h"
#include "FlatControls.h"
#include "LogFile.h"
#include "AboutPage.h"
#include "LogDisplay.h"
#include "TapTempoBox.h"
#include "PluginField.h"
#include "PluginSelector.h"
#include "MainTransport.h"
#include "PatchOrganiser.h"
#include "AudioSingletons.h"
#include "UserPresetWindow.h"
#include "PreferencesDialog.h"
#include "ColourSchemeEditor.h"
#include "PropertiesSingleton.h"
#include "PedalboardProcessors.h"
#include "ApplicationMappingsEditor.h"

#include <sstream>
#include <iostream>

using namespace std;
//[/Headers]

#include "MainPanel.h"


//[MiscUserDefs] You can add your own user definitions and misc code here...

//------------------------------------------------------------------------------
File MainPanel::lastDocument = File();

namespace
{
class CpuMeterSlider final : public Slider
{
public:
  CpuMeterSlider() : Slider("cpuSlider") {}

  void paint(Graphics& g) override
  {
    auto& colours = ColourScheme::getInstance().colours;
    const auto background = colours[L"Window Background"];
    const auto configured = background.overlaidWith(colours[L"CPU Meter Colour"]);
    const auto foreground = background.contrasting(configured, 0.4f);
    const auto bounds = getLocalBounds();
    g.setColour(background);
    g.fillRect(bounds);
    g.setColour(foreground);
    g.drawRect(bounds, 1);
    const auto inside = bounds.reduced(1);
    g.fillRect(inside.withWidth(roundToInt(inside.getWidth() * getValue())));
  }
};

class FlatDialogLookAndFeel : public LookAndFeel_V2
{
public:
  explicit FlatDialogLookAndFeel(ColourScheme::DialogPalette colours = {})
  {
    applyPalette(colours);
  }

  void applyPalette(const ColourScheme::DialogPalette& colours)
  {
    palette = colours;
    ink = palette.ink;
    border = palette.border;
    line = palette.line;
    accent = palette.accent;
    focus = palette.focus;
    const bool original = palette.face == ColourScheme::DialogPalette{}.face;
    const bool dark = palette.face.getPerceivedBrightness() < 0.5f;
    const auto header = original ? Colour(0xffe4eef2) : palette.section;
    headerHover = original ? Colour(0xffc4dae4) : palette.hover;
    headerSorted = original ? Colour(0xffcddfe7) : header.interpolatedWith(ink, 0.09f);
    setColour(PluginListComponent::toolbarColourId, original ? Colour(0xffd7e8ee) : palette.face);
    setColour(PluginListComponent::footerColourId, original ? Colour(0xfff2f6f7) : palette.section);
    setColour(PluginListComponent::alternateRowColourId, original ? Colour(0xfff5f8f9)
                                                               : palette.field.interpolatedWith(ink, 0.045f));
    setColour(PluginListComponent::selectedRowColourId, palette.selection);
    setColour(PluginListComponent::selectedRowEdgeColourId, accent);
    setColour(PluginListComponent::secondaryTextColourId, palette.mutedText);
    setColour(PluginListComponent::blacklistedTextColourId, dark ? Colour(0xfff29b89) : Colour(0xffa43e32));
    setColour(ListBox::backgroundColourId, palette.field);
    setColour(ListBox::textColourId, ink);
    setColour(ListBox::outlineColourId, line);
    setColour(TableHeaderComponent::backgroundColourId, header);
    setColour(TableHeaderComponent::textColourId, ink);
    setColour(TableHeaderComponent::outlineColourId, line);
    setColour(Label::textColourId, palette.mutedText);
    setColour(TextEditor::backgroundColourId, palette.field);
    setColour(TextEditor::textColourId, ink);
    setColour(TextEditor::outlineColourId, border);
    setColour(TextEditor::focusedOutlineColourId, focus);
    setColour(TextEditor::highlightColourId, palette.selection);
    setColour(TextEditor::highlightedTextColourId, ink);
    setColour(TextEditor::shadowColourId, Colours::transparentBlack);
    setColour(PopupMenu::backgroundColourId, palette.field);
    setColour(PopupMenu::textColourId, ink);
    setColour(PopupMenu::highlightedBackgroundColourId, palette.selection);
    setColour(PopupMenu::highlightedTextColourId, ink);
    setColour(PopupMenu::headerTextColourId, ink);
    setColour(TextButton::textColourOffId, original ? Colour(0xff426d81) : accent);
    setColour(TextButton::buttonColourId, header);
    setColour(CaretComponent::caretColourId, ink);
  }

  int getDefaultScrollbarWidth() override { return 11; }
  bool areScrollbarButtonsVisible() override { return false; }
  ImageEffectFilter* getScrollbarEffect() override { return nullptr; }

  void drawScrollbar(Graphics& g, ScrollBar&, int x, int y, int width, int height,
                     bool vertical, int thumbStart, int thumbSize, bool hovered, bool down) override
  {
    g.setColour(palette.scrollTrack);
    g.fillRect(x, y, width, height);
    const auto thumb = vertical ? Rectangle<int>(x, thumbStart, width, thumbSize)
                                : Rectangle<int>(thumbStart, y, thumbSize, height);
    g.setColour(hovered || down ? palette.scrollThumbActive : palette.scrollThumb);
    if (thumbSize > 4)
      g.fillRect(thumb.reduced(2));
  }

  Font getTextButtonFont(TextButton&, int) override { return Font(15.0f); }

  void drawButtonBackground(Graphics& g, Button& button, const Colour&, bool hovered, bool down) override
  {
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const auto alpha = button.isEnabled() ? 1.0f : 0.48f;
    g.setColour((hovered || down ? palette.hover : palette.field).withAlpha(alpha));
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour((button.hasKeyboardFocus(false) ? focus : hovered ? accent : border).withAlpha(alpha));
    g.drawRoundedRectangle(bounds, 4.0f, button.hasKeyboardFocus(false) ? 2.0f : 1.0f);
  }

  void drawButtonText(Graphics& g, TextButton& button, bool, bool) override
  {
    g.setColour(ink.withAlpha(button.isEnabled() ? 1.0f : 0.48f));
    g.setFont(getTextButtonFont(button, button.getHeight()));
    g.drawText(button.getButtonText(), button.getLocalBounds(), Justification::centred);
  }

  void fillTextEditorBackground(Graphics& g, int, int, TextEditor& editor) override
  {
    g.fillAll(editor.findColour(TextEditor::backgroundColourId));
  }

  void drawTextEditorOutline(Graphics& g, int width, int height, TextEditor& editor) override
  {
    const bool focused = editor.hasKeyboardFocus(true);
    g.setColour(focused ? focus : border);
    g.drawRoundedRectangle(Rectangle<float>(width, height).reduced(0.5f), 3.0f, focused ? 2.0f : 1.0f);
  }

  void drawToggleButton(Graphics& g, ToggleButton& button, bool hovered, bool down) override
  {
    const bool labelled = button.getButtonText().isNotEmpty();
    auto bounds = button.getLocalBounds().toFloat();
    auto box = Rectangle<float>(17.0f, 17.0f).withCentre({
      labelled ? bounds.getX() + 10.0f : bounds.getCentreX(), bounds.getCentreY() });
    if (button.getToggleState())
    {
      g.setColour(Colour(0xffffda80));
      g.fillRoundedRectangle(box, 2.0f);
      g.setColour(Colour(0xff634204));
      g.drawRoundedRectangle(box.reduced(0.8f), 2.0f, 1.6f);
      const auto cross = box.reduced(5.0f);
      g.setColour(Colour(0xff382500));
      g.drawLine(cross.getX(), cross.getY(), cross.getRight(), cross.getBottom(), 2.0f);
      g.drawLine(cross.getRight(), cross.getY(), cross.getX(), cross.getBottom(), 2.0f);
    }
    else
    {
      g.setColour(border);
      g.drawRoundedRectangle(box.reduced(0.5f), 2.0f, 1.0f);
    }
    if (hovered || down || button.hasKeyboardFocus(false))
    {
      g.setColour(button.hasKeyboardFocus(false) ? focus : accent);
      g.drawRoundedRectangle(box.expanded(1.0f), 3.0f, 1.0f);
    }
    if (labelled)
    {
      g.setColour(ink);
      g.setFont(Font(15.0f));
      g.drawText(button.getButtonText(), bounds.withTrimmedLeft(23.0f), Justification::centredLeft);
    }
  }

  void drawTableHeaderBackground(Graphics& g, TableHeaderComponent& header) override
  {
    g.fillAll(header.findColour(TableHeaderComponent::backgroundColourId));
    g.setColour(line);
    g.drawHorizontalLine(header.getHeight() - 1, 0.0f, float(header.getWidth()));
  }

  void drawTreeviewPlusMinusBox(Graphics& g, const Rectangle<float>& area,
                              Colour, bool isOpen, bool isMouseOver) override
  {
    const auto box = area.withSizeKeepingCentre(12.0f, 12.0f);
    g.setColour(isMouseOver ? palette.hover : palette.field);
    g.fillRoundedRectangle(box, 2.0f);
    g.setColour(border);
    g.drawRoundedRectangle(box.reduced(0.5f), 2.0f, 1.0f);
    g.setColour(ink);
    g.drawLine(box.getX() + 3.0f, box.getCentreY(), box.getRight() - 3.0f, box.getCentreY(), 1.2f);
    if (!isOpen)
      g.drawLine(box.getCentreX(), box.getY() + 3.0f, box.getCentreX(), box.getBottom() - 3.0f, 1.2f);
  }

  void drawTableHeaderColumn(Graphics& g, TableHeaderComponent& header, const String& name,
                             int columnId, int width, int height, bool hovered, bool down, int flags) override
  {
    const bool ascending = (flags & TableHeaderComponent::sortedForwards) != 0;
    const bool sorted = ascending || (flags & TableHeaderComponent::sortedBackwards) != 0;
    if (hovered || down || sorted)
      g.fillAll(hovered || down ? headerHover : headerSorted);
    g.setColour(line);
    g.drawVerticalLine(width - 1, 0.0f, float(height));
    g.drawHorizontalLine(height - 1, 0.0f, float(width));
    auto area = Rectangle<int>(width, height).reduced(4, 0);
    if (sorted)
    {
      auto arrow = area.removeFromRight(9).toFloat().withSizeKeepingCentre(8.0f, 5.0f);
      Path triangle;
      triangle.addTriangle(arrow.getX(), ascending ? arrow.getBottom() : arrow.getY(),
                           arrow.getRight(), ascending ? arrow.getBottom() : arrow.getY(),
                           arrow.getCentreX(), ascending ? arrow.getY() : arrow.getBottom());
      g.setColour(accent);
      g.fillPath(triangle);
    }
    if (columnId == PluginListComponent::favoriteColumnId)
    {
      drawFavoriteStarGlyph(g, area.toFloat().withSizeKeepingCentre(22.0f, 22.0f), false, accent);
      return;
    }
    g.setColour(header.findColour(TableHeaderComponent::textColourId));
    g.setFont(Font(13.0f));
    g.drawFittedText(name, area.reduced(4, 0), name == "BL" ? Justification::centred
                                                         : Justification::centredLeft, 1);
  }

protected:
  ColourScheme::DialogPalette palette;
  Colour ink, border, line, accent, focus, headerHover, headerSorted;
};

class AudioSettingsLookAndFeel : public FlatDialogLookAndFeel
{
public:
  AudioSettingsLookAndFeel()
    : FlatDialogLookAndFeel(ColourScheme::getInstance().getDialogPalette())
  {
    setColour(Label::textColourId, ink);
    setColour(ListBox::outlineColourId, border);
    setColour(ComboBox::backgroundColourId, palette.field);
    setColour(ComboBox::textColourId, ink);
    setColour(ComboBox::outlineColourId, border);
    setColour(ComboBox::focusedOutlineColourId, focus);
    setColour(ComboBox::arrowColourId, palette.mutedText);
  }

  Font getComboBoxFont(ComboBox&) override { return Font(15.0f); }
  Font getLabelFont(Label&) override { return Font(15.0f); }
  Font getPopupMenuFont() override { return Font(15.0f); }

  BorderSize<int> getLabelBorderSize(Label& label) override
  {
    return dynamic_cast<ComboBox*>(label.getParentComponent()) != nullptr
      ? BorderSize<int>(0) : BorderSize<int>(0, 0, 0, 8);
  }

  void positionComboBoxText(ComboBox& box, Label& label) override
  {
    label.setBounds(10, 1, jmax(0, box.getWidth() - 40), box.getHeight() - 2);
    label.setFont(getComboBoxFont(box));
    label.setMinimumHorizontalScale(1.0f);
  }

  void drawComboBox(Graphics& g, int width, int height, bool down,
                    int buttonX, int buttonY, int buttonW, int buttonH, ComboBox& box) override
  {
    const auto bounds = Rectangle<float>(float(width), float(height)).reduced(0.5f);
    const bool focused = box.hasKeyboardFocus(true);
    const float alpha = box.isEnabled() ? 1.0f : 0.5f;
    g.setColour(box.findColour(ComboBox::backgroundColourId).withAlpha(alpha));
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour((focused ? focus : down ? accent : border).withAlpha(alpha));
    g.drawRoundedRectangle(bounds, 4.0f, focused ? 2.0f : 1.0f);

    const auto arrow = Rectangle<float>(10.0f, 5.0f).withCentre({
      buttonX + buttonW * 0.5f, buttonY + buttonH * 0.5f });
    Path chevron;
    chevron.startNewSubPath(arrow.getX(), arrow.getY());
    chevron.lineTo(arrow.getCentreX(), arrow.getBottom());
    chevron.lineTo(arrow.getRight(), arrow.getY());
    g.setColour(box.findColour(ComboBox::arrowColourId).withAlpha(alpha));
    g.strokePath(chevron, PathStrokeType(1.5f, PathStrokeType::curved, PathStrokeType::rounded));
  }

  void drawTickBox(Graphics& g, Component&, float x, float y, float w, float h,
                   bool ticked, bool enabled, bool highlighted, bool down) override
  {
    const auto box = Rectangle<float>(x, y, w, h).withSizeKeepingCentre(18.0f, 18.0f);
    const float alpha = enabled ? 1.0f : 0.5f;
    g.setColour((ticked ? Colour(0xffffda80) : palette.field).withAlpha(alpha));
    g.fillRoundedRectangle(box, 2.0f);
    g.setColour((ticked ? Colour(0xff634204) : border).withAlpha(alpha));
    g.drawRoundedRectangle(box.reduced(0.8f), 2.0f, ticked ? 1.6f : 1.0f);
    if (ticked)
    {
      Path check;
      check.startNewSubPath(box.getX() + 4.0f, box.getCentreY());
      check.lineTo(box.getX() + 7.5f, box.getBottom() - 4.0f);
      check.lineTo(box.getRight() - 3.5f, box.getY() + 4.0f);
      g.setColour(Colour(0xff382500).withAlpha(alpha));
      g.strokePath(check, PathStrokeType(2.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    if (highlighted || down)
    {
      g.setColour(accent.withAlpha(alpha));
      g.drawRoundedRectangle(box.expanded(1.0f), 3.0f, 1.0f);
    }
  }

  void drawLevelMeter(Graphics& g, int width, int height, float level) override
  {
    const auto bounds = Rectangle<float>(float(width), float(height)).reduced(0.5f);
    g.setColour(palette.section);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(border);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    static constexpr uint32 fills[] = {
      0xff58b969, 0xff58b969, 0xff69bd55, 0xff7cc14b, 0xff94c549, 0xffaac946,
      0xffd6ca39, 0xffe9c33b, 0xfff0aa3c, 0xffef8b38, 0xffe75b46, 0xffd93d3b
    };
    static constexpr uint32 edges[] = {
      0xff39884a, 0xff39884a, 0xff458d39, 0xff528d35, 0xff6e9435, 0xff869735,
      0xffa69b2b, 0xffb0962d, 0xffbb7b27, 0xffb96526, 0xffac4235, 0xffa73130
    };
    constexpr int segmentCount = 12;
    const float gap = 1.5f;
    const float segmentWidth = (bounds.getWidth() - 7.0f - gap * (segmentCount - 1)) / segmentCount;
    const float segmentHeight = jmin(22.0f, bounds.getHeight() - 4.0f);
    if (segmentWidth <= 0.0f || segmentHeight <= 0.0f) return;
    const auto litCount = roundToInt(jlimit(0.0f, 1.0f, level) * segmentCount);
    for (int i = 0; i < segmentCount; ++i)
    {
      const auto segment = Rectangle<float>(bounds.getX() + 3.5f + i * (segmentWidth + gap),
        bounds.getCentreY() - segmentHeight / 2.0f, segmentWidth, segmentHeight);
      const Colour fill(fills[i]);
      const bool lit = i < litCount;
      g.setColour(lit ? fill : palette.meterUnlit.interpolatedWith(fill, 0.15f));
      g.fillRect(segment);
      g.setColour(lit ? Colour(edges[i]) : palette.meterUnlitEdge.interpolatedWith(fill, 0.3f));
      g.drawRect(segment, 0.8f);
    }
  }
};

class MiscSettingsLookAndFeel final : public AudioSettingsLookAndFeel
{
public:
  Font getLabelFont(Label& label) override { return label.getFont(); }
  BorderSize<int> getLabelBorderSize(Label&) override { return {}; }

  void drawToggleButton(Graphics& g, ToggleButton& button, bool hovered, bool down) override
  {
    auto bounds = button.getLocalBounds();
    const auto tick = bounds.removeFromLeft(24).toFloat();
    bounds.removeFromLeft(6);
    const auto enabled = button.isEnabled();
    if (enabled && hovered)
    {
      g.setColour(palette.hover);
      g.fillRoundedRectangle(button.getLocalBounds().toFloat(), 3.0f);
    }
    drawTickBox(g, button, tick.getX(), tick.getY(), tick.getWidth(), tick.getHeight(),
                button.getToggleState(), enabled, hovered || button.hasKeyboardFocus(false), down);
    g.setColour(ink.withAlpha(enabled ? 1.0f : 0.5f));
    g.setFont(Font(15.0f));
    g.drawText(button.getButtonText(), bounds, Justification::centredLeft);
  }
};

class PedalboardPluginListComponent final : public PluginListComponent
{
public:
  explicit PedalboardPluginListComponent(KnownPluginList& pluginList)
    : PluginListComponent(AudioPluginFormatManagerSingleton::getInstance(),
                          pluginList,
                          PropertiesSingleton::getInstance().getUserSettings()->getFile()
                            .getSiblingFile("RecentlyCrashedPluginsList"),
                          PropertiesSingleton::getInstance().getUserSettings()),
      listLookAndFeel(ColourScheme::getInstance().getDialogPalette()),
      blacklistedVariants(PropertiesSingleton::getBlacklistedPluginVariants())
  {
    setLookAndFeel(&listLookAndFeel);
    getTableListBox().getViewport()->setScrollBarThickness(11);
    PropertiesSingleton::normalizeFavoritePluginVariants(pluginList.getTypes());
    favorites = PropertiesSingleton::getFavoritePluginVariants();
    setPluginFlagColumn("BL", "Blacklist",
      [this](const PluginDescription& plugin)
      {
        return blacklistedVariants.contains(plugin.createIdentifierString());
      },
      [this](const PluginDescription& plugin, bool blacklisted)
      {
        blacklistedVariants = PropertiesSingleton::setPluginVariantsBlacklisted(
          { plugin.createIdentifierString() }, blacklisted);
      });
    setPluginFavoriteColumn(String::charToString(0x2606),
      [this](bool rowButton)
      {
        auto star = std::make_unique<FavoriteStarButton>(rowButton ? "Favorite" : "Favorites only (*)", rowButton);
        styleFavorite(*star);
        return star;
      },
      [this](const PluginDescription& plugin)
      {
        return favorites.contains(PropertiesSingleton::getFavoriteVariantIdentifier(plugin));
      },
      [this](const PluginDescription& plugin, bool favorite)
      {
        favorites = PropertiesSingleton::setPluginVariantFavorite(
          PropertiesSingleton::getFavoriteVariantIdentifier(plugin), favorite);
      });
  }

  ~PedalboardPluginListComponent() override { setLookAndFeel(nullptr); }

  void themeChanged()
  {
    listLookAndFeel.applyPalette(ColourScheme::getInstance().getDialogPalette());
    sendLookAndFeelChange();
    const auto refreshStars = [this](auto&& visit, Component& component) -> void
    {
      if (auto* star = dynamic_cast<FavoriteStarButton*>(&component))
        styleFavorite(*star);
      for (auto* child : component.getChildren())
        visit(visit, *child);
    };
    refreshStars(refreshStars, *this);
    repaint();
  }

  void favoritesChanged()
  {
    const auto updated = PropertiesSingleton::getFavoritePluginVariants();
    if (updated != favorites)
    {
      favorites = updated;
      refreshPluginFavorites();
    }
  }

  PopupMenu createMenuForRow(int rowNumber) override
  {
    auto menu = PluginListComponent::createMenuForRow(rowNumber);
    auto selection = getTableListBox().getSelectedRows();
    if (!selection.contains(rowNumber))
    {
      selection.clear();
      selection.addRange({ rowNumber, rowNumber + 1 });
    }

    StringArray pluginIds;
    bool canBlacklist = false;
    bool canUnblacklist = false;
    for (int i = 0; i < selection.size(); ++i)
    {
      PluginDescription plugin;
      if (!getPluginForRow(selection[i], plugin))
        continue;

      const auto pluginId = plugin.createIdentifierString();
      pluginIds.add(pluginId);
      if (blacklistedVariants.contains(pluginId))
        canUnblacklist = true;
      else
        canBlacklist = true;
    }

    if (pluginIds.isEmpty())
      return menu;

    const Component::SafePointer<PedalboardPluginListComponent> component(this);
    const auto addCommand = [&menu, &pluginIds, &component](const String& label, bool blacklist)
    {
      menu.addItem(PopupMenu::Item(label).setAction(
        [component, pluginIds, blacklist]
        {
          if (auto* list = component.getComponent())
          {
            list->blacklistedVariants = PropertiesSingleton::setPluginVariantsBlacklisted(
              pluginIds, blacklist);
            list->refreshPluginFlags();
          }
        }));
    };

    const bool multiple = pluginIds.size() > 1;
    menu.addSeparator();
    if (canBlacklist)
      addCommand(multiple ? "Blacklist selected plug-ins" : "Blacklist", true);
    if (canUnblacklist)
      addCommand(multiple ? "Remove selected plug-ins from Blacklist" : "Remove from Blacklist", false);

    return menu;
  }

private:
  void styleFavorite(FavoriteStarButton& star)
  {
    star.setColour(TextButton::textColourOffId, listLookAndFeel.findColour(TextButton::textColourOffId));
    star.setColour(TextButton::buttonColourId, listLookAndFeel.findColour(TextButton::buttonColourId));
  }

  FlatDialogLookAndFeel listLookAndFeel;
  StringArray blacklistedVariants, favorites;
};
}

//------------------------------------------------------------------------------
class PluginListWindow  : public DocumentWindow
{
public:
    PluginListWindow(KnownPluginList& knownPluginList, MainPanel *p):
    DocumentWindow("Available Plugins",
                   ColourScheme::getInstance().getDialogPalette().face,
				   DocumentWindow::minimiseButton | DocumentWindow::closeButton),
	panel(p)
    {
        setContentOwned(new PedalboardPluginListComponent(knownPluginList), true);

        setResizable(true, false);
        setResizeLimits(420, 230, 2400, 1800);
        //setTopLeftPosition(60, 60);
		centreWithSize(1050, 500);
		setUsingNativeTitleBar(true);
		//setDropShadowEnabled(false);
		getPeer()->setIcon(ImageCache::getFromMemory(Images::icon512_png,
													 Images::icon512_pngSize));

        restoreWindowStateFromString(PropertiesSingleton::getInstance().getUserSettings()->getValue("listWindowPos"));
        setVisible(true);
    }

    ~PluginListWindow()
    {
		panel->setListWindow(0);

        PropertiesSingleton::getInstance().getUserSettings()->setValue("listWindowPos", getWindowStateAsString());
    }

    void closeButtonPressed()
    {
        delete this;
    }

  void favoritesChanged()
  {
    if (auto* content = dynamic_cast<PedalboardPluginListComponent*>(getContentComponent()))
      content->favoritesChanged();
  }

  void themeChanged()
  {
    setBackgroundColour(ColourScheme::getInstance().getDialogPalette().face);
    if (auto* content = dynamic_cast<PedalboardPluginListComponent*>(getContentComponent()))
      content->themeChanged();
  }
  private:
	///	The 'parent' main panel.
	MainPanel *panel;
};
//[/MiscUserDefs]

//==============================================================================
MainPanel::MainPanel (ApplicationCommandManager *appManager)
    : FileBasedDocument(".pdl", "*.pdl", "Choose a set of patches to open...", "Choose a set of patches to save as..."),
      Thread("OSC Thread"), commandManager(appManager), currentPatch(0),
      patchLabel (0),
      prevPatch (0),
      nextPatch (0),
      patchComboBox (0),
      viewport (0),
      cpuSlider (0),
      cpuLabel (0),
      playButton (0),
      rtzButton (0),
      tempoLabel (0),
      tempoEditor (0),
      tapTempoButton (0)
{
    addAndMakeVisible (patchLabel = new Label (L"patchLabel",
                                               L"Patch:"));
    patchLabel->setFont (Font (15.0000f, Font::plain));
    patchLabel->setJustificationType (Justification::centredLeft);
    patchLabel->setEditable (false, false, false);
    patchLabel->setColour (TextEditor::textColourId, Colours::black);
    patchLabel->setColour (TextEditor::backgroundColourId, Colour (0x0));

    addAndMakeVisible (prevPatch = new FlatControlButton ("prevPatch", "Previous patch", FlatControlButton::Kind::previousPatch));
    prevPatch->addListener (this);

    addAndMakeVisible (nextPatch = new FlatControlButton ("nextPatch", "Next patch", FlatControlButton::Kind::nextPatch));
    nextPatch->addListener (this);

    addAndMakeVisible (patchComboBox = new ComboBox (L"patchComboBox"));
    patchComboBox->setEditableText (true);
    patchComboBox->setJustificationType (Justification::centredLeft);
    patchComboBox->setTextWhenNothingSelected (String());
    patchComboBox->setTextWhenNoChoicesAvailable (L"(no choices)");
    patchComboBox->addItem (L"1 - <untitled>", 1);
    patchComboBox->addItem (L"<new patch>", 2);
    patchComboBox->addListener (this);

    addAndMakeVisible (viewport = new Viewport (L"new viewport"));
    viewport->setScrollBarThickness(11);
    viewport->getHorizontalScrollBar().setAutoHide(true);
    viewport->getVerticalScrollBar().setAutoHide(true);

    addAndMakeVisible (cpuSlider = new CpuMeterSlider());
    cpuSlider->setRange (0, 1, 0);
    cpuSlider->setSliderStyle (Slider::LinearBar);
    cpuSlider->setTextBoxStyle (Slider::NoTextBox, true, 80, 20);
    cpuSlider->addListener (this);

    addAndMakeVisible (cpuLabel = new Label (L"cpuLabel",
                                             L"CPU Usage:"));
    cpuLabel->setFont (Font (15.0000f, Font::plain));
    cpuLabel->setJustificationType (Justification::centredLeft);
    cpuLabel->setEditable (false, false, false);
    cpuLabel->setColour (TextEditor::textColourId, Colours::black);
    cpuLabel->setColour (TextEditor::backgroundColourId, Colour (0x0));

    addAndMakeVisible (playButton = new FlatControlButton ("playButton", "Play (main transport)", FlatControlButton::Kind::play));
    playButton->setName (L"playButton");

    addAndMakeVisible (rtzButton = new FlatControlButton ("rtzButton", "Return to zero (main transport)", FlatControlButton::Kind::returnToZero));
    rtzButton->setName (L"rtzButton");

    addAndMakeVisible (tempoLabel = new Label (L"tempoLabel",
                                               L"Tempo:"));
    tempoLabel->setFont (Font (15.0000f, Font::plain));
    tempoLabel->setJustificationType (Justification::centredLeft);
    tempoLabel->setEditable (false, false, false);
    tempoLabel->setColour (TextEditor::textColourId, Colours::black);
    tempoLabel->setColour (TextEditor::backgroundColourId, Colour (0x0));

    addAndMakeVisible (tempoEditor = new TextEditor (L"tempoEditor"));
    tempoEditor->setMultiLine (false);
    tempoEditor->setReturnKeyStartsNewLine (false);
    tempoEditor->setReadOnly (false);
    tempoEditor->setScrollbarsShown (false);
    tempoEditor->setCaretVisible (true);
    tempoEditor->setPopupMenuEnabled (true);
    tempoEditor->setFont (Font(14.0f, Font::bold));
    tempoEditor->setBorder(BorderSize<int>(1));
    tempoEditor->setIndents(1, 1);
    tempoEditor->setJustification(Justification::centred);
    tempoEditor->setText (L"120.00");

    addAndMakeVisible (tapTempoButton = new FlatControlButton ("tapTempoButton", "Tap tempo", FlatControlButton::Kind::tapTempo));
    tapTempoButton->setName (L"tapTempoButton");


    //[UserPreSize]

	//Logger::setCurrentLogger(this);


	patches.add(0);

	programChangePatch = currentPatch;
	lastCombo = 1;

	listWindow = 0;

	doNotSaveNextPatch = false;

	lastTempoTicks = 0;

	prevPatch->setTooltip(L"Previous patch");
	nextPatch->setTooltip(L"Next patch");
	playButton->setTooltip(L"Play (main transport)");
	rtzButton->setTooltip(L"Return to zero (main transport)");
	tapTempoButton->setTooltip(L"Tap tempo");

	//So the user can't drag the cpu meter.
	cpuSlider->setInterceptsMouseClicks(false, true);
	playButton->addListener(this);
	rtzButton->addListener(this);

	MainTransport::getInstance()->registerTransport(this);

	tempoEditor->addListener(this);
	tempoEditor->setInputRestrictions(0, L"0123456789.");

	tapTempoButton->addListener(this);

	//Setup the soundcard.
	String tempstr;
	auto savedAudioState = PropertiesSingleton::getInstance().getUserSettings()->getXmlValue("audioDeviceState");
    tempstr = deviceManager.initialise(2, 2, savedAudioState.get(), true);

	//Load the plugin list.
	auto savedPluginList = PropertiesSingleton::getInstance().getUserSettings()->getXmlValue("pluginList");
    if (savedPluginList != 0)
    {
        pluginList.recreateFromXml(*savedPluginList);
    }
	{
		LevelProcessor lev;
		FilePlayerProcessor fPlay;
		OutputToggleProcessor toggle;
		VuMeterProcessor vuMeter;
		RecorderProcessor recorder;
		MetronomeProcessor metronome;
		LooperProcessor looper;
		PluginDescription desc;

		lev.fillInPluginDescription(desc);
		pluginList.addType(desc);

		fPlay.fillInPluginDescription(desc);
		pluginList.addType(desc);

		toggle.fillInPluginDescription(desc);
		pluginList.addType(desc);

		vuMeter.fillInPluginDescription(desc);
		pluginList.addType(desc);

		recorder.fillInPluginDescription(desc);
		pluginList.addType(desc);

		metronome.fillInPluginDescription(desc);
		pluginList.addType(desc);

		looper.fillInPluginDescription(desc);
		pluginList.addType(desc);
	}
	pluginList.addChangeListener(this);
  PropertiesSingleton::getFavoritePluginChanges().addChangeListener(this);

	pluginList.sort(KnownPluginList::sortAlphabetically, true);

	//Setup the signal path to connect it to the soundcard.
	graphPlayer.setProcessor(&signalPath.getGraph());
	deviceManager.addAudioCallback(&graphPlayer);

	//Setup midi.
	{
		int i;
		StringArray midiDevices = MidiInput::getDevices();

		for(i=0;i<midiDevices.size();++i)
			deviceManager.addMidiInputCallback(midiDevices[i], &graphPlayer);
	}

	//Setup the PluginField.
	PluginField *field = new PluginField(&signalPath,
										 &pluginList,
										 commandManager);
	field->addChangeListener(this);
	viewport->setViewedComponent(field);
	viewport->setWantsKeyboardFocus(false);

	patchComboBox->setSelectedId(1);

	//Setup the socket.
	{
		String port, address;

		port = PropertiesSingleton::getInstance().getUserSettings()->getValue("OSCPort", "5678");
		if(port == "")
			port = "5678";
		address = PropertiesSingleton::getInstance().getUserSettings()->getValue("OSCMulticastAddress");

		if(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("OscInput", "1"))
		{
			sock.setPort((int16_t)port.getIntValue());
			sock.setMulticastGroup(std::string(address.toUTF8()));
			sock.bindSocket();
			startThread();
		}
	}

	savePatch();

	//Necessary?
    Process::setPriority(Process::HighPriority);

	//Used to ensure we get MidiAppMapping events even when the window's not
	//focused.
	appManager->setFirstCommandTarget(this);

    //[/UserPreSize]

    setSize (1024, 570);


    //[Constructor] You can add your own custom stuff here..

	//Setup the program change warning.
	warningBox = new CallOutBox(warningText, patchComboBox->getBounds(), this);
	warningBox->setVisible(false);

	//Start timers.
	startTimer(CpuTimer, 100);
	startTimer(MidiAppTimer, 30);

	//To load the default patch.
	{
		File defaultPatch = JuceHelperStuff::getAppDataFolder().getChildFile("default.pdl");

		if(defaultPatch.existsAsFile())
			commandManager->invokeDirectly(FileNew, true);
	}
    //[/Constructor]
}

MainPanel::~MainPanel()
{
    //[Destructor_pre]. You can add your own custom destruction code here..
  PropertiesSingleton::getFavoritePluginChanges().removeChangeListener(this);

	int i;
	StringArray midiDevices = MidiInput::getDevices();

	//Logger::setCurrentLogger(0);

	signalThreadShouldExit();

	//deviceManager.setAudioCallback(0);
	deviceManager.removeAudioCallback(&graphPlayer);
	for(i=0;i<midiDevices.size();++i)
		deviceManager.removeMidiInputCallback(midiDevices[i], &graphPlayer);
    graphPlayer.setProcessor(0);
    signalPath.clear(false, false, false);

	if(listWindow)
		delete listWindow;

	for(i=0;i<patches.size();++i)
		delete patches[i];
    //[/Destructor_pre]

    deleteAndZero (patchLabel);
    deleteAndZero (prevPatch);
    deleteAndZero (nextPatch);
    deleteAndZero (patchComboBox);
    deleteAndZero (viewport);
    deleteAndZero (cpuSlider);
    deleteAndZero (cpuLabel);
    deleteAndZero (playButton);
    deleteAndZero (rtzButton);
    deleteAndZero (tempoLabel);
    deleteAndZero (tempoEditor);
    deleteAndZero (tapTempoButton);


    //[Destructor]. You can add your own custom destruction code here..

	MainTransport::getInstance()->unregisterTransport(this);
	if(LogFile::getInstance().getIsLogging())
		LogFile::getInstance().stop();

    //[/Destructor]
}

//==============================================================================
void MainPanel::paint (Graphics& g)
{
    //[UserPrePaint] Add your own custom painting code here..
    const auto fieldColour = ColourScheme::getInstance().colours[L"Field Background"];
    viewport->getHorizontalScrollBar().setColour(ScrollBar::backgroundColourId, fieldColour);
    viewport->getVerticalScrollBar().setColour(ScrollBar::backgroundColourId, fieldColour);

    //[/UserPrePaint]

    g.fillAll (Colour (0xffeeece1));

    //[UserPaint] Add your own custom painting code here..

	g.fillAll(ColourScheme::getInstance().colours[L"Window Background"]);

    //[/UserPaint]
}

void MainPanel::resized()
{
    const auto toolbarY = getHeight() - 33;
    patchLabel->setBounds (8, toolbarY, 48, 24);
    patchComboBox->setBounds (56, toolbarY, 160, 24);
    prevPatch->setBounds (222, toolbarY, 24, 24);
    nextPatch->setBounds (248, toolbarY, 24, 24);
    viewport->setBounds (0, 0, getWidth() - 0, getHeight() - 40);
    const auto transportX = jmax(429, getWidth() / 2 - 32);
    tempoLabel->setBounds (transportX - 151, toolbarY, 58, 24);
    tempoEditor->setBounds (transportX - 93, toolbarY, 70, 24);
    tapTempoButton->setBounds (transportX - 20, toolbarY + 4, 10, 16);
    rtzButton->setBounds (transportX, toolbarY - 4, 32, 32);
    playButton->setBounds (transportX + 34, toolbarY - 4, 32, 32);
    const auto meterWidth = jlimit(0, 150, getWidth() - transportX - 160);
    cpuSlider->setBounds (getWidth() - meterWidth - 6, toolbarY, meterWidth, 24);
    cpuLabel->setBounds (getWidth() - meterWidth - 86, toolbarY, 78, 24);
    cpuSlider->setVisible(meterWidth > 0);
    cpuLabel->setVisible(meterWidth > 0);
    //[UserResized] Add your own custom resize handling here..

    if (auto* field = dynamic_cast<PluginField*>(viewport->getViewedComponent()))
      field->resizeToFitPlugins();

    //[/UserResized]
}

void MainPanel::buttonClicked (Button* buttonThatWasClicked)
{
    //[UserbuttonClicked_Pre]
    //[/UserbuttonClicked_Pre]

    if (buttonThatWasClicked == prevPatch)
    {
        //[UserButtonCode_prevPatch] -- add your button handler code here..
		commandManager->invokeDirectly(PatchPrevPatch, true);
        //[/UserButtonCode_prevPatch]
    }
    else if (buttonThatWasClicked == nextPatch)
    {
        //[UserButtonCode_nextPatch] -- add your button handler code here..
        /*if(patchComboBox->getSelectedItemIndex() < (patchComboBox->getNumItems()-2))
        	patchComboBox->setSelectedItemIndex(patchComboBox->getSelectedItemIndex()+1);*/
		commandManager->invokeDirectly(PatchNextPatch, true);
        //[/UserButtonCode_nextPatch]
    }

    //[UserbuttonClicked_Post]

	else if(buttonThatWasClicked == playButton)
		commandManager->invokeDirectly(TransportPlay, true);
	else if(buttonThatWasClicked == rtzButton)
		commandManager->invokeDirectly(TransportRtz, true);
	else if(buttonThatWasClicked == tapTempoButton)
	{
		PluginField *pluginField = dynamic_cast<PluginField *>(viewport->getViewedComponent());
		TapTempoBox tempoBox(pluginField, tempoEditor);

		CallOutBox callout(tempoBox, tapTempoButton->getBounds(), this);
		callout.runModalLoop();
	}

    //[/UserbuttonClicked_Post]
}

void MainPanel::comboBoxChanged (ComboBox* comboBoxThatHasChanged)
{
    //[UsercomboBoxChanged_Pre]
    //[/UsercomboBoxChanged_Pre]

    if (comboBoxThatHasChanged == patchComboBox)
    {
        //[UserComboBoxCode_patchComboBox] -- add your combo box handling code here..

		//Add a new patch.
		if(patchComboBox->getSelectedItemIndex() == (patchComboBox->getNumItems()-1))
		{
			String tempstr;

			//Save current patch.
			savePatch();

			//Setup the new ComboBox stuff.
			tempstr << patchComboBox->getNumItems() << " - <untitled>";
			patchComboBox->changeItemText(patchComboBox->getNumItems(),
										  tempstr);
			patchComboBox->addItem("<new patch>", patchComboBox->getNumItems()+1);
			patches.add(0);

			//Make the new patch the current patch, clear it to the default
			//state.
			patchComboBox->setSelectedId(patchComboBox->getNumItems()-1, false);
			switchPatch(patchComboBox->getNumItems()-2);
			savePatch();

			changed();
		}
		//Update the patch text if the user's changed it.
		else if(patchComboBox->getSelectedItemIndex() == -1)
		{
		    patchComboBox->changeItemText(lastCombo,
		    							  patchComboBox->getText());
			patches[currentPatch]->setAttribute("name", patchComboBox->getText());

			changed();
		}
		//Switch to the new patch.
		else
		{
			switchPatch(patchComboBox->getSelectedItemIndex());
		}

		lastCombo = patchComboBox->getSelectedId();

        //[/UserComboBoxCode_patchComboBox]
    }

    //[UsercomboBoxChanged_Post]
    //[/UsercomboBoxChanged_Post]
}

void MainPanel::sliderValueChanged (Slider* sliderThatWasMoved)
{
    //[UsersliderValueChanged_Pre]
    //[/UsersliderValueChanged_Pre]

    if (sliderThatWasMoved == cpuSlider)
    {
        //[UserSliderCode_cpuSlider] -- add your slider handling code here..
        //[/UserSliderCode_cpuSlider]
    }

    //[UsersliderValueChanged_Post]
    //[/UsersliderValueChanged_Post]
}



//[MiscUserCode] You can add your own definitions of your custom methods or any other code here...

//------------------------------------------------------------------------------
#include "LayoutIcons.h"

PopupMenu MainPanel::layoutMenu()
{
  PopupMenu menu;
  auto* field = layoutField();
  const int count = field ? field->selectedPluginCount() : 0;
  for (int i = 0; i < PluginField::actionCount; ++i)
  {
    if (i == PluginField::topEdge || i == PluginField::horizontalGaps) menu.addSeparator();
    menu.addItem(LayoutIcons::firstId + i, LayoutIcons::names[i],
                 count >= (i >= PluginField::horizontalGaps ? 3 : 2));
  }
  return menu;
}

StringArray MainPanel::getMenuBarNames()
{
	StringArray retval;

	retval.add(L"File");
	retval.add(L"Edit");
	retval.add(L"Options");
	retval.add(L"Help");

	return retval;
}

//------------------------------------------------------------------------------
PopupMenu MainPanel::getMenuForIndex(int topLevelMenuIndex,
									 const String &menuName)
{
	PopupMenu retval;

	if(menuName == L"File")
	{
		retval.addCommandItem(commandManager, FileNew);
		retval.addCommandItem(commandManager, FileOpen);
		retval.addSeparator();
		retval.addCommandItem(commandManager, FileSave);
		retval.addCommandItem(commandManager, FileSaveAs);
		retval.addSeparator();
		retval.addCommandItem(commandManager, FileSaveAsDefault);
		retval.addCommandItem(commandManager, FileResetDefault);
		retval.addSeparator();
		retval.addCommandItem(commandManager, FileExit);
	}
	else if(menuName == L"Edit")
	{
		retval.addItem(LayoutIcons::undoId, "Undo Layout", layoutField() && layoutField()->canUndoLayout());
    retval.addSubMenu("Layout", layoutMenu());
    retval.addSeparator();
    retval.addCommandItem(commandManager, EditDeleteConnection);
		retval.addSeparator();
		retval.addCommandItem(commandManager, EditOrganisePatches);
		retval.addCommandItem(commandManager, EditUserPresetManagement);
	}
	else if(menuName == L"Options")
	{
		retval.addCommandItem(commandManager, OptionsAudio);
		retval.addCommandItem(commandManager, OptionsPluginList);
		retval.addCommandItem(commandManager, OptionsPreferences);
		retval.addCommandItem(commandManager, OptionsColourSchemes);
		retval.addSeparator();
		retval.addCommandItem(commandManager, OptionsKeyMappings);
	}
	else if(menuName == L"Help")
	{
		retval.addCommandItem(commandManager, HelpDocumentation);
		retval.addCommandItem(commandManager, HelpLog);
		retval.addSeparator();
		retval.addCommandItem(commandManager, HelpAbout);
	}

	return retval;
}

//------------------------------------------------------------------------------
void MainPanel::menuItemSelected(int menuItemID, int topLevelMenuIndex)
{
  if (auto* field = layoutField())
  {
    if (menuItemID == LayoutIcons::undoId) field->undoLayout();
    else if (menuItemID >= LayoutIcons::firstId && menuItemID < LayoutIcons::firstId + PluginField::actionCount)
      field->applyLayout(menuItemID - LayoutIcons::firstId);
  }

}

//------------------------------------------------------------------------------
ApplicationCommandTarget *MainPanel::getNextCommandTarget()
{
	return findFirstTargetParentComponent();
}

//------------------------------------------------------------------------------
void MainPanel::getAllCommands(Array<CommandID> &commands)
{
	const CommandID ids[] = { FileNew,
							  FileOpen,
							  FileSave,
							  FileSaveAs,
							  FileSaveAsDefault,
							  FileResetDefault,
							  FileExit,
							  EditDeleteConnection,
							  EditOrganisePatches,
							  EditUserPresetManagement,
							  OptionsPreferences,
							  OptionsAudio,
							  OptionsPluginList,
							  OptionsColourSchemes,
							  OptionsKeyMappings,
							  HelpAbout,
							  HelpDocumentation,
							  HelpLog,
							  PatchNextPatch,
							  PatchPrevPatch,
							  TransportPlay,
							  TransportRtz,
							  TransportTapTempo
							};
	commands.addArray(ids, numElementsInArray(ids));
}

//------------------------------------------------------------------------------
void MainPanel::getCommandInfo(const CommandID commandID,
							   ApplicationCommandInfo &result)
{
	const String fileCategory(L"File");
	const String editCategory(L"Edit");
	const String optionsCategory(L"Options");
	const String helpCategory(L"Help");
	const String patchCategory(L"Patch");
	const String transportCategory(L"Main Transport");

	switch(commandID)
	{
		case FileNew:
			result.setInfo(L"New",
						   L"Creates a new pedalboard file to work from.",
						   fileCategory,
						   0);
			result.addDefaultKeypress(L'n', ModifierKeys::commandModifier);
			break;
		case FileOpen:
			result.setInfo(L"Open...",
						   L"Opens an existing pedalboard file from disk.",
						   fileCategory,
						   0);
			result.addDefaultKeypress(L'o', ModifierKeys::commandModifier);
			break;
		case FileSave:
			result.setInfo(L"Save",
						   L"Saves the current pedalboard file to disk.",
						   fileCategory,
						   0);
			result.addDefaultKeypress(L's', ModifierKeys::commandModifier);
			break;
		case FileSaveAs:
			result.setInfo(L"Save As...",
						   L"Saves the current pedalboard file to a new file on disk.",
						   fileCategory,
						   0);
			result.addDefaultKeypress(L's', ModifierKeys::commandModifier|ModifierKeys::shiftModifier);
			break;
		case FileSaveAsDefault:
			result.setInfo(L"Save As Default",
						   L"Saves the current pedalboard file as the default file to load.",
						   fileCategory,
						   0);
			break;
		case FileResetDefault:
			result.setInfo(L"Clear Default Board...",
						   L"Back up the default board and start with an empty board next time.",
						   fileCategory,
						   0);
			break;
		case FileExit:
			result.setInfo(L"Exit",
						   L"Quits the program.",
						   fileCategory,
						   0);
			break;
		case EditDeleteConnection:
			result.setInfo(L"Delete selected connection(s)",
						   L"Deletes the selected connection(s).",
						   editCategory,
						   0);
			result.addDefaultKeypress(KeyPress::deleteKey, ModifierKeys());
			result.addDefaultKeypress(KeyPress::backspaceKey, ModifierKeys());
			break;
		case EditOrganisePatches:
			result.setInfo(L"Organise patches",
						   L"Opens the patch organiser.",
						   editCategory,
						   0);
			break;
		case EditUserPresetManagement:
			result.setInfo(L"User Preset Management",
						   L"Opens the user preset managemet window.",
						   editCategory,
						   0);
			break;
		case OptionsPreferences:
			result.setInfo(L"Misc Settings",
						   L"Displays miscellaneous settings.",
						   optionsCategory,
						   0);
			break;
		case OptionsAudio:
			result.setInfo(L"Audio Settings",
						   L"Displays soundcard settings.",
						   optionsCategory,
						   0);
			break;
		case OptionsPluginList:
			result.setInfo(L"Plugin List",
						   L"Options to scan and remove plugins.",
						   optionsCategory,
						   0);
			break;
		case OptionsColourSchemes:
			result.setInfo(L"Colour Schemes",
						   L"Load and edit alternate colour schemes.",
						   optionsCategory,
						   0);
			break;
		case OptionsKeyMappings:
			result.setInfo(L"Application Mappings",
						   L"Change the application mappings.",
						   optionsCategory,
						   0);
			break;
		case HelpDocumentation:
			result.setInfo(L"Documentation",
						   L"Loads the documentation in your default browser.",
						   helpCategory,
						   0);
			result.addDefaultKeypress(KeyPress::F1Key, ModifierKeys());
			break;
		case HelpLog:
			result.setInfo(L"Event Log",
						   L"Displays an event log for the program.",
						   helpCategory,
						   0);
			break;
		case HelpAbout:
			result.setInfo(L"About",
						   L"Shows some details about the program.",
						   helpCategory,
						   0);
			break;
		case PatchNextPatch:
			result.setInfo(L"Next Patch",
						   L"Switches to the next patch.",
						   patchCategory,
						   0);
			break;
		case PatchPrevPatch:
			result.setInfo(L"Previous Patch",
						   L"Switches to the previous patch.",
						   patchCategory,
						   0);
			break;
		case TransportPlay:
			result.setInfo(L"Play/Pause",
						   L"Plays/pauses the main transport.",
						   transportCategory,
						   0);
			result.addDefaultKeypress(KeyPress::spaceKey, ModifierKeys());
			break;
		case TransportRtz:
			result.setInfo(L"Return to Zero",
						   L"Returns the main transport to the zero position.",
						   transportCategory,
						   0);
			break;
		case TransportTapTempo:
			result.setInfo(L"Tap Tempo",
						   L"Used to set the tempo by 'tapping'.",
						   transportCategory,
						   0);
			break;
	}
}

//------------------------------------------------------------------------------
bool MainPanel::perform(const InvocationInfo &info)
{
	int i;
	PluginField *field = (PluginField *)viewport->getViewedComponent();

	switch(info.commandID)
	{
		case FileNew:
			{
				File defaultFile = JuceHelperStuff::getAppDataFolder().getChildFile("default.pdl");

				//Delete all the patches.
				for(i=0;i<patches.size();++i)
					delete patches[i];
				patches.clear();

				//Clear the PluginField.
				if(defaultFile.existsAsFile())
					loadDocument(defaultFile);
				else
				{
					field->clear();

					//Load the default patch into patches.
					patches.add(field->getXml());

					patchComboBox->clear(true);
					patchComboBox->addItem("1 - <untitled>", 1);
					patchComboBox->addItem("<new patch>", 2);
					patchComboBox->setSelectedId(1, true);
					currentPatch = 0;

					changed();

					int temp;

					temp = patches.size();

					field->clearDoubleClickMessage();
				}
			}
			break;
		case FileOpen:
			loadFromUserSpecifiedFile(true);
			field->clearDoubleClickMessage();
			break;
		case FileSave:
			save(true, true);
			break;
		case FileSaveAs:
			saveAsInteractive(true);
			break;
		case FileSaveAsDefault:
			{
				File defaultFile = JuceHelperStuff::getAppDataFolder().getChildFile("default.pdl");

				const auto saved = saveDocument(defaultFile);
        if (saved.failed())
          AlertWindow::showMessageBox(AlertWindow::WarningIcon, "Could not save default board",
                                      saved.getErrorMessage());
			}
			break;
		case FileResetDefault:
      {
        const auto folder = JuceHelperStuff::getAppDataFolder();
        const auto startup = folder.getChildFile("default.pdl");
        if (!startup.existsAsFile())
        {
          AlertWindow::showMessageBox(AlertWindow::InfoIcon, "No default board",
                                      "There is no saved default board to clear.");
          break;
        }

        const auto backup = folder.getNonexistentChildFile("Default board backup", ".pdl");
        const auto warning = "Use this if you want to start from scratch next time you run PedalBoard. "
                             "To first save your current setup, choose \"File >> Save As...\".\n\n"
                             "Planned backup location:\n" + folder.getFullPathName()
                             + "\n\nOpen your saved file to restore your setup. "
                               "You can choose Save As Default at any time.";
        if (!AlertWindow::showOkCancelBox(AlertWindow::WarningIcon, "Clear default board?",
                                         warning, "Clear Default Board", "Cancel"))
          break;

        if (!startup.moveFileTo(backup))
          AlertWindow::showMessageBox(AlertWindow::WarningIcon, "Could not move default board",
                                      "Check the default board at " + startup.getFullPathName());
      }
			break;
		case FileExit:
			((App *)JUCEApplication::getInstance())->getWindow()->closeButtonPressed();
			break;
		case EditDeleteConnection:
			field->deleteConnection();
			changed();
			break;
		case EditOrganisePatches:
			//Save the current patch.
			{
				XmlElement *patch = field->getXml();

				patch->setAttribute("name", patchComboBox->getItemText(lastCombo-1));

				delete patches[currentPatch];
				patches.set(currentPatch, patch);
			}
			//Open the organiser.
			{
				PatchOrganiser patchOrganiser(this, patches);

				patchOrganiser.setSize(400, 300);

				JuceHelperStuff::showModalDialog(L"Patch Organiser",
												 &patchOrganiser,
												 0,
												 ColourScheme::getInstance().colours[L"Window Background"],
												 true,
												 true);
			}
			break;
		case EditUserPresetManagement:
			//Open the preset window.
			{
				FlatDialogLookAndFeel presetLookAndFeel(ColourScheme::getInstance().getDialogPalette());
				UserPresetWindow win(&pluginList);
				win.setLookAndFeel(&presetLookAndFeel);

				win.setSize(400, 300);

				JuceHelperStuff::showModalDialog(L"User Preset Management",
												 &win,
												 this,
												 ColourScheme::getInstance().getDialogPalette().face,
												 true,
												 true);
				win.setLookAndFeel(nullptr);
			}
			break;
		case OptionsPreferences:
			{
				MiscSettingsLookAndFeel settingsLookAndFeel;
				String tempstr;
				tempstr << sock.getPort();
				PreferencesDialog dlg(this, tempstr, sock.getMulticastGroup().c_str());
				dlg.setLookAndFeel(&settingsLookAndFeel);

				JuceHelperStuff::showModalDialog(L"Misc Settings",
												 &dlg,
												 this,
												 ColourScheme::getInstance().getDialogPalette().face,
												 true,
												 false);
				dlg.setLookAndFeel(nullptr);
			}
			break;
		case OptionsAudio:
			{
        AudioSettingsLookAndFeel audioLookAndFeel;
				AudioDeviceSelectorComponent win(deviceManager,
												 1,
												 16,
												 1,
												 16,
												 true,
												 false,
												 false,
												 false);
        win.setLookAndFeel(&audioLookAndFeel);
        win.setItemHeight(33);
        auto* settings = PropertiesSingleton::getInstance().getUserSettings();
        const int savedWidth = settings->getIntValue("audioSettingsWidth");
        const int preferredWidth = savedWidth > 0 ? savedWidth : win.getPreferredWidth();
        const auto* display = Desktop::getInstance().getDisplays().getDisplayForPoint(getScreenBounds().getCentre());
        const int maximumWidth = display != nullptr ? jmax(1, display->userArea.getWidth() - 40) : preferredWidth;
        const int dialogWidth = jlimit(1, maximumWidth, preferredWidth);
        win.setSize(dialogWidth, 520);

				savePatch();

				JuceHelperStuff::showModalDialog(L"Audio Settings",
												 &win,
												 this,
												 ColourScheme::getInstance().getDialogPalette().face,
												 true,
												 true);
        if (win.getWidth() > 0 && win.getWidth() != dialogWidth)
        {
          settings->setValue("audioSettingsWidth", win.getWidth());
          PropertiesSingleton::getInstance().saveIfNeeded();
        }
				switchPatch(patchComboBox->getSelectedId()-1, false, true);

				auto audioState = deviceManager.createStateXml();
				if(audioState)
				{
					PropertiesSingleton::getInstance().getUserSettings()->setValue("audioDeviceState", audioState.get());
				}
			}
			break;
		case OptionsPluginList:
      if (listWindow == nullptr)
        listWindow = new PluginListWindow(pluginList, this);
      listWindow->toFront(true);
			break;
		case OptionsColourSchemes:
			{
				ColourSchemeEditor *dlg = new ColourSchemeEditor();

				dlg->addChangeListener(this);

				JuceHelperStuff::showNonModalDialog(L"Colour Schemes",
													dlg,
													this,
													ColourScheme::getInstance().getDialogPalette().face,
													true,
                          true, false, false, [dlg] { return dlg->confirmClose(); });
			}
			break;
		case OptionsKeyMappings:
			{
				StupidWindow *win = (StupidWindow *)getParentComponent();
				ApplicationMappingsEditor editor(win->getAppManager(),
												 field->getMidiManager(),
												 field->getOscManager());

				editor.setSize(414, 524);
				JuceHelperStuff::showModalDialog("Application Mappings",
												 &editor,
												 this,
												 ColourScheme::getInstance().colours[L"Window Background"],
												 false,
												 true);
			}
			break;
		case HelpAbout:
			{
				AboutPage dlg;

				JuceHelperStuff::showModalDialog(L"About",
												 &dlg,
												 0,
												 ColourScheme::getInstance().colours[L"Window Background"],
												 true,
												 false);
			}
			break;
		case HelpDocumentation:
			{
#ifdef WIN32
				File docDir(File::getSpecialLocation(File::currentApplicationFile).getParentDirectory().getChildFile("documentation"));
#elif defined(LINUX)

#elif defined(__APPLE__)
				File docDir(File::getSpecialLocation(File::currentApplicationFile).getChildFile("Contents").getChildFile("Resources").getChildFile("documentation"));
#endif
				File docIndex(docDir.getChildFile("index.html"));

				if(docIndex.existsAsFile())
				{
					URL docUrl(docDir.getChildFile("index.html").getFullPathName());

					docUrl.launchInDefaultBrowser();
				}
				else
				{
					AlertWindow::showMessageBox(AlertWindow::WarningIcon,
													 "Documentation Missing",
													 "Could not find documentation/index.html");
				}
			}
			break;
		case HelpLog:
			{
				LogDisplay *dlg = new LogDisplay();

				dlg->setSize(600, 400);

				JuceHelperStuff::showNonModalDialog(L"Event Log",
													dlg,
													0,
													ColourScheme::getInstance().colours[L"Window Background"],
													true,
													true,
													false,
													true);
			}
			break;
		case PatchNextPatch:
			if(patchComboBox->getSelectedItemIndex() < (patchComboBox->getNumItems()-2))
        		patchComboBox->setSelectedItemIndex(patchComboBox->getSelectedItemIndex()+1);
			else if(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("LoopPatches", true))
        		patchComboBox->setSelectedItemIndex(0);
			field->clearDoubleClickMessage();
			break;
		case PatchPrevPatch:
			if(patchComboBox->getSelectedItemIndex() > 0)
        		patchComboBox->setSelectedItemIndex(patchComboBox->getSelectedItemIndex()-1);
			else if(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("LoopPatches", true))
				patchComboBox->setSelectedItemIndex(patchComboBox->getNumItems()-2);
			field->clearDoubleClickMessage();
			break;
		case TransportPlay:
			MainTransport::getInstance()->toggleState();
			break;
		case TransportRtz:
			MainTransport::getInstance()->setReturnToZero();
			break;
		case TransportTapTempo:
			{
				int64 delta;
				double tempo;
				double seconds;
				std::wstringstream converterString;
				int64 ticks = Time::getHighResolutionTicks();

				if(lastTempoTicks > 0)
				{
					delta = ticks - lastTempoTicks;

					seconds = Time::highResolutionTicksToSeconds(delta);
					if(seconds > 0.0)
					{
						tempo = (1.0f/seconds) * 60.0;
						field->setTempo(tempo);

						converterString.precision(2);
						converterString.fill(L'0');
						converterString << std::fixed << tempo;
						tempoEditor->setText(converterString.str().c_str(), false);
					}
				}
				lastTempoTicks = ticks;
			}
			break;
	}
	return true;
}

//------------------------------------------------------------------------------
void MainPanel::setCommandManager(ApplicationCommandManager *manager)
{
	commandManager = manager;
}

//------------------------------------------------------------------------------
void MainPanel::invokeCommandFromOtherThread(CommandID commandID)
{
	midiAppFifo.writeID(commandID);
}

//------------------------------------------------------------------------------
void MainPanel::updateTempoFromOtherThread(double tempo)
{
	midiAppFifo.writeTempo(tempo);
}

//------------------------------------------------------------------------------
void MainPanel::switchPatch(int newPatch, bool savePrev, bool reloadPatch)
{
	if(doNotSaveNextPatch)
	{
		savePrev = false;
		doNotSaveNextPatch = false;
	}

	if(((newPatch != currentPatch) && !reloadPatch) || !savePrev)
	{
		PluginField *field = ((PluginField *)viewport->getViewedComponent());
		XmlElement *patch = 0;

		if(savePrev)
		{
			patch = field->getXml();

			patch->setAttribute("name", patchComboBox->getItemText(lastCombo-1));
		}

		if((newPatch > -1) && (newPatch < patches.size()))
		{
			//Save current patch.
			if(patch)
			{
				delete patches[currentPatch];
				patches.set(currentPatch, patch);
			}

			//Load new patch if it exists.
			currentPatch = newPatch;
			programChangePatch = currentPatch;
			patch = patches[currentPatch];
			if(patch)
			{
				//patchComboBox->setText(patch->getStringAttribute("name"), true);
				//field->loadFromXml(patch->getChildByName("FILTERGRAPH"));
				field->loadFromXml(patch);
				field->clearDoubleClickMessage();

				tempoEditor->setText(String(field->getTempo(), 2), false);
			}
			else
			{
				String tempstr;

				field->clear();
				patch = field->getXml();

				tempstr << (currentPatch+1) << " - <untitled>";
				patch->setAttribute("name", tempstr);

				patches.set(currentPatch, patch);

				tempoEditor->setText(L"120.00");
			}
			lastTempoTicks = 0;
		}
	}
}

//------------------------------------------------------------------------------
void MainPanel::timerCallback(int timerId)
{
	switch(timerId)
	{
		case CpuTimer:
			cpuSlider->setValue(deviceManager.getCpuUsage());

			/*if(programChangePatch != currentPatch)
			{
				if((programChangePatch < patches.size()) && (programChangePatch > -1))
					patchComboBox->setSelectedId(programChangePatch+1);
				programChangePatch = currentPatch;
			}*/
			break;
		case MidiAppTimer:
			if(midiAppFifo.getNumWaitingID() > 0)
				commandManager->invokeDirectly(midiAppFifo.readID(), true);
			if(midiAppFifo.getNumWaitingTempo() > 0)
			{
				stringstream converterString;
				double tempo = midiAppFifo.readTempo();
				PluginField *field = (PluginField *)viewport->getViewedComponent();

				Logger::writeToLog(String(tempo));

				field->setTempo(tempo);

				converterString.precision(2);
				converterString.fill(L'0');
				converterString << std::fixed << tempo;
				tempoEditor->setText(converterString.str().c_str(), false);
			}
			if(midiAppFifo.getNumWaitingPatchChange() > 0)
			{
				int index = midiAppFifo.readPatchChange();

				if((index > -1) && (index < patches.size()))
				{
					patchComboBox->setSelectedItemIndex(index);

					if(warningBox->isVisible())
						warningBox->setVisible(false);
				}
				else
				{
					warningText.setIndex(index);
					if(!warningBox->isVisible())
						warningBox->setVisible(true);
					else
						warningBox->repaint();
					startTimer(ProgramChangeTimer, 5 * 1000); //5 seconds.
				}
			}
			break;
		case ProgramChangeTimer:
			warningBox->setVisible(false);
			stopTimer(ProgramChangeTimer);
			break;
	}
}

//------------------------------------------------------------------------------
void MainPanel::changeListenerCallback(ChangeBroadcaster *changedObject)
{
	ColourSchemeEditor *ed = dynamic_cast<ColourSchemeEditor *>(changedObject);

	if(changedObject == MainTransport::getInstance())
	{
    const bool playing = MainTransport::getInstance()->getState();
    playButton->setToggleState(playing, dontSendNotification);
    playButton->setTooltip(playing ? "Pause (main transport)" : "Play (main transport)");

		//To decrement the counter.
		MainTransport::getInstance()->getReturnToZero();
	}
  else if (changedObject == &PropertiesSingleton::getFavoritePluginChanges())
  {
    if (auto* field = dynamic_cast<PluginField*>(viewport->getViewedComponent()))
      field->refreshPluginFavorites();
    if (listWindow != nullptr)
      listWindow->favoritesChanged();
  }
	else if(changedObject == dynamic_cast<PluginField *>(viewport->getViewedComponent()))
		changed();
  else if (ed) // The colour scheme editor's updated our colour scheme.
  {
    if (auto* laf = dynamic_cast<BranchesLAF*>(&getLookAndFeel()))
      laf->refreshThemeColours();
    // TextEditor stores its existing text in colour runs. Recolour the BPM
    // value immediately so it follows a live change of theme.
    tempoEditor->applyColourToAllText(tempoEditor->findColour(TextEditor::textColourId), false);
    if (listWindow != nullptr)
      listWindow->themeChanged();
    repaint();
  }
	else
	{
		//Save the plugin list every time it gets changed, so that if we're scanning
		//and it crashes, we've still saved the previous ones
		auto savedPluginList = pluginList.createXml();

		if(savedPluginList != 0)
		{
			PropertiesSingleton::getInstance().getUserSettings()->setValue("pluginList", savedPluginList.get());


			PropertiesSingleton::getInstance().saveIfNeeded();
		}
	}
}

//------------------------------------------------------------------------------
void MainPanel::textEditorTextChanged(TextEditor &editor)
{
	if(&editor == tempoEditor)
	{
		PluginField *field = dynamic_cast<PluginField *>(viewport->getViewedComponent());

		if(field)
			field->setTempo(tempoEditor->getText().getDoubleValue());
	}
}

//------------------------------------------------------------------------------
void MainPanel::textEditorReturnKeyPressed(TextEditor &editor)
{
	if(&editor == tempoEditor)
	{
		PluginField *field = dynamic_cast<PluginField *>(viewport->getViewedComponent());

		if(field)
			field->setTempo(tempoEditor->getText().getDoubleValue());
	}
	playButton->grabKeyboardFocus();
}

//------------------------------------------------------------------------------
bool MainPanel::isInterestedInFileDrag(const StringArray& files)
{
	int i;
	bool retval = false;

	for(i=0;i<files.size();++i)
	{
		if(files[i].endsWith(".pdl"))
		{
			retval = true;
			break;
		}
	}

	return retval;
}

//------------------------------------------------------------------------------
void MainPanel::filesDropped(const StringArray& files, int x, int y)
{
	int i;

	for(i=0;i<files.size();++i)
	{
		if(files[i].endsWith(".pdl"))
		{
			File phil(files[i]);

			if(phil.existsAsFile())
				loadDocument(phil);
			else
			{
				String tempstr;

				tempstr << L"Could not locate file: " << files[i];
				AlertWindow::showMessageBox(AlertWindow::WarningIcon,
											L"File error",
											tempstr);
			}
		}
	}
}

//------------------------------------------------------------------------------
void MainPanel::setSocketPort(const String& port)
{
	int16_t tempVal;
	ScopedLock lock(sockCritSec);

	tempVal = (int16_t)port.getIntValue();
	sock.setPort(tempVal);
	sock.bindSocket();

	PropertiesSingleton::getInstance().getUserSettings()->setValue("OSCPort", port);
}

//------------------------------------------------------------------------------
void MainPanel::setSocketMulticast(const String& address)
{
	ScopedLock lock(sockCritSec);

	sock.setMulticastGroup(std::string(address.toUTF8()));
	sock.bindSocket();

	PropertiesSingleton::getInstance().getUserSettings()->setValue("OSCMulticastAddress", address);
}

//------------------------------------------------------------------------------
void MainPanel::enableAudioInput(bool val)
{
	PluginField *field = dynamic_cast<PluginField *>(viewport->getViewedComponent());

	field->enableAudioInput(val);

	PropertiesSingleton::getInstance().getUserSettings()->setValue("AudioInput", val);
}

//------------------------------------------------------------------------------
void MainPanel::enableMidiInput(bool val)
{
	PluginField *field = dynamic_cast<PluginField *>(viewport->getViewedComponent());

	field->enableMidiInput(val);

	PropertiesSingleton::getInstance().getUserSettings()->setValue("MidiInput", val);
}

//------------------------------------------------------------------------------
void MainPanel::enableOscInput(bool val)
{
	PluginField *field = dynamic_cast<PluginField *>(viewport->getViewedComponent());

	field->enableOscInput(val);

	//If there's no OSC input, we don't need to run the OSC thread.
	if(!val && isThreadRunning())
		signalThreadShouldExit();
	else if(val && !isThreadRunning())
	{
		String port, address;

		port = PropertiesSingleton::getInstance().getUserSettings()->getValue("OSCPort");
		if(port == "")
			port = "5678";
		address = PropertiesSingleton::getInstance().getUserSettings()->getValue("OSCMulticastAddress");

		sock.setPort((int16_t)port.getIntValue());
		sock.setMulticastGroup(std::string(address.toUTF8()));
		sock.bindSocket();
		startThread();
	}

	PropertiesSingleton::getInstance().getUserSettings()->setValue("OscInput", val);
}

//------------------------------------------------------------------------------
void MainPanel::setAutoMappingsWindow(bool val)
{
	PluginField *field = dynamic_cast<PluginField *>(viewport->getViewedComponent());

	field->setAutoMappingsWindow(val);

	PropertiesSingleton::getInstance().getUserSettings()->setValue("AutoMappingsWindow", val);
}

void MainPanel::setLatencyCompensationEnabled(bool enabled)
{
  signalPath.getGraph().setLatencyCompensationEnabled(enabled);
  auto& properties = PropertiesSingleton::getInstance();
  properties.getUserSettings()->setValue("AutomaticLatencyCompensation", enabled);
  properties.saveIfNeeded();
}

//------------------------------------------------------------------------------
void MainPanel::run()
{
	char *data;
	int32_t dataSize;
	PluginField *field = dynamic_cast<PluginField *>(viewport->getViewedComponent());

	while(!threadShouldExit())
	{
		{
			ScopedLock lock(sockCritSec);

			data = sock.getData(dataSize);
		}

		if(field && (dataSize > 0))
			field->socketDataArrived(data, dataSize);
	}
}

//------------------------------------------------------------------------------
String MainPanel::getDocumentTitle()
{
	return "Pedalboard2 Patch File";
}

//------------------------------------------------------------------------------
Result MainPanel::loadDocument (const File& file)
{
	int i;
	XmlDocument doc(file);
	auto root = doc.getDocumentElement();
	//XmlElement *patch;

	if(root)
	{
		if(root->hasTagName("Pedalboard2PatchFile"))
		{
			//Clear existing patches.
			for(i=0;i<patches.size();++i)
				delete patches[i];
			patches.clear();

			//Clear patchComboBox.
			patchComboBox->clear(true);
			/*patchComboBox->addItem(L"1 - <untitled>", 1);
			patchComboBox->addItem(L"<new patch>", 2);
			patchComboBox->setSelectedId(1);*/

			//If there are audio settings saved in this file and
			//pdlAudioSettings is set, load them.
			if(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("pdlAudioSettings"))
			{
				XmlElement *deviceXml = root->getChildByName("DEVICESETUP");

				if(deviceXml)
				{
					String err;

					err = deviceManager.initialise(2, 2, deviceXml, true);

					if(err != "")
					{
						AlertWindow::showMessageBoxAsync(AlertWindow::WarningIcon,
														 "Audio Device Error",
														 "Could not initialise audio settings loaded from .pdl file");
					}
				}
			}

			//Load any xml patches into patches.
			forEachXmlChildElement(*root, patch)
			{
				if(patch->getTagName() == "Patch")
					patches.add(patch);
			}

			//Remove xml patches from root, so they don't get deleted.
			for(i=(root->getNumChildElements()-1);i>=0;--i)
			{
				if(root->getChildElement(i)->getTagName() == "Patch")
					root->removeChildElement(root->getChildElement(i), false);
			}

			//Load the current patch.
			switchPatch(0, false);

			//Fill out patchComboBox.
			for(i=0;i<patches.size();++i)
				patchComboBox->addItem(patches[i]->getStringAttribute("name"), i+1);
			patchComboBox->addItem(L"<new patch>", patches.size()+1);
			patchComboBox->setSelectedId(1, true);
		}
	}

	return Result::ok();
}

//------------------------------------------------------------------------------
Result MainPanel::saveDocument (const File& file)
{
	int i;
	PluginField *field = ((PluginField *)viewport->getViewedComponent());
	XmlElement *main = new XmlElement("Pedalboard2PatchFile");
	XmlElement *patch = field->getXml();

	//Save the current patch.
	{
		patch->setAttribute("name", patchComboBox->getText());

		delete patches[currentPatch];
		patches.set(currentPatch, patch);
	}

	for(i=0;i<patches.size();++i)
		main->addChildElement(patches[i]);

	if(PropertiesSingleton::getInstance().getUserSettings()->getBoolValue("pdlAudioSettings"))
		main->addChildElement(deviceManager.createStateXml().release());

	const auto startup = JuceHelperStuff::getAppDataFolder().getChildFile("default.pdl");
  Result result = Result::ok();
  if (file == startup && file.existsAsFile()
      && !file.copyFileTo(file.getParentDirectory().getNonexistentChildFile("Default board backup", ".pdl")))
    result = Result::fail("Could not back up the default board. Save cancelled.");
  else if (!main->writeToFile(file, ""))
    result = Result::fail("Could not save " + file.getFullPathName());

	//Remove the child "Patch" elements so they don't get deleted.
	for((i=main->getNumChildElements()-1);i>=0;--i)
		main->removeChildElement(main->getChildElement(i), false);

	delete main;

  return result;
}

//------------------------------------------------------------------------------
File MainPanel::getLastDocumentOpened()
{
	return lastDocument;
}

//------------------------------------------------------------------------------
void MainPanel::setLastDocumentOpened (const File& file)
{
	lastDocument = file;
}

//------------------------------------------------------------------------------
void MainPanel::addPatch(XmlElement *patch)
{
	patches.add(patch);

	patchComboBox->changeItemText(patchComboBox->getNumItems(),
								  patch->getStringAttribute("name"));
	patchComboBox->addItem("<new patch>", patchComboBox->getNumItems()+1);

	changed();
}

//------------------------------------------------------------------------------
void MainPanel::savePatch()
{
	XmlElement *patch = 0;
	PluginField *field = ((PluginField *)viewport->getViewedComponent());

	//Save current patch.
	patch = field->getXml();
	patch->setAttribute("name", patchComboBox->getItemText(lastCombo-1));
	delete patches[currentPatch];
	patches.set(currentPatch, patch);
}

//------------------------------------------------------------------------------
void MainPanel::duplicatePatch(int index)
{
	String tempstr;
	XmlElement *patch;
	//PluginField *field = ((PluginField *)viewport->getViewedComponent());

	jassert((index > -1) && (index < patches.size()));

	//Save current patch.
	savePatch();

	//Setup the new ComboBox stuff.
	tempstr << patches[index]->getStringAttribute("name") << " (copy)";
	patchComboBox->changeItemText(patchComboBox->getNumItems(), tempstr);
	patchComboBox->addItem("<new patch>", patchComboBox->getNumItems()+1);

	//Copy the current patch to the new one.
	patch = new XmlElement(*patches[index]);
	patch->setAttribute("name", tempstr);
	patches.set(patches.size(), patch);

	changed();
}

//------------------------------------------------------------------------------
void MainPanel::nextSwitchDoNotSavePrev()
{
	doNotSaveNextPatch = true;
}

//------------------------------------------------------------------------------
void MainPanel::switchPatchFromProgramChange(int newPatch)
{
	//programChangePatch = newPatch;
	/*if(newPatch > currentPatch)
		midiAppFifo.writeID(PatchNextPatch);
	else if(newPatch < currentPatch)
		midiAppFifo.writeID(PatchPrevPatch);*/
	midiAppFifo.writePatchChange(newPatch);
}

//------------------------------------------------------------------------------
/*void MainPanel::logMessage(const String &message)
{
	CharPointer_UTF8 temp = message.toUTF8();
	String endline = L"\n";

	outFile.write(temp.getAddress(), temp.length());
	outFile.write(endline.toUTF8().getAddress(), endline.toUTF8().length());
}*/

//[/MiscUserCode]


//==============================================================================
#if 0
/*  -- Jucer information section --

    This is where the Jucer puts all of its metadata, so don't change anything in here!

BEGIN_JUCER_METADATA

<JUCER_COMPONENT documentType="Component" className="MainPanel" componentName=""
                 parentClasses="public Component, public MenuBarModel, public ApplicationCommandTarget, public MultiTimer, public ChangeListener, public FileBasedDocument, public Thread, public FileDragAndDropTarget, public TextEditor::Listener"
                 constructorParams="ApplicationCommandManager *appManager" variableInitialisers="FileBasedDocument(&quot;.pdl&quot;, &quot;*.pdl&quot;, &quot;Choose a set of patches to open...&quot;, &quot;Choose a set of patches to save as...&quot;),&#10;Thread(&quot;OSC Thread&quot;), commandManager(appManager), currentPatch(0)&#10;"
                 snapPixels="8" snapActive="1" snapShown="1" overlayOpacity="0.330000013"
                 fixedSize="0" initialWidth="1024" initialHeight="570">
  <BACKGROUND backgroundColour="ffeeece1"/>
  <LABEL name="patchLabel" id="7487f2115f5ed988" memberName="patchLabel"
         virtualName="" explicitFocusOrder="0" pos="8 33R 48 24" edTextCol="ff000000"
         edBkgCol="0" labelText="Patch:" editableSingleClick="0" editableDoubleClick="0"
         focusDiscardsChanges="0" fontname="Default font" fontsize="15"
         bold="0" italic="0" justification="33"/>
  <TEXTBUTTON name="prevPatch" id="342ff0e9a494b29" memberName="prevPatch"
              virtualName="" explicitFocusOrder="0" pos="264 33R 24 24" buttonText="-"
              connectedEdges="2" needsCallback="1" radioGroupId="0"/>
  <TEXTBUTTON name="nextPatch" id="6247f6fccfbcb165" memberName="nextPatch"
              virtualName="" explicitFocusOrder="0" pos="288 33R 24 24" buttonText="+"
              connectedEdges="1" needsCallback="1" radioGroupId="0"/>
  <COMBOBOX name="patchComboBox" id="20bec1c831d2831c" memberName="patchComboBox"
            virtualName="" explicitFocusOrder="0" pos="56 33R 200 24" editable="1"
            layout="33" items="1 - &lt;untitled&gt;&#10;&lt;new patch&gt;"
            textWhenNonSelected="" textWhenNoItems="(no choices)"/>
  <VIEWPORT name="new viewport" id="17841313120b1834" memberName="viewport"
            virtualName="" explicitFocusOrder="0" pos="0 0 0M 40M" vscroll="1"
            hscroll="1" scrollbarThickness="18" contentType="0" jucerFile=""
            contentClass="" constructorParams=""/>
  <SLIDER name="cpuSlider" id="49855b028c510925" memberName="cpuSlider"
          virtualName="" explicitFocusOrder="0" pos="156R 33R 150 24" min="0"
          max="1" int="0" style="LinearBar" textBoxPos="NoTextBox" textBoxEditable="0"
          textBoxWidth="80" textBoxHeight="20" skewFactor="1"/>
  <LABEL name="cpuLabel" id="896921bd35cf3005" memberName="cpuLabel" virtualName=""
         explicitFocusOrder="0" pos="236R 33R 78 24" edTextCol="ff000000"
         edBkgCol="0" labelText="CPU Usage:" editableSingleClick="0" editableDoubleClick="0"
         focusDiscardsChanges="0" fontname="Default font" fontsize="15"
         bold="0" italic="0" justification="33"/>
  <GENERICCOMPONENT name="playButton" id="382190f9abb24dc2" memberName="playButton"
                    virtualName="" explicitFocusOrder="0" pos="50%c 38R 36 36" class="DrawableButton"
                    params="&quot;playButton&quot;, DrawableButton::ImageOnButtonBackground"/>
  <GENERICCOMPONENT name="rtzButton" id="22f2164788c3f1be" memberName="rtzButton"
                    virtualName="" explicitFocusOrder="0" pos="38 32R 24 24" posRelativeX="382190f9abb24dc2"
                    class="DrawableButton" params="&quot;rtzButton&quot;, DrawableButton::ImageOnButtonBackground"/>
  <LABEL name="tempoLabel" id="b6ca8b83aba988fd" memberName="tempoLabel"
         virtualName="" explicitFocusOrder="0" pos="-151 33R 64 24" posRelativeX="382190f9abb24dc2"
         edTextCol="ff000000" edBkgCol="0" labelText="Tempo:" editableSingleClick="0"
         editableDoubleClick="0" focusDiscardsChanges="0" fontname="Default font"
         fontsize="15" bold="0" italic="0" justification="33"/>
  <TEXTEDITOR name="tempoEditor" id="17103462ab2d58d1" memberName="tempoEditor"
              virtualName="" explicitFocusOrder="0" pos="-87 33R 52 24" posRelativeX="382190f9abb24dc2"
              initialText="120.00" multiline="0" retKeyStartsLine="0" readonly="0"
              scrollbars="1" caret="1" popupmenu="1"/>
  <GENERICCOMPONENT name="tapTempoButton" id="2fec60b9d3555246" memberName="tapTempoButton"
                    virtualName="" explicitFocusOrder="0" pos="-31 27R 10 16" posRelativeX="382190f9abb24dc2"
                    class="ArrowButton" params="L&quot;tapTempoButton&quot;, 0.0, Colour(0x40000000)"/>
</JUCER_COMPONENT>

END_JUCER_METADATA
*/
#endif
