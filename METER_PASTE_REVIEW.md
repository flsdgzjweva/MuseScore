# Meter-preserving paste review

This branch is a community prototype related to MuseScore issue #15590. It includes the shared C++/Qt/QML implementation and its supplemental regression tests. It is ready for source review and native application testing; it is not an official MuseScore release.

## Build this branch

After cloning this fork, check out `meter-paste-review` and initialize the pinned submodules:

```sh
git switch meter-paste-review
git submodule update --init --recursive
```

Build with the repository's standard native development instructions for the operating system. The application changes require no personal Windows builder. This branch is based on upstream `e32154cc04e12a05f52942cd9dc7b7e7f67685ce`; later main-branch changes have not been merged into it.

## Try the behavior

1. Select a passage that contains time-signature changes and use normal Copy.
2. Select a whole destination measure and use Special Paste: the copied passage inserts before it.
3. Select a note/rest or part of a destination measure and use Special Paste: the prefix is preserved, the first copied fragment replaces the rest of that first destination bar, and subsequent copied measures insert at their own barlines.
4. Check the printed meter matches the resulting duration and use Undo/Redo.
5. In the Selection filter, Time signatures controls normal Paste. Preferences > Note input > Special Paste chooses the current filter plus time signatures, All, or a named preset honored exactly.
6. Try copied key signatures with transposing instruments in written and Concert pitch views. For single-staff keys/barlines, try both scope choices. Repeat barlines affect score-wide playback.

Defaults: Special Paste is Ctrl+Alt+V on Windows/Linux and Command+Option+V on macOS through Qt's portable modifier mapping. Toggle Time signatures is Ctrl+Alt+Shift+T / Command+Option+Shift+T to avoid the common Linux terminal binding. Both actions can be remapped in Preferences.

## Validation and limits

The prepared source revision passed 32 supplemental tests: 30 real engraving/clipboard tests and two isolated QML-engine startup checks. Test setup and coverage are described in `tools/meter-paste-tests/README.md`. These were run during prototype preparation; the recovered, identical source was not recompiled in this publication environment. The supplemental harness is not yet part of standard project CTest targets. Native Windows, macOS and Linux GUI builds still require validation for this cleaned review candidate.

Local meters, affected destination tuplets and excerpt insertion have restrictions. Larger orchestral selections, linked parts, cross-staff notation, uncommon barline spans, navigation labels and save/reopen behavior need broader native testing.

## Contribution provenance

Substantial code and documentation assistance: OpenAI Codex. Feature commits use the contributor’s public GitHub username and GitHub noreply email, with `Assisted-by: OpenAI Codex`; no contributor CLA has been signed by the assistant. Before any upstream submission, the human contributor should review and understand the changes, agree scope with maintainers, run the relevant native tests and follow MuseScore's AI policy and PR template.

This branch contains feature source, test code and this review guide. It does not include the private review website, screenshots, local configuration, user scores, compiled test app or personal build directories.
