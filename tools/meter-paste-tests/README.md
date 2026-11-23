# Special Paste regression tests

This Linux test harness exercises the real engraving editor, native score readers/writers, and clipboard helpers without building the whole application. It supplies font and configuration stubs. It does not test the Windows UI, fonts, dialog layout, or keyboard delivery.

Build the existing `tools/check_build_without_qt` CMake project with `CMAKE_EXPORT_COMPILE_COMMANDS=ON`, and build its `engraving` target. Use system zlib (`EXTDEPS_OVERRIDE_ZLIB=system`) and the standard bundled dependencies for the other libraries. Install the Qt 6.10.0 Linux SDK. Build GoogleTest 1.17.0 with GoogleMock and `CMAKE_POSITION_INDEPENDENT_CODE=ON`.

Then run, adjusting the paths:

```sh
python tools/meter-paste-tests/run-tests.py \
  --engine-build /path/to/build-noqt \
  --qt /path/to/Qt/6.10.0/gcc_64 \
  --gtest-source /path/to/googletest \
  --gtest-build /path/to/build-gtest
```

The suite covers partial source measures, shortened final measures, pickups, unchanged compound meters, shortening and extending a 9/8 destination, prefix pitches in sparse voices and other staves, undo/redo, full-measure insertion versus first-beat replacement, redundant time signatures, frozen source snapshots, selected-staff scope, spanner offsets, keys inherited from before the selection, transposed key-signature scope, and both repeat-conflict resolutions. Navigation markings are unchecked by default.

The test fixtures use native score XML in memory. The order of dotted durations follows MuseScore's writer: dots precede durationType. Output can contain unavailable-resource and clipboard EID diagnostics in this lightweight environment; assertions check the editing results directly.

The QML startup checks also load the preset-button hover connection through the real Qt QML engine. They use a small button interface matching MuseScore FlatButton's exposed mouseArea API, without rendering the full themed control. One check reproduces rejection of the previous nonexistent onHoveredChanged handler; the other extracts the current production connection, instantiates it and verifies that a hover notification controls the timer.

Key-signature regressions also cover copying from both concert and transposing staves in either pitch view, ordinary paste and meter-preserving insertion, the actual KeySig objects and rendered accidental counts, undo/redo, and toggling Concert pitch after pasting. Duplicate pasted key events are removed when the same key is already in effect, including overwriting an existing destination change. Initial signatures and instrument-transposition changes retain their notation context.

Barline regressions cover the off-by-default filter separately from repeats, all eight ordinary barline styles, short/tick spans, internal decorative barlines, generated final barlines in frozen snapshots, selected-staff scope, and undo/redo. A measure-end style that falls inside a destination bar rolls back cleanly; retry can omit the styles or preserve the copied meters. Single-staff keys and barlines share one scope choice without extending pasted notes to other staves. Repeat barlines remain score-wide playback boundaries even for a single-staff paste.


The upstream review candidate omits the test-user preset-name migration and the obsolete special-copy action. Copy is the only copy command. All uses an explicit complete filter; named presets remain user-defined. Special Paste defaults to Ctrl+Alt+V (Command+Option+V on macOS through Qt). Toggle time signatures uses Ctrl+Alt+Shift+T (Command+Option+Shift+T on macOS), avoiding the common Linux Ctrl+Alt+T terminal binding. Native OS shortcut delivery and full application builds still need validation on each supported platform.
