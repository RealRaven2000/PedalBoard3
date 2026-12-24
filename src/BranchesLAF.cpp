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
BranchesLAF::BranchesLAF():
LookAndFeel_V2()
{
  refreshThemeColours();
}

void BranchesLAF::refreshThemeColours()
{
  auto& colours = ColourScheme::getInstance().colours;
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
  setColour(AlertWindow::backgroundColourId, background);
  setColour(AlertWindow::textColourId, text);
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
	Path highlight, shadow;
	Colour buttonCol = ColourScheme::getInstance().colours[L"Button Colour"];
	/*GradientBrush grad(backgroundColour.brighter(0.8f),
					   0.0f,
					   0.0f,
					   backgroundColour.darker(0.05f),
					   0.0f,
					   (float)(button.getHeight()),
					   false);*/
	/*ColourGradient grad(backgroundColour.brighter(0.8f),
					    0.0f,
					    0.0f,
					    backgroundColour.darker(0.05f),
					    0.0f,
					    (float)(button.getHeight()),
					    false);*/
	ColourGradient grad(buttonCol.brighter(0.8f),
					    0.0f,
					    0.0f,
					    buttonCol.darker(0.05f),
					    0.0f,
					    (float)(button.getHeight()),
					    false);

	g.setColour(Colours::black);
	g.drawRoundedRectangle(1.0f,
						   1.0f,
						   (float)(button.getWidth()-2),
						   (float)(button.getHeight()-2),
						   4.0f,
						   1.0f);
	//g.setColour(Colour(0xFFEEECE1));
	//g.setColour(backgroundColour);
	//g.setBrush(&grad);
	g.setGradientFill(grad);
	g.fillRoundedRectangle(1.0f,
						   1.0f,
						   (float)(button.getWidth()-2),
						   (float)(button.getHeight()-2),
						   4.0f);

	/*g.setColour(Colour(0x08000000));
	g.fillRoundedRectangle(1.0f,
						   (float)(button.getHeight()/2),
						   (float)(button.getWidth()-2),
						   (float)(button.getHeight()-2),
						   4.0f);*/

	//Draw mouse over.
	if(isMouseOverButton)
	{
		g.setColour(ColourScheme::getInstance().colours[L"Button Highlight"]);
		g.drawRoundedRectangle(2.0f,
							   2.0f,
							   (float)(button.getWidth()-4),
							   (float)(button.getHeight()-4),
							   4.0f,
							   3.0f);
	}

	//Draw highlight.
	highlight.startNewSubPath(2.0f, (float)(button.getHeight()-3));
	highlight.lineTo(2.0f, 4.0f);
	highlight.quadraticTo(2.0f, 2.0f, 4.0f, 2.0f);
	highlight.lineTo((float)(button.getWidth()-3), 2.0f);
	if(!isButtonDown)
	{
		if(!isMouseOverButton)
			g.setColour(buttonCol.brighter(1.0f).withAlpha(0.69f));
		else
			g.setColour(buttonCol.brighter(1.0f).withAlpha(0.38f));
		g.strokePath(highlight, PathStrokeType(2.0f,
											   PathStrokeType::curved,
											   PathStrokeType::rounded));
	}
	else
	{
		g.setColour(Colour(0x20000000));
		g.strokePath(highlight, PathStrokeType(1.0f,
											   PathStrokeType::curved,
											   PathStrokeType::rounded));
	}

	//Draw shadow.
	shadow.startNewSubPath(3.0f, (float)(button.getHeight()-2));
	shadow.lineTo((float)(button.getWidth()-4),
				  (float)(button.getHeight()-2));
	shadow.quadraticTo((float)(button.getWidth()-2),
						  (float)(button.getHeight()-2),
						  (float)(button.getWidth()-2),
						  (float)(button.getHeight()-4));
	shadow.lineTo((float)(button.getWidth()-2), 3.0f);
	if(!isButtonDown)
	{
		g.setColour(Colour(0x20000000));
		g.strokePath(shadow, PathStrokeType(1.0f,
											PathStrokeType::curved,
											PathStrokeType::rounded));
	}
	else
	{
		if(!isMouseOverButton)
			g.setColour(buttonCol.brighter(1.0f).withAlpha(0.69f));
		else
			g.setColour(buttonCol.brighter(1.0f).withAlpha(0.38f));
		g.strokePath(shadow, PathStrokeType(2.0f,
											PathStrokeType::curved,
											PathStrokeType::rounded));
	}
}

//------------------------------------------------------------------------------
void BranchesLAF::drawButtonText(Graphics &g,
								 TextButton &button,
								 bool isMouseOverButton,
								 bool isButtonDown)
{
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
	return getMenuBarFont(menuBar, itemIndex, itemText)
            .getStringWidth(itemText) + menuBar.getHeight() - 8;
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

	//Draw the text.
	g.setColour(Colour(0x80000000));
	g.drawText(textToShow,
			   2,
			   1,
			   width-4,
			   height-2,
			   Justification(Justification::horizontallyCentred),
			   true);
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
    g.fillAll(label.findColour(Label::backgroundColourId));

    if(!label.isBeingEdited())
    {
        const float alpha = label.isEnabled() ? 1.0f : 0.5f;

		g.setColour(ColourScheme::getInstance().colours[L"Text Colour"]);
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
    const float boxSize = w * 0.7f;

    drawGlassSphere(g, x, y + (h - boxSize) * 0.5f, boxSize,
					ColourScheme::getInstance().colours[L"Tick Box Colour"].withMultipliedAlpha(isEnabled ? 1.0f : 0.5f),
                    isEnabled ? ((isButtonDown || isMouseOverButton) ? 1.1f : 0.5f) : 0.3f);

    if(ticked)
    {
        Path tick;
		Colour tempCol = ColourScheme::getInstance().colours[L"Vector Colour"];
        tick.startNewSubPath(1.5f, 3.0f);
        tick.lineTo(3.0f, 6.0f);
        tick.lineTo(6.0f, 0.0f);

		g.setColour(isEnabled ? tempCol : tempCol.withAlpha(0.25f));

        const AffineTransform trans(AffineTransform::scale(w / 9.0f, h / 9.0f)
                                         .translated(x, y));

        g.strokePath(tick, PathStrokeType(2.5f), trans);
    }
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
