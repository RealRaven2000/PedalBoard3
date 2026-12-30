#include "MainPanel.h"
#include "PatchOrganiser.h"
#include "ColourScheme.h"
#include "JuceHelperStuff.h"

void PatchOrganiser::Editor::mouseDown(const MouseEvent& e)
{
  TextEditor::mouseDown(e);
  selectAll();
  auto* controls = findParentComponentOfClass<PatchOrganiser>();
  if (this == &controls->search)
  {
    controls->managing = false;
    controls->filter(String());
  }
}

bool PatchOrganiser::Editor::keyPressed(const KeyPress& key)
{
  auto* controls = findParentComponentOfClass<PatchOrganiser>();
  if (key == KeyPress::escapeKey || key == KeyPress::returnKey ||
      (this == &controls->search && (key == KeyPress::upKey || key == KeyPress::downKey)))
    return controls->keyPressed(key);
  return TextEditor::keyPressed(key);
}

PatchOrganiser::PatchOrganiser(MainPanel& owner) : board(owner)
{
  addAndMakeVisible(search);
  addChildComponent(panel);
  panel.addAndMakeVisible(list);
  panel.addChildComponent(rename);
  search.setName("Search patches");
  rename.setName("Patch name");
  for (auto* editor : { &search, &rename })
  {
    editor->setSelectAllWhenFocused(true);
    editor->addListener(this);
  }
  list.setModel(this);
  list.setName("Patches");
  list.setRowHeight(24);

  const String copyPath = "M8 8H21V21H8Z M5 16H3V3H16V5";
  auto setup = [this](Component& parent, FlatButton& button, String path, String name)
  {
    parent.addAndMakeVisible(button);
    button.setName(name);
    button.setTooltip(name);

    button.addListener(this);
    if (path.isNotEmpty())
    {
      button.image = Drawable::createFromSVGString(
        "<svg xmlns='http://www.w3.org/2000/svg' width='24' height='24' viewBox='0 0 24 24'>"
        "<path fill='none' stroke='white' stroke-width='1.8' stroke-linejoin='round' "
        "stroke-linecap='round' d='" + path + "'/></svg>");
    }
  };
  setup(*this, copy, copyPath, "Copy active patch");
  setup(*this, gear, "M10 2H14L15 5L17 6L20 5L22 9L19 11V13L22 15L20 19L17 18L15 19L14 22H10L9 19L7 18L4 19L2 15L5 13V11L2 9L4 5L7 6L9 5Z M15.5 12A3.5 3.5 0 1 1 8.5 12A3.5 3.5 0 1 1 15.5 12Z",
        "Manage patches");
  setup(panel, fresh, "M12 20H4V3H16V12 M17 13V22M13 17.5H21", "New empty patch");
  setup(panel, duplicate, copyPath, "Copy patch");
  setup(panel, remove, "M3 6H21M9 6V3H15V6M5 6L6 21H18L19 6M10 10V17M14 10V17", "Delete patch");
  setup(panel, startup, "M2 11L11 3L20 11M5 9V20H11M18 13V22M14 17H22", "Copy from default");
  setup(panel, ok, {}, "Confirm patch name");
  ok.setButtonText("Apply");
  setup(panel, done, "M5 5L19 19M19 5L5 19", "Close patch manager");
  addMouseListener(this, true);
  updateAppearance();
}

void PatchOrganiser::updateAppearance()
{
  const auto palette = ColourScheme::getInstance().getDialogPalette();
  list.setColour(ListBox::backgroundColourId, palette.field);
  for (auto* editor : { &search, &rename })
  {
    editor->setColour(TextEditor::backgroundColourId, palette.field);
    editor->setColour(TextEditor::textColourId, palette.ink);
    editor->setColour(TextEditor::outlineColourId, palette.border);
    editor->setColour(TextEditor::focusedOutlineColourId, palette.editorFocus);
    editor->setColour(TextEditor::highlightColourId, palette.selection);
    editor->setColour(TextEditor::highlightedTextColourId, palette.ink);
    editor->applyColourToAllText(palette.ink, false);
  }
  for (auto* button : { &copy, &gear, &fresh, &duplicate, &remove, &startup, &done })
  {
    if (button->image)
    {
      button->image->replaceColour(button->imageInk, palette.ink);
      button->imageInk = palette.ink;
    }
  }
  repaint();
}

void PatchOrganiser::FlatButton::paintButton(Graphics& g, bool hover, bool down)
{
  const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
  const auto palette = ColourScheme::getInstance().getDialogPalette();
  const float opacity = isEnabled() ? 1.0f : 0.4f;
  if (getName() != "Close patch manager" || hover)
  {
    g.setColour((down ? palette.selection : hover ? palette.hover : palette.field).withAlpha(opacity));
    g.fillRoundedRectangle(bounds, 3);
    g.setColour((hover || hasKeyboardFocus(false) ? palette.focus : palette.border).withAlpha(opacity));
    g.drawRoundedRectangle(bounds, 3, 1);
  }
  if (image)
    image->drawWithin(g, bounds.withSizeKeepingCentre(17, 17), RectanglePlacement::centred,
                      opacity);
  else
  {
    g.setColour(palette.ink.withAlpha(opacity));
    g.drawText(getButtonText(), getLocalBounds(), Justification::centred);
  }
}

void PatchOrganiser::showHelp(Component* target)
{
  help = "Select a patch to rename it. Click Activate to load it on the board.";
  if (target == &fresh) help = "Create an empty patch in this set.";
  if (target == &duplicate) help = "Copy the selected patch with its latest edits.";
  if (target == &remove) help = remove.isEnabled() ? "Delete the selected patch after confirmation."
                                                  : "Switch patches first to delete the active patch.";
  if (target == &startup) help = "Copy the startup default into this set.";
  if (target == &done) help = "Close and discard any unconfirmed name.";
  if (target == &ok) help = "Save the name and keep the manager open.";
  if (target == &rename || rename.isParentOf(target)) help = "Enter saves the name. Esc cancels the edit.";
  if (target == &copy) help = "Copy the active board with its current edits.";
  if (target == &gear) help = "Close the patch manager.";
  repaint();
}

void PatchOrganiser::mouseEnter(const MouseEvent& e) { if (managing) showHelp(e.eventComponent); }
void PatchOrganiser::mouseExit(const MouseEvent&) { if (managing) showHelp(this); }

void PatchOrganiser::captureEmptyBoard()
{
  // Capture the initial I/O nodes before the startup file loads any plug-ins.
  emptyBoard.reset(new XmlElement(*board.patches[board.currentPatch]));
  emptyBoard->setAttribute("tempo", 120.0);
}

void PatchOrganiser::resized()
{
  search.setBounds(56, getHeight()-33, 160, 24);
  copy.setBounds(222, getHeight()-33, 24, 24);
  gear.setBounds(248, getHeight()-33, 24, 24);
  const int width = managing ? 435 : 216;
  const int height = jmin(getHeight()-44, managing ? 420 : 8 + 24*jlimit(1, 10, matches.size()));
  panel.setBounds(managing ? gear.getRight()-185 : search.getX(), search.getY()-height-4, width, height);
  list.setBounds(4, managing ? 74 : 4, width-8, height-(managing ? 152 : 8));
  int x = 10;
  for (auto* button : { &fresh, &duplicate, &remove, &startup })
  {
    button->setBounds(x, 35, 34, 30);
    x += 40;
  }
  rename.setBounds(10, height-70, width-90, 28);
  ok.setBounds(width-74, height-70, 64, 28);
  done.setBounds(width-40, 6, 30, 26);
}

void PatchOrganiser::paint(Graphics& g)
{
  if (!panel.isVisible()) return;
  auto bounds = panel.getBounds();
  const auto palette = ColourScheme::getInstance().getDialogPalette();
  g.setColour(palette.face);
  g.fillRoundedRectangle(bounds.toFloat(), 5);
  g.setColour(palette.ink);
  g.drawRoundedRectangle(bounds.toFloat().reduced(1.0f), 4.0f, 2.0f);
  if (managing)
  {
    g.setFont(ColourScheme::captionFont(20.0f));
    g.drawText("Patch manager", bounds.getX()+10, bounds.getY(), 180, 34, Justification::centredLeft);
    g.setColour(palette.hint);
    g.setFont(14.0f);
    g.drawFittedText(help, bounds.getX()+10, bounds.getBottom()-40, bounds.getWidth()-20, 34,
                     Justification::centredLeft, 2);
  }
  else if (matches.isEmpty())
    g.drawText("No matching patches", bounds, Justification::centred);
}

void PatchOrganiser::filter(const String& query)
{
  const auto term = query.trim();
  matches.clear();
  for (int i = 0; i < board.patches.size(); ++i)
    if (term.isEmpty() || board.patchName(i).containsIgnoreCase(term))
      matches.add(i);

  for (auto* button : { &fresh, &duplicate, &remove, &startup, &ok, &done })
    button->setVisible(managing);
  rename.setVisible(managing);
  list.setVisible(!matches.isEmpty());
  panel.setVisible(true);
  resized();
  list.setRowHeight(managing ? 31 : 24);
  list.updateContent();
  if (!matches.isEmpty())
    list.selectRow(jmax(0, matches.indexOf(managing ? selectedPatch : board.currentPatch)));
  repaint();
}

void PatchOrganiser::refresh()
{
  const String name = board.patchName(board.currentPatch);
  search.setText(name, false);
  selectedPatch = board.currentPatch;
  rename.setText(name, false);
  ok.setEnabled(false);
  remove.setEnabled(false);
  if (managing) filter(String());
  else closePanel();
}

void PatchOrganiser::closePanel()
{
  managing = false;
  panel.setVisible(false);
  search.setText(board.patchName(board.currentPatch), false);
  repaint();
}

void PatchOrganiser::toggleManager()
{
  if (managing) closePanel();
  else
  {
    managing = true;
    showHelp(this);
    refresh();
    grabKeyboardFocus();
  }
}

int PatchOrganiser::getNumRows() { return matches.size(); }

namespace
{
  constexpr int activeColumnWidth = 88;

  void drawPatchAction(Graphics& g, Rectangle<int> bounds, const String& text, Colour ink)
  {
    g.setColour(ink);
    g.setFont(ColourScheme::captionFont(20.0f));
    g.drawText(text, bounds, Justification::centred);
  }
}

PatchOrganiser::ActivationCell::ActivationCell()
{
  // Let clicks outside the action pass through to the list's normal row selection.
  setInterceptsMouseClicks(false, true);
  button.setButtonText("Activate");
  addAndMakeVisible(button);
}

void PatchOrganiser::ActivationCell::resized()
{
  button.setBounds(getLocalBounds().removeFromRight(activeColumnWidth).reduced(8, 2));
}

void PatchOrganiser::ActivationCell::ActivateButton::paintButton(Graphics& g, bool hover, bool down)
{
  const auto palette = ColourScheme::getInstance().getDialogPalette();
  const auto bounds = getLocalBounds().toFloat().reduced(1.0f);
  if (!hover && !down && !keyboardFocus)
  {
    if (!showPrompt) return;
    Path outline, dashed;
    outline.addRoundedRectangle(bounds, 3.0f);
    const float dashes[] { 3.0f, 2.0f };
    PathStrokeType(1.0f).createDashedStroke(dashed, outline, dashes, 2);
    g.setColour(palette.focus.withAlpha(0.65f));
    g.fillPath(dashed);
    g.setColour(palette.ink);
    g.setFont(Font(FontOptions(13.0f)));
    g.drawText("Activate?", getLocalBounds(), Justification::centred);
    return;
  }
  g.setColour(palette.actionFill);
  g.fillRoundedRectangle(bounds, 3.0f);
  g.setColour(palette.checkmark);
  g.drawRoundedRectangle(bounds, 3.0f, 2.0f);
  drawPatchAction(g, getLocalBounds(), getButtonText(), palette.checkmark);
}

Component* PatchOrganiser::refreshComponentForRow(int row, bool selected, Component* existing)
{
  std::unique_ptr<ActivationCell> cell(static_cast<ActivationCell*>(existing));
  if (!managing || !isPositiveAndBelow(row, matches.size()) || matches[row] == board.currentPatch)
    return nullptr;

  if (!cell)
    cell = std::make_unique<ActivationCell>();

  // ListBox recycles row components as the list scrolls.
  const int index = matches[row];
  cell->button.showPrompt = selected;
  cell->button.repaint();
  cell->button.setName("Activate " + board.patchName(index));
  cell->button.onClick = [this, index]
  {
    if (managing && index != board.currentPatch)
      board.switchPatch(index);
  };
  return cell.release();
}

void PatchOrganiser::paintListBoxItem(int row, Graphics& g, int width, int height, bool selected)
{
  if (!isPositiveAndBelow(row, matches.size())) return;
  const auto palette = ColourScheme::getInstance().getDialogPalette();
  if (selected) g.fillAll(palette.selection);
  g.setColour(palette.ink);
  if (managing)
  {
    width -= activeColumnWidth;
    g.setColour(palette.ink.withAlpha(0.16f));
    g.drawVerticalLine(width, 0.0f, static_cast<float>(height));
    if (matches[row] == board.currentPatch)
      drawPatchAction(g, {width, 0, activeColumnWidth, height}, "Active", palette.focus);
    g.setColour(palette.ink);
  }
  g.setFont(Font(FontOptions(14.0f)));
  g.drawText(String(matches[row]+1).paddedLeft('0', 2) + "   " + board.patchName(matches[row]),
             8, 0, width-12, height, Justification::centredLeft);
}

void PatchOrganiser::activate(int row)
{
  if (!isPositiveAndBelow(row, matches.size())) return;
  const int index = matches[row];
  if (managing)
  {
    selectForEditing(index);
    return;
  }
  closePanel();
  board.switchPatch(index);
  refresh();
  grabKeyboardFocus();
}

void PatchOrganiser::listBoxItemClicked(int row, const MouseEvent&) { activate(row); }
void PatchOrganiser::returnKeyPressed(int row) { activate(row); }

void PatchOrganiser::textEditorFocusLost(TextEditor& editor)
{
  if (&editor == &search && !managing && !list.hasKeyboardFocus(true))
    closePanel();
}

void PatchOrganiser::textEditorTextChanged(TextEditor& editor)
{
  if (&editor == &search)
  {
    if (search.hasKeyboardFocus(false)) filter(search.getText());
  }
  else
  {
    const auto name = rename.getText().trim();
    ok.setEnabled(name.isNotEmpty() && name != board.patchName(selectedPatch));
  }
}

void PatchOrganiser::selectedRowsChanged(int row)
{
  if (managing && isPositiveAndBelow(row, matches.size()) && matches[row] != selectedPatch)
    selectForEditing(matches[row]);
}

void PatchOrganiser::selectForEditing(int index)
{
  selectedPatch = index;
  rename.setText(board.patchName(index), false);
  ok.setEnabled(false);
  remove.setEnabled(index != board.currentPatch && board.patches.size() > 1);
  list.selectRow(index);
  list.repaint();
}

void PatchOrganiser::applyName()
{
  const auto name = rename.getText().trim();
  if (name.isEmpty() || name == board.patchName(selectedPatch)) return;
  board.patches[selectedPatch]->setAttribute("name", name);
  board.changed();
  search.setText(board.patchName(board.currentPatch), false);
  selectForEditing(selectedPatch);
  gear.grabKeyboardFocus();
}

bool PatchOrganiser::keyPressed(const KeyPress& key)
{
  if (key == KeyPress::escapeKey)
  {
    if (rename.hasKeyboardFocus(false))
    {
      selectForEditing(selectedPatch);
      rename.setHighlightedRegion({ rename.getText().length(), rename.getText().length() });
      gear.grabKeyboardFocus();
    }
    else closePanel();
    return true;
  }
  if (key == KeyPress::returnKey)
  {
    if (rename.hasKeyboardFocus(false)) applyName();
    else if (panel.isVisible()) activate(list.getSelectedRow());
    return true;
  }
  if (search.hasKeyboardFocus(false) && (key == KeyPress::upKey || key == KeyPress::downKey))
  {
    if (!panel.isVisible()) filter(String());
    const int count = matches.size();
    if (count)
      list.selectRow((list.getSelectedRow()+count+(key == KeyPress::upKey ? -1 : 1)) % count);
    return true;
  }
  return false;
}

String PatchOrganiser::uniqueName(String base) const
{
  String name = base;
  for (int suffix = 2; ; ++suffix)
  {
    int i = 0;
    while (i < board.patches.size() && !board.patchName(i).equalsIgnoreCase(name)) ++i;
    if (i == board.patches.size()) break;
    name = base + " " + String(suffix);
  }
  return name;
}

void PatchOrganiser::append(XmlElement* patch, String base)
{
  patch->setAttribute("name", uniqueName(base));
  board.patches.add(patch);
  board.changed();
  managing = true;
  filter(String());
  selectForEditing(board.patches.size()-1);
  help = "Patch added. Click Activate at the right of its row to try it.";
  repaint();
}

void PatchOrganiser::deleteSelected()
{
  if (selectedPatch == board.currentPatch || board.patches.size() < 2) return;
  auto* target = board.patches[selectedPatch];
  if (!AlertWindow::showOkCancelBox(AlertWindow::WarningIcon, "Delete patch",
      "Delete " + board.patchName(selectedPatch) + "?", "Delete", "Cancel")) return;

  // A MIDI program change can arrive while the confirmation is open.
  const int index = board.patches.indexOf(target);
  if (index < 0 || index == board.currentPatch) return;
  delete board.patches.removeAndReturn(index);
  if (index < board.currentPatch) --board.currentPatch;
  board.programChangePatch = board.currentPatch;
  board.changed();
  filter(String());
  selectForEditing(jmin(index, board.patches.size()-1));
}

void PatchOrganiser::buttonClicked(Button* button)
{
  if (button == &gear) toggleManager();
  else if (button == &done) closePanel();
  else if (button == &ok) applyName();
  else if (button == &remove) deleteSelected();
  else if (button == &copy || button == &duplicate)
  {
    const int source = button == &copy ? board.currentPatch : selectedPatch;
    if (source == board.currentPatch) board.savePatch();
    append(new XmlElement(*board.patches[source]), board.patchName(source) + " copy");
  }
  else if (button == &fresh)
    append(new XmlElement(*emptyBoard), "Untitled");
  else if (button == &startup)
  {
    const auto file = JuceHelperStuff::getAppDataFolder().getChildFile("default.pdl");
    if (!file.existsAsFile())
    {
      append(new XmlElement(*emptyBoard), "Default");
      return;
    }
    auto root = XmlDocument::parse(file);
    auto* patch = root && root->hasTagName("Pedalboard2PatchFile") ? root->getChildByName("Patch") : nullptr;
    if (!patch || !patch->getChildByName("FILTERGRAPH"))
    {
      AlertWindow::showMessageBoxAsync(AlertWindow::WarningIcon, "Copy from default", "Cannot read default patch.");
      return;
    }
    append(new XmlElement(*patch), "Default");
  }
}
