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

#ifndef WAYLANDWINDOWINTERFACE_H
#define WAYLANDWINDOWINTERFACE_H

#include "windowinterface.h"

#include <QHash>

namespace KWayland
{
namespace Client
{
class ConnectionThread;
class PlasmaWindow;
class PlasmaWindowManagement;
class Registry;
}
}

class WaylandWindowInterface : public WindowInterface
{
    Q_OBJECT

public:
    explicit WaylandWindowInterface(QObject *parent = nullptr);
    ~WaylandWindowInterface() override;

    void enableBlurBehind(QWindow *view, bool enable = true, const QRegion &region = QRegion()) override;

    WId activeWindow() override;
    void minimizeWindow(WId win) override;
    void closeWindow(WId id) override;
    void forceActiveWindow(WId win) override;

    QMap<QString, QVariant> requestInfo(quint64 wid) override;
    QString desktopFilePath(quint64 wid) override;

    void setIconGeometry(quint64 wid, const QRect &rect) override;
    void startInitWindows() override;

private:
    quint64 windowId(const KWayland::Client::PlasmaWindow *window) const;
    KWayland::Client::PlasmaWindow *windowForId(quint64 id) const;
    bool isAcceptableWindow(KWayland::Client::PlasmaWindow *window) const;
    QString appIdForWindow(KWayland::Client::PlasmaWindow *window) const;
    QString desktopPathForWindow(KWayland::Client::PlasmaWindow *window) const;

    void handleWindowCreated(KWayland::Client::PlasmaWindow *window);
    void handleWindowRemoved(KWayland::Client::PlasmaWindow *window);
    void updateActiveWindow();

private:
    KWayland::Client::ConnectionThread *m_connection;
    KWayland::Client::Registry *m_registry;
    KWayland::Client::PlasmaWindowManagement *m_windowManagement;
    QHash<quint64, KWayland::Client::PlasmaWindow *> m_windows;
    quint64 m_activeWindowId;
};

#endif // WAYLANDWINDOWINTERFACE_H
