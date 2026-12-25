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

#include <initializer_list>
#include <string>

#include "serialization/xmlstreamreader.h"
#include "serialization/xmlstreamwriter.h"

namespace mu::notation {
// Rewrite clipboard XML with the framework parser, preserving text and escaping
// attributes. A scope of -1 keeps the original staff-scope attributes.
inline muse::ByteArray rewriteClipboardXml(const muse::ByteArray& input,
                                           std::initializer_list<muse::AsciiStringView> omitted = {}, int scope = -1)
{
    muse::XmlStreamReader reader(input);
    std::string output;
    const auto escape = [](const muse::String& text) {
        return muse::XmlStreamWriter::escapeString(text.toStdString());
    };
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement()) {
            bool skip = false;
            for (const auto& name : omitted) {
                skip |= reader.name() == name;
            }
            if (skip) {
                reader.skipCurrentElement();
                continue;
            }
            const auto name = reader.name();
            output += "<" + std::string(name.ascii(), name.size());
            for (const auto& attribute : reader.attributes()) {
                if (scope >= 0 && name == "StaffList" && (attribute.name == "keyScope" || attribute.name == "barlineScope")) {
                    continue;
                }
                output += " " + std::string(attribute.name.ascii(), attribute.name.size()) + "=\"" + escape(attribute.value) + "\"";
            }
            if (scope == 1 && name == "StaffList") {
                output += " keyScope=\"all\" barlineScope=\"all\"";
            }
            output += ">";
        } else if (reader.isEndElement()) {
            const auto name = reader.name();
            output += "</" + std::string(name.ascii(), name.size()) + ">";
        } else if (reader.isCharacters()) {
            output += escape(reader.text());
        }
    }
    return reader.isError() ? muse::ByteArray() : muse::ByteArray(output.c_str(), output.size());
}
}
