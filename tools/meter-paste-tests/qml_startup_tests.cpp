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

#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QRegularExpression>
#include <QTimer>

namespace {
QByteArray sourceFile(const char* relative)
{
    const QDir directory = QFileInfo(QString::fromUtf8(__FILE__)).dir();
    QFile file(directory.filePath(QStringLiteral("../../") + QString::fromUtf8(relative)));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

void waitForImports(QQmlComponent& component)
{
    if (!component.isLoading()) {
        return;
    }
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(&component, &QQmlComponent::statusChanged, &loop, &QEventLoop::quit);
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    timeout.start(5000);
    loop.exec();
}

QByteArray buttonWithHandler(const QByteArray& handler)
{
    // Match the public surface used here from MuseScore's FlatButton: it is a
    // FocusScope with a mouseArea alias, without a hovered property or signal.
    // The actual rendering, theme and navigation are irrelevant to this check.
    return "import QtQuick\nFocusScope {\n"
           "id: morePresetsButton\n"
           "property alias mouseArea: area\n"
           "MouseArea { id: area; anchors.fill: parent; hoverEnabled: true }\n"
           "Timer { id: presetHoverTimer; objectName: 'presetHoverTimer'; interval: 600 }\n"
           + handler + "\n}";
}
}

TEST(QmlStartup, PreviousHoverHandlerIsRejectedByTheQmlEngine)
{
    const QByteArray nativeButton = sourceFile("muse/framework/uicomponents/qml/Muse/UiComponents/FlatButton.qml");
    ASSERT_TRUE(nativeButton.contains("FocusScope {"));
    ASSERT_TRUE(nativeButton.contains("property alias mouseArea: mouseArea"));
    EXPECT_FALSE(QRegularExpression(QStringLiteral("\\bproperty\\s+(?:alias|bool)\\s+hovered\\b"))
                 .match(QString::fromUtf8(nativeButton)).hasMatch());

    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(buttonWithHandler("onHoveredChanged: {}"), QUrl("inmemory:/broken-preset.qml"));
    waitForImports(component);
    ASSERT_TRUE(component.isError());
    EXPECT_TRUE(component.errorString().contains("onHoveredChanged"));
}

TEST(QmlStartup, PresetHoverConnectionLoadsAndControlsTimer)
{
    const QByteArray panel = sourceFile("src/notationscene/qml/MuseScore/NotationScene/SelectionFilterPanel.qml");
    const qsizetype button = panel.indexOf("id: morePresetsButton");
    ASSERT_GE(button, 0);
    const qsizetype start = panel.indexOf("                    Connections {", button);
    const qsizetype end = panel.indexOf("                    Timer {", start);
    ASSERT_GT(start, button);
    ASSERT_GT(end, start);
    const QByteArray handler = panel.mid(start, end - start);
    ASSERT_TRUE(handler.contains("target: morePresetsButton.mouseArea"));
    ASSERT_TRUE(handler.contains("function onHoveredChanged()"));

    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(buttonWithHandler(handler), QUrl("inmemory:/fixed-preset.qml"));
    waitForImports(component);
    ASSERT_TRUE(component.isReady()) << component.errorString().toStdString();
    std::unique_ptr<QObject> object(component.create());
    ASSERT_TRUE(object) << component.errorString().toStdString();
    QObject* mouseArea = object->property("mouseArea").value<QObject*>();
    QObject* timer = object->findChild<QObject*>(QStringLiteral("presetHoverTimer"));
    ASSERT_TRUE(mouseArea);
    ASSERT_TRUE(timer);
    // With the pointer outside, a hover notification must stop a pending open.
    ASSERT_TRUE(QMetaObject::invokeMethod(timer, "start"));
    EXPECT_TRUE(timer->property("running").toBool());
    ASSERT_TRUE(QMetaObject::invokeMethod(mouseArea, "hoveredChanged"));
    EXPECT_FALSE(timer->property("running").toBool());
}
