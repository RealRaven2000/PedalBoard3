#pragma once
#include "../JuceLibraryCode/JuceHeader.h"

class MainPanel;

class PatchOrganiser : public Component, private ListBoxModel,
                       private Button::Listener, private TextEditor::Listener
{
public:
  PatchOrganiser(MainPanel&);
  void captureEmptyBoard();
  void refresh();
  void updateAppearance();
  void toggleManager();
  void resized() override;
  void paint(Graphics&) override;
  bool keyPressed(const KeyPress&) override;

private:
  struct Editor : TextEditor
  {
    bool keyPressed(const KeyPress&) override;
    void mouseDown(const MouseEvent& e) override;
  };

  void filter(const String&);
  void closePanel();
  void activate(int);
  String uniqueName(String base) const;
  void append(XmlElement*, String);
  void applyName();
  void buttonClicked(Button*) override;
  void textEditorTextChanged(TextEditor&) override;
  void textEditorFocusLost(TextEditor&) override;
  int getNumRows() override;
  void paintListBoxItem(int, Graphics&, int, int, bool) override;
  Component* refreshComponentForRow(int, bool, Component*) override;
  void listBoxItemClicked(int, const MouseEvent&) override;
  void returnKeyPressed(int) override;

  MainPanel& board;
  Editor search, rename;
  struct FlatButton : TextButton
  {
    void paintButton(Graphics&, bool, bool) override;
    std::unique_ptr<Drawable> image;
    Colour imageInk = Colours::white;
  };

  struct ActivationCell final : Component
  {
    ActivationCell();
    void resized() override;
    struct ActivateButton final : FlatButton
    {
      bool showPrompt = false;
      bool keyboardFocus = false;

      void focusGained(FocusChangeType cause) override
      {
        FlatButton::focusGained(cause);
        keyboardFocus = cause == focusChangedByTabKey;
        repaint();
      }

      void focusLost(FocusChangeType cause) override
      {
        FlatButton::focusLost(cause);
        keyboardFocus = false;
        repaint();
      }

      void paintButton(Graphics&, bool, bool) override;
    } button;
  };

  void showHelp(Component*);
  void mouseEnter(const MouseEvent&) override;
  void mouseExit(const MouseEvent&) override;
  void selectedRowsChanged(int) override;
  void selectForEditing(int);
  void deleteSelected();
  int selectedPatch = 0;
  String help;
  std::unique_ptr<XmlElement> emptyBoard;
  FlatButton copy, gear, fresh, duplicate, remove, startup, ok, done;
  Component panel;
  ListBox list;
  Array<int> matches;
  bool managing = false;
};
