# Meter-preserving paste review

This branch is a community prototype related to MuseScore issue #15590. It includes the shared C++/Qt/QML implementation and its supplemental regression tests. It is ready for source review and native application testing; it is not an official MuseScore release.

## Build this branch

After cloning this fork, check out `meter-paste-current-main` and initialize the pinned submodules:

```sh
git switch meter-paste-current-main
git submodule update --init --recursive
```

Build with the repository's standard native development instructions for the operating system. The application changes require no personal Windows builder. This branch is based on upstream `39f4c6a8db064c7c9c96a3057f4346b61014ebeb`. The original working prototype remains on `meter-paste-review`. The current-main port uses native editing transactions and error results, the platform-independent notation clipboard, typed command registration and asynchronous paste-choice dialogs. Clipboard snapshots use a versioned native JSON/XML payload; copy the passage again when switching from the older prototype.

## Windows test builds

The fork can use the repository's existing **Build: Windows** GitHub Actions workflow, selecting this branch, `windows_x64`, build mode `devel`, and publish `off`. The development build produces an unpackable archive. It does not install over an official release. The separate `windows_portable` option builds the PortableApps package instead. Fork Actions must be enabled by the repository owner before a workflow can run.

Extract the development archive into its own directory. Launch its `bin/MuseScore4.exe` with `--user-data-dir` pointing to a dedicated test-data directory. For example, from the extracted application directory in PowerShell:

```powershell
& .\bin\MuseScore4.exe --user-data-dir (Join-Path (Get-Location) 'MeterPasteTestData')
```

Keep that test-data directory separate from the official installation's data. Native builds require the current repository toolchain; its Windows CI pins Qt 6.11.2 and uses Visual Studio 2022 on a Windows 2025 runner.

## Additional changes for review

This branch now includes the additions previously tested on `meter-paste-chord-symbols`, retaining the meter-preserving paste, structural filters, preset management and centered preset menu button from `8ff4057`. The original commits are preserved so reviewers can choose which changes to include:

- [33407d5](https://github.com/flsdgzjweva/MuseScore/commit/33407d5): chord-symbol-only copying with every voice deselected, together with its three regression tests. This commit is independent of the meter-paste and preferences changes and can be omitted or reverted as a unit.
- [4ea8b88](https://github.com/flsdgzjweva/MuseScore/commit/4ea8b88): Clear all and saved-preset ordering in Preferences.
- [a032521](https://github.com/flsdgzjweva/MuseScore/commit/a032521): the preset-editor visual improvements. This uses the Clear all and ordering actions from `4ea8b88`; it does not require `33407d5`.
- [b55c7bc](https://github.com/flsdgzjweva/MuseScore/commit/b55c7bc) and [67f9f47](https://github.com/flsdgzjweva/MuseScore/commit/67f9f47): the category bulk-edit model and aligned header actions with live selection counts. These preferences changes are also independent of `33407d5`.

The `meter-paste-chord-symbols` branch retains its previously tested state separately. The preceding `meter-paste-current-main` version remains available in the history at `8ff4057`.

With every voice deselected and Chord symbols selected, range Copy includes chord symbols at their original beat offsets. Normal Paste adds those symbols without replacing destination notes or rests. The exception applies when all voices are deselected; individual voice selections retain their existing filtering behavior. The same filtered content works with frozen copied passages and meter-preserving insertion.

In Preferences > Note input > Selection filter defaults and presets, use Clear all, select Chord symbols, enter a name and Save preset to create a chord-symbol-only preset. Clear all edits the current configuration; use Save preset or Save as default to save it.

Select a saved preset in Edit configuration and use Move up or Move down to change its saved order. The first four saved presets appear directly in the Selection filter; additional presets appear in its hover menu. Default and All (Notation + System) remain above the saved presets.

The preset editor uses a single configuration toolbar with native arrow and delete buttons. Voices, chord notes, notation elements and system elements are grouped into responsive grids using MuseScore's themed controls. Each category heading shows a selected count and a compact Select all or Clear all action on the right. A partly selected category offers Select all; a fully selected category offers Clear all. The Chords category includes Include single notes. Category edits affect the current draft, which is saved with Save preset or Save as default.

Included elements provides global Clear all and Select all actions. Its Select all action aligns with the category actions at the outer right edge. The preset name and primary Save preset action are together below the choices, with default/reset actions separated. Local component previews were checked in both themes, at a narrow width and with larger text, including all 41 option mappings, the four category controls, mixed-state transitions and isolation between categories. These component checks use a preview settings backend and do not replace full-application testing.

## Try the behavior

1. Select a passage that contains time-signature changes and use normal Copy.
2. Select a whole destination measure and use Special Paste: the copied passage inserts before it.
3. Select a note/rest or part of a destination measure and use Special Paste: the prefix is preserved, the first copied fragment replaces the rest of that first destination bar, and subsequent copied measures insert at their own barlines.
4. Check the printed meter matches the resulting duration and use Undo/Redo.
5. The Selection filter always shows Default and All (Notation + System), followed by the first four saved presets. All includes voices, chord notes, single notes, barlines and time signatures. Time signatures controls normal Paste. Preferences > Note input > Special Paste chooses the current filter plus time signatures, All, or a named preset honored exactly.
6. Try copied key signatures with transposing instruments in written and Concert pitch views. For single-staff keys/barlines, try both scope choices. Repeat barlines affect score-wide playback.

Defaults: Special Paste is Ctrl+Alt+V on Windows/Linux and Command+Option+V on macOS through Qt's portable modifier mapping. Toggle Time signatures is Ctrl+Alt+Shift+T / Command+Option+Shift+T to avoid the common Linux terminal binding. Both actions can be remapped in Preferences.

## Validation and limits

The Linux GCC 14 engraving build passed, together with 35 editing/clipboard/compatibility tests and two Qt 6.11.2 QML startup tests. Compiler checks also passed for the changed notation, selection-filter, preferences and menu integration. The 50 changed C++ source/header files pass the repository-pinned Uncrustify 0.74.0 check. Test setup and coverage are described in `tools/meter-paste-tests/README.md`. The supplemental harness is not yet part of standard project CTest targets.

The Windows x64 development build from source revision `67f9f47` passed compilation and packaging: [download the test archive with aligned category actions](https://github.com/flsdgzjweva/MuseScore/actions/runs/51883086595/artifacts/17887018074). The [previous build from `a032521`](https://github.com/flsdgzjweva/MuseScore/actions/runs/51868380406/artifacts/17880997818) includes the redesigned preset editor before category toggles. The [earlier test archive from `eb07899`](https://github.com/flsdgzjweva/MuseScore/actions/runs/51859328773/artifacts/17879458577) retains the previous preset-editor layout for comparison. The [preceding `meter-paste-current-main` build](https://github.com/flsdgzjweva/MuseScore/actions/runs/51822606584/artifacts/17863222410) also remains available. Extract the GitHub artifact ZIP and then the application `.7z` inside it; use the separate test-data launch command above. Full Windows GUI use and native macOS/Linux application builds still need manual validation; neither the isolated QML checks nor a successful compilation replaces that testing.

Local meters, affected destination tuplets and excerpt insertion have restrictions. Larger orchestral selections, linked parts, cross-staff notation, uncommon barline spans, navigation labels and save/reopen behavior need broader native testing.

## Contribution provenance

Substantial code and documentation assistance: OpenAI Codex. Feature commits use the contributor’s public GitHub username and GitHub noreply email, with `Assisted-by: OpenAI Codex`; no contributor CLA has been signed by the assistant. Before any upstream submission, the human contributor should review and understand the changes, agree scope with maintainers, run the relevant native tests and follow MuseScore's AI policy and PR template.

This branch contains feature source, test code and this review guide. It does not include the private review website, screenshots, local configuration, user scores, compiled test app or personal build directories.
