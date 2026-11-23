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
#include "copiedpassage.h"

#include "clipboardxml.h"
#include "serialization/json.h"

#include "io/buffer.h"
#include "engraving/compat/scoreaccess.h"
#include "engraving/dom/keysig.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/segment.h"
#include "engraving/rw/inoutdata.h"
#include "engraving/rw/rwregister.h"

using namespace mu::engraving;
using namespace mu::notation;

static constexpr const char* SNAPSHOT_FORMAT = "application/x-musescore-copied-passage";

bool CopiedPassage::capture(Score* source, MimeData* data)
{
    const Selection& selection = source->selection();
    if (!selection.isRange() || !selection.startSegment() || selection.tickEnd() <= selection.tickStart()) {
        return false;
    }
    Measure* first = selection.startSegment()->measure();
    if (first->isMMRest()) {
        first = first->mmRestFirst();
    }
    Measure* last = source->tick2measure(selection.tickEnd() - Fraction::eps());
    if (!first || !last) {
        return false;
    }
    rw::WriteInOutData writeData(source);
    writeData.ctx.setRange({ first, last->nextMeasure(), selection.staffStart(), selection.staffEnd() });
    auto buffer = muse::io::Buffer::opened(muse::io::IODevice::WriteOnly);
    if (!rw::RWRegister::writer()->writeScore(source, &buffer, &writeData)) {
        return false;
    }
    // Layout locks and linked parts can refer to objects outside this fragment.
    const muse::ByteArray xml = rewriteClipboardXml(buffer.data(),
                                                    { "pageLock", "systemLock", "SystemDividers", "Excerpt", "linkedTo" });
    if (xml.empty()) {
        return false;
    }
    muse::JsonArray explicitKeys;
    Segment* keys = first->findSegmentR(SegmentType::KeySig, Fraction(0, 1));
    for (staff_idx_t staff = selection.staffStart(); staff < selection.staffEnd(); ++staff) {
        EngravingItem* key = keys ? keys->element(staff * VOICES) : nullptr;
        explicitKeys.append(key && !key->generated());
    }
    muse::JsonObject snapshot;
    snapshot.set("version", 2);
    snapshot.set("score", muse::String::fromUtf8(xml));
    snapshot.set("offset", (selection.tickStart() - first->tick()).toString());
    snapshot.set("length", (selection.tickEnd() - selection.tickStart()).toString());
    snapshot.set("keys", explicitKeys);
    data->setData(SNAPSHOT_FORMAT, muse::JsonDocument(snapshot).toJson(muse::JsonDocument::Format::Compact));
    return true;
}

bool CopiedPassage::applyFilter(const muse::modularity::ContextPtr& context, MimeData* data, const SelectionFilter& filter)
{
    const muse::JsonObject snapshot = muse::JsonDocument::fromJson(data->data(SNAPSHOT_FORMAT)).rootObject();
    if (snapshot.value("version").toInt() != 2) {
        return false;
    }
    std::unique_ptr<MasterScore> source(compat::ScoreAccess::createMasterScoreWithBaseStyle(context));
    source->setMscVersion(Constants::MSC_VERSION);
    XmlReader xml(snapshot.value("score").toString().toUtf8());
    if (!rw::RWRegister::reader()->readScoreFile(source.get(), xml, nullptr) || xml.isError() || !source->firstMeasure()) {
        return false;
    }
    source->updateTicksAndTimeSigMap();
    // Range export synthesizes an initial key for pitch context. It is not a
    // copied key change unless the source actually contained one here.
    const muse::JsonArray keys = snapshot.value("keys").toArray();
    if (keys.size() != source->nstaves()) {
        return false;
    }
    Segment* keySegment = source->firstMeasure()->findSegmentR(SegmentType::KeySig, Fraction(0, 1));
    for (staff_idx_t staff = 0; keySegment && staff < source->nstaves(); ++staff) {
        if (EngravingItem* key = keySegment->element(staff * VOICES)) {
            key->setGenerated(!keys.at(int(staff)).toBool());
        }
    }
    const Fraction start = Fraction::fromString(snapshot.value("offset").toString());
    const Fraction length = Fraction::fromString(snapshot.value("length").toString());
    if (start < Fraction(0, 1) || length <= Fraction(0, 1) || start + length > source->endTick()) {
        return false;
    }
    source->selectionFilter() = filter;
    source->selection().setRangeTicks(start, start + length, 0, source->nstaves());
    source->selection().updateSelectedElements();
    if (!source->selection().canCopy()) {
        return false;
    }
    const muse::ByteArray payload = source->selection().mimeData();
    if (payload.empty()) {
        return false;
    }
    data->setData(mimeStaffListFormat, payload);
    return true;
}
