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

PortholeWidget::PortholeWidget(const Theme & theme, QWidget * parent)
    : QWidget(parent), m_theme(theme)
{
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
    glass.setColorAt(1.0, QColor(QStringLiteral("#050A0D")));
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
    : QWidget(parent), m_theme(theme)
{
}

void SonarWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal w = width();
    const qreal h = height();
    const QPointF center(w / 2.0, h / 2.0);

    static const int alphas[4] = {60, 45, 30, 20};
    static const int radii[4] = {24, 48, 72, 88};
    p.setBrush(Qt::NoBrush);
    for (int i = 0; i < 4; ++i)
    {
        const QColor ring(m_theme.accent.red(), m_theme.accent.green(),
                          m_theme.accent.blue(), alphas[i]);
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

    QColor sweep = m_theme.accent;
    sweep.setAlpha(120);
    p.setPen(QPen(sweep, 1.5));
    p.save();
    p.translate(center);
    p.rotate(-35.0);
    p.drawLine(QPointF(0, 0), QPointF(0, -88));
    p.restore();

    p.setPen(Qt::NoPen);
    p.setBrush(m_theme.accent);
    p.drawEllipse(center, 3.0, 3.0);

    QFont labelFont = font();
    labelFont.setPointSize(7);
    labelFont.setCapitalization(QFont::AllUppercase);
    p.setFont(labelFont);
    p.setPen(m_theme.muted);
    p.drawText(rect().adjusted(8, 0, -8, -4),
               Qt::AlignLeft | Qt::AlignBottom, QStringLiteral("SONAR"));
}
