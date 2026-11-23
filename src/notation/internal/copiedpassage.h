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

#include "notation/types/mimedata.h"
#include "engraving/dom/selectionfilter.h"
#include "modularity/ioc.h"

namespace mu::engraving {
class Score;
}

namespace mu::notation {
// An independent, unfiltered snapshot of the copied staves and measures. This
// allows Special Paste to apply a different filter after the source is closed.
class CopiedPassage
{
public:
    static bool capture(engraving::Score* source, MimeData* data);
    static bool applyFilter(const muse::modularity::ContextPtr& context, MimeData* data, const engraving::SelectionFilter& filter);
};
}
