#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "ColourScheme.h"

class FlatControlButton final : public Button
{
public:
  enum class Kind { edit, midi, bypass, play, returnToZero, previousPatch, nextPatch,
                    exchangeLeft, exchangeRight, newPreset, savePreset, deletePreset, undoPreset,
                    copy, pasteColour, tapTempo };

  FlatControlButton(const String& name, const String& tooltip, Kind type)
    : Button(name), kind(type)
  {
    setTooltip(tooltip);
    switch (kind)
    {
      case Kind::edit: break;
      case Kind::midi:
        normal = makeIcon(
          "<circle cx='12' cy='12' r='9.3' fill='none' stroke='#000000' stroke-width='1.7'/>"
          "<path d='M10 3v2.2h4V3' fill='none' stroke='#000000' stroke-width='1.7'/>"
          "<g fill='#000000'><circle cx='6.8' cy='10.3' r='1.35'/>"
          "<circle cx='8.5' cy='14.5' r='1.35'/><circle cx='12' cy='16.3' r='1.35'/>"
          "<circle cx='15.5' cy='14.5' r='1.35'/><circle cx='17.2' cy='10.3' r='1.35'/></g>");
        break;
      case Kind::bypass:
        normal = makeBypassIcon("#f5f4f7");
        toggled = makeBypassIcon("#ffdb39");
        break;
      case Kind::play:
        normal = makeIcon("<path fill='#000000' d='M7 4v16l13-8z'/>");
        toggled = makeIcon("<path fill='#000000' d='M6 4h4v16H6z M14 4h4v16h-4z'/>");
        break;
      case Kind::returnToZero:
        normal = makeIcon("<path fill='#000000' d='M4 5h2.5v14H4z M19 5v14L8 12z'/>");
        break;
      case Kind::previousPatch:
        normal = makeIcon("<path d='M5 12h14' fill='none' stroke='#000000' stroke-width='2'/>");
        break;
      case Kind::nextPatch:
        normal = makeIcon("<path d='M5 12h14 M12 5v14' fill='none' stroke='#000000' stroke-width='2'/>");
        break;
      case Kind::exchangeLeft:
        normal = makeIcon("<path d='M20 12H4 M11 5L4 12l7 7' fill='none' stroke='#000000' "
                          "stroke-width='2.6' stroke-linecap='round' stroke-linejoin='round'/>");
        break;
      case Kind::exchangeRight:
        normal = makeIcon("<path d='M4 12h16 M13 5l7 7-7 7' fill='none' stroke='#000000' "
                          "stroke-width='2.6' stroke-linecap='round' stroke-linejoin='round'/>");
        break;
      case Kind::copy:
        normal = makeIcon("<path d='M15 7V3H4v13h4 M9 8h11v13H9z' "
                          "fill='none' stroke='#000000' stroke-width='2' "
                          "stroke-linecap='round' stroke-linejoin='round'/>");
        break;
      case Kind::newPreset:
        normal = makeIcon("<path d='M5 3h9l5 5v13H5z M14 3v6h5 M9 15h6 M12 12v6' "
                          "fill='none' stroke='#000000' stroke-width='1.7' "
                          "stroke-linecap='round' stroke-linejoin='round'/>");
        break;
      case Kind::savePreset:
        normal = makeIcon("<path d='M4 3h13l3 3v15H4z M8 3v6h8V3 M8 21v-8h8v8' "
                          "fill='none' stroke='#000000' stroke-width='1.7' "
                          "stroke-linecap='round' stroke-linejoin='round'/>");
        break;
      case Kind::undoPreset:
        normal = makeIcon("<path d='M9 4L3 10L9 16 M3 10H14a6 6 0 0 1 0 12H9' "
                          "fill='none' stroke='#000000' stroke-width='1.8' "
                          "stroke-linecap='round' stroke-linejoin='round'/>");
        break;
      case Kind::deletePreset:
        normal = makeIcon("<path d='M3 6H21 M9 6V3H15V6 M5 6L6 21H18L19 6 "
                          "M10 10V17 M14 10V17' fill='none' stroke='#000000' "
                          "stroke-width='1.8' stroke-linecap='round' stroke-linejoin='round'/>");
        break;
      case Kind::pasteColour:
        normal = makeIcon("<path d='M6 5H4Q3 5 3 6V19Q3 20 4 20H8 M14 5H16Q17 5 17 6V7 "
                          "M7 3H13Q14 3 14 4V7H6V4Q6 3 7 3Z M11 10H21V22H11Z' "
                          "fill='none' stroke='#000000' stroke-width='2' "
                          "stroke-linecap='round' stroke-linejoin='round'/>");
        break;
      case Kind::tapTempo:
        normal = makeIcon("<path d='M7 3l12 9L7 21z' fill='#000000'/>");
        break;
    }
  }

  void paintButton(Graphics& g, bool highlighted, bool down) override
  {
    auto& colours = ColourScheme::getInstance().colours;
    const bool patch = kind == Kind::previousPatch || kind == Kind::nextPatch;
    const bool tap = kind == Kind::tapTempo;
    const bool transport = kind == Kind::play || kind == Kind::returnToZero || patch || tap;
    const bool exchange = kind == Kind::exchangeLeft || kind == Kind::exchangeRight;
    const bool toolbar = kind == Kind::newPreset || kind == Kind::savePreset
                      || kind == Kind::deletePreset || kind == Kind::undoPreset
                      || kind == Kind::copy;
    const auto background = colours[transport ? L"Window Background" : L"Plugin Background"];
    auto ink = background.contrasting(colours[L"Text Colour"], 0.55f);
    const auto bounds = getLocalBounds().toFloat();
    if (kind == Kind::pasteColour)
    {
      ink = findColour(TextButton::textColourOffId);
      const bool focused = hasKeyboardFocus(false);
      if (highlighted || down || focused)
      {
        g.setColour(ink.withMultipliedAlpha(down || focused ? 0.75f : 0.40f));
        g.drawRoundedRectangle(bounds.reduced(1.0f), 4.0f, focused ? 2.0f : 1.0f);
      }
    }
    else if (toolbar)
    {
      const auto palette = ColourScheme::getInstance().getDialogPalette();
      const auto enabled = isEnabled();
      const auto frame = bounds.reduced(0.5f);
      const auto focused = hasKeyboardFocus(true);
      const auto opacity = enabled ? 1.0f : 0.48f;
      ink = palette.ink;
      g.setColour((enabled && (highlighted || down) ? palette.hover : palette.field).withAlpha(opacity));
      g.fillRoundedRectangle(frame, 4.0f);
      g.setColour((focused ? palette.focus : enabled && highlighted ? palette.accent : palette.border).withAlpha(opacity));
      g.drawRoundedRectangle(frame, 4.0f, focused ? 2.0f : 1.0f);
    }
    else if ((!exchange || isEnabled()) && (highlighted || down || hasKeyboardFocus(true)))
    {
      g.setColour(background.interpolatedWith(ink, down ? 0.17f : 0.09f));
      if (transport)
      {
        g.fillRect(bounds);
        g.setColour(ink);
        g.drawRect(bounds, 2.0f);
      }
      else
        g.fillRoundedRectangle(bounds.reduced(1.0f), 4.0f);
    }
    const bool active = getToggleState();
    if (kind == Kind::bypass && active)
    {
      g.setColour(Colour(down || highlighted ? 0xffffdb39 : 0xffffe66a));
      g.fillRoundedRectangle(bounds.withSizeKeepingCentre(20.0f, 20.0f), 3.0f);
      ink = Colour(0xff715917);
    }
    if (kind == Kind::edit)
    {
      g.setColour(ink);
      g.setFont(Font(24.0f, Font::bold));
      g.drawText("e", getLocalBounds().translated(0, -2), Justification::centred);
      return;
    }
    auto& icon = active && toggled != nullptr ? toggled : normal;
    auto& previousInk = active && toggled != nullptr ? toggledInk : normalInk;
    if (icon == nullptr) return;
    if (previousInk != ink)
    {
      icon->replaceColour(previousInk, ink);
      previousInk = ink;
    }
    const float size = kind == Kind::pasteColour ? 24.0f : tap ? 12.0f : toolbar ? 19.0f : patch ? 16.0f : transport || exchange ? 20.0f : kind == Kind::midi ? 18.432f : 15.36f;
    const auto origin = bounds.withSizeKeepingCentre(size, size).getPosition();
    icon->draw(g, toolbar && !isEnabled() ? 0.48f : 1.0f,
               AffineTransform::scale(size / 24.0f).translated(origin.x, origin.y));
  }

private:
  static std::unique_ptr<Drawable> makeIcon(const String& content)
  {
    return Drawable::createFromSVGString(
      "<svg xmlns='http://www.w3.org/2000/svg' width='24' height='24' viewBox='0 0 24 24'>"
      + content + "</svg>");
  }

  static std::unique_ptr<Drawable> makeBypassIcon(const String& fill)
  {
    return makeIcon("<g fill='none' stroke='#000000' stroke-width='1.75' "
      "stroke-linecap='round' stroke-linejoin='round'><path d='M2 14h4 M18 14h4'/>"
      "<rect x='6' y='10' width='12' height='9' rx='1' fill='" + fill + "'/>"
      "<path d='M2 10V5h20v5'/></g>");
  }

  Kind kind;
  std::unique_ptr<Drawable> normal, toggled;
  Colour normalInk = Colours::black, toggledInk = Colours::black;
};
