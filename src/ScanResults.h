#pragma once

// Included inside MainPanel's private namespace. The single scanner worker
// writes pending rows only. The message thread owns the saved report and UI.
struct ScanEntry
{
  String path, format, issue;
  int count = 0;

  String name() const { return File::isAbsolutePath(path) ? File(path).getFileName() : path; }

  String result() const
  {
    if (issue.isNotEmpty()) return issue;
    if (count == 0) return "Not recognized";
    return String(count) + (count == 1 ? " plug-in found" : " plug-ins found");
  }
};

struct ScanHistory
{
  StringArray manual;
  Array<ScanEntry> last, pending, saved;
  StringArray retryBlocks;
  bool retrying = false;
  bool started = false;

  static PropertiesFile& settings()
  {
    return *PropertiesSingleton::getInstance().getUserSettings();
  }

  ScanHistory()
  {
    if (auto xml = settings().getXmlValue("scanHistory"))
      for (const auto* node : xml->getChildIterator())
      {
        const auto path = node->getStringAttribute("path");
        if (path.isEmpty()) continue;
        ScanEntry item { path, node->getStringAttribute("format", "VST3"),
                         node->getStringAttribute("issue"), node->getIntAttribute("count") };
        if (node->getBoolAttribute("manual")) manual.addIfNotAlreadyThere(path);
        if (node->getBoolAttribute("last")) last.add(item);
        if (node->getBoolAttribute("saved")) saved.add(item);
      }
  }

  static ScanEntry lookup(const Array<ScanEntry>& rows, const String& path)
  {
    for (const auto& row : rows)
      if (row.path == path) return row;
    return {path, File(path).hasFileExtension("vst3") ? "VST3" : String(), "Not checked"};
  }

  static void put(Array<ScanEntry>& rows, const ScanEntry& item)
  {
    for (auto& row : rows)
      if (row.path == item.path)
      {
        row = item;
        return;
      }
    rows.add(item);
  }

  StringArray exclusions(KnownPluginList& list) const
  {
    auto paths = manual;
    // A block discovered during this run needs a decision on Last scan.
    // The automatic block stays in force even while the row is under review.
    for (const auto& path : list.getBlacklistedFiles())
      if (std::none_of(last.begin(), last.end(), [&](const auto& row) { return row.path == path; }))
        paths.addIfNotAlreadyThere(path);
    return paths;
  }

  void save()
  {
    XmlElement xml("SCANHISTORY");
    const auto append = [&](const ScanEntry& row, bool recent)
    {
      auto* node = xml.createNewChildElement("ENTRY");
      node->setAttribute("path", row.path);
      node->setAttribute("format", row.format);
      node->setAttribute("issue", row.issue);
      node->setAttribute("count", row.count);
      node->setAttribute(recent ? "last" : "saved", true);
      node->setAttribute("manual", manual.contains(row.path));
    };
    for (const auto& row : last) append(row, true);
    for (const auto& row : saved) append(row, false);
    settings().setValue("scanHistory", &xml);
    settings().saveIfNeeded();
  }

  void setExcluded(const String& path, bool exclude, bool persist = true)
  {
    if (exclude)
    {
      manual.addIfNotAlreadyThere(path);
      put(saved, lookup(last, path));
    }
    else
      manual.removeString(path);
    if (persist) save();
  }

  void begin(KnownPluginList& list, AudioPluginFormat& format,
             PluginDirectoryScanner& scanner, bool retry)
  {
    started = true;
    pending.clear();
    auto paths = scanner.getScanCandidates();
    retryBlocks.clear();
    // Cached candidates are still part of the folder scan, even when no
    // helper needs to run. Count each bundle once, including shell variants.
    const auto known = list.getTypes();
    retrying = retry;
    // The marker file can reapply automatic blocks when the scan candidates change.
    for (int i = paths.size(); --i >= 0;)
    {
      const auto path = paths[i];
      if (!retry && (manual.contains(path) || list.getBlacklistedFiles().contains(path)))
      {
        SessionLog::write("Skipping " + path);
        paths.remove(i);
      }
      else if (!retry && list.isListingUpToDate(path, format))
      {
        const auto types = std::count_if(known.begin(), known.end(), [&](const auto& plugin)
        {
          return plugin.fileOrIdentifier == path && plugin.pluginFormatName == format.getName();
        });
        if (types > 0)
          record(path, format.getName(), (int) types, "Up to date");
        paths.remove(i);
      }
    }
    scanner.setFilesOrIdentifiersToScan(paths);
    if (retry)
      for (const auto& path : paths)
        if (list.getBlacklistedFiles().contains(path))
        {
          retryBlocks.add(path);
          list.removeFromBlacklist(path);
        }
  }

  void record(const String& path, const String& format, int count, const String& issue)
  {
    pending.add({path, format, issue, count});
  }

  void finish(KnownPluginList& list)
  {
    // Restore blocks for failed, cancelled and unvisited candidates.
    for (const auto& path : retryBlocks)
      if (std::none_of(pending.begin(), pending.end(), [&](const auto& row)
          { return row.path == path && row.count > 0; }))
        list.addToBlacklist(path);
    if (!retrying && (started || !pending.isEmpty())) last.clear();
    started = false;
    for (const auto& row : pending)
    {
      // A failed retry of an older block must stay in Exclusions.
      const bool stillBlocked = retryBlocks.contains(row.path) && !row.count;
      if (!stillBlocked || std::any_of(last.begin(), last.end(),
          [&](const auto& entry) { return entry.path == row.path; }))
        put(last, row);
      if (manual.contains(row.path) || list.getBlacklistedFiles().contains(row.path))
        put(saved, row);
    }
    saved.removeIf([&](const ScanEntry& row)
    {
      return !manual.contains(row.path) && !list.getBlacklistedFiles().contains(row.path);
    });
    pending.clear();
    retryBlocks.clear();
    retrying = false;
    save();
  }
};

static void confirmExclusion(Component& owner, KnownPluginList& list, const StringArray& paths,
                             std::function<void(int)> callback)
{
  const auto plugins = list.getTypes();
  StringArray details;
  String title = "Exclude " + String(paths.size()) + " selected entries from future scans?";
  String action = "Exclude";
  String info = "You can still use them on your boards. Restore them under Available Plugins > Exclusions.";
  for (const auto& path : paths)
  {
    int count = 0;
    for (const auto& plugin : plugins)
      if (plugin.fileOrIdentifier == path) ++count;
    const auto name = File(path).getFileName();
    const auto shared = name.startsWithIgnoreCase("WaveShell");
    if (paths.size() == 1)
    {
      title = "Exclude " + name + " from future scans?";
      if (count > 1 || shared)
      {
        const auto amount = count > 1 ? "all " + String(count) : String("all");
        title = "Exclude " + amount + " plug-ins in this "
          + (shared ? "WaveShell" : "bundle") + " from future scans?";
        info = "You can still use them on your boards. PedalBoard will skip this "
          + String(shared ? "WaveShell" : "bundle") + " when checking for updates.";
        action = count > 1 ? "Exclude all " + String(count) : "Exclude all";
      }
    }
    if (details.size() < 7 || count > 1 || shared)
      details.add(name + (count > 1 ? " (" + String(count) + " plug-ins)" : shared ? " (all plug-ins)" : String()));
  }
  if (paths.size() > details.size())
    details.add("and " + String(paths.size() - details.size()) + " more");
  AlertWindow::showAsync(MessageBoxOptions().withTitle(title)
    .withMessage(info + "\n\n" + details.joinIntoString("\n")).withAssociatedComponent(&owner)
    .withButton(action, 1).withButton("Cancel", 0), std::move(callback));
}
class ScanResultsPanel final : public Component, private ListBoxModel
{
public:
  std::function<void()> onChange;
  std::function<void(StringArray, String, bool)> onRetry;

  ScanResultsPanel(ScanHistory& report, KnownPluginList& plugins, bool exclusionsOnly)
    : history(report), registry(plugins)
  {
    for (Component* child : std::initializer_list<Component*> {
           &tabs, &summary, &search, &groups, &status, &clear, &resultList, &all, &detail, &count,
           &retry, &apply, &copy, &undo, &notice, &done })
      addAndMakeVisible(child);

    search.setTextToShowWhenEmpty("Filter plug-ins or folders", colours.mutedText);
    search.setName("Filter scan results");
    groups.setName("Folder or group");
    status.setName("Scan result");
    groups.addItem("All groups", 1);
    tabs.addTab("Last scan", colours.section, -1);
    tabs.addTab("Exclusions", colours.section, -1);
    tabs.setCurrentTabIndex(exclusionsOnly ? 1 : 0, false);
    tabs.onSwitch = [this]
    {
      // Only apply the choices made in the current tab.
      pending.swapWith(otherTabChanges);
      resetFilters();
    };
    populateStatus();
    groups.setSelectedId(1, dontSendNotification);
    search.onTextChange = groups.onChange = status.onChange = [this] { refresh(); };
    clear.onClick = [this] { resetFilters(); };
    resultList.setModel(this);
    resultList.setRowHeight(32);
    resultList.setOutlineThickness(1);
    resultList.setMultipleSelectionEnabled(true);
    all.onClick = [this]
    {
      const auto value = all.getToggleState();
      for (const auto& item : visible)
        if (canMark(item.path)) mark(item.path, value);
      updateButtons();
      resultList.updateContent();
      resultList.repaint();
    };
    apply.onClick = [this] { applyChanges(); };
    undo.onClick = [this]
    {
      for (const auto& path : previous)
        history.setExcluded(path, !history.manual.contains(path), false);
      previous.clear();
      history.save();
      notice.setText("Change undone.", dontSendNotification);
      onChange();
      refresh();
    };
    done.getProperties().set("primaryAction", true);
    apply.getProperties().set("accentAction", true);
    done.onClick = [this]
    {
      if (pending.isEmpty() && otherTabChanges.isEmpty()) return closeResults();
      const Component::SafePointer<ScanResultsPanel> safe(this);
      AlertWindow::showAsync(MessageBoxOptions().withTitle("Discard pending changes?")
        .withMessage(String(pending.size() + otherTabChanges.size()) + " changes have not been applied.")
        .withButton("Discard", 1).withButton("Cancel", 0).withAssociatedComponent(this),
        [safe](int answer) { if (safe != nullptr && answer == 1) safe->closeResults(); });
    };
    copy.onClick = [this]
    {
      StringArray lines { "PedalBoard3 " PEDALBOARD_PRODUCT_VERSION_TEXT " - Scan results" };
      for (const auto& entry : entries)
        lines.add(entry.path + " | " + entry.result() + " | " + policy(entry.path));
      SystemClipboard::copyTextToClipboard(lines.joinIntoString("\n"));
      notice.setText("Report copied.", dontSendNotification);
    };
    retry.onClick = [this] { retrySelected(); };
    detail.setReadOnly(true);
    detail.setMultiLine(true, true);
    detail.setScrollbarsShown(true);
    detail.setIndents(8, 6);
    detail.setColour(TextEditor::backgroundColourId, colours.section);
    for (auto* label : { &summary, &count, &notice })
      label->setColour(Label::textColourId, colours.ink);
    setSize(950, 620);
    refresh();
  }

  ~ScanResultsPanel() override { resultList.setModel(nullptr); }

  void paint(Graphics& g) override
  {
    g.fillAll(colours.face);
    const auto panel = getLocalBounds().reduced(10).withTrimmedBottom(48).toFloat();
    g.setColour(colours.section);
    g.fillRoundedRectangle(panel, 5);
    g.setColour(colours.line);
    g.drawRoundedRectangle(panel.reduced(0.5f), 5, 1);
    const auto header = resultList.getBounds().withHeight(30).translated(0, -30);
    g.setColour(colours.section.interpolatedWith(colours.ink, 0.08f));
    g.fillRect(header);
    g.setColour(colours.ink);
    g.setFont(FontOptions(14.0f).withStyle("Bold"));
    drawColumns(g, header, "Plug-in", "Scan result", "Next scan", colours.ink);
  }

  void resized() override
  {
    auto area = getLocalBounds().reduced(20);
    auto footer = area.removeFromBottom(30);
    copy.setBounds(footer.removeFromLeft(115));
    footer.removeFromLeft(8);
    undo.setBounds(footer.removeFromLeft(75));
    done.setBounds(footer.removeFromRight(100));
    notice.setBounds(footer.reduced(8, 0));
    area.removeFromBottom(19);
    auto top = area.removeFromTop(34);
    tabs.setBounds(top.removeFromLeft(320));
    summary.setBounds(top.withTrimmedLeft(8));
    area.removeFromTop(9);
    auto filters = area.removeFromTop(31);
    clear.setBounds(filters.removeFromRight(68));
    filters.removeFromRight(7);
    status.setBounds(filters.removeFromRight(164));
    filters.removeFromRight(7);
    groups.setBounds(filters.removeFromRight(166));
    filters.removeFromRight(7);
    search.setBounds(filters);
    area.removeFromTop(10);
    auto header = area.removeFromTop(30);
    all.setBounds(header.removeFromRight(184));
    auto actions = area.removeFromBottom(31);
    apply.setBounds(actions.removeFromRight(168));
    actions.removeFromRight(8);
    retry.setBounds(actions.removeFromRight(155));
    count.setBounds(actions);
    area.removeFromBottom(9);
    detail.setBounds(area.removeFromBottom(68));
    area.removeFromBottom(8);
    resultList.setBounds(area);
  }

private:
  struct ResultTabs final : TabbedButtonBar
  {
    ResultTabs() : TabbedButtonBar(TabsAtTop) {}
    std::function<void()> onSwitch;
    void currentTabChanged(int, const String&) override
    {
      if (onSwitch) onSwitch();
    }
  };

  bool inExclusions() const { return tabs.getCurrentTabIndex() == 1; }

  void populateStatus()
  {
    status.clear(dontSendNotification);
    if (inExclusions())
      status.addItemList({"All reasons", "Excluded by you", "Auto-blocked"}, 1);
    else
      status.addItemList({"All outcomes", "Scan failed", "Recognized", "Not checked"}, 1);
    status.setSelectedId(1, dontSendNotification);
  }

  void resetFilters()
  {
    search.setText({}, false);
    groups.setSelectedId(1, dontSendNotification);
    populateStatus();
    refresh();
  }

  String groupFor(const ScanEntry& item) const
  {
    const auto name = item.name();
    if (name.startsWithIgnoreCase("WaveShell")) return "WaveShell";
    if (name.startsWithIgnoreCase("uaudio_")) return "Universal Audio";
    return File::isAbsolutePath(item.path) ? File(item.path).getParentDirectory().getFileName()
                                           : item.format;
  }

  bool automatic(const String& path) const { return registry.getBlacklistedFiles().contains(path); }
  bool canMark(const String& path) const { return !inExclusions() || history.manual.contains(path); }
  bool marked(const String& path) const { return pending.contains(path); }

  String policy(const String& path) const
  {
    if (history.manual.contains(path)) return "Excluded by you";
    return automatic(path) ? "Auto-blocked" : "Scan normally";
  }

  void mark(const String& path, bool value)
  {
    if (value) pending.addIfNotAlreadyThere(path);
    else pending.removeString(path);
  }

  void refresh()
  {
    const auto selectedPath = isPositiveAndBelow(resultList.getSelectedRow(), visible.size()) ? visible.getReference(resultList.getSelectedRow()).path : String();
    const auto onlyExcluded = inExclusions();
    const auto excluded = history.exclusions(registry);
    entries.clear();
    if (onlyExcluded)
    {
      const auto known = registry.getTypes();
      for (const auto& path : excluded)
      {
        auto item = ScanHistory::lookup(history.saved, path);
        if (item.issue == "Not checked")
          for (const auto& plugin : known)
            if (plugin.fileOrIdentifier == path)
            {
              item.format = plugin.pluginFormatName;
              ++item.count;
              item.issue.clear();
            }
        entries.add(item);
      }
    }
    else
    {
      for (const auto& item : history.last)
        if (!history.manual.contains(item.path))
          entries.add(item);
    }

    const auto total = entries.size();
    tabs.setTabName(1, "Exclusions (" + String(excluded.size()) + ")");
    StringArray folders;
    for (const auto& item : entries) folders.addIfNotAlreadyThere(groupFor(item));
    folders.removeEmptyStrings();
    folders.sort(true);
    const auto oldGroup = groups.getSelectedId() > 1 ? groups.getText() : String();
    groups.clear(dontSendNotification);
    groups.addItem("All groups", 1);
    groups.addItemList(folders, 2);
    groups.setSelectedId(jmax(1, folders.indexOf(oldGroup) + 2), dontSendNotification);
    const auto filter = status.getSelectedId();
    const auto query = search.getText().trim();
    visible.clear();
    int index = 0;
    for (const auto& item : entries)
    {
      const auto manual = history.manual.contains(item.path);
      const auto blocked = automatic(item.path);
      if (onlyExcluded)
      {
        if ((!manual && !blocked) || (filter == 2 && !manual) || (filter == 3 && (!blocked || manual)))
          continue;
      }
      else
      {
        const auto unchecked = item.issue == "Not checked";
        if ((filter == 2 && (item.count > 0 || unchecked)) || (filter == 3 && !item.count)
            || (filter == 4 && !unchecked))
          continue;
      }
      if (groups.getSelectedId() > 1 && groupFor(item) != groups.getText()) continue;
      if (query.isNotEmpty() && !(item.path + " " + groupFor(item)).containsIgnoreCase(query)) continue;
      if (item.path == selectedPath) index = visible.size();
      visible.add(item);
    }
    const auto shown = String(visible.size()) + " of " + String(total) + " shown";
    const auto blockedHere = std::count_if(entries.begin(), entries.end(), [&](const auto& item)
    {
      return automatic(item.path) && !history.manual.contains(item.path);
    });
    summary.setText(shown + (onlyExcluded
      ? "   |   " + String(total - history.manual.size()) + " auto-blocked   |   "
        + String(history.manual.size()) + " by you"
      : (blockedHere ? "   |   " + String((int) blockedHere) + " newly auto-blocked" : String())),
      dontSendNotification);
    resultList.updateContent();
    resultList.deselectAllRows();
    if (!visible.isEmpty()) resultList.selectRow(index);
    updateDetail();
    resultList.repaint();
  }

  void updateButtons()
  {
    int checked = 0, eligible = 0;
    for (const auto& item : visible)
    {
      if (canMark(item.path)) ++eligible;
      if (marked(item.path)) ++checked;
    }
    const auto hidden = pending.size() - checked;
    const auto restoring = inExclusions();
    all.setEnabled(eligible > 0);
    all.setToggleState(checked > 0 && checked == eligible, dontSendNotification);
    const String label = restoring ? "Scan again next time" : "Exclude in future";
    all.setButtonText(label + (checked > 0 && checked < eligible ? " (-)" : ""));
    count.setText(pending.isEmpty() ? String() : String(pending.size()) + " selected"
      + (hidden ? " (" + String(hidden) + " hidden)" : String()), dontSendNotification);
    apply.setEnabled(!pending.isEmpty());
    const bool moving = !pending.isEmpty() && std::all_of(pending.begin(), pending.end(),
      [&](const auto& path) { return automatic(path); });
    apply.setButtonText(restoring ? "Scan again next time" : moving ? "Move to Exclusions" : "Apply exclusions");
    undo.setVisible(!previous.isEmpty());
    retry.setEnabled(!visible.isEmpty() && pending.isEmpty() && otherTabChanges.isEmpty());
    retry.setTooltip(pending.isEmpty() && otherTabChanges.isEmpty() ? "Retry the highlighted plug-in"
      : "Apply pending changes on both tabs before retrying");
  }

  void updateDetail()
  {
    const auto index = resultList.getSelectedRow();
    if (!isPositiveAndBelow(index, visible.size()))
      detail.setText(entries.isEmpty() ? "No previous scan results." : "No matching entries.", false);
    else
    {
      const auto& row = visible.getReference(index);
      const auto hint = history.manual.contains(row.path)
        ? (automatic(row.path) ? "A successful retry also needs to clear the automatic block."
                               : "Select this entry to include it in the next scan.")
        : automatic(row.path) ? "A successful retry clears the automatic block."
        : row.count > 1 ? "Exclusion would apply to all " + String(row.count) + " plug-ins in this bundle."
        : row.count == 0 ? "PedalBoard could not identify a plug-in. Retry after checking the installation."
        : String("You can keep using this plug-in on your boards.");
      detail.setText(row.path + "\n" + hint, false);
    }
    detail.setCaretPosition(0);
    updateButtons();
  }

  int getNumRows() override { return visible.size(); }
  void selectedRowsChanged(int) override
  {
    const auto n = resultList.getNumSelectedRows();
    retry.setButtonText(n > 1 ? "Retry selected (" + String(n) + ")" : String("Retry"));
    updateDetail();
  }

  void drawColumns(Graphics& g, Rectangle<int> area, const String& name,
                   const String& outcome, const String& next, Colour nextColour,
                   int pluginCount = 0) const
  {
    area.removeFromRight(184);
    const auto c = area.removeFromRight(138);
    const auto b = area.removeFromRight(190);
    auto label = area.reduced(9, 0);
    if (pluginCount > 1)
    {
      const Graphics::ScopedSaveState saved(g);
      const auto countText = "(" + String(pluginCount) + ")";
      const auto countFont = g.getCurrentFont().withHeight(12.5f);
      const int countWidth = GlyphArrangement::getStringWidthInt(countFont, countText);
      const int nameWidth = GlyphArrangement::getStringWidthInt(g.getCurrentFont(), name);
      // Reserve the count before JUCE shortens a long filename.
      label.setWidth(jmin(nameWidth, jmax(0, label.getWidth() - countWidth - 6)));
      g.setFont(countFont);
      g.setColour(colours.mutedText);
      g.drawText(countText, label.getRight() + 6, label.getY(), countWidth, label.getHeight(),
                 Justification::centredLeft);
    }
    g.drawText(name, label, Justification::centredLeft);
    g.drawText(outcome, b, Justification::centredLeft);
    g.setColour(nextColour);
    g.drawText(next, c, Justification::centredLeft);
  }

  void paintListBoxItem(int index, Graphics& g, int width, int height, bool active) override
  {
    if (!isPositiveAndBelow(index, visible.size())) return;
    const auto& row = visible.getReference(index);
    if (active || index % 2)
    {
      g.fillAll(active ? colours.selection : colours.field.interpolatedWith(colours.ink, 0.04f));
      if (active)
      {
        g.setColour(colours.accent);
        g.fillRect(0, 0, 4, height);
      }
    }
    const bool dark = colours.face.getPerceivedBrightness() < 0.5f;
    const auto nextColour = history.manual.contains(row.path) ? colours.mutedText
      : automatic(row.path) ? Colour(dark ? 0xffffda7c : 0xff875300)
                            : Colour(dark ? 0xffb7df95 : 0xff326124);
    g.setColour(colours.ink);
    g.setFont(FontOptions(15.0f));
    drawColumns(g, { 0, 0, width, height }, row.name(), row.result(), policy(row.path), nextColour, row.count);
  }

  Component* refreshComponentForRow(int index, bool, Component* existing) override
  {
    if (!isPositiveAndBelow(index, visible.size())) { delete existing; return nullptr; }
    struct RowCheck final : Component
    {
      RowCheck()
      {
        setInterceptsMouseClicks(false, true);
        addAndMakeVisible(toggle);
      }
      void resized() override { toggle.setBounds(getLocalBounds().removeFromRight(184).reduced(8, 0)); }
      ToggleButton toggle;
    };
    auto* holder = static_cast<RowCheck*>(existing);
    if (!holder) holder = new RowCheck();
    auto* box = &holder->toggle;
    const auto path = visible.getReference(index).path;
    box->setVisible(canMark(path));
    box->setToggleState(marked(path), dontSendNotification);
    box->onClick = [this, path, index, box]
    {
      resultList.selectRow(index);
      mark(path, box->getToggleState());
      updateButtons();
    };
    return holder;
  }

  void applyChanges()
  {
    StringArray additions;
    for (const auto& path : pending)
      if (!history.manual.contains(path)) additions.add(path);
    const Component::SafePointer<ScanResultsPanel> safe(this);
    const auto commit = [safe](int answer)
    {
      if (safe == nullptr || answer != 1) return;
      safe->previous = safe->pending;
      for (const auto& path : safe->previous)
        safe->history.setExcluded(path, !safe->history.manual.contains(path), false);
      safe->pending.clear();
      safe->history.save();
      safe->notice.setText("Changes applied.", dontSendNotification);
      safe->onChange();
      safe->refresh();
    };
    if (additions.isEmpty()) return commit(1);
    if (std::all_of(additions.begin(), additions.end(), [&](const auto& path) { return automatic(path); }))
    {
      const auto label = additions.size() == 1 ? File(additions[0]).getFileName()
                                               : String(additions.size()) + " plug-ins";
      AlertWindow::showAsync(MessageBoxOptions().withTitle("Move " + label + " to Exclusions?")
        .withMessage("PedalBoard will skip future scans until you include them again.")
        .withButton("Move to Exclusions", 1).withButton("Cancel", 0)
        .withAssociatedComponent(this), commit);
      return;
    }
    confirmExclusion(*this, registry, additions, commit);
  }

  void closeResults()
  {
    if (auto* window = findParentComponentOfClass<DialogWindow>())
      window->exitModalState(0);
    if (auto* window = findParentComponentOfClass<DialogWindow>())
      window->setVisible(false);
  }

  void retrySelected()
  {
    if (!pending.isEmpty() || !otherTabChanges.isEmpty()) return;
    if (!isPositiveAndBelow(resultList.getSelectedRow(), visible.size())) return;
    const auto item = visible.getReference(resultList.getSelectedRow());
    if (item.path.isEmpty()) return;
    StringArray paths;
    for (int i = 0; i < resultList.getNumSelectedRows(); ++i)
    {
      const auto index = resultList.getSelectedRow(i);
      if (!isPositiveAndBelow(index, visible.size())) return;
      const auto& row = visible.getReference(index);
      if (row.format != item.format)
      {
        AlertWindow::showMessageBoxAsync(AlertWindow::InfoIcon, "Retry", "Select one plug-in format at a time.");
        return;
      }
      paths.addIfNotAlreadyThere(row.path);
    }
    const auto hint = paths.size() > 1 ? "Successful retries clear automatic blocks. Your own exclusions stay in place."
      : history.manual.contains(item.path)
      ? "You can try it once and keep it excluded from future scans."
      : automatic(item.path) ? "If the scan succeeds, PedalBoard will lift the automatic block."
      : "PedalBoard will check this plug-in for updates.";
    const Component::SafePointer<ScanResultsPanel> safe(this);
    AlertWindow::showAsync(MessageBoxOptions().withTitle("Retry " + (paths.size() > 1 ? String(paths.size()) + " plug-ins" : item.name()) + "?")
      .withMessage(hint).withButton("Retry", 1).withButton("Cancel", 0)
      .withAssociatedComponent(this), [safe, item, paths](int answer)
      {
        if (safe == nullptr || answer != 1) return;
        const auto callback = safe->onRetry;
        const bool exclusionsOnly = safe->inExclusions();
        safe->closeResults();
        MessageManager::callAsync([callback, item, paths, exclusionsOnly]
        {
          callback(paths, item.format, exclusionsOnly);
        });
      });
  }

  ScanHistory& history;
  KnownPluginList& registry;
  ColourScheme::DialogPalette colours = ColourScheme::getInstance().getDialogPalette();
  Array<ScanEntry> entries, visible;
  StringArray pending, previous, otherTabChanges;
  Label summary, count, notice;
  TextEditor search, detail;
  ResultTabs tabs;
  ComboBox groups, status;
  ToggleButton all { "Exclude in future" };
  TextButton clear { "Clear" }, retry { "Retry" }, apply { "Apply exclusions" };
  TextButton copy { "Copy report" }, undo { "Undo" }, done { "Done" };
  ListBox resultList;
};
