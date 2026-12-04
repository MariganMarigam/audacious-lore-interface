/*
 * loreui.cc - minimal build-spike interface plugin for Audacious
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#include <QApplication>
#include <QLabel>
#include <QMainWindow>
#include <QPointer>

#include <libaudcore/i18n.h>
#include <libaudcore/plugin.h>
#include <libaudqt/iface.h>
#include <libaudqt/libaudqt.h>

static QPointer<QMainWindow> lore_window;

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

        lore_window = new QMainWindow;
        lore_window->setWindowTitle(QStringLiteral("Lore Interface"));
        auto * label = new QLabel(
            QStringLiteral("Deep-Sea Station\nLore Interface build spike"),
            lore_window);
        label->setAlignment(Qt::AlignCenter);
        lore_window->setCentralWidget(label);
        lore_window->resize(1100, 340);
        return true;
    }

    void cleanup() override
    {
        delete lore_window;
        audqt::cleanup();
    }

    void run() override { QApplication::exec(); }

    void show(bool show) override
    {
        if (!lore_window)
            return;

        lore_window->setVisible(show);

        if (show)
        {
            lore_window->activateWindow();
            lore_window->raise();
        }
    }

    void quit() override
    {
        QObject::connect(lore_window.data(), &QObject::destroyed,
                         &QApplication::quit);
        lore_window->deleteLater();
    }
};

EXPORT LoreUI aud_plugin_instance;
