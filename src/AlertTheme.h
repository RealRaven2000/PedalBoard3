#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "ColourScheme.h"

template <typename Base>
class AlertTheme : public Base
{
public:
  static bool isPrimaryAction(const Button& button)
  {
    return button.getProperties()["primaryAction"] || button.isRegisteredForShortcut(KeyPress(KeyPress::returnKey));
  }

  static Colour primaryFill() { return ::ColourScheme::getInstance().getDialogPalette().actionFill; }
  static Colour primaryInk()  { return ::ColourScheme::getInstance().getDialogPalette().actionInk; }

  static void drawPrimaryAction(Graphics& g, Button& button, bool hovered, bool down, Colour focus)
  {
    const bool focused = button.hasKeyboardFocus(false);
    const auto area = button.getLocalBounds().toFloat().reduced(focused ? 1.0f : 0.5f);
    const auto fill = down ? primaryFill().darker(0.13f)
                           : hovered ? primaryFill().brighter(0.13f) : primaryFill();
    const float opacity = button.isEnabled() ? 1.0f : 0.48f;
    g.setColour(fill.withAlpha(opacity));
    g.fillRoundedRectangle(area, 5.0f);
    g.setColour((focused ? focus : fill.interpolatedWith(primaryInk(), 0.18f)).withAlpha(opacity));
    g.drawRoundedRectangle(area, 5.0f, focused ? 2.0f : 1.0f);
  }

  static void drawSelectedBox(Graphics& g, juce::Rectangle<float> box, float alpha = 1.0f)
  {
    const auto palette = ::ColourScheme::getInstance().getDialogPalette();
    g.setColour(palette.actionFill.withMultipliedAlpha(alpha));
    g.fillRoundedRectangle(box, 2.0f);
    g.setColour(palette.checkmark.withMultipliedAlpha(alpha));
    g.drawRoundedRectangle(box.reduced(0.8f), 2.0f, 1.6f);
    drawCheckmark(g, box);
  }

  static void drawCheckmark(Graphics& g, juce::Rectangle<float> box)
  {
    const auto cross = box.reduced(box.getWidth() * (5.0f / 17.0f));
    g.drawLine(cross.getX(), cross.getY(), cross.getRight(), cross.getBottom(), 2.0f);
    g.drawLine(cross.getRight(), cross.getY(), cross.getX(), cross.getBottom(), 2.0f);
  }

  void drawPopupMenuItem(Graphics& g, const juce::Rectangle<int>& area, bool separator,
                         bool enabled, bool highlighted, bool checked, bool hasSubMenu,
                         const String& text, const String& shortcut, const Drawable* icon,
                         const Colour* textColour) override
  {
    // Let JUCE lay out the shortcut, submenu arrow and any custom icon.
    Base::drawPopupMenuItem(g, area, separator, enabled, highlighted, false,
                            hasSubMenu, text, shortcut, icon, textColour);
    if (separator || !checked || icon != nullptr) return;

    const Graphics::ScopedSaveState saved(g);
    const auto size = jlimit(8, 17, area.getHeight() - 6);
    const auto box = juce::Rectangle<int>(size, size).withCentre({
      area.getX() + 4 + size / 2, area.getCentreY() });
    drawSelectedBox(g, box.toFloat(), enabled ? 1.0f : 0.45f);
  }

  void drawButtonBackground(Graphics& g, Button& button, const Colour& colour,
                            bool hovered, bool down) override
  {
    auto* alert = dynamic_cast<AlertWindow*>(button.getParentComponent());
    if (alert == nullptr)
    {
      Base::drawButtonBackground(g, button, colour, hovered, down);
      return;
    }

    const auto face = alert->findColour(AlertWindow::backgroundColourId);
    const auto ink = alert->findColour(AlertWindow::textColourId);
    if (isPrimaryAction(button))
      return drawPrimaryAction(g, button, hovered, down, ink);
    const auto focused = button.hasKeyboardFocus(false);
    const auto bounds = button.getLocalBounds().toFloat().reduced(focused ? 1.0f : 0.5f);
    g.setColour(face.interpolatedWith(ink, down ? 0.20f : hovered ? 0.12f : 0.04f));
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(focused ? ink : alert->findColour(AlertWindow::outlineColourId));
    g.drawRoundedRectangle(bounds, 6.0f, focused ? 2.0f : 1.0f);
  }

  void drawButtonText(Graphics& g, TextButton& button, bool hovered, bool down) override
  {
    auto* alert = dynamic_cast<AlertWindow*>(button.getParentComponent());
    if (alert == nullptr)
    {
      Base::drawButtonText(g, button, hovered, down);
      return;
    }

    const auto primary = isPrimaryAction(button);
    const auto ink = primary ? primaryInk() : alert->findColour(AlertWindow::textColourId);
    g.setColour(ink.withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.48f));
    g.setFont(this->getTextButtonFont(button, button.getHeight()));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(4, 0),
                     Justification::centred, 2);
  }

  void drawAlertBox(Graphics& g, AlertWindow& alert, const Rectangle<int>& area,
                    TextLayout& layout) override
  {
    const auto type = alert.getAlertType();
    if (type != AlertWindow::WarningIcon && type != AlertWindow::QuestionIcon)
    {
      Base::drawAlertBox(g, alert, area, layout);
      return;
    }

    const auto face = alert.findColour(AlertWindow::backgroundColourId);
    g.fillAll(face);
    auto textArea = area;
    const auto slot = textArea.removeFromLeft(80);
    Graphics::ScopedSaveState state(g);
    {
      Graphics::ScopedSaveState iconState(g);
      const auto size = jmin(52, slot.getWidth(), slot.getHeight());
      g.addTransform(AffineTransform::scale(size / 60.0f).translated(
        slot.getCentreX() - size * 0.5f, slot.getY() + 3.0f));
      if (type == AlertWindow::QuestionIcon)
        drawQuestion(g);
      else
        drawWarning(g, face);
    }
    g.setColour(alert.findColour(AlertWindow::textColourId));
    layout.draw(g, textArea.toFloat());
    g.setColour(alert.findColour(AlertWindow::outlineColourId));
    g.drawRect(alert.getLocalBounds());
  }

private:
  static void drawQuestion(Graphics& g)
  {
    g.setColour(Colour(0xff087b95));
    g.fillEllipse(0.0f, 0.0f, 60.0f, 60.0f);

    g.addTransform(AffineTransform::scale(0.75f, 0.75f, 30.0f, 30.0f));
    Path hook;
    hook.startNewSubPath(19, 21);
    hook.cubicTo(20, 9, 41, 9, 41, 21);
    hook.cubicTo(41, 30, 30, 29, 30, 37);
    g.setColour(Colours::white);
    g.strokePath(hook, PathStrokeType(6.0f, PathStrokeType::curved,
                                      PathStrokeType::rounded));
    g.fillEllipse(26.5f, 43.0f, 7.0f, 7.0f);
  }

  static void drawWarning(Graphics& g, Colour face)
  {
    Path triangle;
    triangle.startNewSubPath(24, 9);
    triangle.quadraticTo(30, -1, 36, 9);
    triangle.lineTo(57, 46);
    triangle.quadraticTo(62, 56, 51, 56);
    triangle.lineTo(9, 56);
    triangle.quadraticTo(-2, 56, 3, 46);
    triangle.closeSubPath();
    const Colour yellow(0xffffcc26);
    g.setColour(yellow);
    g.fillPath(triangle);
    if (face.getPerceivedBrightness() >= 0.5f)
      g.setColour(Colour(0xff946600));
    g.strokePath(triangle, PathStrokeType(3.5f));
    g.setColour(Colour(0xff302915));
    g.fillRoundedRectangle(27.0f, 18.0f, 6.0f, 20.0f, 3.0f);
    g.fillEllipse(26.7f, 41.7f, 6.6f, 6.6f);
  }
};
