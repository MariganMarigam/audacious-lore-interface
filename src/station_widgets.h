/*
 * station_widgets.h - painted station surface widgets
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#ifndef LORE_STATION_WIDGETS_H
#define LORE_STATION_WIDGETS_H

#include <QWidget>

#include "theme.h"

class StationSurface final : public QWidget
{
public:
    explicit StationSurface(const Theme & theme, QWidget * parent = nullptr);
    void setTheme(const Theme & theme);

protected:
    void paintEvent(QPaintEvent * event) override;

private:
    Theme m_theme;
};

class PortholeWidget final : public QWidget
{
public:
    explicit PortholeWidget(const Theme & theme, QWidget * parent = nullptr);

protected:
    void paintEvent(QPaintEvent * event) override;

private:
    Theme m_theme;
};

class SonarWidget final : public QWidget
{
public:
    explicit SonarWidget(const Theme & theme, QWidget * parent = nullptr);

protected:
    void paintEvent(QPaintEvent * event) override;

private:
    Theme m_theme;
};

#endif
