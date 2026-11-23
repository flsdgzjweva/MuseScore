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

#include "uuid.h"
#include "notation/types/mimedata.h"

#include "engraving/dom/score.h"

namespace mu::notation {
// Tracks which selected range owns the clipboard, so filter changes cannot copy a destination instead.
class CopiedRange
{
public:
    CopiedRange() = default;
    CopiedRange(const engraving::Score* score, MimeData* data)
        : m_score(score), m_startTick(score->selection().tickStart()), m_endTick(score->selection().tickEnd()),
        m_startStaff(score->selection().staffStart()), m_endStaff(score->selection().staffEnd()),
        m_origin(muse::ByteArray(muse::Uuid::gen().c_str()))
    {
        data->setData(engraving::mimeSelectionOriginFormat, m_origin);
    }

    bool matches(const engraving::Score* score, const engraving::IMimeData* data) const
    {
        const engraving::Selection& range = score->selection();
        return data && !m_origin.empty() && data->data(engraving::mimeSelectionOriginFormat) == m_origin
               && m_score == score && range.isRange()
               && range.tickStart() == m_startTick && range.tickEnd() == m_endTick
               && range.staffStart() == m_startStaff && range.staffEnd() == m_endStaff;
    }

private:
    const engraving::Score* m_score = nullptr;
    engraving::Fraction m_startTick;
    engraving::Fraction m_endTick;
    engraving::staff_idx_t m_startStaff = 0;
    engraving::staff_idx_t m_endStaff = 0;
    muse::ByteArray m_origin;
};
}
