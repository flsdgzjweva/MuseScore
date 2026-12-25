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

#include "clipboardxml.h"
#include "notation/types/mimedata.h"
#include "engraving/dom/mscore.h"

namespace mu::notation {
class TimeSignatureClipboard
{
public:
    static std::unique_ptr<MimeData> withMode(const engraving::IMimeData* data, bool includeMeters)
    {
        auto result = std::make_unique<MimeData>();
        for (const std::string& format : data->formats()) {
            if (format != engraving::mimeTimeSignatureAutomaticFormat
                && (includeMeters || format != engraving::mimeTimeSignatureMapFormat)) {
                result->setData(format, data->data(format));
            }
        }
        result->setImageData(data->imageData());
        if (includeMeters && data->hasFormat(engraving::mimeTimeSignatureCandidateFormat)) {
            result->setData(engraving::mimeTimeSignatureMapFormat, data->data(engraving::mimeTimeSignatureCandidateFormat));
        }
        return result;
    }

    static bool hasSingleStaffKeyChanges(const engraving::IMimeData* data)
    {
        return hasSingleStaffElement(data, "KeySig");
    }

    static bool hasSingleStaffBarlines(const engraving::IMimeData* data)
    {
        return hasSingleStaffElement(data, "Barline");
    }

    static bool hasSingleStaffElement(const engraving::IMimeData* data, muse::AsciiStringView element)
    {
        muse::XmlStreamReader reader(data->data(engraving::mimeStaffListFormat));
        if (!reader.readNextStartElement() || reader.name() != "StaffList" || reader.intAttribute("staves") != 1) {
            return false;
        }
        while (!reader.atEnd()) {
            reader.readNext();
            if (reader.isStartElement() && reader.name() == element) {
                return true;
            }
        }
        return false;
    }

    static bool setStaffScope(MimeData* data, bool allStaves, bool omitMarkings)
    {
        const auto rewritten = omitMarkings
                               ? rewriteClipboardXml(data->data(engraving::mimeStaffListFormat), { "KeySig", "Barlines" }, 0)
                               : rewriteClipboardXml(data->data(engraving::mimeStaffListFormat), {}, allStaves ? 1 : 0);
        return replaceStaffData(data, rewritten);
    }

    static bool removeBarlineStyles(MimeData* data)
    {
        return replaceStaffData(data, rewriteClipboardXml(data->data(engraving::mimeStaffListFormat), { "Barlines" }));
    }

    static bool removeRepeatMarkings(MimeData* data)
    {
        return replaceStaffData(data, rewriteClipboardXml(data->data(engraving::mimeStaffListFormat),
                                                          { "RepeatBarlines", "Volta", "MeasureElement", "PlayCountText" }));
    }

private:
    static bool replaceStaffData(MimeData* data, const muse::ByteArray& rewritten)
    {
        if (rewritten.empty()) {
            return false;
        }
        data->setData(engraving::mimeStaffListFormat, rewritten);
        return true;
    }
};
}
