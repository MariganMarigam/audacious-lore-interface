/*
 * station_widgets.h - painted station surface widgets
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#ifndef LORE_STATION_WIDGETS_H
#define LORE_STATION_WIDGETS_H

#include <QPixmap>
#include <QTimer>
#include <QWidget>
#include <atomic>

#include <libaudcore/visualizer.h>

#include "theme.h"

class StationSurface final : public QWidget
{
public:
    explicit StationSurface(const Theme & theme, QWidget * parent = nullptr);
    void setTheme(const Theme & theme);
    void setBackdrop(const QPixmap & art);

protected:
    void paintEvent(QPaintEvent * event) override;
    void resizeEvent(QResizeEvent * event) override;

private:
    void rebuildBackdrop();
    Theme m_theme;
    QPixmap m_artSource, m_backdrop;
};

class PortholeWidget final : public QWidget, public Visualizer
{
public:
    explicit PortholeWidget(const Theme & theme, QWidget * parent = nullptr);
    ~PortholeWidget() override;
    void setAlbumArt(const QPixmap & art);
    void setPlaying(bool playing);
    void setVisualizerEnabled(bool enabled);
    bool visualizerEnabled() const { return m_userEnabled; }

protected:
    void paintEvent(QPaintEvent * event) override;
    void showEvent(QShowEvent * event) override;
    void hideEvent(QHideEvent * event) override;
    void clear() override;
    void render_mono_pcm(const float * pcm) override;

private:
    void applyVis();
    static constexpr int kPcm = 512;
    static constexpr int kHalf = 256;
    Theme m_theme;
    QPixmap m_art;
    QTimer * m_idleTimer = nullptr;
    qreal m_phase = 0.0;
    bool m_playing = false;
    bool m_userEnabled = false;
    bool m_visActive = false;
    float m_pcm[2][kPcm]{};
    std::atomic<int> m_pcmRead{0};
};

class SonarWidget final : public QWidget, public Visualizer
{
public:
    explicit SonarWidget(const Theme & theme, QWidget * parent = nullptr);
    ~SonarWidget() override;
    void setVisualizerEnabled(bool enabled);
    bool visualizerEnabled() const { return m_userEnabled; }

protected:
    void paintEvent(QPaintEvent * event) override;
    void showEvent(QShowEvent * event) override;
    void hideEvent(QHideEvent * event) override;
    void clear() override;
    void render_freq(const float * freq) override;

private:
    void applyVis();
    static constexpr int kBands = 64;
    Theme m_theme;
    float m_xscale[kBands + 1]{};
    float m_levels[kBands]{};
    float m_peaks[kBands]{};
    bool m_visActive = false;
    bool m_userEnabled = false;
};

#endif
