/*
 * station_widgets.h - painted station surface widgets
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#ifndef LORE_STATION_WIDGETS_H
#define LORE_STATION_WIDGETS_H

#include <QWidget>

#include <libaudcore/visualizer.h>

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

class SonarWidget final : public QWidget, public Visualizer
{
public:
    explicit SonarWidget(const Theme & theme, QWidget * parent = nullptr);
    ~SonarWidget() override;
    void setVisualizerEnabled(bool enabled);
    bool visualizerEnabled() const { return m_visEnabled; }

protected:
    void paintEvent(QPaintEvent * event) override;
    void clear() override;
    void render_freq(const float * freq) override;

private:
    static constexpr int kBands = 32;
    Theme m_theme;
    float m_xscale[kBands + 1]{};
    float m_levels[kBands]{};
    float m_peaks[kBands]{};
    bool m_visEnabled = false;
};

#endif
