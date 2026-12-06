/*
 * loreui.cc - Lore interface plugin for Audacious
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#include <QApplication>
#include <QPointer>

#include <libaudcore/i18n.h>
#include <libaudcore/plugin.h>
#include <libaudcore/runtime.h>
#include <libaudqt/iface.h>
#include <libaudqt/libaudqt.h>

#include "main_window.h"

class LoreUI : public audqt::QtIfacePlugin
{
public:
    constexpr LoreUI()
        : audqt::QtIfacePlugin(
              {N_("Lore Interface"), "loreui", nullptr, nullptr, PluginQtOnly})
    {
    }

    bool init() override
    {
        audqt::init();

        if (m_window)
            delete m_window;

        m_window = new MainWindow;
        return true;
    }

    void cleanup() override
    {
        delete m_window;
        audqt::cleanup();
    }

    void run() override { QApplication::exec(); }

    void show(bool show) override
    {
        if (!m_window)
            return;

        m_window->setVisible(show);

        if (show)
        {
            m_window->startLiveUpdates();
            m_window->activateWindow();
            m_window->raise();
        }
        else
        {
            m_window->stopLiveUpdates();
        }
    }

    void quit() override
    {
        if (!m_window)
        {
            QApplication::quit();
            return;
        }

        m_window->stopLiveUpdates();
        QObject::connect(m_window.data(), &QObject::destroyed,
                         &QApplication::quit);
        m_window->deleteLater();
    }

private:
    QPointer<MainWindow> m_window;
};

EXPORT LoreUI aud_plugin_instance;
