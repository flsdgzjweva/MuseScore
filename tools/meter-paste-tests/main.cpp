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
#include <gmock/gmock.h>
#include "modularity/ioc.h"
#include "engraving/tests/mocks/engravingconfigurationmock.h"
#include "global/tests/mocks/filesystemmock.h"
#include "engraving/iengravingfontsprovider.h"
#include "engraving/iengravingcontextconfiguration.h"
#include "engraving/infrastructure/shape.h"
#include "engraving/dom/mscore.h"
#include "engraving/dom/stafftype.h"
#include "engraving/style/defaultstyle.h"
#include "fontproviderstub.h"
#include "engraving/rendering/score/scorerenderer.h"
#include "engraving/rendering/single/singlerenderer.h"
#include "engraving/rendering/editmode/editmoderenderer.h"
using namespace mu::engraving;
using namespace testing;
class TestFont : public IEngravingFont
{
    std::string label="Test";
public:
    const std::string& name() const override { return label; }
    const std::string& family() const override { return label; }
    bool isValid(SymId) const override { return true; }
    bool hasOversizedNoteheadsSupport() const override { return false; }
    char32_t symCode(SymId id) const override { return 0xe000 + int(id); }
    SymId fromCode(char32_t) const override { return SymId::noSym; }
    muse::String toString(SymId) const override { return u"x"; }
    std::unordered_map<Sid, PropertyValue> engravingDefaults() const override { return {}; }
    double width(SymId, double m) const override { return 10 * m; }
    double width(const SymIdList& l, double m) const override { return 10 * m * l.size(); }
    double height(SymId, double m) const override { return 10 * m; }
    double advance(SymId, double m) const override { return 10 * m; }
    RectF bbox(SymId, double m) const override { return { 0, -5 * m, 10 * m, 10 * m }; }
    RectF bbox(SymId, const SizeF& m) const override { return { 0, -5 * m.height(), 10 * m.width(), 10 * m.height() }; }
    RectF bbox(const SymIdList& l, double m) const override { return { 0, -5 * m, 10 * m * l.size(), 10 * m }; }
    RectF bbox(const SymIdList& l, const SizeF& m) const override
    {
        return { 0, -5 * m.height(), 10 * m.width() * l.size(), 10 * m.height() };
    }
    Shape shape(const SymIdList& l, double m) const override { return Shape(bbox(l, m)); }
    Shape shape(const SymIdList& l, const SizeF& m) const override { return Shape(bbox(l, m)); }
    Shape shapeWithCutouts(SymId i, double m) override { return Shape(bbox(i, m)); }
    Shape shapeWithCutouts(SymId i, const SizeF& m) override { return Shape(bbox(i, m)); }
    PointF smuflAnchor(SymId, SmuflAnchorId, double) const override { return {}; }
    void draw(SymId, muse::draw::Painter*, double, const PointF&, double) const override {}
    void draw(SymId, muse::draw::Painter*, const SizeF&, const PointF&, double) const override {}
    void draw(const SymIdList&, muse::draw::Painter*, double, const PointF&, double) const override {}
    void draw(const SymIdList&, muse::draw::Painter*, const SizeF&, const PointF&, double) const override {}
};
class TestFonts : public IEngravingFontsProvider
{
    IEngravingFontPtr font=std::make_shared<TestFont>();
public:
    void addInternalFont(const std::string&, const std::string&, const muse::io::path_t&) override {}
    void addExternalFont(const std::string&, const std::string&, const muse::io::path_t&, const muse::io::path_t&) override {}
    void addExternalFont(const std::string&, const std::string&, std::shared_ptr<muse::io::IODevice>,
                         std::shared_ptr<muse::io::IODevice>) override {}
    IEngravingFontPtr fontByName(const std::string&) const override { return font; }
    std::vector<IEngravingFontPtr> fonts() const override { return { font }; }
    void setFallbackFont(const std::string&) override {}
    IEngravingFontPtr fallbackFont() const override { return font; }
    bool isFallbackFont(const IEngravingFont*) const override { return true; }
    void clearExternalFonts() override {}
    void loadAllFonts() override {}
};
class TestContextConfiguration : public IEngravingContextConfiguration
{
public: double guiScaling() const override { return 1; }
    bool isAccessibleEnabled() const override { return false; }
};
int main(int argc, char** argv)
{
    InitGoogleTest(&argc, argv);
    auto cfg=std::make_shared<NiceMock<EngravingConfigurationMock> >();
    static const IEngravingConfiguration::DebuggingOptions dbg{};
    ON_CALL(*cfg, debuggingOptions()).WillByDefault(ReturnRef(dbg));
    ON_CALL(*cfg, defaultColor()).WillByDefault(Return(muse::draw::Color::BLACK));
    ON_CALL(*cfg, displayedDefaultColor(_)).WillByDefault(Return(muse::draw::Color::BLACK));
    auto ioc=muse::modularity::globalIoc();
    ioc->registerExport<IEngravingConfiguration>("tests", cfg);
    ioc->registerExport<IEngravingFontsProvider>("tests", new TestFonts());
    ioc->registerExport<muse::draw::IFontProvider>("tests", new muse::draw::FontProviderStub());
    ioc->registerExport<muse::io::IFileSystem>("tests", new NiceMock<muse::io::FileSystemMock>());
    ioc->registerExport<rendering::IScoreRenderer>("tests", new rendering::score::ScoreRenderer());
    ioc->registerExport<rendering::ISingleRenderer>("tests", new rendering::single::SingleRenderer());
    ioc->registerExport<rendering::IEditModeRenderer>("tests", new rendering::editmode::EditModeRenderer());
    auto ctx=std::make_shared<muse::modularity::Context>(1);
    muse::modularity::ioc(ctx)->registerExport<IEngravingContextConfiguration>("tests", new TestContextConfiguration());
    DefaultStyle::instance()->init({}, {}, { 210.0 / 25.4, 297.0 / 25.4 });
    StaffType::initStaffTypes(muse::draw::Color::BLACK);
    MScore::testMode=true;
    MScore::noGui=true;
    return RUN_ALL_TESTS();
}
