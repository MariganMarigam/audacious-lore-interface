/*
 * station_widgets.cc - painted station surface widgets
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#include "station_widgets.h"

#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>
#include <QRadialGradient>
#include <QtMath>
#include <algorithm>
#include <cmath>

#include <libaudcore/interface.h>

StationSurface::StationSurface(const Theme & theme, QWidget * parent)
    : QWidget(parent), m_theme(theme)
{
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setAutoFillBackground(false);
}

void StationSurface::setTheme(const Theme & theme)
{
    m_theme = theme;
    update();
}

void StationSurface::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const int w = width();
    const int h = height();

    QLinearGradient background(0, 0, 0, h);
    background.setColorAt(0.0, m_theme.abyssTop);
    background.setColorAt(0.62, m_theme.abyssBottom);
    background.setColorAt(1.0, m_theme.hull);
    p.fillRect(rect(), background);

    if (!m_backdrop.isNull())
    {
        p.setOpacity(0.20);
        p.drawPixmap(0, 0, m_backdrop);
        p.setOpacity(1.0);
        QLinearGradient veil(0, 0, 0, h * 0.72);
        veil.setColorAt(0.0, QColor(5, 8, 12, 90));
        veil.setColorAt(1.0, QColor(5, 8, 12, 235));
        p.fillRect(QRect(0, 0, w, int(h * 0.72)), veil);
    }

    QColor topBloom = m_theme.accent;
    topBloom.setAlpha(18);
    QColor topBloomEdge = m_theme.accent;
    topBloomEdge.setAlpha(0);
    QRadialGradient topGlow(QPointF(w * 0.18, h * 0.12), w * 0.45);
    topGlow.setColorAt(0.0, topBloom);
    topGlow.setColorAt(1.0, topBloomEdge);
    p.fillRect(rect(), topGlow);

    QColor bottomBloom = m_theme.accentPressed;
    bottomBloom.setAlpha(12);
    QColor bottomBloomEdge = m_theme.accentPressed;
    bottomBloomEdge.setAlpha(0);
    QRadialGradient bottomGlow(QPointF(w * 0.88, h * 0.90), w * 0.50);
    bottomGlow.setColorAt(0.0, bottomBloom);
    bottomGlow.setColorAt(1.0, bottomBloomEdge);
    p.fillRect(rect(), bottomGlow);

    QRadialGradient vignette(rect().center(), 0.75 * qMax(w, h));
    vignette.setColorAt(0.0, QColor(0, 0, 0, 0));
    vignette.setColorAt(1.0, QColor(0, 0, 0, 70));
    p.fillRect(rect(), vignette);

    QColor seam = m_theme.seam;
    seam.setAlpha(120);
    p.setPen(QPen(seam, 1));
    p.drawLine(0, h - 64, w, h - 64);
}

void StationSurface::setBackdrop(const QPixmap & art)
{
    m_artSource = art;
    rebuildBackdrop();
    update();
}

void StationSurface::rebuildBackdrop()
{
    m_backdrop = QPixmap();
    if (m_artSource.isNull() || width() < 8 || height() < 8)
        return;
    const QPixmap tiny = m_artSource.scaled(
        24, 24, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    m_backdrop = tiny.scaled(width(), qMax(1, int(height() * 0.68)),
                             Qt::KeepAspectRatioByExpanding,
                             Qt::SmoothTransformation);
}

void StationSurface::resizeEvent(QResizeEvent * event)
{
    QWidget::resizeEvent(event);
    rebuildBackdrop();
}

PortholeWidget::PortholeWidget(const Theme & theme, QWidget * parent)
    : QWidget(parent), m_theme(theme)
{
}

void PortholeWidget::setAlbumArt(const QPixmap & art)
{
    m_art = art;
    update();
}

void PortholeWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal w = width();
    const qreal h = height();
    const QPointF center(w / 2.0, h / 2.0);
    const qreal radius = qMin(w, h) / 2.0 - 2;

    QRadialGradient glass(center, radius);
    glass.setColorAt(0.0, QColor(QStringLiteral("#0E2029")));
    glass.setColorAt(1.0, QColor(QStringLiteral("#07090C")));
    p.setPen(Qt::NoPen);
    p.setBrush(glass);
    p.drawEllipse(center, radius, radius);

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(m_theme.seam, 2));
    p.drawEllipse(center, radius, radius);

    QColor innerRim = m_theme.accent;
    innerRim.setAlpha(70);
    p.setPen(QPen(innerRim, 1));
    p.drawEllipse(center, radius - 6, radius - 6);

    p.setPen(QPen(m_theme.seam, 2));
    for (int i = 0; i < 8; ++i)
    {
        p.save();
        p.translate(center);
        p.rotate(i * 45.0);
        p.drawLine(QPointF(0, -(radius - 4)), QPointF(0, -(radius - 10)));
        p.restore();
    }

    QFont labelFont = font();
    labelFont.setPointSize(7);
    labelFont.setCapitalization(QFont::AllUppercase);
    p.setFont(labelFont);
    p.setPen(m_theme.muted);
    p.drawText(rect(), Qt::AlignCenter, QStringLiteral("PORTHOLE"));
}

SonarWidget::SonarWidget(const Theme & theme, QWidget * parent)
    : QWidget(parent), Visualizer(Visualizer::Freq), m_theme(theme)
{
    Visualizer::compute_log_xscale(m_xscale, kBands);
}

SonarWidget::~SonarWidget()
{
    if (m_visEnabled)
        aud_visualizer_remove(this);
}

void SonarWidget::setVisualizerEnabled(bool enabled)
{
    if (enabled == m_visEnabled)
        return;
    m_visEnabled = enabled;
    if (enabled)
        aud_visualizer_add(this);
    else
    {
        aud_visualizer_remove(this);
        clear();
    }
    update();
}

void SonarWidget::clear()
{
    std::fill(m_levels, m_levels + kBands, 0.f);
    std::fill(m_peaks, m_peaks + kBands, 0.f);
    update();
}

void SonarWidget::render_freq(const float * freq)
{
    if (!m_visEnabled)
        return;
    for (int i = 0; i < kBands; ++i)
    {
        float x = 40.f + compute_freq_band(freq, m_xscale, i, kBands);
        x = std::clamp(x, 0.f, 40.f);
        m_peaks[i] = std::max(x, m_peaks[i] - 1.5f);
        m_levels[i] = x;
    }
    update();
}

void SonarWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal w = width();
    const qreal h = height();
    const QPointF center(w / 2.0, h / 2.0);
    const qreal radius = qMin(w, h) / 2.0 - 2;

    static const int alphas[4] = {60, 45, 30, 20};
    static const int radii[4] = {24, 48, 72, 88};
    p.setBrush(Qt::NoBrush);
    for (int i = 0; i < 4; ++i)
    {
        const QColor ring(m_theme.teal.red(), m_theme.teal.green(),
                          m_theme.teal.blue(), alphas[i]);
        p.setPen(QPen(ring, 1));
        p.drawEllipse(center, radii[i], radii[i]);
    }

    p.setPen(QPen(m_theme.seam, 1));
    for (int i = 0; i < 12; ++i)
    {
        p.save();
        p.translate(center);
        p.rotate(i * 30.0);
        p.drawLine(QPointF(0, -84), QPointF(0, -88));
        p.restore();
    }

    QColor sweep = m_theme.teal;
    sweep.setAlpha(120);
    p.setPen(QPen(sweep, 1.5));
    p.save();
    p.translate(center);
    p.rotate(-35.0);
    p.drawLine(QPointF(0, 0), QPointF(0, -88));
    p.restore();

    p.setPen(Qt::NoPen);
    p.setBrush(m_theme.teal);
    p.drawEllipse(center, 3.0, 3.0);

    if (m_visEnabled)
    {
        const qreal r0 = radius * 0.52;
        const qreal start = qDegreesToRadians(210.0);
        const qreal span = qDegreesToRadians(120.0);
        for (int i = 0; i < kBands; ++i)
        {
            const qreal level = std::clamp(m_levels[i], 0.f, 40.f);
            const qreal angle = start + span * (i + 0.5) / kBands;
            const qreal dx = std::cos(angle);
            const qreal dy = std::sin(angle);
            const qreal r1 = r0 + radius * 0.36 * level / 40.0;

            QColor bar = m_theme.teal;
            bar.setAlpha(70 + static_cast<int>(150 * level / 40.0));
            p.setPen(QPen(bar, 2));
            p.drawLine(QPointF(center.x() + r0 * dx, center.y() + r0 * dy),
                       QPointF(center.x() + r1 * dx, center.y() + r1 * dy));

            const qreal peak = std::clamp(m_peaks[i], 0.f, 40.f);
            const qreal rp = r0 + radius * 0.36 * peak / 40.0 + 2.0;
            QColor dot = m_theme.hero;
            dot.setAlpha(180);
            p.setPen(Qt::NoPen);
            p.setBrush(dot);
            p.drawEllipse(
                QPointF(center.x() + rp * dx, center.y() + rp * dy), 1.0, 1.0);
        }
    }

    QFont labelFont = font();
    labelFont.setPointSize(7);
    labelFont.setCapitalization(QFont::AllUppercase);
    p.setFont(labelFont);
    p.setPen(m_theme.muted);
    p.drawText(rect().adjusted(8, 0, -8, -4),
               Qt::AlignLeft | Qt::AlignBottom, QStringLiteral("SONAR"));
}
