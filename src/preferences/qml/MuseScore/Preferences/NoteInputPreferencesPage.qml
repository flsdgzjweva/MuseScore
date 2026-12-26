/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents
import MuseScore.Preferences

import "internal/NoteInput"
import "internal"

PreferencesPage {
    id: root

    Component.onCompleted: {
        noteInputModel.load()
        filterPreferences.load()
    }

    NoteInputPreferencesModel {
        id: noteInputModel
    }

    SelectionFilterPreferencesModel {
        id: filterPreferences
    }

    Column {
        width: parent.width
        spacing: root.sectionsSpacing

        NoteInputSection {
            noteInputMethods: noteInputModel.noteInputMethods()
            defaultNoteInputMethod: noteInputModel.defaultNoteInputMethod
            addAccidentalDotsArticulationsToNextNoteEntered: noteInputModel.addAccidentalDotsArticulationsToNextNoteEntered
            tupletCommandsSelectedDurationAsOptions: noteInputModel.tupletCommandsSelectedDurationAsOptions()
            tupletCommandsSelectedDurationAs: noteInputModel.tupletCommandsSelectedDurationAs
            useNoteInputCursorInInputByDuration: noteInputModel.useNoteInputCursorInInputByDuration

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 1

            onDefaultNoteInputMethodChangeRequested: function(method) {
                noteInputModel.defaultNoteInputMethod = method
            }

            onAddAccidentalDotsArticulationsToNextNoteEnteredChangeRequested: function(add) {
                noteInputModel.addAccidentalDotsArticulationsToNextNoteEntered = add
            }

            onTupletCommandsSelectedDurationAsChangeRequested: function(selectedDurationAs) {
                noteInputModel.tupletCommandsSelectedDurationAs = selectedDurationAs
            }

            onUseNoteInputCursorInInputByDurationChangeRequested: function(use) {
                noteInputModel.useNoteInputCursorInInputByDuration = use
            }
        }

        SeparatorLine {}

        MidiInputSection {
            midiInputEnabled: noteInputModel.midiInputEnabled
            startNoteInputWhenPressingKey: noteInputModel.startNoteInputAtSelectedNoteRestWhenPressingMidiKey
            advanceToNextNote: noteInputModel.advanceToNextNoteOnKeyRelease
            delayBetweenNotes: noteInputModel.delayBetweenNotesInRealTimeModeMilliseconds

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 2

            onMidiInputEnabledChangeRequested: function(enabled) {
                noteInputModel.midiInputEnabled = enabled
            }

            onStartNoteInputWhenPressingKeyChangeRequested: function(start) {
                noteInputModel.startNoteInputAtSelectedNoteRestWhenPressingMidiKey = start
            }

            onAdvanceToNextNoteChangeRequested: function(advance) {
                noteInputModel.advanceToNextNoteOnKeyRelease = advance
            }

            onDelayBetweenNotesChangeRequested: function(delay) {
                noteInputModel.delayBetweenNotesInRealTimeModeMilliseconds = delay
            }
        }

        SeparatorLine {}

        NotePreviewSection {
            id: notePreviewSection

            playNotesWhenEditing: noteInputModel.playNotesWhenEditing
            playPreviewNotesInInputByDuration: noteInputModel.playPreviewNotesInInputByDuration
            playChordWhenEditing: noteInputModel.playNotesWhenEditing ? noteInputModel.playChordWhenEditing : false
            playChordSymbolWhenEditing: noteInputModel.playNotesWhenEditing ? noteInputModel.playChordSymbolWhenEditing : false
            notePlayDurationMilliseconds: noteInputModel.notePlayDurationMilliseconds
            playNotesWithScoreDynamics: noteInputModel.playPreviewNotesWithScoreDynamics

            playNotesOnMidiInputBoxEnabled: noteInputModel.midiInputEnabled && noteInputModel.playNotesWhenEditing
            playNotesOnMidiInput: notePreviewSection.playNotesOnMidiInputBoxEnabled && noteInputModel.playNotesOnMidiInput
            useMidiVelocityAndDurationDuringNoteInput: notePreviewSection.playNotesOnMidiInputBoxEnabled && noteInputModel.useMidiVelocityAndDurationDuringNoteInput

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 3

            onPlayNotesWhenEditingChangeRequested: function(play) {
                noteInputModel.playNotesWhenEditing = play
            }

            onPlayPreviewNotesInInputByDurationChangeRequested: function(play) {
                noteInputModel.playPreviewNotesInInputByDuration = play
            }

            onPlayChordWhenEditingChangeRequested: function(play) {
                noteInputModel.playChordWhenEditing = play
            }

            onPlayChordSymbolWhenEditingChangeRequested: function(play) {
                noteInputModel.playChordSymbolWhenEditing = play
            }

            onNotePlayDurationChangeRequested: function(duration) {
                noteInputModel.notePlayDurationMilliseconds = duration
            }

            onPlayNotesWithScoreDynamicsChangeRequested: function(play) {
                noteInputModel.playPreviewNotesWithScoreDynamics = play
            }

            onPlayNotesOnMidiInputChangeRequested: function(play) {
                noteInputModel.playNotesOnMidiInput = play
            }

            onUseMidiVelocityAndDurationDuringNoteInputChangeRequested: function(use) {
                noteInputModel.useMidiVelocityAndDurationDuringNoteInput = use
            }
        }

        SeparatorLine {}

        VoiceAssignmentSection {
            width: parent.width

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 4

            dynamicsApplyToAllVoices: noteInputModel.dynamicsApplyToAllVoices

            onDynamicsApplyToAllVoicesChangeRequested: function(value) {
                noteInputModel.dynamicsApplyToAllVoices = value
            }
        }

        SeparatorLine {}

        FretboardDiagramsSection {
            width: parent.width

            autoUpdateFretboardDiagrams: noteInputModel.autoUpdateFretboardDiagrams

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 5

            onAutoUpdateFretboardDiagramsChangeRequested: function(update) {
                noteInputModel.autoUpdateFretboardDiagrams = update
            }
        }

        SeparatorLine {}

        NoteColorsSection {
            width: parent.width

            colorNotes: noteInputModel.colorNotesOutsideOfUsablePitchRange
            warnGuitarBends: noteInputModel.warnGuitarBends

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 6

            onColorNotesChangeRequested: function(color) {
                noteInputModel.colorNotesOutsideOfUsablePitchRange = color
            }

            onWarnGuitarBendsChangeRequested: function(warn) {
                noteInputModel.warnGuitarBends = warn
            }
        }

        SeparatorLine {}

        BaseSection {
            id: copyPasteSection
            width: parent.width
            title: qsTrc("preferences", "Copy and paste")

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 7

            Column {
                width: parent.width
                spacing: 12

                ComboBoxWithTitle {
                    title: qsTrc("preferences", "Special Paste:")
                    controlWidth: 360
                    currentIndex: indexOfValue(noteInputModel.specialPasteFilter)
                    model: noteInputModel.specialPasteOptions

                    navigationName: "TimeSignaturePasteMode"
                    navigationPanel: copyPasteSection.navigation
                    navigationRow: 0

                    onValueEdited: function(index, value) {
                        noteInputModel.specialPasteFilter = value
                    }
                }

                StyledTextLabel {
                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap
                    text: qsTrc("preferences", "Special Paste uses this selection filter. A preset also controls whether time signatures are included. Paste follows the Time signatures selection filter.")
                }
            }
        }

        SeparatorLine {}

        BaseSection {
            id: filterDefaultsSection
            width: parent.width
            title: qsTrc("preferences", "Selection filter defaults and presets")
            rowSpacing: 18

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 8

            StyledTextLabel {
                width: parent.width
                horizontalAlignment: Text.AlignLeft
                wrapMode: Text.WordWrap
                opacity: 0.75
                text: qsTrc("preferences", "Choose which elements are selected by default in newly opened scores, or save a preset to switch filters quickly in the Selection filter panel.")
            }

            Column {
                width: parent.width
                spacing: 8

                StyledTextLabel {
                    text: qsTrc("preferences", "Edit configuration:")
                    horizontalAlignment: Text.AlignLeft
                }

                RowLayout {
                    width: parent.width
                    spacing: 8

                    StyledDropdown {
                        id: presetConfigurationSelector
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0

                        model: filterPreferences.presets
                        currentIndex: indexOfValue(filterPreferences.currentPresetName)
                        navigation.name: "EditSelectionFilterPreset"
                        navigation.panel: filterDefaultsSection.navigation
                        navigation.row: 0
                        navigation.column: 0
                        navigation.accessible.name: qsTrc("preferences", "Edit configuration")

                        onActivated: function(index, value) {
                            filterPreferences.choosePreset(value)
                        }
                    }

                    FlatButton {
                        icon: IconCode.ARROW_UP
                        toolTipTitle: qsTrc("preferences", "Move up")
                        enabled: presetConfigurationSelector.currentIndex > 1
                        navigation.panel: filterDefaultsSection.navigation
                        navigation.row: 0
                        navigation.column: 1
                        onClicked: filterPreferences.movePreset(-1)
                    }

                    FlatButton {
                        icon: IconCode.ARROW_DOWN
                        toolTipTitle: qsTrc("preferences", "Move down")
                        enabled: presetConfigurationSelector.currentIndex > 0
                                 && presetConfigurationSelector.currentIndex < filterPreferences.presets.length - 1
                        navigation.panel: filterDefaultsSection.navigation
                        navigation.row: 0
                        navigation.column: 2
                        onClicked: filterPreferences.movePreset(1)
                    }

                    FlatButton {
                        icon: IconCode.DELETE_TANK
                        toolTipTitle: qsTrc("preferences", "Delete preset")
                        enabled: filterPreferences.currentPresetName !== ""
                        navigation.panel: filterDefaultsSection.navigation
                        navigation.row: 0
                        navigation.column: 3
                        onClicked: filterPreferences.deletePreset()
                    }
                }

                StyledTextLabel {
                    width: parent.width
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap
                    opacity: 0.75
                    text: qsTrc("preferences", "The first four saved presets appear in the Selection filter panel. Move frequently used presets to the top.")
                }
            }

            SeparatorLine {}

            RowLayout {
                width: parent.width
                spacing: 8

                StyledTextLabel {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: qsTrc("preferences", "Included elements")
                    font: ui.theme.bodyBoldFont
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap
                }

                FlatButton {
                    objectName: "ClearAllSelectionFilterOptions"
                    text: qsTrc("preferences", "Clear all")
                    transparent: true
                    minWidth: 80
                    margins: 8
                    navigation.panel: filterDefaultsSection.navigation
                    navigation.row: 1
                    navigation.column: 0
                    onClicked: filterPreferences.clearAll()
                }

                FlatButton {
                    objectName: "SelectAllSelectionFilterOptions"
                    text: qsTrc("preferences", "Select all")
                    transparent: true
                    minWidth: 80
                    margins: 8
                    navigation.panel: filterDefaultsSection.navigation
                    navigation.row: 1
                    navigation.column: 1

                    onClicked: {
                        for (const category of Object.keys(filterPreferences.categoryStates)) {
                            filterPreferences.setCategorySelected(category, true)
                        }
                    }
                }
            }

            Repeater {
                model: [
                    { title: qsTrc("notation", "Voices"), columns: 4 },
                    { title: qsTrc("notation", "Chords"), columns: 3 },
                    { title: qsTrc("notation", "Notation elements"), columns: 2 },
                    { title: qsTrc("notation", "System elements"), columns: 2 }
                ]

                delegate: StyledGroupBox {
                    id: filterCategory
                    required property var modelData
                    required property int index
                    readonly property int navigationRow: index * 50 + 2
                    readonly property int checkState: filterPreferences.categoryStates[title] ?? Qt.Unchecked

                    width: filterDefaultsSection.width
                    title: modelData.title

                    SortFilterProxyModel {
                        id: selectedCategoryOptions
                        sourceModel: categoryOptions
                        filters: FilterValue {
                            roleName: "isSelected"
                            roleValue: true
                        }
                    }

                    label: RowLayout {
                        x: 0
                        y: filterCategory.topInset
                        width: filterCategory.width
                        spacing: 12

                        StyledTextLabel {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            text: filterCategory.title
                            font: ui.theme.bodyBoldFont
                            horizontalAlignment: Text.AlignLeft
                            wrapMode: Text.WordWrap
                        }

                        StyledTextLabel {
                            text: qsTrc("preferences", "%1/%2 selected").arg(selectedCategoryOptions.rowCount).arg(categoryOptions.rowCount)
                            opacity: 0.75
                        }

                        FlatButton {
                            objectName: "SelectionFilterCategoryAction" + filterCategory.index
                            text: filterCategory.checkState === Qt.Checked ? qsTrc("preferences", "Clear all")
                                                                          : qsTrc("preferences", "Select all")
                            transparent: true
                            minWidth: 80
                            margins: 8
                            enabled: categoryOptions.rowCount > 0
                            navigation.panel: filterDefaultsSection.navigation
                            navigation.row: filterCategory.navigationRow
                            navigation.accessible.name: filterCategory.title + ": " + text
                            navigation.accessible.description: qsTrc("preferences", "%1 of %2 selected").arg(selectedCategoryOptions.rowCount).arg(categoryOptions.rowCount)

                            onClicked: filterPreferences.setCategorySelected(filterCategory.title, filterCategory.checkState !== Qt.Checked)
                        }
                    }

                    GridLayout {
                        width: parent.width
                        columns: width >= 480 ? filterCategory.modelData.columns
                                             : width >= 300 ? Math.min(2, filterCategory.modelData.columns) : 1
                        uniformCellWidths: true
                        columnSpacing: 16
                        rowSpacing: 10

                        Repeater {
                            model: SortFilterProxyModel {
                                id: categoryOptions
                                sourceModel: filterPreferences
                                filters: FilterValue {
                                    roleName: "category"
                                    roleValue: filterCategory.modelData.title
                                }
                            }

                            delegate: CheckBox {
                                id: filterOption
                                required property var model
                                required property int index
                                readonly property int sourceRow: categoryOptions.mapToSource(categoryOptions.index(index, 0)).row

                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                Layout.alignment: Qt.AlignTop

                                text: model.title
                                checked: model.isSelected
                                navigation.panel: filterDefaultsSection.navigation
                                navigation.row: filterCategory.navigationRow + index + 1

                                onClicked: filterPreferences.setSelected(sourceRow, !checked)
                            }
                        }
                    }
                }
            }

            SeparatorLine {}

            Column {
                width: parent.width
                spacing: 8

                StyledTextLabel {
                    text: qsTrc("preferences", "Preset name:")
                    horizontalAlignment: Text.AlignLeft
                }

                RowLayout {
                    width: parent.width
                    spacing: 12

                    TextInputField {
                        id: presetNameField
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0

                        hint: qsTrc("preferences", "Preset name")
                        currentText: filterPreferences.currentPresetName
                        maximumLength: 60
                        navigation.name: "SelectionFilterPresetName"
                        navigation.panel: filterDefaultsSection.navigation
                        navigation.row: 200
                        navigation.column: 0
                        navigation.accessible.name: qsTrc("preferences", "Preset name")
                    }

                    FlatButton {
                        text: qsTrc("preferences", "Save preset")
                        accentButton: true
                        enabled: presetNameField.inputField.text.trim().length > 0
                        navigation.panel: filterDefaultsSection.navigation
                        navigation.row: 200
                        navigation.column: 1
                        onClicked: filterPreferences.savePreset(presetNameField.inputField.text)
                    }
                }

                StyledTextLabel {
                    width: parent.width
                    visible: text !== ""
                    text: filterPreferences.errorMessage
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.WordWrap
                }
            }

            RowLayout {
                width: parent.width
                spacing: 12

                FlatButton {
                    text: qsTrc("preferences", "Save as default")
                    navigation.panel: filterDefaultsSection.navigation
                    navigation.row: 201
                    navigation.column: 0
                    onClicked: filterPreferences.saveAsDefault()
                }

                Item { Layout.fillWidth: true }

                FlatButton {
                    text: qsTrc("preferences", "Reset defaults")
                    transparent: true
                    navigation.panel: filterDefaultsSection.navigation
                    navigation.row: 201
                    navigation.column: 1
                    onClicked: filterPreferences.resetDefaults()
                }
            }
        }
    }
}
