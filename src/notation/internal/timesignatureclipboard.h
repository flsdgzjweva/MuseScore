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

#pragma once

#include <QMimeData>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include "engraving/dom/mscore.h"
#include "engraving/editing/paste.h"

namespace mu::notation {
class TimeSignatureClipboard
{
public:
    static QMimeData* withMode(const QMimeData* data, bool includeMeters)
    {
        auto result = new QMimeData();
        for (const QString& format : data->formats()) {
            result->setData(format, data->data(format));
        }
        result->removeFormat(engraving::mimeTimeSignatureAutomaticFormat);
        if (includeMeters && data->hasFormat(engraving::mimeTimeSignatureCandidateFormat)) {
            result->setData(engraving::mimeTimeSignatureMapFormat, data->data(engraving::mimeTimeSignatureCandidateFormat));
        } else if (!includeMeters) {
            result->removeFormat(engraving::mimeTimeSignatureMapFormat);
        }
        return result;
    }

    static bool hasSingleStaffKeyChanges(const QMimeData* data)
    {
        return hasSingleStaffElement(data, "KeySig");
    }

    static bool hasSingleStaffBarlines(const QMimeData* data)
    {
        return hasSingleStaffElement(data, "Barline");
    }

    static bool hasSingleStaffElement(const QMimeData* data, const char* element)
    {
        QXmlStreamReader reader(data->data(engraving::mimeStaffListFormat));
        if (!reader.readNextStartElement() || reader.name() != QLatin1String("StaffList")
            || reader.attributes().value("staves").toInt() != 1) {
            return false;
        }
        while (!reader.atEnd()) {
            reader.readNext();
            if (reader.isStartElement() && reader.name() == QLatin1String(element)) {
                return true;
            }
        }
        return false;
    }

    static bool setStaffScope(QMimeData* data, bool allStaves, bool omitMarkings)
    {
        QXmlStreamReader reader(data->data(engraving::mimeStaffListFormat));
        QByteArray rewritten;
        QXmlStreamWriter writer(&rewritten);
        while (!reader.atEnd()) {
            reader.readNext();
            if (reader.isStartElement() && omitMarkings
                && (reader.name() == QLatin1String("KeySig") || reader.name() == QLatin1String("Barlines"))) {
                reader.skipCurrentElement();
            } else if (reader.isStartElement() && reader.name() == QLatin1String("StaffList")) {
                writer.writeStartElement(reader.name().toString());
                QXmlStreamAttributes attributes = reader.attributes();
                for (qsizetype i = attributes.size(); i-- > 0;) {
                    if (attributes[i].name() == QLatin1String("keyScope") || attributes[i].name() == QLatin1String("barlineScope")) {
                        attributes.removeAt(i);
                    }
                }
                writer.writeAttributes(attributes);
                if (allStaves && !omitMarkings) {
                    writer.writeAttribute("keyScope", "all");
                    writer.writeAttribute("barlineScope", "all");
                }
            } else {
                writer.writeCurrentToken(reader);
            }
        }
        if (reader.hasError()) {
            return false;
        }
        data->setData(engraving::mimeStaffListFormat, rewritten);
        return true;
    }

    static bool removeBarlineStyles(QMimeData* data)
    {
        QXmlStreamReader reader(data->data(engraving::mimeStaffListFormat));
        QByteArray rewritten;
        QXmlStreamWriter writer(&rewritten);
        while (!reader.atEnd()) {
            reader.readNext();
            if (reader.isStartElement() && reader.name() == QLatin1String("Barlines")) {
                reader.skipCurrentElement();
                continue;
            }
            writer.writeCurrentToken(reader);
        }
        if (reader.hasError()) {
            return false;
        }
        data->setData(engraving::mimeStaffListFormat, rewritten);
        return true;
    }

    static bool removeRepeatMarkings(QMimeData* data)
    {
        QXmlStreamReader reader(data->data(engraving::mimeStaffListFormat));
        QByteArray rewritten;
        QXmlStreamWriter writer(&rewritten);
        while (!reader.atEnd()) {
            reader.readNext();
            if (reader.isStartElement() && (reader.name() == QLatin1String("RepeatBarlines")
                                            || reader.name() == QLatin1String("Volta")
                                            || reader.name() == QLatin1String("MeasureElement")
                                            || reader.name() == QLatin1String("PlayCountText"))) {
                reader.skipCurrentElement();
                continue;
            }
            writer.writeCurrentToken(reader);
        }
        if (reader.hasError()) {
            return false;
        }
        data->setData(engraving::mimeStaffListFormat, rewritten);
        return true;
    }
};
}
