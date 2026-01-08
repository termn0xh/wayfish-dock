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

#include "waylandwindowinterface.h"
#include "utils.h"
#include <QDebug>
#include <QTimer>

#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>

using namespace KWayland::Client;

WaylandWindowInterface::WaylandWindowInterface(QObject *parent)
    : WindowInterface(parent)
    , m_connection(ConnectionThread::fromApplication(this))
    , m_registry(nullptr)
    , m_windowManagement(nullptr)
    , m_activeWindowId(0)
{
    if (!m_connection) {
        qWarning() << "Wayland connection not available for window tracking";
        return;
    }

    m_registry = new Registry(this);
    m_registry->create(m_connection);

    connect(m_registry, &Registry::plasmaWindowManagementAnnounced, this,
            [this](quint32 name, quint32 version) {
                if (m_windowManagement) {
                    return;
                }
                m_windowManagement = m_registry->createPlasmaWindowManagement(name, version, this);
                if (!m_windowManagement) {
                    qWarning() << "Failed to bind PlasmaWindowManagement";
                    return;
                }

                connect(m_windowManagement, &PlasmaWindowManagement::windowCreated,
                        this, &WaylandWindowInterface::handleWindowCreated);
                connect(m_windowManagement, &PlasmaWindowManagement::activeWindowChanged,
                        this, &WaylandWindowInterface::updateActiveWindow);

                startInitWindows();
                updateActiveWindow();
            });

    m_registry->setup();
}

WaylandWindowInterface::~WaylandWindowInterface() = default;

void WaylandWindowInterface::enableBlurBehind(QWindow *view, bool enable, const QRegion &region)
{
    Q_UNUSED(view)
    Q_UNUSED(enable)
    Q_UNUSED(region)
}

WId WaylandWindowInterface::activeWindow()
{
    return m_activeWindowId;
}

void WaylandWindowInterface::minimizeWindow(WId win)
{
    PlasmaWindow *window = windowForId(win);
    if (!window) {
        return;
    }

    if (!window->isMinimized()) {
        window->requestToggleMinimized();
    }
}

void WaylandWindowInterface::closeWindow(WId id)
{
    PlasmaWindow *window = windowForId(id);
    if (!window) {
        return;
    }

    window->requestClose();
}

void WaylandWindowInterface::forceActiveWindow(WId win)
{
    PlasmaWindow *window = windowForId(win);
    if (!window) {
        return;
    }

    window->requestActivate();
}

QMap<QString, QVariant> WaylandWindowInterface::requestInfo(quint64 wid)
{
    QMap<QString, QVariant> result;
    PlasmaWindow *window = windowForId(wid);
    if (!window) {
        return result;
    }

    const QString appId = appIdForWindow(window);
    const QString iconName = appId.isEmpty() ? window->title() : appId;
    const QString visibleName = window->title().isEmpty() ? appId : window->title();

    result.insert(QStringLiteral("iconName"), iconName.toLower());
    result.insert(QStringLiteral("active"), window->isActive());
    result.insert(QStringLiteral("visibleName"), visibleName);
    result.insert(QStringLiteral("id"), appId);

    return result;
}

QString WaylandWindowInterface::desktopFilePath(quint64 wid)
{
    PlasmaWindow *window = windowForId(wid);
    if (!window) {
        return QString();
    }

    return desktopPathForWindow(window);
}

void WaylandWindowInterface::setIconGeometry(quint64 wid, const QRect &rect)
{
    Q_UNUSED(wid)
    Q_UNUSED(rect)
}

void WaylandWindowInterface::startInitWindows()
{
    if (!m_windowManagement) {
        return;
    }

    const QList<PlasmaWindow *> windows = m_windowManagement->windows();
    for (PlasmaWindow *window : windows) {
        handleWindowCreated(window);
    }
}

quint64 WaylandWindowInterface::windowId(const PlasmaWindow *window) const
{
    return reinterpret_cast<quintptr>(window);
}

PlasmaWindow *WaylandWindowInterface::windowForId(quint64 id) const
{
    return m_windows.value(id, nullptr);
}

bool WaylandWindowInterface::isAcceptableWindow(PlasmaWindow *window) const
{
    if (!window) {
        return false;
    }

    if (window->skipTaskbar() || window->skipSwitcher()) {
        return false;
    }

    const QString appId = appIdForWindow(window).toLower();
    if (appId == QLatin1String("cutefish-dock") ||
        appId == QLatin1String("wayfish-dock") ||
        appId == QLatin1String("cutefish-statusbar") ||
        appId == QLatin1String("wayfish-statusbar") ||
        appId == QLatin1String("cutefish-launcher") ||
        appId == QLatin1String("wayfish-launcher")) {
        return false;
    }

    return true;
}

QString WaylandWindowInterface::appIdForWindow(PlasmaWindow *window) const
{
    if (!window) {
        return QString();
    }

    QString appId = window->appId();
    if (appId.endsWith(QLatin1String(".desktop"))) {
        appId.chop(8);
    }

    if (appId.isEmpty()) {
        appId = window->resourceName();
    }

    if (appId.isEmpty()) {
        appId = window->title();
    }

    return appId;
}

QString WaylandWindowInterface::desktopPathForWindow(PlasmaWindow *window) const
{
    if (!window) {
        return QString();
    }

    const QString appId = appIdForWindow(window);
    if (appId.isEmpty()) {
        return QString();
    }

    QString path = Utils::instance()->desktopPathFromAppId(appId);
    if (!path.isEmpty()) {
        return path;
    }

    const QString resourceName = window->resourceName();
    if (!resourceName.isEmpty()) {
        path = Utils::instance()->desktopPathFromMetadata(appId, window->pid(), resourceName);
        if (!path.isEmpty()) {
            return path;
        }

        path = Utils::instance()->desktopPathFromAppId(resourceName);
    }

    return path;
}

void WaylandWindowInterface::handleWindowCreated(PlasmaWindow *window)
{
    if (!window || !isAcceptableWindow(window)) {
        return;
    }

    const quint64 id = windowId(window);
    if (m_windows.contains(id)) {
        return;
    }

    m_windows.insert(id, window);

    connect(window, &PlasmaWindow::unmapped, this, [this, window] {
        handleWindowRemoved(window);
    });

    const QString appId = appIdForWindow(window);
    qInfo() << "Wayland window added" << id << appId << window->title();

    if (qEnvironmentVariableIsSet("WAYFISH_DOCK_TEST_ACTIVATE")) {
        QTimer::singleShot(200, window, [window, appId] {
            qInfo() << "Wayfish dock test: requestActivate" << appId;
            window->requestActivate();
        });
    }

    if (qEnvironmentVariableIsSet("WAYFISH_DOCK_TEST_MINIMIZE")) {
        QTimer::singleShot(400, window, [window, appId] {
            qInfo() << "Wayfish dock test: requestToggleMinimized" << appId;
            window->requestToggleMinimized();
        });
    }

    if (qEnvironmentVariableIsSet("WAYFISH_DOCK_TEST_CLOSE")) {
        QTimer::singleShot(600, window, [window, appId] {
            qInfo() << "Wayfish dock test: requestClose" << appId;
            window->requestClose();
        });
    }

    emit windowAdded(id);
}

void WaylandWindowInterface::handleWindowRemoved(PlasmaWindow *window)
{
    if (!window) {
        return;
    }

    const quint64 id = windowId(window);
    if (!m_windows.contains(id)) {
        return;
    }

    m_windows.remove(id);

    if (m_activeWindowId == id) {
        m_activeWindowId = 0;
    }

    qInfo() << "Wayland window removed" << id;
    emit windowRemoved(id);
}

void WaylandWindowInterface::updateActiveWindow()
{
    if (!m_windowManagement) {
        return;
    }

    PlasmaWindow *active = m_windowManagement->activeWindow();
    quint64 id = 0;
    if (active && isAcceptableWindow(active)) {
        id = windowId(active);
    }

    if (m_activeWindowId != id) {
        m_activeWindowId = id;
        qInfo() << "Wayland active window changed" << id;
        emit activeChanged(id);
    }
}
