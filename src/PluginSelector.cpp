#include "PluginSelector.h"
#include "BranchesLAF.h"
#include "ColourScheme.h"
#include "PropertiesSingleton.h"

#include <algorithm>
#include <set>
#include <vector>

namespace
{
  constexpr int headerHeight = 38;
  constexpr int groupHeight = 26;
  constexpr int rowHeight = 25;
  constexpr int statusHeight = 30;
  constexpr int minimumSelectorWidth = 300;
  constexpr int minimumSelectorHeight = 220;
  constexpr auto selectorWidthKey = "PluginSelectorWidth";
  constexpr auto selectorHeightKey = "PluginSelectorHeight";
  const Colour activeFill(0xffffda80);
  const Colour activeInk(0xff634204);
  const Colour favoriteFill(0xffffda44);
  const Colour favoriteOutline(0xff70500e);

  Colour textColour() { return ColourScheme::getInstance().colours[L"Text Colour"]; }
  Colour panelColour() { return ColourScheme::getInstance().colours[L"Window Background"]; }

  void drawStarGlyph(Graphics& g, Rectangle<float> bounds, bool active, Colour ink)
  {
    static const Path svgStar = Drawable::parseSVGPath(
      "M12 2.5 L14.9 8.7 L21.7 9.5 L16.7 14.1 L18 20.8 "
      "L12 17.4 L6 20.8 L7.3 14.1 L2.3 9.5 L9.1 8.7 Z");
    auto star = svgStar;
    const float side = jmin(bounds.getWidth(), bounds.getHeight());
    star.scaleToFit(bounds.getX() + side * 0.16f, bounds.getY() + side * 0.16f,
                    side * 0.68f, side * 0.68f, true);
    if (active)
    {
      g.setColour(favoriteFill);
      g.fillPath(star);
      g.setColour(favoriteOutline);
      g.strokePath(star, PathStrokeType(jmax(0.9f, side * 0.063f),
                                        PathStrokeType::curved, PathStrokeType::rounded));
    }
    else
    {
      g.setColour(ink);
      g.strokePath(star, PathStrokeType(1.65f, PathStrokeType::curved, PathStrokeType::rounded));
    }
  }

  void drawChooserIcon(Graphics& g, Rectangle<float> bounds)
  {
    g.setColour(Colour(0xff657841));
    g.fillRoundedRectangle(bounds, 4.0f);
    Path pulse;
    pulse.startNewSubPath(3.0f, 12.0f);
    pulse.lineTo(7.0f, 12.0f);
    pulse.lineTo(10.0f, 5.0f);
    pulse.lineTo(13.0f, 18.0f);
    pulse.lineTo(16.0f, 9.0f);
    pulse.lineTo(19.0f, 12.0f);
    pulse.lineTo(21.0f, 12.0f);
    pulse.applyTransform(AffineTransform::scale(bounds.getWidth() / 24.0f)
                           .translated(bounds.getX(), bounds.getY()));
    g.setColour(Colours::white);
    g.strokePath(pulse, PathStrokeType(1.6f, PathStrokeType::curved, PathStrokeType::rounded));
  }

  class SelectorLookAndFeel final : public BranchesLAF
  {
  public:
    int getCallOutBoxBorderSize(const CallOutBox&) override { return 8; }
    void drawTextEditorOutline(Graphics& g, int width, int height, TextEditor& editor) override
    {
      const bool focused = editor.hasKeyboardFocus(true) && !editor.isReadOnly();
      g.setColour(editor.findColour(focused ? TextEditor::focusedOutlineColourId
                                            : TextEditor::outlineColourId));
      g.drawRect(0, 0, width, height, focused ? 2 : 1);
    }
  };

  String categoryFor(const PluginDescription& plugin)
  {
    auto categories = StringArray::fromTokens(plugin.category, "|", "");
    categories.trim();
    categories.removeEmptyStrings();
    for (const auto& category : categories)
      if (!category.equalsIgnoreCase("Fx") && !category.equalsIgnoreCase("Effect") &&
          !category.equalsIgnoreCase("Instrument") && !category.equalsIgnoreCase("Other"))
        return category;
    return plugin.isInstrument ? "Instrument" : "Other";
  }

  String manufacturerFor(const PluginDescription& plugin)
  {
    auto name = plugin.manufacturerName.trim();
    return name.isEmpty() ? String("Other") : name;
  }

  struct Group
  {
    String name, key;
    Array<int> plugins;
    std::vector<Group> children;
  };

  Group& findGroup(std::vector<Group>& groups, const String& name, const String& key)
  {
    for (auto& group : groups)
      if (group.name.equalsIgnoreCase(name))
        return group;
    groups.push_back({ name, key, {}, {} });
    return groups.back();
  }

  class GroupingButton final : public Button
  {
  public:
    GroupingButton() : Button("Manufacturer / Category")
    {
      setClickingTogglesState(true);
      setTooltip("Manufacturer / Category");
    }

    void paintButton(Graphics& g, bool highlighted, bool down) override
    {
      auto bounds = getLocalBounds().toFloat().reduced(1.0f);
      const auto ink = textColour();
      g.setColour(panelColour().contrasting(0.13f));
      g.fillRoundedRectangle(bounds, bounds.getHeight() / 2.0f);
      g.setColour(ink.withAlpha(0.65f));
      g.drawRoundedRectangle(bounds, bounds.getHeight() / 2.0f, 1.5f);
      const auto side = bounds.getHeight() - 4.0f;
      auto thumb = Rectangle<float>(side, side).withCentre({ getToggleState()
        ? bounds.getRight() - 2.0f - side / 2.0f : bounds.getX() + 2.0f + side / 2.0f,
        bounds.getCentreY() });
      const Colour thumbColour(0xff657841);
      g.setColour(highlighted || down ? thumbColour.brighter(0.12f) : thumbColour);
      g.fillRoundedRectangle(thumb, side / 2.0f);
      g.setColour(Colours::white);
      g.setFont(Font(13.0f, Font::bold));
      g.drawText(getToggleState() ? "C" : "M", thumb.toNearestInt(), Justification::centred);
    }
  };

  class ResultButton final : public Button
  {
  public:
    ResultButton(const String& label, bool isHeading, bool open, int count = 0)
      : Button(label), heading(isHeading), expanded(open), pluginCount(count)
    {
      setTooltip(label);
    }

    void paintButton(Graphics& g, bool highlighted, bool down) override
    {
      auto bounds = getLocalBounds();
      if (highlighted || down || hasKeyboardFocus(false) || (heading && expanded))
      {
        g.setColour(panelColour().contrasting(expanded ? 0.13f : 0.08f));
        g.fillRect(bounds);
      }
      g.setColour(textColour());
      if (heading)
      {
        auto arrow = bounds.removeFromLeft(23).toFloat().reduced(8.0f, 9.0f);
        Path symbol;
        if (expanded)
          symbol.addTriangle(arrow.getX(), arrow.getY(), arrow.getRight(), arrow.getY(),
                             arrow.getCentreX(), arrow.getBottom());
        else
          symbol.addTriangle(arrow.getX(), arrow.getY(), arrow.getX(), arrow.getBottom(),
                             arrow.getRight(), arrow.getCentreY());
        g.fillPath(symbol);
        g.setFont(Font(12.0f));
        g.drawText(String(pluginCount), bounds.removeFromRight(35).reduced(4, 0),
                   Justification::centredRight);
      }
      g.setFont(heading ? ColourScheme::captionFont(18.5f) : Font(14.0f));
      g.drawFittedText(getName(), bounds.reduced(3, 0), Justification::centredLeft, 1, 0.8f);
      if (heading)
      {
        g.setColour(textColour().withAlpha(0.13f));
        g.drawHorizontalLine(getHeight() - 1, 0.0f, float(getWidth()));
      }
    }

  private:
    bool heading, expanded;
    int pluginCount;
  };

  class SelectorCallOutBox final : public CallOutBox
  {
  public:
    SelectorCallOutBox(Component& content, Rectangle<int> anchor)
      : CallOutBox(content, anchor, nullptr), selectorContent(content) {}

    void resizeTo(Rectangle<int> bounds)
    {
      const ScopedValueSetter<bool> resizing(manualResize, true);
      const int border = 2 * getBorderSize();
      selectorContent.setSize(jmax(1, bounds.getWidth() - border),
                              jmax(1, bounds.getHeight() - border));
      setBounds(bounds);
    }

    void childBoundsChanged(Component* child) override
    {
      // CallOutBox normally repositions itself around its anchor whenever its
      // content changes size. A manual resize already has its final bounds.
      if (!manualResize) CallOutBox::childBoundsChanged(child);
    }

  private:
    Component& selectorContent;
    bool manualResize = false;
  };

  // Use the same asynchronous ownership and foreground dismissal as JUCE's
  // launchAsynchronously, with the resizable callout subclass above.
  class SelectorCalloutSession final : public ModalComponentManager::Callback, private Timer
  {
  public:
    SelectorCalloutSession(std::unique_ptr<Component> body, Rectangle<int> anchor)
      : content(std::move(body)), box(*content, anchor)
    {
      box.setVisible(true);
      box.enterModalState(true, this);
      startTimer(200);
    }

    SelectorCallOutBox& getBox() { return box; }
    void modalStateFinished(int) override {}

  private:
    void timerCallback() override
    {
      if (!Process::isForegroundProcess()) box.dismiss();
    }

    std::unique_ptr<Component> content;
    SelectorCallOutBox box;
  };

  class SelectorResizeBorder final : public Component
  {
  public:
    explicit SelectorResizeBorder(std::function<void()> finished)
      : resizeFinished(std::move(finished))
    {
      setAlwaysOnTop(true);
      setWantsKeyboardFocus(false);
    }

    ~SelectorResizeBorder() override
    {
      if (box != nullptr) box->removeMouseListener(this);
    }

    void attach(SelectorCallOutBox& target, Rectangle<int> allowedBounds)
    {
      box = &target;
      limits = allowedBounds;
      // The visible callout border lies just outside the selector content.
      target.addMouseListener(this, false);
    }

    void setLimits(Rectangle<int> allowedBounds) { limits = allowedBounds; }

    bool isDragging() const { return dragging; }

    bool hitTest(int x, int y) override
    {
      return !getLocalBounds().reduced(3).contains(x, y);
    }

    void mouseEnter(const MouseEvent& e) override { updateZone(e); }
    void mouseMove(const MouseEvent& e) override { updateZone(e); }

    void mouseExit(const MouseEvent&) override
    {
      if (!dragging) setResizeCursor(MouseCursor::NormalCursor);
    }

    void mouseDown(const MouseEvent& e) override
    {
      if (box == nullptr || !e.mods.isLeftButtonDown()) return;
      updateZone(e);
      dragging = !zone.isDraggingWholeObject();
      if (!dragging) return;
      originalBounds = box->getBounds();
      originalMouse = e.getScreenPosition();
    }

    void mouseDrag(const MouseEvent& e) override
    {
      if (!dragging || box == nullptr) return;
      const auto delta = e.getScreenPosition() - originalMouse;
      const int minWidth = jmin(minimumSelectorWidth, limits.getWidth());
      const int minHeight = jmin(minimumSelectorHeight, limits.getHeight());
      auto bounds = originalBounds;
      if (zone.isDraggingLeftEdge())
        bounds.setLeft(jlimit(limits.getX(), originalBounds.getRight() - minWidth,
                              originalBounds.getX() + delta.x));
      if (zone.isDraggingRightEdge())
        bounds.setRight(jlimit(originalBounds.getX() + minWidth, limits.getRight(),
                               originalBounds.getRight() + delta.x));
      if (zone.isDraggingTopEdge())
        bounds.setTop(jlimit(limits.getY(), originalBounds.getBottom() - minHeight,
                             originalBounds.getY() + delta.y));
      if (zone.isDraggingBottomEdge())
        bounds.setBottom(jlimit(originalBounds.getY() + minHeight, limits.getBottom(),
                                originalBounds.getBottom() + delta.y));
      if (bounds == box->getBounds()) return;
      box->resizeTo(bounds);
    }

    void mouseUp(const MouseEvent&) override
    {
      if (!dragging || box == nullptr) return;
      dragging = false;
      auto& properties = PropertiesSingleton::getInstance();
      auto* settings = properties.getUserSettings();
      if (box->getWidth() != originalBounds.getWidth())
        settings->setValue(selectorWidthKey, box->getWidth());
      if (box->getHeight() != originalBounds.getHeight())
        settings->setValue(selectorHeightKey, box->getHeight());
      properties.saveIfNeeded();
      if (resizeFinished) resizeFinished();
      setResizeCursor(MouseCursor::NormalCursor);
    }

  private:
    void updateZone(const MouseEvent& e)
    {
      if (dragging || box == nullptr) return;
      zone = ResizableBorderComponent::Zone::fromPositionOnBorder(box->getLocalBounds(),
        BorderSize<int>(box->getBorderSize() + 3), e.getEventRelativeTo(box.getComponent()).getPosition());
      setResizeCursor(zone.getMouseCursor());
    }

    void setResizeCursor(MouseCursor cursor)
    {
      setMouseCursor(cursor);
      if (box != nullptr) box->setMouseCursor(cursor);
    }

    std::function<void()> resizeFinished;
    Component::SafePointer<SelectorCallOutBox> box;
    Rectangle<int> limits, originalBounds;
    Point<int> originalMouse;
    ResizableBorderComponent::Zone zone;
    bool dragging = false;
  };

  class SelectorDragHandle final : public Component
  {
  public:
    SelectorDragHandle()
    {
      setName("Move plug-in selector");
      setMouseCursor(MouseCursor::DraggingHandCursor);
      setWantsKeyboardFocus(false);
    }

    void attach(SelectorCallOutBox& target, Rectangle<int> available,
                std::function<void()> movedCallback)
    {
      box = &target;
      workArea = available;
      moved = std::move(movedCallback);
    }

    void paint(Graphics& g) override
    {
      drawChooserIcon(g, getLocalBounds().toFloat());
    }

    void mouseDown(const MouseEvent& e) override
    {
      if (box == nullptr || !e.mods.isLeftButtonDown()) return;
      dragging = true;
      originalMouse = e.getScreenPosition();
      originalPosition = box->getPosition();
    }

    void mouseDrag(const MouseEvent& e) override
    {
      if (!dragging || box == nullptr) return;
      const auto desired = originalPosition + e.getScreenPosition() - originalMouse;
      const Point<int> position(
        jlimit(workArea.getX(), jmax(workArea.getX(), workArea.getRight() - box->getWidth()), desired.x),
        jlimit(workArea.getY(), jmax(workArea.getY(), workArea.getBottom() - box->getHeight()), desired.y));
      if (position == box->getPosition()) return;
      box->setTopLeftPosition(position);
      if (moved) moved();
    }

    void mouseUp(const MouseEvent&) override { dragging = false; }

  private:
    Component::SafePointer<SelectorCallOutBox> box;
    Rectangle<int> workArea;
    Point<int> originalMouse, originalPosition;
    std::function<void()> moved;
    bool dragging = false;
  };

  class PluginSelector final : public Component, private ChangeListener
  {
  public:
    PluginSelector(Array<PluginDescription> source,
                  std::function<void(const PluginDescription&)> selectedCallback,
                  std::function<void()> dismissedCallback,
                  std::function<void()> favoriteCallback)
      : plugins(std::move(source)), selected(std::move(selectedCallback)),
        dismissed(std::move(dismissedCallback)), favoritesChanged(std::move(favoriteCallback)),
        favorites(PropertiesSingleton::getFavoritePluginVariants()),
        favoriteFilter("Favorites only (*)")
    {
      auto* settings = PropertiesSingleton::getInstance().getUserSettings();
      PropertiesSingleton::getFavoritePluginChanges().addChangeListener(this);
      // Retain the settings keys used by the earlier test builds.
      categoryMode = settings->getBoolValue("PluginChooserCategoryMode", false);
      showStatus = settings->getBoolValue("PluginChooserStatusBar", false);
      categories.reserve(size_t(plugins.size()));
      manufacturers.reserve(size_t(plugins.size()));
      for (const auto& plugin : plugins)
      {
        categories.push_back(categoryFor(plugin));
        manufacturers.push_back(manufacturerFor(plugin));
      }

      addAndMakeVisible(search);
      search.setFont(Font(14.0f));
      search.setTextToShowWhenEmpty("Search plug-ins", textColour().withAlpha(0.55f));
      search.setIndents(8, 3);
      search.setColour(TextEditor::textColourId, textColour());
      search.setColour(TextEditor::outlineColourId, textColour().withAlpha(0.45f));
      search.setColour(TextEditor::focusedOutlineColourId, activeInk);
      search.setColour(TextEditor::shadowColourId, Colours::transparentBlack);
      search.onTextChange = [this] { filterCollapsed.clear(); rebuild(true); };
      search.onEscapeKey = [this] { handleEscape(); };
      search.onReturnKey = [this] { if (matches.size() == 1) choose(matches[0]); };
      addAndMakeVisible(grouping);
      grouping.setToggleState(categoryMode, dontSendNotification);
      grouping.onClick = [this]
      {
        categoryMode = grouping.getToggleState();
        auto& properties = PropertiesSingleton::getInstance();
        properties.getUserSettings()->setValue("PluginChooserCategoryMode", categoryMode);
        properties.saveIfNeeded();
        filterCollapsed.clear();
        rebuild(true);
      };
      addAndMakeVisible(favoriteFilter);
      favoriteFilter.onClick = [this]
      {
        auto words = searchWords();
        words.removeString("*");
        if (favoriteFilter.getToggleState()) words.insert(0, "*");
        search.setText(words.joinIntoString(" "), true);
        search.grabKeyboardFocus();
      };
      addAndMakeVisible(viewport);
      viewport.setViewedComponent(&results, false);
      viewport.setScrollBarsShown(true, false);
      viewport.setScrollBarThickness(11);
      addChildComponent(expandAll);
      addChildComponent(collapseAll);
      addChildComponent(countLabel);
      expandAll.setVisible(showStatus);
      collapseAll.setVisible(showStatus);
      countLabel.setVisible(showStatus);
      expandAll.onClick = [this] { setAll(true); };
      collapseAll.onClick = [this] { setAll(false); };
      countLabel.setJustificationType(Justification::centredRight);
      countLabel.setFont(Font(12.0f));
      addAndMakeVisible(dragHandle);
      addAndMakeVisible(resizeBorder);
      setWantsKeyboardFocus(true);
    }

    ~PluginSelector() override
    {
      PropertiesSingleton::getFavoritePluginChanges().removeChangeListener(this);
      viewport.setViewedComponent(nullptr, false);
      if (!committed && dismissed) dismissed();
    }

    void focusSearch() { search.grabKeyboardFocus(); }

    void changeListenerCallback(ChangeBroadcaster*) override
    {
      const auto updated = PropertiesSingleton::getFavoritePluginVariants();
      if (updated != favorites)
      {
        favorites = updated;
        scheduleRebuild();
      }
    }
    LookAndFeel& getSelectorLookAndFeel() { return selectorLookAndFeel; }
    void attachWindowControls(SelectorCallOutBox& box, Rectangle<int> limits, Rectangle<int> workArea)
    {
      resizeBorder.attach(box, limits);
      dragHandle.attach(box, workArea, [this, workArea] { resizeBorder.setLimits(workArea); });
    }

    void paint(Graphics& g) override
    {
      g.fillAll(panelColour());
      g.setColour(textColour().withAlpha(0.18f));
      g.drawHorizontalLine(headerHeight - 1, 0.0f, float(getWidth()));
      if (showStatus)
        g.drawHorizontalLine(getHeight() - statusHeight, 0.0f, float(getWidth()));
    }

    void resized() override
    {
      auto area = getLocalBounds();
      auto header = area.removeFromTop(headerHeight).reduced(5, 5);
      dragHandle.setBounds(5, 7, 24, 24);
      header.removeFromLeft(30);
      favoriteFilter.setBounds(header.removeFromRight(28));
      header.removeFromRight(6);
      grouping.setBounds(header.removeFromRight(55));
      header.removeFromRight(6);
      search.setBounds(header);
      if (showStatus)
      {
        auto footer = area.removeFromBottom(statusHeight).reduced(4, 3);
        expandAll.setBounds(footer.removeFromLeft(85));
        footer.removeFromLeft(4);
        collapseAll.setBounds(footer.removeFromLeft(85));
        countLabel.setBounds(footer);
      }
      viewport.setBounds(area);
      resizeBorder.setBounds(getLocalBounds());
      if (resizeBorder.isDragging()) scheduleRebuild();
      else rebuild(true);
    }

    bool keyPressed(const KeyPress& key) override
    {
      if (key == KeyPress::escapeKey)
      {
        handleEscape();
        return true;
      }
      return false;
    }

  private:
    StringArray searchWords() const
    {
      auto words = StringArray::fromTokens(search.getText(), true);
      words.trim();
      words.removeEmptyStrings();
      return words;
    }

    bool isOpen(const Group& group) const
    {
      return filtering ? filterCollapsed.count(group.key) == 0
                       : manualExpanded.count(group.key) != 0 || autoExpanded.count(group.key) != 0;
    }

    void buildGroups()
    {
      groups.clear();
      matches.clear();
      auto terms = searchWords();
      filtering = !terms.isEmpty();
      const bool onlyFavorites = terms.contains("*");
      terms.removeString("*");
      favoriteFilter.setToggleState(onlyFavorites, dontSendNotification);
      for (int i = 0; i < plugins.size(); ++i)
      {
        const auto& plugin = plugins.getReference(i);
        if (onlyFavorites && !favorites.contains(PropertiesSingleton::getFavoriteVariantIdentifier(plugin))) continue;
        const auto label = plugin.name + " " + manufacturers[size_t(i)] + " " + categories[size_t(i)];
        bool match = true;
        for (const auto& term : terms)
          if (!label.containsIgnoreCase(term)) { match = false; break; }
        if (!match) continue;
        matches.add(i);
        const auto& category = categories[size_t(i)];
        const auto& manufacturer = manufacturers[size_t(i)];
        if (categoryMode)
          findGroup(groups, category, "C:" + category).plugins.add(i);
        else
        {
          auto& group = findGroup(groups, manufacturer, "M:" + manufacturer);
          group.plugins.add(i);
          findGroup(group.children, category, group.key + ":" + category).plugins.add(i);
        }
      }
      sortGroups(groups);
      countLabel.setText(String(matches.size()) + (matches.size() == 1 ? " plug-in" : " plug-ins"),
                         dontSendNotification);
    }

    void sortGroups(std::vector<Group>& list)
    {
      std::sort(list.begin(), list.end(), [](const Group& a, const Group& b)
      { return a.name.compareIgnoreCase(b.name) < 0; });
      for (auto& group : list)
      {
        auto* begin = group.plugins.begin();
        std::sort(begin, group.plugins.end(), [this](int a, int b)
        {
          return plugins.getReference(a).name.compareIgnoreCase(plugins.getReference(b).name) < 0;
        });
        sortGroups(group.children);
      }
    }

    int columnsFor(int depth) const { return jlimit(1, 3, (contentWidth - 16 - depth * 20) / 235); }

    int treeHeight(const std::vector<Group>& list, int depth) const
    {
      int height = 0;
      for (const auto& group : list)
      {
        height += groupHeight;
        if (!isOpen(group)) continue;
        if (!group.children.empty()) height += treeHeight(group.children, depth + 1);
        else height += 6 + ((group.plugins.size() + columnsFor(depth) - 1) /
                             columnsFor(depth)) * rowHeight;
      }
      return height;
    }

    void fitGroups(std::vector<Group>& list)
    {
      for (auto& group : list)
      {
        if (isOpen(group) || manualCollapsed.count(group.key) != 0) continue;
        autoExpanded.insert(group.key);
        if (treeHeight(groups, 0) + 8 > viewport.getHeight()) autoExpanded.erase(group.key);
      }
      for (auto& group : list)
        if (isOpen(group)) fitGroups(group.children);
    }

    void rebuild(bool fit, bool resetScroll = true)
    {
      const auto scroll = fit && resetScroll ? 0 : viewport.getViewPositionY();
      buildGroups();
      contentWidth = jmax(1, viewport.getWidth() - viewport.getScrollBarThickness());
      if (fit)
      {
        autoExpanded.clear();
        if (!filtering) fitGroups(groups);
      }
      rows.clear();
      int y = 4;
      if (matches.isEmpty())
      {
        auto* empty = new Label({}, favoriteFilter.getToggleState()
          ? "No favorites match. Turn off the star to search all plug-ins."
          : "No matching plug-ins.");
        empty->setJustificationType(Justification::centred);
        rows.add(empty);
        results.addAndMakeVisible(empty);
        empty->setBounds(4, 0, jmax(1, contentWidth - 8), viewport.getHeight());
      }
      else
        layoutGroups(groups, 0, y);
      results.setSize(contentWidth, jmax(viewport.getHeight(), y + 4));
      viewport.setViewPosition(0, scroll);
    }

    void scheduleRebuild()
    {
      if (rebuildPending) return;
      rebuildPending = true;
      Component::SafePointer<PluginSelector> safe(this);
      MessageManager::callAsync([safe]() mutable
      {
        if (safe != nullptr)
        {
          safe->rebuildPending = false;
          safe->rebuild(false);
        }
      });
    }

    void layoutGroups(const std::vector<Group>& list, int depth, int& y)
    {
      for (const auto& group : list)
      {
        const auto open = isOpen(group);
        auto* heading = new ResultButton(group.name, true, open, group.plugins.size());
        const int indent = 4 + depth * 20;
        rows.add(heading);
        results.addAndMakeVisible(heading);
        heading->setBounds(indent, y, jmax(1, contentWidth - indent - 4), groupHeight);
        heading->onClick = [this, key = group.key, open]
        {
          if (filtering)
          {
            if (open) filterCollapsed.insert(key); else filterCollapsed.erase(key);
          }
          else if (open)
          {
            manualExpanded.erase(key); autoExpanded.erase(key); manualCollapsed.insert(key);
          }
          else
          {
            manualExpanded.insert(key); manualCollapsed.erase(key);
          }
          scheduleRebuild();
        };
        y += groupHeight;
        if (!open) continue;
        if (!group.children.empty()) layoutGroups(group.children, depth + 1, y);
        else layoutPlugins(group, depth, y);
      }
    }

    void layoutPlugins(const Group& group, int depth, int& y)
    {
      const int columns = columnsFor(depth);
      const int left = 16 + depth * 20;
      const int width = jmax(1, (contentWidth - left - 4) / columns);
      const int top = y + 3;
      for (int i = 0; i < group.plugins.size(); ++i)
      {
        const int index = group.plugins[i];
        const auto& plugin = plugins.getReference(index);
        const auto id = PropertiesSingleton::getFavoriteVariantIdentifier(plugin);
        const int x = left + (i % columns) * width;
        const int row = top + (i / columns) * rowHeight;
        auto* star = new FavoriteStarButton("Favorite " + plugin.name, true);
        star->setToggleState(favorites.contains(id), dontSendNotification);
        star->onClick = [this, star, id]
        {
          favorites = PropertiesSingleton::setPluginVariantFavorite(id, star->getToggleState());
          if (favoritesChanged) favoritesChanged();
          scheduleRebuild();
        };
        rows.add(star);
        results.addAndMakeVisible(star);
        star->setBounds(x, row - 2, 24, rowHeight);
        auto* name = new ResultButton(plugin.name, false, false);
        name->setTooltip(plugin.manufacturerName + " - " + plugin.name + " (" + plugin.pluginFormatName + ")");
        name->onClick = [this, index] { choose(index); };
        rows.add(name);
        results.addAndMakeVisible(name);
        name->setBounds(x + 24, row, jmax(1, width - 25), rowHeight);
      }
      y += 6 + ((group.plugins.size() + columns - 1) / columns) * rowHeight;
    }

    void setGroups(const std::vector<Group>& list, bool open)
    {
      for (const auto& group : list)
      {
        if (filtering)
        {
          if (open) filterCollapsed.erase(group.key); else filterCollapsed.insert(group.key);
        }
        else if (open)
        {
          manualExpanded.insert(group.key); manualCollapsed.erase(group.key);
        }
        else
        {
          manualExpanded.erase(group.key); autoExpanded.erase(group.key); manualCollapsed.insert(group.key);
        }
        setGroups(group.children, open);
      }
    }

    void setAll(bool open) { setGroups(groups, open); rebuild(false); }

    void handleEscape()
    {
      if (search.getText().isNotEmpty()) { search.setText({}, true); focusSearch(); }
      else if (auto* box = findParentComponentOfClass<CallOutBox>()) box->dismiss();
    }

    void choose(int index)
    {
      if (committed) return;
      committed = true;
      const auto plugin = plugins.getReference(index);
      auto callback = selected;
      if (auto* box = findParentComponentOfClass<CallOutBox>()) box->dismiss();
      MessageManager::callAsync([callback, plugin] { if (callback) callback(plugin); });
    }

    Array<PluginDescription> plugins;
    SelectorLookAndFeel selectorLookAndFeel;
    std::function<void(const PluginDescription&)> selected;
    std::function<void()> dismissed, favoritesChanged;
    StringArray favorites;
    std::vector<String> manufacturers, categories;
    std::vector<Group> groups;
    Array<int> matches;
    std::set<String> manualExpanded, manualCollapsed, autoExpanded, filterCollapsed;
    bool categoryMode = false, filtering = false, showStatus = false;
    bool committed = false, rebuildPending = false;
    int contentWidth = 1;
    TextEditor search;
    GroupingButton grouping;
    FavoriteStarButton favoriteFilter;
    Component results;
    Viewport viewport;
    OwnedArray<Component> rows;
    TextButton expandAll { "Expand all" }, collapseAll { "Collapse all" };
    Label countLabel;
    SelectorDragHandle dragHandle;
    SelectorResizeBorder resizeBorder { [this] { rebuild(true, false); } };
  };
}

FavoriteStarButton::FavoriteStarButton(const String& name, bool hoverOnly)
  : Button(name), frameOnHover(hoverOnly)
{
  setClickingTogglesState(true);
  setTooltip(name);
}

void FavoriteStarButton::paintButton(Graphics& g, bool highlighted, bool down)
{
  const float side = jmax(1.0f, float(jmin(getWidth(), getHeight())) - 4.0f);
  const auto bounds = Rectangle<float>(side, side).withCentre(getLocalBounds().toFloat().getCentre());
  const bool active = getToggleState();
  const bool showFrame = !frameOnHover || highlighted || down || hasKeyboardFocus(false);
  const auto ink = active ? activeInk : isColourSpecified(TextButton::textColourOffId)
    ? findColour(TextButton::textColourOffId) : textColour();
  if (showFrame)
  {
    const auto background = isColourSpecified(TextButton::buttonColourId)
      ? findColour(TextButton::buttonColourId) : panelColour();
    g.setColour(active ? activeFill : background.contrasting(highlighted || down ? 0.13f : 0.03f));
    g.fillRoundedRectangle(bounds, 3.0f);
    g.setColour(ink.withAlpha(active || highlighted || hasKeyboardFocus(false) ? 1.0f : 0.55f));
    g.drawRoundedRectangle(bounds, 3.0f, active || hasKeyboardFocus(false) ? 1.9f : 1.25f);
  }
  drawStarGlyph(g, bounds, active, ink.withAlpha(showFrame ? 1.0f : 0.65f));
}

void drawFavoriteStarIndicator(Graphics& g, Rectangle<float> bounds)
{
  drawStarGlyph(g, bounds, true, favoriteOutline);
}

void drawFavoriteStarGlyph(Graphics& g, Rectangle<float> bounds, bool active, Colour ink)
{
  drawStarGlyph(g, bounds, active, ink);
}

CallOutBox& launchPluginSelector(Array<PluginDescription> plugins, Rectangle<int> screenAnchor,
                               std::function<void(const PluginDescription&)> selected,
                               std::function<void()> dismissed,
                               std::function<void()> favoritesChanged)
{
  auto area = Desktop::getInstance().getDisplays().getDisplayForPoint(screenAnchor.getPosition())->userArea.reduced(12);
  auto* settings = PropertiesSingleton::getInstance().getUserSettings();
  const int defaultWidth = jlimit(420, 900, roundToInt(area.getWidth() / 3.0f));
  const int preferredWidth = jmin(area.getWidth(), jmax(minimumSelectorWidth,
    settings->getIntValue(selectorWidthKey, defaultWidth)));
  const int roomRight = area.getRight() - screenAnchor.getRight() - 8;
  const int roomLeft = screenAnchor.getX() - 8 - area.getX();
  const bool placeRight = roomRight >= preferredWidth ||
    (roomLeft < preferredWidth && roomRight >= roomLeft);
  const int width = jmax(1, jmin(preferredWidth, placeRight ? roomRight : roomLeft));
  const int defaultHeight = jmax(420, roundToInt(area.getHeight() * 0.75f));
  const int height = jmin(area.getHeight(), jmax(minimumSelectorHeight,
    settings->getIntValue(selectorHeightKey, defaultHeight)));
  auto selector = std::make_unique<PluginSelector>(std::move(plugins), std::move(selected),
                                                std::move(dismissed), std::move(favoritesChanged));
  auto* content = selector.get();
  content->setSize(jmax(1, width - 40), jmax(1, height - 40));
  auto& box = (new SelectorCalloutSession(std::move(selector), screenAnchor))->getBox();
  box.setArrowSize(6.0f);
  box.setLookAndFeel(&content->getSelectorLookAndFeel());
  const auto border = box.getBorderSize();
  content->setSize(jmax(1, width - border * 2), jmax(1, height - border * 2));
  box.updatePosition(screenAnchor, area);
  int x = placeRight ? screenAnchor.getRight() + 8 : screenAnchor.getX() - box.getWidth() - 8;
  x = jlimit(area.getX(), jmax(area.getX(), area.getRight() - box.getWidth()), x);
  int y = jlimit(area.getY(), jmax(area.getY(), area.getBottom() - box.getHeight()), screenAnchor.getY() + 8);
  box.setTopLeftPosition(x, y);
  auto resizeLimits = area;
  if (placeRight) resizeLimits.setLeft(jmax(area.getX(), screenAnchor.getRight() + 8));
  else resizeLimits.setRight(jmin(area.getRight(), screenAnchor.getX() - 8));
  content->attachWindowControls(box, resizeLimits, area);
  content->focusSearch();
  return box;
}
