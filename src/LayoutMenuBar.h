#pragma once

#include "LayoutIcons.h"

class LayoutMenuBar : public MenuBarComponent, private MultiTimer
{
  struct Tool : public Button
  {
    Tool(MainPanel& owner, int index)
      : Button(LayoutIcons::names[index]), panel(owner), action(index)
    {
      setTooltip(getName());
      onClick = [this]
      {
        if (auto* field = panel.layoutField()) field->applyLayout(action);
      };
    }

    void buttonStateChanged() override
    {
      if (auto* field = panel.layoutField())
        field->previewLayout(isEnabled() && isOver() && !isDown() ? action : -1);
    }

    void paintButton(Graphics& g, bool over, bool down) override
    {
      auto& palette = ColourScheme::getInstance().colours;
      const auto ink = palette[L"Text Colour"];
      const auto background = palette[L"Window Background"];
      const auto accent = background.getPerceivedBrightness() > 0.55f
        ? Colour(0xff006572) : Colour(0xff00e2e8);
      if (!icon || ink != iconInk || accent != iconAccent)
      {
        iconInk = ink;
        iconAccent = accent;
        auto svg = String(LayoutIcons::svg[action])
          .replace("white", "#" + ink.toDisplayString(false))
          .replace("#00e2e8", "#" + accent.toDisplayString(false));
        if (auto xml = XmlDocument::parse(svg)) icon = Drawable::createFromSVG(*xml);
      }
      if (over && isEnabled())
      {
        g.setColour(accent.withAlpha(down ? 0.32f : 0.18f));
        g.fillRoundedRectangle(getLocalBounds().toFloat(), 4.0f);
        g.setColour(accent);
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 4.0f, 1.0f);
      }
      if (icon)
        icon->drawWithin(g, getLocalBounds().toFloat().reduced(2.0f),
                         RectanglePlacement::centred, isEnabled() ? 1.0f : 0.65f);
    }

    MainPanel& panel;
    int action;
    Colour iconInk, iconAccent;
    std::unique_ptr<Drawable> icon;
  };

public:
  explicit LayoutMenuBar(MainPanel& owner) : MenuBarComponent(&owner), panel(owner)
  {
    for (int i = 0; i < PluginField::actionCount; ++i)
      addAndMakeVisible(tools.add(new Tool(panel, i)));
    addChildComponent(compact);
    compact.onClick = [this]
    {
      Component::SafePointer<MainPanel> safe(&panel);
      panel.layoutMenu().showMenuAsync(PopupMenu::Options().withTargetComponent(&compact),
        [safe](int id) mutable { if (safe && id) safe->menuItemSelected(id, -1); });
    };
    timerCallback(1);
    MultiTimer::startTimer(1, 100);
  }

  void resized() override
  {
    MenuBarComponent::resized();
    int x = 0;
    auto names = panel.getMenuBarNames();
    for (int i = 0; i < names.size(); ++i)
      x += getLookAndFeel().getMenuBarItemWidth(*this, i, names[i]);
    const bool narrow = getWidth() - x < 308;
    compact.setBounds(x + 4, 1, 68, getHeight() - 2);
    compact.setVisible(narrow);
    for (int i = 0; i < tools.size(); ++i)
    {
      if (i % 3 == 0) x += 12;
      tools[i]->setBounds(x, 1, 32, getHeight() - 2);
      tools[i]->setVisible(!narrow);
      x += 34;
    }
    if (narrow)
      if (auto* field = panel.layoutField()) field->previewLayout(-1);
  }

  void paintOverChildren(Graphics& g) override
  {
    if (compact.isVisible()) return;
    g.setColour(ColourScheme::getInstance().colours[L"Text Colour"].withAlpha(0.5f));
    for (int i : { 0, 3, 6 })
      g.fillRect(tools[i]->getX() - 7, 4, 1, getHeight() - 8);
  }

private:
  void timerCallback(int) override
  {
    auto* field = panel.layoutField();
    const int count = field ? field->selectedPluginCount() : 0;
    for (auto* tool : tools)
      tool->setEnabled(count >= (tool->action >= PluginField::horizontalGaps ? 3 : 2));
  }

  MainPanel& panel;
  OwnedArray<Tool> tools;
  TextButton compact { "Layout" };
};
