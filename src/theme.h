/*
 * theme.h - color tokens for the Lore interface
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#ifndef LORE_THEME_H
#define LORE_THEME_H

#include <QColor>
#include <QString>

struct Theme
{
    QColor abyssTop, abyssBottom, hull, seam, text, hero, muted;
    QColor accent, accentHover, accentPressed, amber, coral;
    QColor copperDeep, brass, teal;

    static Theme fromSystem();
    QString styleSheet() const;
};

#endif
