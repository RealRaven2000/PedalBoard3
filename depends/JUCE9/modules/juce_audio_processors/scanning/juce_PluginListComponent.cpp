/*
  ==============================================================================

   This file is part of the JUCE framework.
   Copyright (c) Raw Material Software Limited

   JUCE is an open source framework subject to commercial or open source
   licensing.

   By downloading, installing, or using the JUCE framework, or combining the
   JUCE framework with any other source code, object code, content or any other
   copyrightable work, you agree to the terms of the JUCE End User Licence
   Agreement, and all incorporated terms including the JUCE Privacy Policy and
   the JUCE Website Terms of Service, as applicable, which will bind you. If you
   do not agree to the terms of these agreements, we will not license the JUCE
   framework to you, and you must discontinue the installation or download
   process and cease use of the JUCE framework.

   JUCE End User Licence Agreement: https://juce.com/legal/juce-9-licence/
   JUCE Privacy Policy: https://juce.com/juce-privacy-policy
   JUCE Website Terms of Service: https://juce.com/juce-website-terms-of-service/

   Or:

   You may also use this code under the terms of the AGPLv3:
   https://www.gnu.org/licenses/agpl-3.0.en.html

   THE JUCE FRAMEWORK IS PROVIDED "AS IS" WITHOUT ANY WARRANTY, AND ALL
   WARRANTIES, WHETHER EXPRESSED OR IMPLIED, INCLUDING WARRANTY OF
   MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE, ARE DISCLAIMED.

  ==============================================================================
*/

namespace juce
{

class PluginListComponent::TableModel  : public TableListBoxModel
{
public:
    TableModel (PluginListComponent& c, KnownPluginList& l)  : owner (c), list (l) {}

    int getNumRows() override
    {
        return visiblePlugins.size() + visibleBlacklistFiles.size();
    }

  void refreshRows (const String& query, bool includeBlacklisted)
  {
    StringArray terms;
    terms.addTokens (query, " \t\r\n", {});
    terms.removeEmptyStrings();
    const bool favoritesOnly = owner.isPluginFavorite && terms.contains ("*");
    if (favoritesOnly)
      terms.removeString ("*");
    const auto matches = [&terms](const String& searchText)
    {
      return std::all_of (terms.begin(), terms.end(), [&searchText](const String& term)
      {
        return searchText.containsIgnoreCase (term);
      });
    };

    visiblePlugins = list.getTypes();
    visibleBlacklistFiles = list.getBlacklistedFiles();
    visiblePlugins.removeIf ([this, &terms, &matches, includeBlacklisted, favoritesOnly](const PluginDescription& plugin)
    {
      if (! includeBlacklisted && owner.isPluginFlagSet && owner.isPluginFlagSet (plugin))
        return true;
      if (favoritesOnly && ! owner.isPluginFavorite (plugin))
        return true;

      return ! terms.isEmpty() && ! matches (plugin.name + "\n" + plugin.descriptiveName + "\n"
                                             + plugin.manufacturerName + "\n" + plugin.pluginFormatName + "\n"
                                             + plugin.category);
    });

    if (! includeBlacklisted || favoritesOnly)
      visibleBlacklistFiles.clear();
    else
      for (int i = visibleBlacklistFiles.size(); --i >= 0;)
        if (! matches (visibleBlacklistFiles[i]))
          visibleBlacklistFiles.remove (i);

    const auto& header = owner.table.getHeader();
    if (header.getSortColumnId() == favoriteColumnId && owner.isPluginFavorite)
    {
      const auto forwards = header.isSortedForwards();
      std::stable_sort (visiblePlugins.begin(), visiblePlugins.end(), [this, forwards](const PluginDescription& a,
                                                                                    const PluginDescription& b)
      {
        const auto first = owner.isPluginFavorite (a);
        const auto second = owner.isPluginFavorite (b);
        return first != second ? (forwards ? first : second) : a.name.compareNatural (b.name) < 0;
      });
    }
  }

  const PluginDescription* getPlugin (int row) const
  {
    return isPositiveAndBelow (row, visiblePlugins.size()) ? &visiblePlugins.getReference (row) : nullptr;
  }

  String getScanBlacklistFile (int row) const
  {
    const int index = row - visiblePlugins.size();
    return isPositiveAndBelow (index, visibleBlacklistFiles.size()) ? visibleBlacklistFiles[index] : String();
  }

    void paintRowBackground (Graphics& g, int rowNumber, int, int height, bool rowIsSelected) override
    {
        g.fillAll (owner.findColour (rowIsSelected ? selectedRowColourId
                                                   : rowNumber % 2 == 0 ? ListBox::backgroundColourId
                                                                        : alternateRowColourId));
        if (rowIsSelected)
        {
          g.setColour (owner.findColour (selectedRowEdgeColourId));
          g.fillRect (0, 0, 3, height);
        }
    }

    enum
    {
        nameCol = 1,
        typeCol = 2,
        categoryCol = 3,
        manufacturerCol = 4,
        descCol = 5,
        flagCol = 6
    };

  Component* refreshComponentForCell (int row, int columnId, bool, Component* existing) override
  {
    if (columnId != flagCol && columnId != favoriteColumnId)
      return nullptr;

    const auto* plugin = getPlugin (row);
    if (plugin == nullptr)
    {
      delete existing;
      return nullptr;
    }

    const bool favorite = columnId == favoriteColumnId;
    auto* button = static_cast<Button*> (existing);
    if (button == nullptr)
      button = favorite ? owner.createFavoriteButton (true).release() : new ToggleButton();

    const auto label = (favorite ? String ("Favorite") : owner.pluginFlagTooltip) + ": " + plugin->name;
    button->setName (label);
    button->setTooltip (label);
    button->setToggleState (favorite ? owner.isPluginFavorite (*plugin) : owner.isPluginFlagSet (*plugin),
                            dontSendNotification);
    button->onClick = [this, button, description = *plugin, favorite]
    {
      if (favorite)
        owner.setPluginFavorite (description, button->getToggleState());
      else
        owner.setPluginFlag (description, button->getToggleState());

      if (favorite || ! owner.includeBlacklistedButton.getToggleState())
      {
        // Refresh after the click because the filter can remove this button.
        MessageManager::callAsync ([component = Component::SafePointer<PluginListComponent> (&owner), favorite]
        {
          if (auto* listComponent = component.getComponent())
          {
            if (favorite)
              listComponent->refreshPluginFavorites();
            else
              listComponent->refreshPluginFlags();
          }
        });
      }
    };
    return button;
  }

    void paintCell (Graphics& g, int row, int columnId, int width, int height, bool /*rowIsSelected*/) override
    {
      if (columnId == flagCol || columnId == favoriteColumnId)
        return;

        String text;
        const auto* plugin = getPlugin (row);
        const bool isBlacklisted = plugin == nullptr;

        if (isBlacklisted)
        {
            if (columnId == nameCol)
                text = getScanBlacklistFile (row);
            else if (columnId == descCol)
                text = TRANS("Deactivated after failing to initialise correctly");
        }
        else
        {
            const auto& desc = *plugin;

            switch (columnId)
            {
                case nameCol:         text = desc.name; break;
                case typeCol:         text = desc.pluginFormatName; break;
                case categoryCol:     text = desc.category.isNotEmpty() ? desc.category : "-"; break;
                case manufacturerCol: text = desc.manufacturerName; break;
                case descCol:         text = getPluginDescription (desc); break;

                default: jassertfalse; break;
            }
        }

        if (text.isNotEmpty())
        {
            const auto blacklistedInk = owner.getLookAndFeel().isColourSpecified (blacklistedTextColourId)
                ? owner.findColour (blacklistedTextColourId) : Colour (0xffa43e32);
            g.setColour (isBlacklisted ? blacklistedInk
                                       : owner.findColour (columnId == nameCol ? ListBox::textColourId
                                                                              : secondaryTextColourId));
            g.setFont (Font (15.0f));
            g.drawFittedText (text, 8, 0, jmax (0, width - 16), height, Justification::centredLeft, 1, 1.0f);
        }
    }

    String getCellTooltip (int row, int) override
    {
      if (auto* plugin = getPlugin (row))
        return plugin->name + "\n" + plugin->fileOrIdentifier;
      return getScanBlacklistFile (row);
    }

    void cellClicked (int rowNumber, int columnId, const juce::MouseEvent& e) override
    {
        TableListBoxModel::cellClicked (rowNumber, columnId, e);

        if (rowNumber >= 0 && rowNumber < getNumRows() && e.mods.isPopupMenu())
            owner.createMenuForRow (rowNumber).showMenuAsync (PopupMenu::Options().withDeletionCheck (owner));
    }

    void deleteKeyPressed (int) override
    {
        owner.removeSelectedPlugins();
    }

    void sortOrderChanged (int newSortColumnId, bool isForwards) override
    {
        switch (newSortColumnId)
        {
            case nameCol:         list.sort (KnownPluginList::sortAlphabetically, isForwards); break;
            case typeCol:         list.sort (KnownPluginList::sortByFormat, isForwards); break;
            case categoryCol:     list.sort (KnownPluginList::sortByCategory, isForwards); break;
            case manufacturerCol: list.sort (KnownPluginList::sortByManufacturer, isForwards); break;
            case descCol:         break;
            case favoriteColumnId: break;

            default: jassertfalse; break;
        }
        owner.table.deselectAllRows();
        owner.updateList();
    }

    static String getPluginDescription (const PluginDescription& desc)
    {
        StringArray items;

        if (desc.descriptiveName != desc.name)
            items.add (desc.descriptiveName);

        items.add (desc.version);

        items.removeEmptyStrings();
        return items.joinIntoString (" - ");
    }

    PluginListComponent& owner;
    KnownPluginList& list;
  Array<PluginDescription> visiblePlugins;
  StringArray visibleBlacklistFiles;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TableModel)
};

//==============================================================================
namespace
{
  // Keep the text in a scrolling viewport. Long file paths must never change
  // the bounds of the progress bar or cover the dismissal button.
  class PluginScanPanel final : public Component
  {
  public:
    PluginScanPanel (const String& initialText, double* progress)
      : button (progress != nullptr ? TRANS ("Cancel") : TRANS ("OK"))
    {
      details.setMultiLine (true, true);
      details.setReadOnly (true);
      details.setScrollbarsShown (true);
      details.setPopupMenuEnabled (false);
      details.setIndents (10, 10);
      details.setFont (FontOptions (16.0f));
      details.setText (initialText, false);
      details.setCaretPosition (0);
      addAndMakeVisible (details);

      if (progress != nullptr)
      {
        bar = std::make_unique<ProgressBar> (*progress);
        addAndMakeVisible (*bar);
      }

      button.onClick = [this]
      {
        if (auto* dialog = findParentComponentOfClass<DialogWindow>())
          dialog->setVisible (false);
      };
      addAndMakeVisible (button);
      setSize (720, bar != nullptr ? 270 : 420);
    }

    void paint (Graphics& g) override
    {
      const auto panel = getLocalBounds().reduced (10).toFloat().reduced (0.5f);
      g.setColour (findColour (PluginListComponent::footerColourId));
      g.fillRoundedRectangle (panel, 5.0f);
      g.setColour (findColour (ListBox::outlineColourId));
      g.drawRoundedRectangle (panel, 5.0f, 1.0f);
    }

    void resized() override
    {
      auto area = getLocalBounds().reduced (22);
      button.setBounds (area.removeFromBottom (34).withSizeKeepingCentre (116, 34));
      area.removeFromBottom (18);
      if (bar != nullptr)
      {
        bar->setBounds (area.removeFromBottom (26));
        area.removeFromBottom (18);
      }
      details.setBounds (area);
    }

    void setFile (const String& file)
    {
      if (file.isEmpty() || file == lastFile)
        return;

      lastFile = file;
      details.setText (TRANS ("Testing") + ":\n\n" + file, false);
      details.setCaretPosition (0);
    }

    static std::unique_ptr<DialogWindow> show (Component& owner, const String& title,
                                               const String& text, double* progress = nullptr)
    {
      DialogWindow::LaunchOptions options;
      options.dialogTitle = title;
      options.dialogBackgroundColour = owner.findColour (AlertWindow::backgroundColourId);
      options.content.setOwned (new PluginScanPanel (text, progress));
      options.componentToCentreAround = &owner;
      options.useNativeTitleBar = true;
      options.resizable = true;
      options.useBottomRightCornerResizer = false;
      std::unique_ptr<DialogWindow> window (options.create());
      window->setLookAndFeel (&owner.getLookAndFeel());
      window->setResizeLimits (440, 240, 10000, 10000);
      window->enterModalState (true);
      return window;
    }

  private:
    TextEditor details;
    TextButton button;
    std::unique_ptr<ProgressBar> bar;
    String lastFile;
  };
}

class PluginListComponent::Scanner final : private Timer
{
public:
    static std::shared_ptr<Scanner> make (PluginListComponent& plc,
                                          AudioPluginFormat& format,
                                          const StringArray& filesOrIdentifiers,
                                          PropertiesFile* properties,
                                          bool allowPluginsWhichRequireAsynchronousInstantiation,
                                          int threads,
                                          const String& title,
                                          const String& text)
    {
        std::shared_ptr<Scanner> strong { new Scanner (plc,
                                                       format,
                                                       filesOrIdentifiers,
                                                       properties,
                                                       allowPluginsWhichRequireAsynchronousInstantiation,
                                                       threads,
                                                       title,
                                                       text) };
        strong->doScan (strong);
        return strong;
    }

    ~Scanner() override
    {
        if (pool != nullptr)
        {
            pool->removeAllJobs (true, 60000);
            pool.reset();
        }
    }

private:
    enum Flags
    {
        stopRequested   = 1 << 0,   // Set to indicate to the background scanner that it should stop asap
        finished        = 1 << 1,   // Set by the scanner to indicate that it's done
    };

    PluginListComponent& owner;
    AudioPluginFormat& formatToScan;
    StringArray filesOrIdentifiersToScan;
    PropertiesFile* propertiesToUse;
    std::unique_ptr<PluginDirectoryScanner> scanner;
    AlertWindow pathChooserWindow;
    struct ScanFolders final : FileSearchPathListComponent
    {
        void paint (Graphics& g) override
        {
            const auto panel = getLocalBounds().toFloat().reduced (0.5f);
            g.setColour (findColour (PluginListComponent::footerColourId));
            g.fillRoundedRectangle (panel, 5.0f);
            g.setColour (findColour (ListBox::outlineColourId));
            g.drawRoundedRectangle (panel, 5.0f, 1.0f);
        }

        void resized() override
        {
            FileSearchPathListComponent::resized();
            for (auto* child : getChildren())
            {
                if (auto* list = dynamic_cast<ListBox*> (child))
                {
                    list->setBounds (getLocalBounds().reduced (10).withTrimmedBottom (34));
                    list->setColour (ListBox::backgroundColourId, findColour (ListBox::backgroundColourId));
                    list->setColour (ListBox::outlineColourId, findColour (ListBox::outlineColourId));
                }
                else if (auto* button = dynamic_cast<Button*> (child))
                    button->setTopLeftPosition (button->getX() + (button->getX() < 60 ? 8 : -8),
                                                getHeight() - 32);
            }
        }
    };
    ScanFolders pathList;
    const String progressTitle, progressText;
    double progress = 0;
    std::unique_ptr<DialogWindow> progressWindow;
    const int numThreads;
    bool allowAsync, timerReentrancyCheck = false;
    std::atomic<int> flags { 0 };
    std::unique_ptr<ThreadPool> pool;
    std::set<String> initiallyBlacklistedFiles = std::invoke ([&]
    {
        const auto blacklisted = owner.list.getBlacklistedFiles();
        return std::set<String> (blacklisted.begin(), blacklisted.end());
    });
    ScopedMessageBox messageBox;

    Scanner (PluginListComponent& plc,
             AudioPluginFormat& format,
             const StringArray& filesOrIdentifiers,
             PropertiesFile* properties,
             bool allowPluginsWhichRequireAsynchronousInstantiation,
             int threads,
             const String& title,
             const String& text)
        : owner (plc),
          formatToScan (format),
          filesOrIdentifiersToScan (filesOrIdentifiers),
          propertiesToUse (properties),
          pathChooserWindow (TRANS ("Select folders to scan..."), String(), MessageBoxIconType::NoIcon, &plc),
          progressTitle (title), progressText (text),
          numThreads (threads),
          allowAsync (allowPluginsWhichRequireAsynchronousInstantiation)
    {
    }

    void doScan (std::weak_ptr<Scanner> weakSelf)
    {
        FileSearchPath path (formatToScan.getDefaultLocationsToSearch());

        // You need to use at least one thread when scanning plug-ins asynchronously
        jassert (! allowAsync || (numThreads > 0));

        // If the filesOrIdentifiersToScan argument isn't empty, we should only scan these
        // If the path is empty, then paths aren't used for this format.
        if (filesOrIdentifiersToScan.isEmpty() && path.getNumPaths() > 0)
        {
           #if ! JUCE_IOS
            if (propertiesToUse != nullptr)
                path = getLastSearchPath (*propertiesToUse, formatToScan);
           #endif

            pathChooserWindow.setLookAndFeel (&owner.getLookAndFeel());
            pathList.setLookAndFeel (&owner.getLookAndFeel());
            pathList.setColour (ListBox::textColourId, owner.findColour (ListBox::textColourId));
            pathList.setColour (TextEditor::highlightColourId, owner.findColour (TextEditor::highlightColourId));
            pathList.setSize (500, 300);
            pathList.setPath (path);

            pathChooserWindow.addCustomComponent (&pathList);
            pathChooserWindow.addButton (TRANS ("Scan"),   1, KeyPress (KeyPress::returnKey));
            pathChooserWindow.addButton (TRANS ("Cancel"), 0, KeyPress (KeyPress::escapeKey));

            pathChooserWindow.enterModalState (true,
                                               ModalCallbackFunction::create ([weakSelf] (auto result)
                                               {
                                                   if (const auto strong = weakSelf.lock())
                                                   {
                                                       if (result != 0)
                                                           strong->warnUserAboutUnsuitablePaths (weakSelf);
                                                       else
                                                           strong->finishedScan();
                                                   }
                                               }));
            pathChooserWindow.toFront (true);
        }
        else
        {
            startScan (weakSelf);
        }
    }

    // Try to dissuade people from to scanning their entire C: drive, or other system folders.
    void warnUserAboutUnsuitablePaths (std::weak_ptr<Scanner> weakSelf)
    {
        for (int i = 0; i < pathList.getPath().getNumPaths(); ++i)
        {
            auto f = pathList.getPath().getRawString (i);

            if (File::isAbsolutePath (f) && isUnsuitablePath (File (f)))
            {
                auto options = MessageBoxOptions{}.withIconType (MessageBoxIconType::WarningIcon)
                                                  .withTitle (TRANS ("Plugin Scanning"))
                                                  .withMessage (TRANS ("If you choose to scan folders that contain non-plugin files, "
                                                                       "then scanning may take a long time, and can cause crashes when "
                                                                       "attempting to load unsuitable files.")
                                                                + newLine
                                                                + TRANS ("Are you sure you want to scan the folder \"XYZ\"?").replace ("XYZ", f))
                                                  .withButton (TRANS ("Scan"), 1)
                                                  .withButton (TRANS ("Cancel"), 0);
                messageBox = AlertWindow::showScopedAsync (options, [weakSelf] (int result)
                {
                    if (const auto strong = weakSelf.lock())
                    {
                        if (result != 0)
                            strong->startScan (weakSelf);
                        else
                            strong->finishedScan();
                    }
                });

                return;
            }
        }

        startScan (weakSelf);
    }

    static bool isUnsuitablePath (const File& f)
    {
        Array<File> roots;
        File::findFileSystemRoots (roots);

        if (roots.contains (f))
            return true;

        File::SpecialLocationType pathsThatWouldBeUnsuitableToScan[]
            = { File::globalApplicationsDirectory,
                File::userHomeDirectory,
                File::userDocumentsDirectory,
                File::userDesktopDirectory,
                File::tempDirectory,
                File::userMusicDirectory,
                File::userMoviesDirectory,
                File::userPicturesDirectory };

        for (auto location : pathsThatWouldBeUnsuitableToScan)
        {
            auto sillyFolder = File::getSpecialLocation (location);

            if (f == sillyFolder || sillyFolder.isAChildOf (f))
                return true;
        }

        return false;
    }

    void startScan (std::weak_ptr<Scanner> weakSelf)
    {
        pathChooserWindow.setVisible (false);

        scanner.reset (new PluginDirectoryScanner (owner.list, formatToScan, pathList.getPath(),
                                                   true, owner.deadMansPedalFile, allowAsync));

        if (! filesOrIdentifiersToScan.isEmpty())
        {
            scanner->setFilesOrIdentifiersToScan (filesOrIdentifiersToScan);
        }
        else if (propertiesToUse != nullptr)
        {
            setLastSearchPath (*propertiesToUse, formatToScan, pathList.getPath());
            propertiesToUse->saveIfNeeded();
        }

        if (owner.prepareScan != nullptr)
            owner.prepareScan (formatToScan, *scanner);

        progressWindow = PluginScanPanel::show (owner, progressTitle, progressText, &progress);

        if (numThreads > 0)
        {
            pool.reset (new ThreadPool (ThreadPoolOptions{}.withNumberOfThreads (numThreads)));

            for (int i = numThreads; --i >= 0;)
                pool->addJob (new ScanJob (*this), true);
        }

        startTimer (20);
    }

    void finishedScan()
    {
        stopTimer();
        if (pool != nullptr && pool->getNumJobs() != 0)
        {
            startTimer (50);
            return;
        }

        progressWindow.reset();
        const auto blacklisted = owner.list.getBlacklistedFiles();
        std::set<String> allBlacklistedFiles (blacklisted.begin(), blacklisted.end());

        std::vector<String> newBlacklistedFiles;
        std::set_difference (allBlacklistedFiles.begin(), allBlacklistedFiles.end(),
                             initiallyBlacklistedFiles.begin(), initiallyBlacklistedFiles.end(),
                             std::back_inserter (newBlacklistedFiles));

        owner.scanFinished (scanner != nullptr ? scanner->getFailedFiles() : StringArray(),
                            newBlacklistedFiles);
    }

    void timerCallback() override
    {
        if (timerReentrancyCheck)
            return;

        if (! progressWindow->isVisible())
        {
            flags |= stopRequested | finished;
            if (pool != nullptr)
                pool->removeAllJobs (true, 0);
        }

        progress = scanner->getProgress();

        if (pool == nullptr)
        {
            const ScopedValueSetter<bool> setter (timerReentrancyCheck, true);

            if (doNextScan())
                startTimer (20);
        }

        if ((flags & finished) != 0)
            finishedScan();
        else
            static_cast<PluginScanPanel*> (progressWindow->getContentComponent())->setFile (scanner->getCurrentScanFile());
    }

    bool doNextScan()
    {
        String pluginBeingScanned;
        if ((flags & stopRequested) == 0 && scanner->scanNextFile (! owner.forceRescan, pluginBeingScanned))
            return true;

        flags |= finished;
        return false;
    }

    struct ScanJob final : public ThreadPoolJob
    {
        explicit ScanJob (Scanner& s)  : ThreadPoolJob ("pluginscan"), scanner (s) {}

        JobStatus runJob() override
        {
            while (scanner.doNextScan() && ! shouldExit())
            {}

            return jobHasFinished;
        }

        Scanner& scanner;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScanJob)
    };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Scanner)
};

//==============================================================================
PluginListComponent::PluginListComponent (AudioPluginFormatManager& manager, KnownPluginList& listToEdit,
                                          const File& deadMansPedal, PropertiesFile* const props,
                                          bool allowPluginsWhichRequireAsynchronousInstantiation)
    : formatManager (manager),
      list (listToEdit),
      deadMansPedalFile (deadMansPedal),
      clearFilterButton (TRANS("Clear")),
      includeBlacklistedButton (TRANS("Include blacklisted")),
      optionsButton ("Options..."),
      propertiesToUse (props),
      allowAsync (allowPluginsWhichRequireAsynchronousInstantiation),
      numThreads (allowAsync ? 1 : 0)
{
    tableModel.reset (new TableModel (*this, listToEdit));

    TableHeaderComponent& header = table.getHeader();

    header.addColumn (TRANS("Name"),         TableModel::nameCol,         260, 100, 700, TableHeaderComponent::defaultFlags | TableHeaderComponent::sortedForwards);
    header.addColumn (TRANS("Format"),       TableModel::typeCol,         90, 90, 90,    TableHeaderComponent::notResizable);
    header.addColumn (TRANS("Category"),     TableModel::categoryCol,     150, 100, 300);
    header.addColumn (TRANS("Manufacturer"), TableModel::manufacturerCol, 220, 100, 500);
    header.addColumn (TRANS("Description"),  TableModel::descCol,         250, 100, 700, TableHeaderComponent::notSortable);

    table.setHeaderHeight (28);
    table.setRowHeight (25);
    table.setModel (tableModel.get());
    table.setMultipleSelectionEnabled (true);
    addAndMakeVisible (table);

  filterEditor.setFont (Font (15.0f));
  filterEditor.setIndents (8, 3);
  lookAndFeelChanged();
  filterEditor.onTextChange = [this]
  {
    clearFilterButton.setEnabled (filterEditor.getText().isNotEmpty());
    applyListFilter();
  };
  filterEditor.onEscapeKey = [this] { filterEditor.setText ({}, true); };
  clearFilterButton.onClick = [this]
  {
    filterEditor.setText ({}, true);
    filterEditor.grabKeyboardFocus();
  };
  clearFilterButton.setEnabled (false);
  includeBlacklistedButton.setToggleState (propertiesToUse != nullptr
                                           && propertiesToUse->getBoolValue ("includeBlacklisted", false),
                                           dontSendNotification);
  includeBlacklistedButton.onClick = [this]
  {
    applyListFilter();
    if (propertiesToUse != nullptr)
      propertiesToUse->setValue ("includeBlacklisted", includeBlacklistedButton.getToggleState());
  };
  addAndMakeVisible (filterEditor);
  addAndMakeVisible (clearFilterButton);
  addAndMakeVisible (includeBlacklistedButton);
  resultCount.setJustificationType (Justification::centredRight);
  resultCount.setFont (Font (13.0f));
  addAndMakeVisible (resultCount);

    addAndMakeVisible (optionsButton);
    optionsButton.onClick = [this]
    {
        createOptionsMenu().showMenuAsync (PopupMenu::Options()
                                              .withDeletionCheck (*this)
                                              .withTargetComponent (optionsButton));
    };

    optionsButton.setTriggeredOnMouseDown (true);

    setSize (400, 600);
    list.addChangeListener (this);
    updateList();
    table.getHeader().reSortTable();

    PluginDirectoryScanner::applyBlacklistingsFromDeadMansPedal (list, deadMansPedalFile);
    deadMansPedalFile.deleteFile();
}

PluginListComponent::~PluginListComponent()
{
    list.removeChangeListener (this);
}

void PluginListComponent::setOptionsButtonText (const String& newText)
{
    optionsButton.setButtonText (newText);
    resized();
}

void PluginListComponent::setPluginFlagColumn (const String& columnName, const String& tooltip,
                                               std::function<bool (const PluginDescription&)> isSet,
                                               std::function<void (const PluginDescription&, bool)> setFlag)
{
  pluginFlagTooltip = tooltip;
  isPluginFlagSet = std::move (isSet);
  setPluginFlag = std::move (setFlag);
  table.getHeader().addColumn (columnName, TableModel::flagCol, 36, 36, 36,
                               TableHeaderComponent::visible, 0);
  updateList();
}

void PluginListComponent::setPluginFavoriteColumn (const String& columnName,
                                                    std::function<std::unique_ptr<Button> (bool)> createButton,
                                                    std::function<bool (const PluginDescription&)> isSet,
                                                    std::function<void (const PluginDescription&, bool)> setFlag)
{
  createFavoriteButton = std::move (createButton);
  isPluginFavorite = std::move (isSet);
  setPluginFavorite = std::move (setFlag);
  table.getHeader().addColumn (columnName, favoriteColumnId, 36, 36, 36,
                               TableHeaderComponent::visible | TableHeaderComponent::sortable, 1);
  favoriteFilterButton = createFavoriteButton (false);
  favoriteFilterButton->setTooltip (TRANS("Favorites only (*)"));
  favoriteFilterButton->onClick = [this]
  {
    StringArray terms;
    terms.addTokens (filterEditor.getText(), " \t\r\n", {});
    terms.removeEmptyStrings();
    terms.removeString ("*");
    if (favoriteFilterButton->getToggleState())
      terms.insert (0, "*");
    filterEditor.setText (terms.joinIntoString (" "), true);
    filterEditor.grabKeyboardFocus();
  };
  addAndMakeVisible (*favoriteFilterButton);
  resized();
  updateList();
}

void PluginListComponent::lookAndFeelChanged()
{
  filterEditor.applyColourToAllText (filterEditor.findColour (TextEditor::textColourId), false);
  filterEditor.setTextToShowWhenEmpty (TRANS("Filter plug-ins"),
                                       filterEditor.findColour (TextEditor::textColourId).withAlpha (0.6f));
}

void PluginListComponent::paint (Graphics& g)
{
  auto area = getLocalBounds();
  g.fillAll (findColour (ListBox::backgroundColourId));
  if (filterEditor.isVisible())
  {
    g.setColour (findColour (toolbarColourId));
    g.fillRect (area.removeFromTop (41));
  }
  if (optionsButton.isVisible())
  {
    g.setColour (findColour (footerColourId));
    g.fillRect (area.removeFromBottom (41));
  }
}

void PluginListComponent::setScanDialogText (const String& title, const String& content)
{
    dialogTitle = title;
    dialogText = content;
}

void PluginListComponent::setNumberOfThreadsForScanning (int num)
{
    numThreads = num;
}

void PluginListComponent::resized()
{
    auto r = getLocalBounds();

  if (filterEditor.isVisible())
  {
    auto filterRow = r.removeFromTop (41).reduced (9, 6);
    includeBlacklistedButton.setBounds (filterRow.removeFromRight (157));
    filterRow.removeFromRight (8);
    if (favoriteFilterButton != nullptr && favoriteFilterButton->isVisible())
    {
      favoriteFilterButton->setBounds (filterRow.removeFromRight (29));
      filterRow.removeFromRight (8);
    }
    clearFilterButton.setBounds (filterRow.removeFromRight (60));
    filterRow.removeFromRight (8);
    filterEditor.setBounds (filterRow);
  }

    if (optionsButton.isVisible())
    {
        auto footer = r.removeFromBottom (41).reduced (9, 6);
        optionsButton.setBounds (footer.removeFromLeft (108));
        footer.removeFromLeft (jmin (154, jmax (0, footer.getWidth() - 115)));
        resultCount.setBounds (footer);
    }

    table.setBounds (r);
}

void PluginListComponent::changeListenerCallback (ChangeBroadcaster*)
{
    table.getHeader().reSortTable();
    table.deselectAllRows();
    updateList();
}

void PluginListComponent::updateList()
{
    if (auto* model = dynamic_cast<TableModel*> (tableModel.get()))
        model->refreshRows (filterEditor.getText(), includeBlacklistedButton.getToggleState());

    table.updateContent();
    table.repaint();
    if (favoriteFilterButton != nullptr)
      favoriteFilterButton->setToggleState (isFavoritesOnly(), dontSendNotification);
    resultCount.setText (String (table.getNumRows()) + " of "
                         + String (list.getNumTypes() + list.getBlacklistedFiles().size()) + " plug-ins",
                         dontSendNotification);
}

bool PluginListComponent::isFavoritesOnly() const
{
  StringArray terms;
  terms.addTokens (filterEditor.getText(), " \t\r\n", {});
  return terms.contains ("*");
}

void PluginListComponent::refreshPluginFavorites()
{
  if (isFavoritesOnly() || table.getHeader().getSortColumnId() == favoriteColumnId)
  {
    table.deselectAllRows();
    updateList();
  }
  else
  {
    table.updateContent();
    table.repaint();
  }
}

void PluginListComponent::applyListFilter()
{
  table.deselectAllRows();
  updateList();
  table.setVerticalPosition (0.0);
}

void PluginListComponent::refreshPluginFlags()
{
  if (includeBlacklistedButton.getToggleState())
  {
    table.updateContent();
    table.repaint();
  }
  else
  {
    table.deselectAllRows();
    updateList();
  }
}

void PluginListComponent::removeSelectedPlugins()
{
    auto selected = table.getSelectedRows();

    for (int i = table.getNumRows(); --i >= 0;)
    {
        if (selected.contains (i))
        {
            PluginDescription plugin;
            if (getPluginForRow (i, plugin))
                list.removeType (plugin);
            else
            {
                const auto file = getScanBlacklistFileForRow (i);
                if (file.isNotEmpty())
                    list.removeFromBlacklist (file);
            }
        }
    }
}

void PluginListComponent::setTableModel (TableListBoxModel* model)
{
    table.setModel (nullptr);
    tableModel.reset (model);
    table.setModel (tableModel.get());
    filterEditor.setVisible (false);
    clearFilterButton.setVisible (false);
    includeBlacklistedButton.setVisible (false);
    if (favoriteFilterButton != nullptr)
      favoriteFilterButton->setVisible (false);
    resultCount.setVisible (false);
    resized();

    table.getHeader().reSortTable();
    table.updateContent();
    table.repaint();
}

bool PluginListComponent::getPluginForRow (int row, PluginDescription& plugin) const
{
  if (auto* model = dynamic_cast<TableModel*> (tableModel.get()))
  {
    if (const auto* description = model->getPlugin (row))
    {
      plugin = *description;
      return true;
    }
    return false;
  }

  const auto plugins = list.getTypes();
  if (! isPositiveAndBelow (row, plugins.size()))
    return false;

  plugin = plugins.getReference (row);
  return true;
}

String PluginListComponent::getScanBlacklistFileForRow (int row) const
{
  if (auto* model = dynamic_cast<TableModel*> (tableModel.get()))
    return model->getScanBlacklistFile (row);

  return list.getBlacklistedFiles()[row - list.getNumTypes()];
}

void PluginListComponent::removeMissingPlugins()
{
    auto types = list.getTypes();

    for (int i = types.size(); --i >= 0;)
    {
        auto type = types.getUnchecked (i);

        if (! formatManager.doesPluginStillExist (type))
            list.removeType (type);
    }
}

PopupMenu PluginListComponent::createOptionsMenu()
{
    PopupMenu menu;
    menu.addItem (PopupMenu::Item (TRANS("Clear list"))
                    .setAction ([this] { list.clear(); }));

    menu.addSeparator();

    for (auto format : formatManager.getFormats())
        if (format->canScanForPlugins())
            menu.addItem (PopupMenu::Item ("Remove all " + format->getName() + " plug-ins")
                            .setEnabled (! list.getTypesForFormat (*format).isEmpty())
                            .setAction ([this, format]
                                        {
                                            for (auto& pd : list.getTypesForFormat (*format))
                                                list.removeType (pd);
                                        }));

    menu.addSeparator();

    menu.addItem (PopupMenu::Item (TRANS("Remove selected plug-in from list"))
                    .setEnabled (table.getNumSelectedRows() > 0)
                    .setAction ([this] { removeSelectedPlugins(); }));

    menu.addItem (PopupMenu::Item (TRANS("Remove any plug-ins whose files no longer exist"))
                    .setAction ([this] { removeMissingPlugins(); }));

    menu.addSeparator();

    PluginDescription selectedPlugin;
    const auto selectedFile = getPluginForRow (table.getSelectedRow(), selectedPlugin)
                                ? File::createFileWithoutCheckingPath (selectedPlugin.fileOrIdentifier) : File();

    menu.addItem (PopupMenu::Item (TRANS("Show folder containing selected plug-in"))
                    .setEnabled (selectedFile.exists())
                    .setAction ([selectedFile] { selectedFile.revealToUser(); }));

    menu.addSeparator();

    for (auto format : formatManager.getFormats())
        if (format->canScanForPlugins())
            menu.addItem (PopupMenu::Item ("Scan for new or updated " + format->getName() + " plug-ins")
                            .setAction ([this, format]  { scanFor (*format); }));

    return menu;
}

PopupMenu PluginListComponent::createMenuForRow (int rowNumber)
{
    PopupMenu menu;

    PluginDescription plugin;
    const auto blacklistedFile = getScanBlacklistFileForRow (rowNumber);
    if (getPluginForRow (rowNumber, plugin))
    {
        const auto pluginFile = File::createFileWithoutCheckingPath (plugin.fileOrIdentifier);
        menu.addItem (PopupMenu::Item (TRANS("Remove plug-in from list"))
                        .setAction ([this, plugin] { list.removeType (plugin); }));

        menu.addItem (PopupMenu::Item (TRANS("Show folder containing plug-in"))
                        .setEnabled (pluginFile.exists())
                        .setAction ([pluginFile] { pluginFile.revealToUser(); }));
    }
    else if (blacklistedFile.isNotEmpty())
    {
        menu.addItem (PopupMenu::Item (TRANS("Remove plug-in from list"))
                        .setAction ([this, blacklistedFile] { list.removeFromBlacklist (blacklistedFile); }));
    }

    return menu;
}

bool PluginListComponent::isInterestedInFileDrag (const StringArray& /*files*/)
{
    return true;
}

void PluginListComponent::filesDropped (const StringArray& files, int, int)
{
    OwnedArray<PluginDescription> typesFound;
    list.scanAndAddDragAndDroppedFiles (formatManager, files, typesFound);
}

FileSearchPath PluginListComponent::getLastSearchPath (PropertiesFile& properties, AudioPluginFormat& format)
{
    auto key = "lastPluginScanPath_" + format.getName();

    if (properties.containsKey (key) && properties.getValue (key, {}).trim().isEmpty())
        properties.removeValue (key);

    return FileSearchPath (properties.getValue (key, format.getDefaultLocationsToSearch().toString()));
}

void PluginListComponent::setLastSearchPath (PropertiesFile& properties, AudioPluginFormat& format,
                                             const FileSearchPath& newPath)
{
    auto key = "lastPluginScanPath_" + format.getName();

    if (newPath.getNumPaths() == 0)
        properties.removeValue (key);
    else
        properties.setValue (key, newPath.toString());
}

//==============================================================================
void PluginListComponent::scanFor (AudioPluginFormat& format)
{
    scanFor (format, StringArray());
}

void PluginListComponent::scanFor (AudioPluginFormat& format, const StringArray& filesOrIdentifiersToScan)
{
    currentScanner = Scanner::make (*this,
                                    format,
                                    filesOrIdentifiersToScan,
                                    propertiesToUse,
                                    allowAsync,
                                    numThreads,
                                    dialogTitle.isNotEmpty() ? dialogTitle : TRANS ("Scanning for plug-ins..."),
                                    dialogText.isNotEmpty()  ? dialogText  : TRANS ("Searching for all possible plug-in files..."));
}

bool PluginListComponent::isScanning() const noexcept
{
    return currentScanner != nullptr;
}

void PluginListComponent::scanFinished (const StringArray& failedFiles,
                                        const std::vector<String>& newBlacklistedFiles)
{
    if (showScanResults != nullptr)
    {
        currentScanner.reset();
        showScanResults();
        return;
    }

    StringArray warnings;

    const auto addWarningText = [&warnings] (const auto& range, const auto& prefix)
    {
        if (range.size() == 0)
            return;

        StringArray names;

        for (auto& f : range)
            names.add (File::createFileWithoutCheckingPath (f).getFileName());

        warnings.add (prefix + ":\n\n" + names.joinIntoString ("\n"));
    };

    addWarningText (newBlacklistedFiles,  TRANS ("The following files encountered fatal errors during validation"));
    addWarningText (failedFiles,          TRANS ("The following files appeared to be plugin files, but failed to load correctly"));

    currentScanner.reset(); // mustn't delete this before using the failed files array

    if (! warnings.isEmpty())
    {
        scanResults = PluginScanPanel::show (*this, TRANS ("Scan complete"),
                                             warnings.joinIntoString ("\n\n"));
    }
}

} // namespace juce
