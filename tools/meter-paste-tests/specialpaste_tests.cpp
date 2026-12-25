/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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
#include <gtest/gtest.h>
#include <array>
#include <string>
#include <tuple>
#include "serialization/xmlstreamreader.h"
#include "engraving/editing/editerror.h"

#include "engraving/compat/scoreaccess.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/barline.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/instrument.h"
#include "engraving/dom/harmony.h"
#include "engraving/dom/part.h"
#include "engraving/dom/keysig.h"
#include "engraving/dom/note.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/timesig.h"
#include "engraving/editing/paste.h"
#include "engraving/editing/editkeysig.h"
#include "engraving/editing/editproperty.h"
#include "engraving/editing/transaction/transaction.h"
#include "engraving/infrastructure/imimedata.h"
#include "engraving/rw/rwregister.h"
#include "notation/internal/copiedpassage.h"
#include "notation/internal/timesignatureclipboard.h"
#include "notation/internal/selectionfilterserialization.h"

using namespace mu::engraving;
using namespace mu::notation;

TEST(ClipboardCompatibility, ScopeRewritePreservesEscapedTextAndAttributes)
{
    MimeData data;
    data.setData(mimeStaffListFormat, muse::ByteArray(
                     "<StaffList staves=\"1\" label=\"A &amp; &quot;B&quot;\"><Staff>"
                     "<Text>A &amp; B &lt;C&gt;</Text><RepeatBarlines><end>1</end></RepeatBarlines>"
                     "</Staff></StaffList>"));
    ASSERT_TRUE(TimeSignatureClipboard::setStaffScope(&data, true, false));
    ASSERT_TRUE(TimeSignatureClipboard::removeRepeatMarkings(&data));
    muse::XmlStreamReader reader(data.data(mimeStaffListFormat));
    ASSERT_TRUE(reader.readNextStartElement());
    EXPECT_EQ(reader.attribute("label"), u"A & \"B\"");
    EXPECT_EQ(reader.attribute("keyScope"), u"all");
    EXPECT_EQ(reader.attribute("barlineScope"), u"all");
    bool foundText = false;
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement() && reader.name() == "Text") {
            EXPECT_EQ(reader.readText(), u"A & B <C>");
            foundText = true;
        }
        EXPECT_FALSE(reader.isStartElement() && reader.name() == "RepeatBarlines");
    }
    EXPECT_TRUE(foundText);
    EXPECT_FALSE(reader.isError());
}

TEST(ClipboardCompatibility, ExistingPresetJsonKeepsItsFilters)
{
    using namespace mu::notation::selectionfilterserialization;
    const auto json = muse::JsonDocument::fromJson(muse::ByteArray(
                                                     "{\"voices\":5,\"notes\":3,\"elements\":0,\"includeSingleNotes\":false}"));
    const SelectionFilter filter = filterFromJson(json.rootObject());
    EXPECT_TRUE(filter.isFiltered(VoicesSelectionFilterTypes(1u)));
    EXPECT_FALSE(filter.isFiltered(VoicesSelectionFilterTypes(2u)));
    EXPECT_FALSE(filter.isFiltered(ElementsSelectionFilterTypes::TIME_SIGNATURE));
    EXPECT_FALSE(filter.isFiltered(ElementsSelectionFilterTypes::BARLINE));
    EXPECT_FALSE(filter.includeSingleNotes());
    const auto saved = filterToJson(filter);
    EXPECT_EQ(saved.value("voices").toInt(), 5);
    EXPECT_EQ(saved.value("notes").toInt(), 3);
    EXPECT_EQ(saved.value("elements").toInt(), 0);
}

namespace {
std::string chord(const char* duration, int pitch = 60, int dots = 0)
{
    return "<Chord><dots>" + std::to_string(dots) + "</dots><durationType>" + std::string(duration)
           + "</durationType><Note><pitch>" + std::to_string(pitch) + "</pitch><tpc>14</tpc></Note></Chord>";
}

std::string timeSig(int n, int d)
{
    return "<TimeSig><sigN>" + std::to_string(n) + "</sigN><sigD>" + std::to_string(d) + "</sigD></TimeSig>";
}

std::string bar(const std::string& contents, const std::string& secondVoice = {})
{
    return "<Measure><voice>" + contents + "</voice>" + (secondVoice.empty() ? std::string() : "<voice>" + secondVoice + "</voice>")
           + "</Measure>";
}

std::string notes(int count, const char* duration = "eighth", int pitch = 60)
{
    std::string xml;
    for (int i = 0; i < count; ++i) {
        xml += chord(duration, pitch + i);
    }
    return xml;
}

std::unique_ptr<MasterScore> read(const std::string& measures, int staves = 1, const std::string& spanners = {}, bool singlePart = false)
{
    std::string xml = "<museScore version=\"" + std::string(Constants::MSC_VERSION_STR) + "\"><Score><Style><useParensRepeatCourtesies>0</useParensRepeatCourtesies>"
                     "<useParensOtherJumpCourtesies>0</useParensOtherJumpCourtesies><useParensRepeatCourtesiesAfterCancelling>0</useParensRepeatCourtesiesAfterCancelling>"
                     "<useParensOtherJumpCourtesiesAfterCancelling>0</useParensOtherJumpCourtesiesAfterCancelling></Style>";
    for (int i = 0; i < (singlePart ? 1 : staves); ++i) {
        xml += "<Part>";
        for (int j = 0; j < (singlePart ? staves : 1); ++j) {
            xml += "<Staff><StaffType group=\"pitched\"><name>stdNormal</name></StaffType></Staff>";
        }
        xml += "<Instrument id=\"piano\"><trackName>Piano</trackName><Channel><program value=\"0\"/></Channel></Instrument></Part>";
    }
    for (int i = 0; i < staves; ++i) {
        xml += "<Staff id=\"" + std::to_string(i + 1) + "\">" + measures + "</Staff>";
    }
    xml += spanners + "</Score></museScore>";
    std::unique_ptr<MasterScore> score(compat::ScoreAccess::createMasterScoreWithBaseStyle(nullptr));
    score->setMscVersion(Constants::MSC_VERSION);
    XmlReader reader(muse::ByteArray(xml.c_str(), xml.size()));
    EXPECT_TRUE(rw::RWRegister::reader()->readScoreFile(score.get(), reader, nullptr));
    EXPECT_FALSE(reader.isError());
    score->updateTicksAndTimeSigMap();
    return score;
}

std::unique_ptr<MimeData> copy(Score* score, Fraction start, Fraction end, staff_idx_t firstStaff = 0, staff_idx_t endStaff = 1)
{
    score->selection().setRangeTicks(start, end, firstStaff, endStaff);
    score->selection().updateSelectedElements();
    EXPECT_TRUE(score->selection().canCopy());
    auto data = std::make_unique<MimeData>();
    data->setData(mimeStaffListFormat, score->selection().mimeData());
    data->setData(mimeTimeSignatureCandidateFormat, score->selection().timeSignatureMimeData());
    data->setData(mimeTimeSignatureMapFormat, data->data(mimeTimeSignatureCandidateFormat));
    EXPECT_TRUE(CopiedPassage::capture(score, data.get()));
    return data;
}

std::optional<EditError> lastPasteError;

bool paste(Score* score, MimeData* data)
{
    const muse::Ret result = score->transactionManager()->transaction(
        muse::TranslatableString::untranslatable("Test paste"),
        [&](Transaction& tx) { Paste::paste(tx, score, data, nullptr); });
    lastPasteError = editErrorFromRet(result);
    return result.success();
}

void expectMeter(Score* score, Measure* measure, Fraction expected)
{
    ASSERT_TRUE(measure);
    EXPECT_EQ(measure->ticks(), expected);
    EXPECT_TRUE(measure->timesig().identical(expected));
    const TimeSig* ts = score->staff(0)->timeSig(measure->tick());
    ASSERT_TRUE(ts);
    EXPECT_TRUE(ts->sig().identical(expected));
}

int pitchAt(Measure* measure, Fraction offset, track_idx_t track = 0)
{
    Segment* s = measure->findSegmentR(SegmentType::ChordRest, offset);
    ChordRest* cr = s ? s->cr(track) : nullptr;
    if (!cr || !cr->isChord()) {
        return -1;
    }
    return toChord(cr)->upNote()->pitch();
}

void applyConcertKey(Score* score, const Fraction& tick, Key concertKey)
{
    score->startCmd(muse::TranslatableString::untranslatable("Set test key"));
    KeySigEvent key;
    key.setConcertKey(concertKey);
    key.setMode(KeyMode::MAJOR);
    for (Staff* staff : score->staves()) {
        EditKeySig::undoChangeKeySig(score->transactionManager()->currentOrDummyTransaction(), score, staff, tick, key);
    }
    score->endCmd();
}

void setConcertView(Score* score, bool concert)
{
    score->startCmd(muse::TranslatableString::untranslatable("Change test pitch view"));
    score->cmdConcertPitchChanged(concert);
    score->endCmd();
}

void expectDisplayedKeys(Score* score, Key concertKey, const std::array<Key, 3>& written)
{
    const bool concertView = score->style().styleB(Sid::concertPitch);
    Segment* segment = score->firstMeasure()->findSegmentR(SegmentType::KeySig, Fraction(0, 1));
    ASSERT_TRUE(segment);
    for (staff_idx_t staff = 0; staff < written.size(); ++staff) {
        const Key expected = concertView ? concertKey : written[staff];
        EXPECT_EQ(score->staff(staff)->concertKey(Fraction(0, 1)), concertKey);
        EXPECT_EQ(score->staff(staff)->key(Fraction(0, 1)), expected);
        const KeySig* signature = toKeySig(segment->element(staff * VOICES));
        ASSERT_TRUE(signature);
        EXPECT_EQ(signature->concertKey(), concertKey);
        EXPECT_EQ(signature->key(), expected);
        EXPECT_EQ(signature->ldata()->keySymbols.size(), size_t(std::abs(int(expected))));
    }
}

void setTestBarline(Score* score, Measure* measure, staff_idx_t staff, BarLineType type,
                    bool internal = false, int from = 0, int to = 0)
{
    score->startCmd(muse::TranslatableString::untranslatable("Set test barline"));
    Segment* segment = measure->undoGetSegmentR(internal ? SegmentType::BarLine : SegmentType::EndBarLine,
                                                internal ? Fraction(1, 2) : measure->ticks());
    BarLine* barline = toBarLine(segment->element(staff * VOICES));
    if (!barline) {
        barline = Factory::createBarLine(segment);
        barline->setTrack(staff * VOICES);
        barline->setSpanStaff(score->staff(staff)->barLineSpan());
        barline->setBarLineType(type);
        score->undoAddElement(barline, false);
    } else {
        barline->undoChangeProperty(Pid::GENERATED, false);
        score->undo(new ChangeProperty(barline, Pid::BARLINE_TYPE, PropertyValue::fromValue(type)));
    }
    barline->undoChangeProperty(Pid::BARLINE_SPAN_FROM, from);
    barline->undoChangeProperty(Pid::BARLINE_SPAN_TO, to);
    score->endCmd();
}
}

namespace {
std::string chordSymbolMeasure()
{
    const std::string first = "<Harmony><harmonyInfo><name>7</name><root>14</root></harmonyInfo></Harmony>";
    const std::string second = "<Harmony><harmonyInfo><name>m</name><root>15</root></harmonyInfo></Harmony>";
    return bar(timeSig(4, 4) + chord("quarter") + first + chord("quarter") + chord("quarter") + second + chord("quarter"));
}

void selectOnlyChordSymbols(Score* score)
{
    score->selectionFilter().setFiltered(VoicesSelectionFilterTypes::ALL, false);
    score->selectionFilter().setFiltered(NotesInChordSelectionFilterTypes::ALL, false);
    score->selectionFilter().setFiltered(ElementsSelectionFilterTypes::ALL, false);
    score->selectionFilter().setIncludeSingleNotes(false);
    score->selectionFilter().setFiltered(ElementsSelectionFilterTypes::CHORD_SYMBOL, true);
}

Harmony* harmonyAt(Score* score, const Fraction& tick, track_idx_t track)
{
    Measure* measure = score->tick2measure(tick);
    Segment* segment = measure ? measure->findSegment(SegmentType::ChordRest, tick) : nullptr;
    EngravingItem* item = segment ? segment->findAnnotation(ElementType::HARMONY, track, track) : nullptr;
    return item ? toHarmony(item) : nullptr;
}

int clipboardHarmonyCount(const MimeData& data)
{
    muse::XmlStreamReader xml(data.data(mimeStaffListFormat));
    int count = 0;
    while (!xml.atEnd()) {
        xml.readNext();
        count += xml.isStartElement() && xml.name() == "Harmony";
    }
    EXPECT_FALSE(xml.isError());
    return count;
}
}

TEST(ChordSymbolCopy, NoVoicesCopiesSymbolsWithoutChangingDestinationMusic)
{
    auto source = read(chordSymbolMeasure(), 2);
    ASSERT_TRUE(harmonyAt(source.get(), Fraction(1, 4), 4));
    ASSERT_TRUE(harmonyAt(source.get(), Fraction(3, 4), 4));
    harmonyAt(source.get(), Fraction(3, 4), 4)->setTrack(6);
    selectOnlyChordSymbols(source.get());
    auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1), 1, 2);
    EXPECT_EQ(source->selection().elements(ElementType::HARMONY).size(), 2);
    EXPECT_TRUE(source->selection().noteList().empty());
    EXPECT_EQ(clipboardHarmonyCount(*data), 2);
    EXPECT_EQ(std::string(data->data(mimeStaffListFormat).constChar()).find("<Chord>"), std::string::npos);
    EXPECT_EQ(std::string(data->data(mimeStaffListFormat).constChar()).find("<Rest>"), std::string::npos);
    data = TimeSignatureClipboard::withMode(data.get(), false);

    auto destination = read(bar(timeSig(4, 4) + chord("quarter", 72)
                                + "<Rest><durationType>quarter</durationType></Rest>" + notes(2, "quarter", 74))
                            + bar(notes(4, "quarter", 80)), 2);
    auto durationState = [&]() {
        std::vector<std::tuple<const ChordRest*, Fraction, Fraction, track_idx_t, int> > state;
        for (Measure* measure = destination->firstMeasure(); measure; measure = measure->nextMeasure()) {
            for (const Segment& segment : measure->segments()) {
                if (!segment.isChordRestType()) {
                    continue;
                }
                for (track_idx_t track = 0; track < destination->ntracks(); ++track) {
                    const ChordRest* cr = segment.cr(track);
                    if (cr) {
                        state.emplace_back(cr, cr->tick(), cr->ticks(), track, cr->isChord() ? toChord(cr)->upNote()->pitch() : -1);
                    }
                }
            }
        }
        return state;
    };
    const auto originalMusic = durationState();
    ChordRest* target = destination->firstMeasure()->findSegmentR(SegmentType::ChordRest, Fraction(1, 4))->cr(4);
    ASSERT_TRUE(target->isRest());
    destination->select(target);
    ASSERT_TRUE(paste(destination.get(), data.get()));
    ASSERT_TRUE(harmonyAt(destination.get(), Fraction(1, 2), 4));
    EXPECT_EQ(harmonyAt(destination.get(), Fraction(1, 2), 4)->rootTpc(), 14);
    ASSERT_TRUE(harmonyAt(destination.get(), Fraction(1, 1), 6));
    EXPECT_EQ(harmonyAt(destination.get(), Fraction(1, 1), 6)->rootTpc(), 15);
    EXPECT_FALSE(harmonyAt(destination.get(), Fraction(1, 2), 0));
    EXPECT_EQ(durationState(), originalMusic);
    destination->undoRedo(true, nullptr);
    EXPECT_FALSE(harmonyAt(destination.get(), Fraction(1, 2), 4));
    EXPECT_FALSE(harmonyAt(destination.get(), Fraction(1, 1), 6));
    EXPECT_EQ(durationState(), originalMusic);
    destination->undoRedo(false, nullptr);
    EXPECT_TRUE(harmonyAt(destination.get(), Fraction(1, 2), 4));
    EXPECT_TRUE(harmonyAt(destination.get(), Fraction(1, 1), 6));
    EXPECT_EQ(durationState(), originalMusic);
}

TEST(ChordSymbolCopy, ChordSymbolSwitchAndIndividualVoiceFiltersAreRespected)
{
    auto source = read(chordSymbolMeasure());
    Harmony* lowerVoiceSymbol = harmonyAt(source.get(), Fraction(3, 4), 0);
    ASSERT_TRUE(lowerVoiceSymbol);
    lowerVoiceSymbol->setTrack(2);
    selectOnlyChordSymbols(source.get());
    source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::CHORD_SYMBOL, false);
    auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
    EXPECT_TRUE(source->selection().elements(ElementType::HARMONY).empty());
    EXPECT_EQ(clipboardHarmonyCount(*data), 0);

    source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::CHORD_SYMBOL, true);
    data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
    EXPECT_EQ(source->selection().elements(ElementType::HARMONY).size(), 2);
    EXPECT_EQ(clipboardHarmonyCount(*data), 2);

    source->selectionFilter().setFiltered(VoicesSelectionFilterTypes::FIRST_VOICE, true);
    data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
    EXPECT_EQ(source->selection().elements(ElementType::HARMONY).size(), 1);
    EXPECT_EQ(clipboardHarmonyCount(*data), 1);
}

TEST(ChordSymbolCopy, FrozenPassageSupportsNoVoiceFilterAndMeterInsertion)
{
    auto source = read(chordSymbolMeasure());
    auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
    selectOnlyChordSymbols(source.get());
    const SelectionFilter symbolsOnly = source->selectionFilter();
    source.reset();
    ASSERT_TRUE(CopiedPassage::applyFilter(nullptr, data.get(), symbolsOnly));
    EXPECT_EQ(clipboardHarmonyCount(*data), 2);
    EXPECT_EQ(std::string(data->data(mimeStaffListFormat).constChar()).find("<Chord>"), std::string::npos);

    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter", 72)));
    Measure* original = destination->firstMeasure();
    destination->selection().setRangeTicks(Fraction(0, 1), Fraction(1, 1), 0, 1);
    destination->selection().updateSelectedElements();
    ASSERT_TRUE(paste(destination.get(), data.get()));
    EXPECT_EQ(destination->firstMeasure()->nextMeasure(), original);
    EXPECT_EQ(pitchAt(destination->firstMeasure(), Fraction(0, 1)), -1);
    EXPECT_EQ(pitchAt(original, Fraction(0, 1)), 72);
    EXPECT_TRUE(harmonyAt(destination.get(), Fraction(1, 4), 0));
    EXPECT_TRUE(harmonyAt(destination.get(), Fraction(3, 4), 0));
    destination->undoRedo(true, nullptr);
    EXPECT_EQ(destination->firstMeasure(), original);
    EXPECT_FALSE(original->nextMeasure());
    destination->undoRedo(false, nullptr);
    EXPECT_EQ(destination->firstMeasure()->nextMeasure(), original);
    EXPECT_TRUE(harmonyAt(destination.get(), Fraction(1, 4), 0));
    EXPECT_TRUE(harmonyAt(destination.get(), Fraction(3, 4), 0));
}

TEST(SpecialPaste, PartialSixFourHasMatchingMeter)
{
    auto source = read(bar(timeSig(6, 4) + notes(6, "quarter")));
    auto data = copy(source.get(), Fraction(1, 4), Fraction(1, 1));
    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter", 72)));
    destination->selection().setRangeTicks(Fraction(0, 1), destination->firstMeasure()->endTick(), 0, 1);
    destination->selection().updateSelectedElements();
    ASSERT_TRUE(paste(destination.get(), data.get()));
    expectMeter(destination.get(), destination->firstMeasure(), Fraction(3, 4));
    expectMeter(destination.get(), destination->firstMeasure()->nextMeasure(), Fraction(4, 4));
}

TEST(SpecialPaste, FinalPartialBarIsNotPadded)
{
    auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter", 65)));
    auto data = copy(source.get(), Fraction(0, 1), Fraction(3, 2));
    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter", 72)));
    destination->selection().setRangeTicks(Fraction(0, 1), destination->firstMeasure()->endTick(), 0, 1);
    destination->selection().updateSelectedElements();
    ASSERT_TRUE(paste(destination.get(), data.get()));
    expectMeter(destination.get(), destination->firstMeasure(), Fraction(4, 4));
    expectMeter(destination.get(), destination->firstMeasure()->nextMeasure(), Fraction(2, 4));
}

TEST(SpecialPaste, CompleteCompoundMeterKeepsItsBeatUnit)
{
    auto source = read(bar(timeSig(6, 8) + notes(6)));
    auto data = copy(source.get(), Fraction(0, 1), Fraction(3, 4));
    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter")));
    destination->selection().setRangeTicks(Fraction(0, 1), destination->firstMeasure()->endTick(), 0, 1);
    destination->selection().updateSelectedElements();
    ASSERT_TRUE(paste(destination.get(), data.get()));
    expectMeter(destination.get(), destination->firstMeasure(), Fraction(6, 8));
}

TEST(SpecialPaste, MiddleOfNineEightPreservesPrefixAndSparseVoice)
{
    auto source = read(bar(timeSig(6, 4) + notes(6, "quarter")));
    auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 4));
    auto destination = read(bar(timeSig(9, 8) + notes(9, "eighth", 72), chord("eighth", 48))
                            + bar(notes(9, "eighth", 80)));
    Measure* first = destination->firstMeasure();
    destination->select(first->findSegmentR(SegmentType::ChordRest, Fraction(3, 8))->cr(0));
    ASSERT_TRUE(paste(destination.get(), data.get()));
    expectMeter(destination.get(), first, Fraction(5, 8));
    EXPECT_EQ(pitchAt(first, Fraction(0, 1)), 72);
    EXPECT_EQ(pitchAt(first, Fraction(1, 8)), 73);
    EXPECT_EQ(pitchAt(first, Fraction(1, 4)), 74);
    EXPECT_EQ(pitchAt(first, Fraction(0, 1), 1), 48);
    EXPECT_EQ(pitchAt(first, Fraction(3, 8)), 60);
    EXPECT_EQ(first->nextMeasure()->tick(), Fraction(5, 8));
    destination->undoRedo(true, nullptr);
    EXPECT_EQ(first->ticks(), Fraction(9, 8));
    EXPECT_EQ(pitchAt(first, Fraction(0, 1), 1), 48);
    destination->undoRedo(false, nullptr);
    EXPECT_EQ(first->ticks(), Fraction(5, 8));
}

TEST(SpecialPaste, GrowingDestinationBarPreservesPrefix)
{
    auto source = read(bar(timeSig(6, 4) + notes(6, "quarter")));
    auto data = copy(source.get(), Fraction(0, 1), Fraction(3, 2));
    auto destination = read(bar(timeSig(9, 8) + notes(9, "eighth", 72)) + bar(notes(9)));
    Measure* first = destination->firstMeasure();
    destination->select(first->findSegmentR(SegmentType::ChordRest, Fraction(3, 8))->cr(0));
    ASSERT_TRUE(paste(destination.get(), data.get()));
    expectMeter(destination.get(), first, Fraction(15, 8));
    EXPECT_EQ(pitchAt(first, Fraction(0, 1)), 72);
    EXPECT_EQ(pitchAt(first, Fraction(1, 8)), 73);
    EXPECT_EQ(pitchAt(first, Fraction(1, 4)), 74);
    EXPECT_EQ(first->nextMeasure()->tick(), Fraction(15, 8));
}

TEST(SpecialPaste, FullMeasureSelectionInsertsButFirstBeatOverwrites)
{
    for (bool fullMeasure : { false, true }) {
        auto source = read(bar(timeSig(3, 4) + notes(3, "quarter")));
        auto data = copy(source.get(), Fraction(0, 1), Fraction(3, 4));
        auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter", 72)));
        Measure* original = destination->firstMeasure();
        if (fullMeasure) {
            destination->selection().setRangeTicks(original->tick(), original->endTick(), 0, 1);
            destination->selection().updateSelectedElements();
        } else {
            destination->select(original->first(SegmentType::ChordRest)->cr(0));
        }
        ASSERT_TRUE(paste(destination.get(), data.get()));
        expectMeter(destination.get(), destination->firstMeasure(), Fraction(3, 4));
        if (fullMeasure) {
            EXPECT_EQ(destination->firstMeasure()->nextMeasure(), original);
            EXPECT_EQ(pitchAt(original, Fraction(0, 1)), 72);
        } else {
            EXPECT_EQ(destination->firstMeasure(), original);
            EXPECT_FALSE(original->nextMeasure());
        }
    }
}

TEST(SpecialPaste, SnapshotSupportsAllAfterSourceIsClosed)
{
    auto source = read(bar(timeSig(4, 4) + "<Dynamic><subtype>f</subtype></Dynamic>" + notes(4, "quarter")));
    source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::DYNAMIC, false);
    auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
    EXPECT_FALSE((std::string(data->data(mimeStaffListFormat).constChar()).find("<Dynamic>") != std::string::npos));
    source.reset();
    SelectionFilter all;
    all.setFiltered(ElementsSelectionFilterTypes::ALL, true);
    ASSERT_TRUE(CopiedPassage::applyFilter(nullptr, data.get(), all));
    EXPECT_TRUE((std::string(data->data(mimeStaffListFormat).constChar()).find("<Dynamic>") != std::string::npos));
    all.setFiltered(ElementsSelectionFilterTypes::DYNAMIC, false);
    ASSERT_TRUE(CopiedPassage::applyFilter(nullptr, data.get(), all));
    EXPECT_FALSE((std::string(data->data(mimeStaffListFormat).constChar()).find("<Dynamic>") != std::string::npos));
}

TEST(SpecialPaste, SnapshotKeepsOnlyCopiedStavesAndNormalPasteWhenMetersOff)
{
    auto source = read(bar(timeSig(3, 4) + notes(3, "quarter")), 3);
    auto data = copy(source.get(), Fraction(0, 1), Fraction(3, 4), 1, 2);
    SelectionFilter preset;
    ASSERT_FALSE(preset.isFiltered(ElementsSelectionFilterTypes::TIME_SIGNATURE));
    ASSERT_TRUE(CopiedPassage::applyFilter(nullptr, data.get(), preset));
    muse::XmlStreamReader reader(data->data(mimeStaffListFormat));
    ASSERT_TRUE(reader.readNextStartElement());
    EXPECT_EQ(reader.intAttribute("staves"), 1);
    data = TimeSignatureClipboard::withMode(data.get(), false);
    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter", 72)));
    Measure* original = destination->firstMeasure();
    destination->selection().setRangeTicks(original->tick(), original->endTick(), 0, 1);
    destination->selection().updateSelectedElements();
    ASSERT_TRUE(paste(destination.get(), data.get()));
    expectMeter(destination.get(), original, Fraction(4, 4));
    EXPECT_EQ(destination->firstMeasure(), original);
    EXPECT_FALSE(original->nextMeasure());
}

TEST(SpecialPaste, NavigationIsOffByDefault)
{
    SelectionFilter filter;
    EXPECT_FALSE(filter.isFiltered(ElementsSelectionFilterTypes::REPEAT_NAVIGATION));
    EXPECT_FALSE(filter.isFiltered(ElementsSelectionFilterTypes::TIME_SIGNATURE));
}

TEST(SpecialPaste, ShorteningPreservesCrossingChordInAnotherStaff)
{
    auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")));
    auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 4));
    auto destination = read(bar(timeSig(9, 8) + chord("half", 48, 1) + notes(3)), 2);
    Measure* first = destination->firstMeasure();
    // Create a target in the selected staff while the other staff sustains a chord.
    destination->startCmd(muse::TranslatableString::untranslatable("Prepare destination"));
    ASSERT_TRUE(destination->makeGapVoice(first->undoGetSegmentR(SegmentType::ChordRest, Fraction(3, 8)),
                                          0, Fraction(3, 8), Fraction(3, 8)));
    destination->setRest(Fraction(3, 8), 0, Fraction(3, 8), false, nullptr, false);
    destination->endCmd();
    destination->select(first->findSegmentR(SegmentType::ChordRest, Fraction(3, 8))->cr(0));
    ASSERT_TRUE(paste(destination.get(), data.get()));
    expectMeter(destination.get(), first, Fraction(5, 8));
    EXPECT_EQ(pitchAt(first, Fraction(0, 1), VOICES), 48);
    EXPECT_EQ(pitchAt(first, Fraction(1, 2), VOICES), 48);
}

TEST(SpecialPaste, KeyScopeHonorsChoiceAndTransposesWrittenKey)
{
    for (int scope : { 0, 1, 2 }) {
        auto source = read(bar(timeSig(4, 4) + "<KeySig><concertKey>2</concertKey></KeySig>" + notes(4, "quarter")));
        source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::KEY_SIGNATURE, true);
        auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
        data = TimeSignatureClipboard::withMode(data.get(), false);
        ASSERT_TRUE(TimeSignatureClipboard::hasSingleStaffKeyChanges(data.get()));
        ASSERT_TRUE(TimeSignatureClipboard::setStaffScope(data.get(), scope == 1, scope == 2));
        auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter")), 2);
        destination->staff(1)->part()->instrument()->setTranspose(Interval(-1, -2));
        destination->style().set(Sid::concertPitch, false);
        destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
        ASSERT_TRUE(paste(destination.get(), data.get()));
        EXPECT_EQ(destination->staff(0)->concertKey(Fraction(0, 1)), scope == 2 ? Key::C : Key::D);
        EXPECT_EQ(destination->staff(1)->concertKey(Fraction(0, 1)), scope == 1 ? Key::D : Key::C);
        if (scope == 1) {
            EXPECT_EQ(destination->staff(1)->key(Fraction(0, 1)), Key::E);
        }
    }
}

TEST(SpecialPaste, SnapshotDoesNotCopyContextKeyFromBeforeRange)
{
    auto source = read(bar(timeSig(4, 4) + "<KeySig><concertKey>2</concertKey></KeySig>" + notes(4, "quarter"))
                       + bar(notes(4, "quarter", 65)));
    auto data = copy(source.get(), Fraction(1, 1), Fraction(2, 1));
    SelectionFilter all;
    all.setFiltered(ElementsSelectionFilterTypes::ALL, true);
    ASSERT_TRUE(CopiedPassage::applyFilter(nullptr, data.get(), all));
    EXPECT_FALSE(TimeSignatureClipboard::hasSingleStaffKeyChanges(data.get()));
}

TEST(SpecialPaste, MatchingPreviousMeterDoesNotAddRedundantSignature)
{
    auto source = read(bar(timeSig(3, 4) + notes(3, "quarter")));
    auto data = copy(source.get(), Fraction(0, 1), Fraction(3, 4));
    auto destination = read(bar(timeSig(3, 4) + notes(3, "quarter")) + bar(notes(3, "quarter", 72)));
    destination->selection().setRangeTicks(Fraction(3, 4), Fraction(3, 2), 0, 1);
    destination->selection().updateSelectedElements();
    ASSERT_TRUE(paste(destination.get(), data.get()));
    Measure* inserted = destination->firstMeasure()->nextMeasure();
    expectMeter(destination.get(), inserted, Fraction(3, 4));
    Segment* signature = inserted->findSegmentR(SegmentType::TimeSig, Fraction(0, 1));
    EXPECT_TRUE(!signature || !signature->element(0) || signature->element(0)->generated());
}

TEST(SpecialPaste, PickupIsClippedAndHasMatchingTimeSignature)
{
    auto source = read("<Measure len=\"3/8\"><voice>" + timeSig(4, 4) + notes(3) + "</voice></Measure>"
                       + bar(notes(4, "quarter")));
    auto data = copy(source.get(), Fraction(0, 1), Fraction(11, 8));
    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter", 72)));
    destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
    ASSERT_TRUE(paste(destination.get(), data.get()));
    expectMeter(destination.get(), destination->firstMeasure(), Fraction(3, 8));
    expectMeter(destination.get(), destination->firstMeasure()->nextMeasure(), Fraction(4, 4));
}

TEST(SpecialPaste, SnapshotSupportsMiddleStaffOfThreeStaffInstrument)
{
    auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")), 3, {}, true);
    auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1), 1, 2);
    SelectionFilter all;
    all.setFiltered(ElementsSelectionFilterTypes::ALL, true);
    ASSERT_TRUE(CopiedPassage::applyFilter(nullptr, data.get(), all));
    muse::XmlStreamReader reader(data->data(mimeStaffListFormat));
    ASSERT_TRUE(reader.readNextStartElement());
    EXPECT_EQ(reader.intAttribute("staves"), 1);
}

TEST(SpecialPaste, SnapshotMovesSpannersToTheCopiedRangeOrigin)
{
    auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")), 1,
                       "<SpannerMap><HairPin><subtype>0</subtype><track>0</track><track2>0</track2>"
                       "<startTick>1/1</startTick><ticks>1/2</ticks></HairPin></SpannerMap>");
    auto data = copy(source.get(), Fraction(1, 1), Fraction(2, 1));
    SelectionFilter all;
    all.setFiltered(ElementsSelectionFilterTypes::ALL, true);
    ASSERT_TRUE(CopiedPassage::applyFilter(nullptr, data.get(), all));
    EXPECT_TRUE((std::string(data->data(mimeStaffListFormat).constChar()).find("<HairPin>") != std::string::npos));
    EXPECT_TRUE((std::string(data->data(mimeStaffListFormat).constChar()).find("<startTick>0/1</startTick>") != std::string::npos));
}

TEST(SpecialPaste, RepeatConflictCanBeResolvedEitherWay)
{
    auto source = read("<Measure><endRepeat>2</endRepeat><voice>" + timeSig(3, 4) + notes(3, "quarter") + "</voice></Measure>");
    source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::REPEAT_BARLINE, true);
    auto original = copy(source.get(), Fraction(0, 1), Fraction(3, 4));
    for (bool withMeters : { false, true }) {
        std::unique_ptr<MimeData> data(TimeSignatureClipboard::withMode(original.get(), false));
        auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter", 72)));
        destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
        EXPECT_FALSE(paste(destination.get(), data.get()));
        EXPECT_EQ(lastPasteError, EditError::DEST_REPEAT_BARLINE);
        EXPECT_EQ(destination->firstMeasure()->ticks(), Fraction(4, 4));
        destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
        if (withMeters) {
            data = TimeSignatureClipboard::withMode(data.get(), true);
        } else {
            ASSERT_TRUE(TimeSignatureClipboard::removeRepeatMarkings(data.get()));
        }
        ASSERT_TRUE(paste(destination.get(), data.get()));
        EXPECT_EQ(destination->firstMeasure()->repeatEnd(), withMeters);
        EXPECT_EQ(destination->firstMeasure()->ticks(), withMeters ? Fraction(3, 4) : Fraction(4, 4));
    }
}

TEST(SpecialPaste, MergedBarKeepsDestinationMeterWhenLengthIsUnchanged)
{
    auto source = read(bar(timeSig(6, 8) + notes(6)));
    auto data = copy(source.get(), Fraction(0, 1), Fraction(3, 4));
    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter", 72)));
    Measure* first = destination->firstMeasure();
    destination->select(first->findSegmentR(SegmentType::ChordRest, Fraction(1, 4))->cr(0));
    ASSERT_TRUE(paste(destination.get(), data.get()));
    expectMeter(destination.get(), first, Fraction(4, 4));
    EXPECT_EQ(pitchAt(first, Fraction(0, 1)), 72);
}

TEST(SpecialPaste, AllStavesKeyScopePreservesConcertKeyAcrossViewsAndPasteModes)
{
    for (bool sourceTransposes : { false, true }) {
        for (bool sourceConcert : { false, true }) {
            for (bool destinationConcert : { false, true }) {
                for (bool withMeters : { false, true }) {
                    SCOPED_TRACE(::testing::Message() << "sourceTransposes=" << sourceTransposes
                                                      << " sourceConcert=" << sourceConcert << " destinationConcert=" << destinationConcert
                                                      << " withMeters=" << withMeters);
                    auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")));
                    if (sourceTransposes) {
                        source->staff(0)->part()->instrument()->setTranspose(Interval(-1, -2));
                    }
                    applyConcertKey(source.get(), Fraction(0, 1), Key::B_B);
                    setConcertView(source.get(), sourceConcert);
                    source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::KEY_SIGNATURE, true);
                    auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
                    SelectionFilter all;
                    all.setFiltered(ElementsSelectionFilterTypes::ALL, true);
                    ASSERT_TRUE(CopiedPassage::applyFilter(nullptr, data.get(), all));
                    data = TimeSignatureClipboard::withMode(data.get(), withMeters);
                    ASSERT_TRUE(TimeSignatureClipboard::setStaffScope(data.get(), true, false));

                    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter")), 3);
                    destination->staff(1)->part()->instrument()->setTranspose(Interval(-1, -2));
                    destination->staff(2)->part()->instrument()->setTranspose(Interval(-4, -7));
                    applyConcertKey(destination.get(), Fraction(0, 1), Key::C);
                    setConcertView(destination.get(), destinationConcert);
                    if (withMeters) {
                        destination->selection().setRangeTicks(Fraction(0, 1), Fraction(1, 1), 0, 1);
                        destination->selection().updateSelectedElements();
                    } else {
                        destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
                    }
                    ASSERT_TRUE(paste(destination.get(), data.get()));
                    expectDisplayedKeys(destination.get(), Key::B_B, { Key::B_B, Key::C, Key::F });
                    destination->undoRedo(true, nullptr);
                    expectDisplayedKeys(destination.get(), Key::C, { Key::C, Key::D, Key::G });
                    destination->undoRedo(false, nullptr);
                    expectDisplayedKeys(destination.get(), Key::B_B, { Key::B_B, Key::C, Key::F });
                    setConcertView(destination.get(), !destinationConcert);
                    expectDisplayedKeys(destination.get(), Key::B_B, { Key::B_B, Key::C, Key::F });
                    setConcertView(destination.get(), destinationConcert);
                    expectDisplayedKeys(destination.get(), Key::B_B, { Key::B_B, Key::C, Key::F });
                }
            }
        }
    }
}

TEST(SpecialPaste, UnchangedPastedKeysDoNotAddSignatures)
{
    for (bool concertView : { false, true }) {
        for (bool replaceChange : { false, true }) {
            SCOPED_TRACE(::testing::Message() << "concertView=" << concertView << " replaceChange=" << replaceChange);
            auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")));
            source->staff(0)->part()->instrument()->setTranspose(Interval(-1, -2));
            applyConcertKey(source.get(), Fraction(0, 1), Key::B_B);
            source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::KEY_SIGNATURE, true);
            auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
            data = TimeSignatureClipboard::withMode(data.get(), false);
            ASSERT_TRUE(TimeSignatureClipboard::setStaffScope(data.get(), true, false));
            auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")), 3);
            destination->staff(1)->part()->instrument()->setTranspose(Interval(-1, -2));
            destination->staff(2)->part()->instrument()->setTranspose(Interval(-4, -7));
            applyConcertKey(destination.get(), Fraction(0, 1), Key::B_B);
            if (replaceChange) {
                applyConcertKey(destination.get(), Fraction(1, 1), Key::C);
            }
            setConcertView(destination.get(), concertView);
            Measure* second = destination->firstMeasure()->nextMeasure();
            destination->select(second->first(SegmentType::ChordRest)->cr(0));
            ASSERT_TRUE(paste(destination.get(), data.get()));
            Segment* signatures = second->findSegmentR(SegmentType::KeySig, Fraction(0, 1));
            for (staff_idx_t staff = 0; staff < 3; ++staff) {
                EXPECT_EQ(destination->staff(staff)->concertKey(Fraction(1, 1)), Key::B_B);
                EXPECT_NE(destination->staff(staff)->currentKeyTick(Fraction(1, 1)), Fraction(1, 1));
                const EngravingItem* signature = signatures ? signatures->element(staff * VOICES) : nullptr;
                EXPECT_TRUE(!signature || signature->generated());
            }
        }
    }
}

TEST(SpecialPaste, BarlineFilterIsOffByDefaultAndIndependentOfRepeats)
{
    SelectionFilter filter;
    EXPECT_FALSE(filter.isFiltered(ElementsSelectionFilterTypes::BARLINE));
    filter.setFiltered(ElementsSelectionFilterTypes::BARLINE, true);
    EXPECT_FALSE(filter.isFiltered(ElementsSelectionFilterTypes::REPEAT_BARLINE));
}

TEST(SpecialPaste, BarlineStylesAndShortSpansRoundTripWithUndo)
{
    const BarLineType types[] = { BarLineType::NORMAL, BarLineType::DOUBLE, BarLineType::END, BarLineType::BROKEN,
                                  BarLineType::DOTTED, BarLineType::REVERSE_END, BarLineType::HEAVY, BarLineType::DOUBLE_HEAVY };
    for (BarLineType type : types) {
        SCOPED_TRACE(int(type));
        auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")));
        setTestBarline(source.get(), source->firstMeasure(), 0, type);
        source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::BARLINE, true);
        auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
        data = TimeSignatureClipboard::withMode(data.get(), false);
        auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")));
        setTestBarline(destination.get(), destination->firstMeasure(), 0, BarLineType::DOUBLE);
        destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
        ASSERT_TRUE(paste(destination.get(), data.get()));
        ASSERT_TRUE(destination->firstMeasure()->endBarLine(0));
        EXPECT_EQ(destination->firstMeasure()->endBarLine(0)->barLineType(), type);
        destination->undoRedo(true, nullptr);
        EXPECT_EQ(destination->firstMeasure()->endBarLine(0)->barLineType(), BarLineType::DOUBLE);
        destination->undoRedo(false, nullptr);
        EXPECT_EQ(destination->firstMeasure()->endBarLine(0)->barLineType(), type);
    }
    for (bool tick : { false, true }) {
        auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")));
        const int from = tick ? BARLINE_SPAN_TICK1_FROM : BARLINE_SPAN_SHORT1_FROM;
        const int to = tick ? BARLINE_SPAN_TICK1_TO : BARLINE_SPAN_SHORT1_TO;
        setTestBarline(source.get(), source->firstMeasure(), 0, BarLineType::NORMAL, false, from, to);
        source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::BARLINE, true);
        auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
        data = TimeSignatureClipboard::withMode(data.get(), false);
        auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")));
        destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
        ASSERT_TRUE(paste(destination.get(), data.get()));
        ASSERT_TRUE(destination->firstMeasure()->endBarLine(0));
        EXPECT_EQ(destination->firstMeasure()->endBarLine(0)->spanFrom(), from);
        EXPECT_EQ(destination->firstMeasure()->endBarLine(0)->spanTo(), to);
    }
}

TEST(SpecialPaste, BarlineCopyHonorsFilterAndDestinationStaff)
{
    auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")), 2);
    setTestBarline(source.get(), source->firstMeasure(), 0, BarLineType::DOUBLE);
    setTestBarline(source.get(), source->firstMeasure(), 1, BarLineType::END);
    for (bool include : { false, true }) {
        source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::BARLINE, include);
        auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1), 1, 2);
        data = TimeSignatureClipboard::withMode(data.get(), false);
        EXPECT_EQ((std::string(data->data(mimeStaffListFormat).constChar()).find("<Barlines>") != std::string::npos), include);
        auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")), 3);
        destination->doLayout();
        destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(2 * VOICES));
        ASSERT_TRUE(paste(destination.get(), data.get()));
        EXPECT_EQ(destination->firstMeasure()->endBarLine(0)->barLineType(), BarLineType::NORMAL);
        EXPECT_EQ(destination->firstMeasure()->endBarLine(1)->barLineType(), BarLineType::NORMAL);
        EXPECT_EQ(destination->firstMeasure()->endBarLine(2)->barLineType(), include ? BarLineType::END : BarLineType::NORMAL);
    }
}

TEST(SpecialPaste, BarlineMismatchOffersBothResolutionPaths)
{
    auto source = read(bar(timeSig(3, 4) + notes(3, "quarter")));
    setTestBarline(source.get(), source->firstMeasure(), 0, BarLineType::DOUBLE);
    source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::BARLINE, true);
    auto original = copy(source.get(), Fraction(0, 1), Fraction(3, 4));
    for (bool meters : { false, true }) {
        std::unique_ptr<MimeData> data(TimeSignatureClipboard::withMode(original.get(), false));
        auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter", 72)) + bar(notes(4, "quarter")));
        destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
        EXPECT_FALSE(paste(destination.get(), data.get()));
        EXPECT_EQ(lastPasteError, EditError::DEST_BARLINE);
        EXPECT_EQ(destination->firstMeasure()->ticks(), Fraction(1, 1));
        EXPECT_EQ(pitchAt(destination->firstMeasure(), Fraction(0, 1)), 72);
        if (meters) {
            data = TimeSignatureClipboard::withMode(data.get(), true);
        } else {
            ASSERT_TRUE(TimeSignatureClipboard::removeBarlineStyles(data.get()));
        }
        destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
        ASSERT_TRUE(paste(destination.get(), data.get()));
        EXPECT_EQ(destination->firstMeasure()->ticks(), meters ? Fraction(3, 4) : Fraction(1, 1));
        EXPECT_EQ(destination->firstMeasure()->endBarLine(0)->barLineType(), meters ? BarLineType::DOUBLE : BarLineType::NORMAL);
    }
}

TEST(SpecialPaste, SnapshotPreservesGeneratedFinalBarline)
{
    auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")));
    source->doLayout();
    ASSERT_EQ(source->lastMeasure()->endBarLine(0)->barLineType(), BarLineType::END);
    auto data = copy(source.get(), Fraction(1, 1), Fraction(2, 1));
    SelectionFilter all;
    all.setFiltered(ElementsSelectionFilterTypes::ALL, true);
    ASSERT_TRUE(CopiedPassage::applyFilter(nullptr, data.get(), all));
    data = TimeSignatureClipboard::withMode(data.get(), false);
    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")));
    destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
    ASSERT_TRUE(paste(destination.get(), data.get()));
    EXPECT_EQ(destination->firstMeasure()->endBarLine(0)->barLineType(), BarLineType::END);
}

TEST(SpecialPaste, InternalBarlineDoesNotCreateMeasureBoundary)
{
    auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")));
    setTestBarline(source.get(), source->firstMeasure(), 0, BarLineType::DOUBLE, true);
    source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::BARLINE, true);
    auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
    data = TimeSignatureClipboard::withMode(data.get(), false);
    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")));
    destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
    ASSERT_TRUE(paste(destination.get(), data.get()));
    EXPECT_EQ(destination->firstMeasure()->ticks(), Fraction(1, 1));
    Segment* segment = destination->firstMeasure()->findSegmentR(SegmentType::BarLine, Fraction(1, 2));
    ASSERT_TRUE(segment);
    ASSERT_TRUE(segment->element(0));
    EXPECT_EQ(toBarLine(segment->element(0))->barLineType(), BarLineType::DOUBLE);
}

TEST(SpecialPaste, BarlineStylesDoNotCopyRepeats)
{
    auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")));
    source->startCmd(muse::TranslatableString::untranslatable("Add source repeat"));
    source->firstMeasure()->undoChangeProperty(Pid::REPEAT_END, true);
    source->endCmd();
    source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::BARLINE, true);
    auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
    data = TimeSignatureClipboard::withMode(data.get(), false);
    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter")) + bar(notes(4, "quarter")));
    destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(0));
    ASSERT_TRUE(paste(destination.get(), data.get()));
    EXPECT_FALSE(destination->firstMeasure()->repeatEnd());
    EXPECT_EQ(destination->firstMeasure()->endBarLine(0)->barLineType(), BarLineType::NORMAL);
}

TEST(SpecialPaste, SingleStaffKeysAndBarlinesShareScopeWithoutExtendingMusic)
{
    for (bool meters : { false, true }) {
        for (bool concert : { false, true }) {
            for (int scope = 0; scope < 3; ++scope) {
                SCOPED_TRACE(::testing::Message() << "meters=" << meters << " concert=" << concert << " scope=" << scope);
                auto source = read(bar(timeSig(4, 4) + notes(4, "quarter", 70)) + bar(notes(4, "quarter")), 2);
                applyConcertKey(source.get(), Fraction(0, 1), Key::B_B);
                setTestBarline(source.get(), source->firstMeasure(), 1, BarLineType::DOUBLE);
                source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::KEY_SIGNATURE, true);
                source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::BARLINE, true);
                auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1), 1, 2);
                data = TimeSignatureClipboard::withMode(data.get(), meters);
                ASSERT_TRUE(TimeSignatureClipboard::hasSingleStaffKeyChanges(data.get()));
                ASSERT_TRUE(TimeSignatureClipboard::hasSingleStaffBarlines(data.get()));
                ASSERT_TRUE(TimeSignatureClipboard::setStaffScope(data.get(), scope == 1, scope == 2));
                EXPECT_EQ(TimeSignatureClipboard::hasSingleStaffKeyChanges(data.get()), scope != 2);
                EXPECT_EQ(TimeSignatureClipboard::hasSingleStaffBarlines(data.get()), scope != 2);
                auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter", 40)) + bar(notes(4, "quarter")), 3);
                destination->staff(1)->part()->instrument()->setTranspose(Interval(-1, -2));
                destination->staff(2)->part()->instrument()->setTranspose(Interval(-4, -7));
                applyConcertKey(destination.get(), Fraction(0, 1), Key::C);
                setConcertView(destination.get(), concert);
                destination->doLayout();
                destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(VOICES));
                ASSERT_TRUE(paste(destination.get(), data.get()));
                for (staff_idx_t staff = 0; staff < 3; ++staff) {
                    const bool apply = scope == 1 || (scope == 0 && staff == 1);
                    EXPECT_EQ(destination->staff(staff)->concertKey(Fraction(0, 1)), apply ? Key::B_B : Key::C);
                    EXPECT_EQ(destination->firstMeasure()->endBarLine(staff)->barLineType(), apply ? BarLineType::DOUBLE : BarLineType::NORMAL);
                    EXPECT_EQ(pitchAt(destination->firstMeasure(), Fraction(0, 1), staff * VOICES), staff == 1 ? 70 : 40);
                }
                destination->undoRedo(true, nullptr);
                for (staff_idx_t staff = 0; staff < 3; ++staff) {
                    EXPECT_EQ(destination->staff(staff)->concertKey(Fraction(0, 1)), Key::C);
                    EXPECT_EQ(destination->firstMeasure()->endBarLine(staff)->barLineType(), BarLineType::NORMAL);
                    EXPECT_EQ(pitchAt(destination->firstMeasure(), Fraction(0, 1), staff * VOICES), 40);
                }
                destination->undoRedo(false, nullptr);
                EXPECT_EQ(destination->firstMeasure()->endBarLine(1)->barLineType(), scope == 2 ? BarLineType::NORMAL : BarLineType::DOUBLE);
            }
        }
    }
}

TEST(SpecialPaste, EmptyBarlineMetadataDoesNotAskForStaffScope)
{
    auto source = read(bar(timeSig(4, 4) + notes(4, "quarter")));
    source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::BARLINE, true);
    auto data = copy(source.get(), Fraction(1, 4), Fraction(1, 2));
    EXPECT_FALSE(TimeSignatureClipboard::hasSingleStaffBarlines(data.get()));
    auto multiple = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
    std::string xml = multiple->data(mimeStaffListFormat).constChar();
    xml.replace(xml.find("staves=\"1\""), 10, "staves=\"2\"");
    multiple->setData(mimeStaffListFormat, muse::ByteArray(xml.c_str(), xml.size()));
    EXPECT_FALSE(TimeSignatureClipboard::hasSingleStaffBarlines(multiple.get()));
}

TEST(SpecialPaste, RepeatBarlinesRemainScoreWideWhenOnlyOneStaffIsPasted)
{
    auto source = read("<Measure><endRepeat>2</endRepeat><voice>" + timeSig(4, 4) + notes(4, "quarter", 70) + "</voice></Measure>");
    source->selectionFilter().setFiltered(ElementsSelectionFilterTypes::REPEAT_BARLINE, true);
    auto data = copy(source.get(), Fraction(0, 1), Fraction(1, 1));
    data = TimeSignatureClipboard::withMode(data.get(), false);
    auto destination = read(bar(timeSig(4, 4) + notes(4, "quarter", 40)) + bar(notes(4, "quarter")), 3);
    destination->select(destination->firstMeasure()->first(SegmentType::ChordRest)->cr(VOICES));
    ASSERT_TRUE(paste(destination.get(), data.get()));
    EXPECT_TRUE(destination->firstMeasure()->repeatEnd());
    destination->doLayout();
    for (staff_idx_t staff = 0; staff < 3; ++staff) {
        ASSERT_TRUE(destination->firstMeasure()->endBarLine(staff));
        EXPECT_EQ(destination->firstMeasure()->endBarLine(staff)->barLineType(), BarLineType::END_REPEAT);
        EXPECT_EQ(pitchAt(destination->firstMeasure(), Fraction(0, 1), staff * VOICES), staff == 1 ? 70 : 40);
    }
    destination->undoRedo(true, nullptr);
    EXPECT_FALSE(destination->firstMeasure()->repeatEnd());
}
