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

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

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

bool CopiedPassage::capture(Score* source, QMimeData* data)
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
    QXmlStreamReader reader(buffer.data().toQByteArray());
    QByteArray xml;
    QXmlStreamWriter writer(&xml);
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement() && (reader.name() == QLatin1String("pageLock")
                                        || reader.name() == QLatin1String("systemLock")
                                        || reader.name() == QLatin1String("SystemDividers")
                                        || reader.name() == QLatin1String("Excerpt")
                                        || reader.name() == QLatin1String("linkedTo"))) {
            reader.skipCurrentElement();
        } else {
            writer.writeCurrentToken(reader);
        }
    }
    if (reader.hasError()) {
        return false;
    }
    QJsonArray explicitKeys;
    Segment* keys = first->findSegmentR(SegmentType::KeySig, Fraction(0, 1));
    for (staff_idx_t staff = selection.staffStart(); staff < selection.staffEnd(); ++staff) {
        EngravingItem* key = keys ? keys->element(staff * VOICES) : nullptr;
        explicitKeys.append(key && !key->generated());
    }
    const QJsonObject snapshot {
        { "version", 1 }, { "score", QString::fromUtf8(xml) },
        { "offset", (selection.tickStart() - first->tick()).toString().toQString() },
        { "length", (selection.tickEnd() - selection.tickStart()).toString().toQString() },
        { "keys", explicitKeys }
    };
    data->setData(SNAPSHOT_FORMAT, qCompress(QJsonDocument(snapshot).toJson(QJsonDocument::Compact)));
    return true;
}

bool CopiedPassage::applyFilter(const muse::modularity::ContextPtr& context, QMimeData* data, const SelectionFilter& filter)
{
    const QJsonObject snapshot = QJsonDocument::fromJson(qUncompress(data->data(SNAPSHOT_FORMAT))).object();
    if (snapshot.value("version").toInt() != 1) {
        return false;
    }
    std::unique_ptr<MasterScore> source(compat::ScoreAccess::createMasterScoreWithBaseStyle(context));
    source->setMscVersion(Constants::MSC_VERSION);
    XmlReader xml(muse::ByteArray::fromQByteArray(snapshot.value("score").toString().toUtf8()));
    if (!rw::RWRegister::reader()->readScoreFile(source.get(), xml, nullptr) || xml.isError() || !source->firstMeasure()) {
        return false;
    }
    source->updateTicksAndTimeSigMap();
    // Range export synthesizes an initial key for pitch context. It is not a
    // copied key change unless the source actually contained one here.
    const QJsonArray keys = snapshot.value("keys").toArray();
    if (keys.size() != qsizetype(source->nstaves())) {
        return false;
    }
    Segment* keySegment = source->firstMeasure()->findSegmentR(SegmentType::KeySig, Fraction(0, 1));
    for (staff_idx_t staff = 0; keySegment && staff < source->nstaves(); ++staff) {
        if (EngravingItem* key = keySegment->element(staff * VOICES)) {
            key->setGenerated(!keys.at(int(staff)).toBool());
        }
    }
    const Fraction start = Fraction::fromString(muse::String::fromQString(snapshot.value("offset").toString()));
    const Fraction length = Fraction::fromString(muse::String::fromQString(snapshot.value("length").toString()));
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
    data->setData(mimeStaffListFormat, payload.toQByteArray());
    return true;
}
