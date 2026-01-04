/*
 * Copyright (C) 2024 WayfishOS Team.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef WINDOWINTERFACE_H
#define WINDOWINTERFACE_H

#include <QObject>
#include <QMap>
#include <QRegion>
#include <QRect>
#include <QVariant>
#include <QWindow>

class WindowInterface : public QObject
{
    Q_OBJECT

public:
    explicit WindowInterface(QObject *parent = nullptr)
        : QObject(parent)
    {
    }
    ~WindowInterface() override = default;

    virtual void enableBlurBehind(QWindow *view, bool enable = true, const QRegion &region = QRegion()) = 0;

    virtual WId activeWindow() = 0;
    virtual void minimizeWindow(WId win) = 0;
    virtual void closeWindow(WId id) = 0;
    virtual void forceActiveWindow(WId win) = 0;

    virtual QMap<QString, QVariant> requestInfo(quint64 wid) = 0;
    virtual QString desktopFilePath(quint64 wid) = 0;

    virtual void setIconGeometry(quint64 wid, const QRect &rect) = 0;
    virtual void startInitWindows() = 0;

signals:
    void windowAdded(quint64 wid);
    void windowRemoved(quint64 wid);
    void activeChanged(quint64 wid);
};

#endif // WINDOWINTERFACE_H
