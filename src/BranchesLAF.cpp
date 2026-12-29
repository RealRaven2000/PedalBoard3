//	BranchesLAF.cpp - LookAndFeel class implementing some different buttons.
//	----------------------------------------------------------------------------
//	This file is part of Branches, a branching story editor.
//	Copyright (c) 2008 Niall Moody.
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

#include "BranchesLAF.h"
#include "ColourScheme.h"
#include "LookAndFeelImages.h"

using namespace std;

//------------------------------------------------------------------------------
namespace
{
  constexpr int tipMargin = 8;
  constexpr int tipPadX = 10;
  constexpr int tipPadY = 5;

  TextLayout layoutTip(const String& text, Colour ink, int availableWidth)
  {
    AttributedString label;
    label.setJustification(Justification::centred);
    label.append(text, Font(FontOptions("Segoe UI", "Semibold", 14.0f)), ink);
    TextLayout layout;
    layout.createLayout(label, (float) jlimit(1, 420, availableWidth));
    return layout;
  }
}

Rectangle<int> BranchesLAF::getTooltipBounds(const String& text, Point<int> cursor,
                                             Rectangle<int> area)
{
  const int padding = 2 * (tipMargin + tipPadX);
  const auto layout = layoutTip(text, Colours::black, area.getWidth() - padding);
  const int width = static_cast<int>(std::ceil(layout.getWidth())) + padding;
  const int height = static_cast<int>(std::ceil(layout.getHeight())) + 2 * (tipMargin + tipPadY);
  const int below = cursor.y + 36 - tipMargin;
  const int above = cursor.y - height - 12 + tipMargin;
  return Rectangle<int>(cursor.x + 10 - tipMargin,
                        below + height <= area.getBottom() ? below : above,
                        width, height).constrainedWithin(area);
}

void BranchesLAF::drawTooltip(Graphics& g, const String& text, int width, int height)
{
  const auto box = Rectangle<float>((float) width, (float) height).reduced(tipMargin);
  Path shape;
  shape.addRoundedRectangle(box.reduced(0.5f), 4.0f);
  DropShadow(Colour(0x38183441), 7, { 0, 3 }).drawForPath(g, shape);
  g.setColour(findColour(TooltipWindow::backgroundColourId));
  g.fillPath(shape);
  g.setColour(findColour(TooltipWindow::outlineColourId));
  g.strokePath(shape, PathStrokeType(1.0f));
  const auto content = box.reduced(tipPadX, tipPadY);
  layoutTip(text, findColour(TooltipWindow::textColourId), (int) content.getWidth())
    .draw(g, content);
}

BranchesLAF::BranchesLAF()
{
  refreshThemeColours();
}

void BranchesLAF::refreshThemeColours()
{
  auto& colours = ColourScheme::getInstance().colours;
  const auto tip = colours["Tooltip Background"];
  setColour(TooltipWindow::backgroundColourId, tip);
  const auto ink = tip.getPerceivedBrightness() > 0.5f ? Colour(0xff142732) : Colours::white;
  setColour(TooltipWindow::textColourId, ink);
  setColour(TooltipWindow::outlineColourId, tip.interpolatedWith(ink, 0.48f));
  const auto background = colours[L"Window Background"];
  const auto text = colours[L"Text Colour"];
  const auto selection = colours[L"Menu Selection Colour"];
  const auto editorBackground = colours[L"Text Editor Colour"];
  const auto editorText = editorBackground.contrasting(text, 0.55f);
  const auto editorSelection = colours[L"Button Highlight"];

  setColour(TextButton::buttonColourId, colours[L"Button Colour"]);
  setColour(TextButton::buttonOnColourId, colours[L"Button Colour"]);
  setColour(PopupMenu::backgroundColourId, background);
  setColour(PopupMenu::textColourId, text);
  setColour(PopupMenu::headerTextColourId, text);
  setColour(PopupMenu::highlightedBackgroundColourId, selection);
  setColour(PopupMenu::highlightedTextColourId, background.overlaidWith(selection).contrasting(text, 0.55f));
  ColourScheme::getInstance().getDialogPalette().applyAlertColours(*this);
  setColour(ComboBox::buttonColourId, colours[L"Button Colour"]);
  setColour(ComboBox::textColourId, text);
  setColour(TextEditor::backgroundColourId, editorBackground);
  setColour(TextEditor::textColourId, editorText);
  setColour(TextEditor::highlightColourId, editorSelection);
  setColour(TextEditor::highlightedTextColourId, editorBackground.overlaidWith(editorSelection).contrasting(editorText, 0.55f));
  setColour(TextEditor::focusedOutlineColourId, selection);
  setColour(CaretComponent::caretColourId, editorText);
  setColour(DirectoryContentsDisplayComponent::highlightColourId, Colour(0xFFD7D1B5));
  setColour(ProgressBar::backgroundColourId, background);
  setColour(ProgressBar::foregroundColourId, colours[L"CPU Meter Colour"]);
}

//------------------------------------------------------------------------------
BranchesLAF::~BranchesLAF()
{
	
}

//------------------------------------------------------------------------------
void BranchesLAF::drawButtonBackground(Graphics &g,
									   Button &button,
									   const Colour &backgroundColour,
									   bool isMouseOverButton,
									   bool isButtonDown)
{
  if (dynamic_cast<AlertWindow*>(button.getParentComponent()))
    return AlertTheme::drawButtonBackground(g, button, backgroundColour,
                                            isMouseOverButton, isButtonDown);
  const auto& colours = ColourScheme::getInstance().colours;
  const auto face = colours.at(L"Button Colour");
  const auto ink = face.contrasting(colours.at(L"Text Colour"), 0.55f);
  const auto focused = button.hasKeyboardFocus(false);
  const auto bounds = button.getLocalBounds().toFloat().reduced(focused ? 1.0f : 0.5f);
  const auto active = isButtonDown || button.getToggleState();
  const auto fill = active ? face.overlaidWith(colours.at(L"Button Highlight"))
                           : face.interpolatedWith(ink, isMouseOverButton ? 0.10f : 0.0f);
  g.setColour(fill);
  g.fillRoundedRectangle(bounds, 4.0f);
  g.setColour(ink.withMultipliedAlpha(focused ? 1.0f : 0.48f));
  g.drawRoundedRectangle(bounds, 4.0f, focused ? 2.0f : 1.0f);
}

//------------------------------------------------------------------------------
void BranchesLAF::drawButtonText(Graphics &g,
								 TextButton &button,
								 bool isMouseOverButton,
								 bool isButtonDown)
{
  if (dynamic_cast<AlertWindow*>(button.getParentComponent()))
    return AlertTheme::drawButtonText(g, button, isMouseOverButton, isButtonDown);

	int inc;

	const auto buttonFont = getTextButtonFont(button, button.getHeight());
  g.setFont(buttonFont);
    g.setColour (ColourScheme::getInstance().colours[L"Text Colour"]
                       .withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.5f));

    const int yIndent = jmin (4, button.proportionOfHeight (0.3f));
    const int cornerSize = jmin (button.getHeight(), button.getWidth()) / 2;

    const int fontHeight = roundFloatToInt (buttonFont.getHeight() * 0.6f);
    const int leftIndent  = jmin (fontHeight, 2 + cornerSize / (button.isConnectedOnLeft() ? 4 : 2));
    const int rightIndent = jmin (fontHeight, 2 + cornerSize / (button.isConnectedOnRight() ? 4 : 2));

	if(isButtonDown)
		inc = 1;
	else
		inc = 0;

    g.drawFittedText (button.getButtonText(),
                      leftIndent+inc,
                      yIndent+inc,
                      button.getWidth() - leftIndent - rightIndent,
                      button.getHeight() - yIndent * 2,
                      Justification::centred, 2);
}

//------------------------------------------------------------------------------
void BranchesLAF::drawScrollbar(Graphics& g, ScrollBar& scrollbar,
                                 int x, int y, int width, int height,
                                 bool vertical, int thumbStartPosition,
                                 int thumbSize, bool hovered, bool down)
{
  const auto base = scrollbar.isColourSpecified(ScrollBar::backgroundColourId)
    ? scrollbar.findColour(ScrollBar::backgroundColourId)
    : ColourScheme::getInstance().colours[L"Window Background"];
  const auto ink = base.contrasting();
  g.setColour(base.interpolatedWith(ink, 0.13f));
  g.fillRect(x, y, width, height);
  if (thumbSize <= 0) return;

  const auto thumb = vertical
    ? Rectangle<float>(static_cast<float>(x), static_cast<float>(thumbStartPosition),
                       static_cast<float>(width), static_cast<float>(thumbSize))
    : Rectangle<float>(static_cast<float>(thumbStartPosition), static_cast<float>(y),
                       static_cast<float>(thumbSize), static_cast<float>(height));
  g.setColour(base.interpolatedWith(ink, hovered || down ? 0.68f : 0.48f));
  g.fillRoundedRectangle(thumb.reduced(2.0f), 4.0f);
}

//------------------------------------------------------------------------------
void BranchesLAF::drawMenuBarBackground(Graphics &g,
									    int width,
									    int height,
									    bool isMouseOverBar,
									    MenuBarComponent &menuBar)
{
	/*GradientBrush grad(Colour(0xFFEEECE1).brighter(0.8f),
					   0.0f,
					   0.0f,
					   Colour(0xFFEEECE1).darker(0.05f),
					   0.0f,
					   (float)height,
					   false);*/
	Colour col = ColourScheme::getInstance().colours[L"Window Background"];

	ColourGradient grad(col.brighter(0.8f),
					    0.0f,
					    0.0f,
					    col.darker(0.05f),
					    0.0f,
					    (float)height,
					    false);

	//g.setBrush(&grad);
	g.setGradientFill(grad);
	g.fillRect(0.0f, 0.0f, (float)width, (float)height);

	g.setColour(Colour(0x30000000));
	g.fillRect(0.0f, (float)height-1.0f, (float)width, 1.0f);
}

//------------------------------------------------------------------------------
Font BranchesLAF::getMenuBarFont(MenuBarComponent &menuBar,
								 int itemIndex,
								 const String &itemText)
{
	return Font(15.0f);
}

//------------------------------------------------------------------------------
void BranchesLAF::drawMenuBarItem(Graphics &g,
								  int width,
								  int height,
								  int itemIndex,
								  const String &itemText,
								  bool isMouseOverItem,
								  bool isMenuOpen,
								  bool isMouseOverBar,
								  MenuBarComponent &menuBar)
{
	map<String, Colour>& colours = ColourScheme::getInstance().colours;

	if (! menuBar.isEnabled())
    {
        g.setColour (colours[L"Text Colour"].withMultipliedAlpha (0.5f));
    }
    else if (isMenuOpen || isMouseOverItem)
    {
        g.fillAll (colours[L"Menu Selection Colour"]);
		g.setColour (findColour(PopupMenu::highlightedTextColourId));
    }
    else
    {
        g.setColour (colours[L"Text Colour"]);
    }

    g.setFont (getMenuBarFont (menuBar, itemIndex, itemText));
    g.drawFittedText (itemText, 0, 0, width, height, Justification::centred, 1);
}

//------------------------------------------------------------------------------
int BranchesLAF::getMenuBarItemWidth(MenuBarComponent &menuBar,
									 int itemIndex,
									 const String &itemText)
{
	return GlyphArrangement::getStringWidthInt(getMenuBarFont(menuBar, itemIndex, itemText), itemText) + menuBar.getHeight() - 8;
}

//------------------------------------------------------------------------------
void BranchesLAF::drawPopupMenuBackground(Graphics &g, int width, int height)
{
	Path highlight, shadow;

	g.fillAll(ColourScheme::getInstance().colours[L"Window Background"]);

	highlight.startNewSubPath(2.0f, (float)(height-3));
	highlight.lineTo(2.0f, 2.0f);
	//highlight.quadraticTo(2.0f, 2.0f, 4.0f, 2.0f);
	highlight.lineTo((float)width, 2.0f);
	g.setColour(Colour(0xB0FFFFFF));
	g.strokePath(highlight, PathStrokeType(1.0f,
										   PathStrokeType::curved,
										   PathStrokeType::rounded));

	//Draw shadow.
	shadow.startNewSubPath(3.0f, (float)(height-2));
	shadow.lineTo((float)(width-2),
				  (float)(height-2));
	/*shadow.quadraticTo((float)(width-2),
						  (float)(height-2),
						  (float)(width-2),
						  (float)(height-4));*/
	shadow.lineTo((float)(width-2), 3.0f);
	g.setColour(Colour(0x20000000));
	g.strokePath(shadow, PathStrokeType(1.0f,
										PathStrokeType::curved,
										PathStrokeType::rounded));

    g.setColour(Colour(0x60000000));
    g.drawRect(0, 0, width, height);
}

//------------------------------------------------------------------------------
const Drawable *BranchesLAF::getDefaultFolderImage()
{
	static DrawableImage im;

	if(im.getImage().isNull())
		im.setImage(ImageCache::getFromMemory(LookAndFeelImages::lookandfeelfolder_32_png, LookAndFeelImages::lookandfeelfolder_32_pngSize));

	return &im;
}

//------------------------------------------------------------------------------
void BranchesLAF::drawComboBox(Graphics& g, int width, int height, bool buttonDown,
                                int buttonX, int buttonY, int buttonW, int buttonH,
                                ComboBox& box)
{
  const auto background = ColourScheme::getInstance().colours[L"Text Editor Colour"];
  const auto ink = background.contrasting();
  g.setColour(background);
  g.fillRect(0, 0, width, height);
  const bool focused = box.isEnabled() && box.hasKeyboardFocus(false);
  g.setColour(focused ? ink : background.interpolatedWith(ink, 0.3f));
  g.drawRect(0, 0, width, height, focused ? 2 : 1);
  if (buttonDown)
  {
    g.setColour(background.interpolatedWith(ink, 0.1f));
    g.fillRect(buttonX, buttonY + 1, buttonW - 1, buttonH - 2);
  }
  const auto cx = buttonX + buttonW * 0.5f;
  const auto cy = buttonY + buttonH * 0.5f;
  Path chevron;
  chevron.startNewSubPath(cx - 4.5f, cy - 2.0f);
  chevron.lineTo(cx, cy + 2.5f);
  chevron.lineTo(cx + 4.5f, cy - 2.0f);
  g.setColour(ink.withAlpha(box.isEnabled() ? 0.8f : 0.3f));
  g.strokePath(chevron, PathStrokeType(1.7f, PathStrokeType::curved, PathStrokeType::rounded));
}

//------------------------------------------------------------------------------
void BranchesLAF::drawProgressBar(Graphics& g,
								  ProgressBar& progressBar,
								  int width,
								  int height,
								  double progress,
								  const String& textToShow)
{
	/*GradientBrush grad(progressBar.findColour(ProgressBar::backgroundColourId).darker(0.2f),
					   0.0f,
					   0.0f,
					   progressBar.findColour(ProgressBar::backgroundColourId),
					   0.0f,
					   (float)height,
					   false);*/
	map<String, Colour>& colours = ColourScheme::getInstance().colours;
	ColourGradient grad(colours[L"Window Background"].darker(0.2f),
					    0.0f,
					    0.0f,
					    colours[L"Window Background"],
					    0.0f,
					    (float)height,
					    false);

	//Draw the background.
	//g.setBrush(&grad);
	g.setGradientFill(grad);
	g.fillRect(0.0f, 0.0f, (float)width, (float)height);
	g.setColour(Colour(0x80000000));
	g.drawRect(0, 0, width, height, 1);

	//Draw the foreground.
	g.setColour(Colour(0x80000000));
	g.drawRoundedRectangle(1.0f,
						   1.0f,
						   (float)(width-2)*(float)progress,
						   (float)(height-2),
						   2.0f,
						   1.0f);
	g.setColour(colours[L"CPU Meter Colour"]);
	g.fillRoundedRectangle(1.0f,
						   1.0f,
						   (float)(width-2)*(float)progress,
						   (float)(height-2),
						   2.0f);

	g.setColour(Colour(0x08000000));
	g.fillRoundedRectangle(1.0f,
						   (float)(height/2),
						   (float)(width-2)*(float)progress,
						   (float)(height-2),
						   2.0f);

  if (textToShow.isEmpty())
    return;

  // The fill can cross the middle of a digit. Contrast each side with
  // its own background while keeping the percentage centred on the bar.
  const int split = 1 + roundToInt((width - 2) * jlimit(0.0, 1.0, progress));
  const auto drawPercentage = [&](int left, int right, Colour background)
  {
    Graphics::ScopedSaveState state(g);
    if (g.reduceClipRegion(left, 0, right - left, height))
    {
      g.setColour(background.contrasting());
      g.setFont(FontOptions(17.0f, Font::bold));
      g.drawText(textToShow, 2, 1, width - 4, height - 2, Justification::centred, true);
    }
  };

  drawPercentage(0, split, colours[L"CPU Meter Colour"]);
  drawPercentage(split, width, colours[L"Window Background"]);
}

//------------------------------------------------------------------------------
void BranchesLAF::drawKeymapChangeButton(Graphics &g,
										 int width,
										 int height,
										 Button &button,
										 const String &keyDescription)
{
	map<String, Colour>& colours = ColourScheme::getInstance().colours;

	if(keyDescription.isNotEmpty())
    {
		drawButtonBackground(g,
							 button,
							 colours[L"Button Colour"],
							 button.isOver(),
							 button.isDown());

		g.setColour(colours[L"Text Colour"]);
        g.setFont(height * 0.6f);
        g.drawFittedText(keyDescription,
                         3,
						 0,
						 width - 6,
						 height,
                         Justification::centred,
						 1);
	}
	else
	{
		const float thickness = 7.0f;
        const float indent = 22.0f;

        Path p;
        p.addEllipse(0.0f, 0.0f, 100.0f, 100.0f);
        p.addRectangle(indent,
					   50.0f - thickness,
					   100.0f - indent * 2.0f,
					   thickness * 2.0f);
        p.addRectangle(50.0f - thickness,
					   indent,
					   thickness * 2.0f,
					   50.0f - indent - thickness);
        p.addRectangle(50.0f - thickness,
					   50.0f + thickness,
					   thickness * 2.0f,
					   50.0f - indent - thickness);
        p.setUsingNonZeroWinding(false);

        g.setColour(colours[L"Text Colour"].withAlpha(button.isDown() ? 0.7f : (button.isOver() ? 0.5f : 0.3f)));
        g.fillPath(p,
				   p.getTransformToScaleToFit(2.0f,
				   2.0f,
				   width - 4.0f,
				   height - 4.0f,
				   true));
	}
}

//------------------------------------------------------------------------------
void BranchesLAF::drawLabel(Graphics& g, Label& label)
{
  // JUCE 9 overlays an intentionally transparent accessibility label on
  // the alert's title and message. Respect its colour before applying the theme.
  if (dynamic_cast<AlertWindow*>(label.getParentComponent()) != nullptr)
  {
    LookAndFeel_V2::drawLabel(g, label);
    return;
  }

    g.fillAll(label.findColour(Label::backgroundColourId));

    if(!label.isBeingEdited())
    {
        const float alpha = label.isEnabled() ? 1.0f : 0.5f;

    auto& palette = ColourScheme::getInstance().colours;
    g.setColour(palette[label.getName() == "titleLabel" ? "Plugin Title Colour" : "Text Colour"]);
        g.setFont(label.getFont());
        g.drawFittedText(label.getText(),
                         label.getBorderSize().subtractedFrom(label.getLocalBounds()),
                         label.getJustificationType(),
                         jmax(1, (int)(label.getHeight()/label.getFont().getHeight())),
                         label.getMinimumHorizontalScale());

        g.setColour(label.findColour(Label::outlineColourId).withMultipliedAlpha(alpha));
        g.drawRect(0, 0, label.getWidth(), label.getHeight());
    }
    else if (label.isEnabled())
    {
        g.setColour(label.findColour(Label::outlineColourId));
        g.drawRect(0, 0, label.getWidth(), label.getHeight());
    }
}

//------------------------------------------------------------------------------
void BranchesLAF::drawToggleButton(Graphics& g,
                                   ToggleButton& button,
                                   bool isMouseOverButton,
                                   bool isButtonDown)
{
    if(button.hasKeyboardFocus (true))
    {
		g.setColour(ColourScheme::getInstance().colours[L"List Selected Colour"]);
        g.drawRect(0, 0, button.getWidth(), button.getHeight());
    }

    float fontSize = jmin(15.0f, button.getHeight() * 0.75f);
    const float tickWidth = fontSize * 1.1f;

    drawTickBox(g, button, 4.0f, (button.getHeight() - tickWidth) * 0.5f,
                tickWidth, tickWidth,
                button.getToggleState(),
                button.isEnabled(),
                isMouseOverButton,
                isButtonDown);

	g.setColour(ColourScheme::getInstance().colours[L"Text Colour"]);
    g.setFont(fontSize);

    if (! button.isEnabled())
        g.setOpacity (0.5f);

    const int textX = (int) tickWidth + 5;

    g.drawFittedText(button.getButtonText(),
                     textX, 0,
                     button.getWidth() - textX - 2, button.getHeight(),
                     Justification::centredLeft, 10);
}

//------------------------------------------------------------------------------
void BranchesLAF::drawTickBox(Graphics& g,
                              Component& component,
                              float x, float y, float w, float h,
                              bool ticked,
                              bool isEnabled,
                              bool isMouseOverButton,
                              bool isButtonDown)
{
  const auto& colours = ColourScheme::getInstance().colours;
  const auto face = colours.at(L"Tick Box Colour");
  const auto ink = face.contrasting(colours.at(L"Vector Colour"), 0.55f);
  const auto alpha = isEnabled ? 1.0f : 0.45f;
  const auto size = jmin(w, h) * 0.8f;
  const Rectangle<float> box(x + (w - size) * 0.5f, y + (h - size) * 0.5f, size, size);
  const auto* button = dynamic_cast<Button*>(&component);
  const bool radio = button != nullptr && button->getRadioGroupId() != 0;
  const auto radius = radio ? size * 0.5f : 2.0f;
  g.setColour(face.withMultipliedAlpha(alpha));
  g.fillRoundedRectangle(box, radius);
  const bool focus = component.hasKeyboardFocus(false);
  g.setColour(ink.withMultipliedAlpha(alpha));
  g.drawRoundedRectangle(box, radius, focus || isMouseOverButton || isButtonDown ? 2.0f : 1.0f);
  if (!ticked)
    return;

  if (radio)
  {
    g.fillEllipse(box.reduced(size * 0.23f));
    return;
  }

  Path tick;
  tick.startNewSubPath(0.18f, 0.5f);
  tick.lineTo(0.41f, 0.74f);
  tick.lineTo(0.82f, 0.24f);
  tick.applyTransform(AffineTransform::scale(size).translated(box.getX(), box.getY()));
  g.strokePath(tick, PathStrokeType(size * 0.16f, PathStrokeType::curved, PathStrokeType::rounded));
}

//------------------------------------------------------------------------------
void BranchesLAF::fillTextEditorBackground(Graphics& g, int /*width*/, int /*height*/,
                                           TextEditor& textEditor)
{
	g.fillAll(ColourScheme::getInstance().colours[L"Text Editor Colour"]);
}

//------------------------------------------------------------------------------
void BranchesLAF::drawCallOutBoxBackground(CallOutBox &box,
										   Graphics &g,
										   const Path &path,
										   Image &cachedImage)
{
	Image content(Image::ARGB, box.getWidth(), box.getHeight(), true);

    {
        Graphics g2(content);

		g2.setColour(ColourScheme::getInstance().colours[L"Window Background"].withAlpha(0.9f));
        g2.fillPath(path);

        g2.setColour(Colours::black.withAlpha(0.8f));
        g2.strokePath(path, PathStrokeType(2.0f));
    }

    DropShadowEffect shadow;
	DropShadow shad(Colours::black.withAlpha(0.5f), 5, Point<int>(2, 2));
    shadow.setShadowProperties(shad);
    shadow.applyEffect(content, g, 1.0f, 1.0f);
}
