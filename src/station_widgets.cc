/*
 * station_widgets.cc - painted station surface widgets
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#include "station_widgets.h"

#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRadialGradient>
#include <QtMath>
#include <algorithm>
#include <cmath>
#include <cstring>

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
    : QWidget(parent), Visualizer(Visualizer::MonoPCM), m_theme(theme)
{
    m_idleTimer = new QTimer(this);
    m_idleTimer->setInterval(40);
    connect(m_idleTimer, &QTimer::timeout, this, [this] {
        m_phase += 0.06;
        if (m_phase > 6.2831853)
            m_phase -= 6.2831853;
        update();
    });
}

PortholeWidget::~PortholeWidget()
{
    if (m_visActive)
        aud_visualizer_remove(this);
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

    if (!m_art.isNull())
    {
        QPainterPath clip;
        clip.addEllipse(center, radius * 0.64, radius * 0.64);
        p.save();
        p.setClipPath(clip);
        const int d = int(radius * 1.28);
        const QPixmap scaled = m_art.scaled(d, d, Qt::KeepAspectRatioByExpanding,
                                           Qt::SmoothTransformation);
        p.drawPixmap(QPointF(center.x() - scaled.width() / 2.0,
                             center.y() - scaled.height() / 2.0), scaled);
        p.restore();
    }
    else
    {
        // "noname album" placeholder: dark disc with grooves, a centered
        // music-note glyph, and a small caption. Drawn before the waveform
        // ring so the ring stays on top.
        const qreal discR = radius * 0.64;

        QRadialGradient disc(center, discR);
        disc.setColorAt(0.0, QColor(QStringLiteral("#101A20")));
        disc.setColorAt(0.58, QColor(QStringLiteral("#0A1116")));
        disc.setColorAt(1.0, QColor(QStringLiteral("#06090C")));
        p.setPen(Qt::NoPen);
        p.setBrush(disc);
        p.drawEllipse(center, discR, discR);

        QColor groove = m_theme.seam;
        groove.setAlpha(70);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(groove, 1));
        for (int i = 1; i <= 3; ++i)
        {
            const qreal gr = discR * (0.38 + 0.18 * i);
            p.drawEllipse(center, gr, gr);
        }

        QColor discRim = m_theme.seam;
        discRim.setAlpha(120);
        p.setPen(QPen(discRim, 1));
        p.drawEllipse(center, discR, discR);

        QColor glyph = m_theme.muted;
        glyph.setAlpha(200);
        const qreal s = discR;
        p.save();
        p.translate(center);
        p.setPen(QPen(glyph, qMax(1.5, s * 0.055), Qt::SolidLine,
                      Qt::RoundCap));
        p.drawLine(QPointF(s * 0.16, -s * 0.30), QPointF(s * 0.16, s * 0.28));
        p.drawLine(QPointF(s * 0.16, -s * 0.30), QPointF(s * 0.46, -s * 0.42));
        p.setPen(Qt::NoPen);
        p.setBrush(glyph);
        p.drawEllipse(QPointF(s * 0.04, s * 0.30), s * 0.14, s * 0.10);
        p.drawEllipse(QPointF(s * 0.34, s * 0.20), s * 0.14, s * 0.10);
        p.restore();

        QFont caption = p.font();
        caption.setPointSizeF(7.5);
        caption.setBold(true);
        caption.setLetterSpacing(QFont::AbsoluteSpacing, 1.5);
        p.setFont(caption);
        p.setPen(m_theme.muted);
        p.drawText(QRectF(center.x() - discR, center.y() + discR * 0.52,
                          discR * 2.0, discR * 0.34),
                   Qt::AlignCenter, QStringLiteral("NO ART"));
    }

    const int r = m_pcmRead.load(std::memory_order_acquire);
    const float * samples = m_pcm[r];
    const qreal rBase = radius * 0.82;
    QPainterPath wave;
    for (int i = 0; i < kHalf; ++i)
    {
        const float v = std::clamp(samples[i * 2], -1.0f, 1.0f);
        const qreal ang = -1.5707963 + 6.2831853 * i / kHalf;
        const qreal rr = rBase + v * radius * 0.10;
        const QPointF pt(center.x() + rr * std::cos(ang),
                         center.y() + rr * std::sin(ang));
        i == 0 ? wave.moveTo(pt) : wave.lineTo(pt);
    }
    wave.closeSubpath();
    QColor pen = m_theme.teal;
    pen.setAlpha(m_visActive ? 220 : 120);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(pen, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(wave);

    if (!m_playing)
    {
        const qreal pr = rBase + std::sin(m_phase) * radius * 0.04;
        QColor pulse = m_theme.accent;
        pulse.setAlpha(int(55 + 35 * (0.5 + 0.5 * std::sin(m_phase))));
        p.setPen(QPen(pulse, 1.5));
        p.drawEllipse(center, pr, pr);
    }
}

void PortholeWidget::setPlaying(bool playing)
{
    m_playing = playing;
    if (!m_idleTimer)
        return;
    if (playing || !isVisible())
        m_idleTimer->stop();
    else if (!m_idleTimer->isActive())
        m_idleTimer->start();
}

void PortholeWidget::setVisualizerEnabled(bool enabled)
{
    m_userEnabled = enabled;
    applyVis();
    update();
}

void PortholeWidget::applyVis()
{
    const bool want = m_userEnabled && isVisible();
    if (want == m_visActive)
        return;
    m_visActive = want;
    if (want)
        aud_visualizer_add(this);
    else
    {
        aud_visualizer_remove(this);
        clear();
    }
}

void PortholeWidget::showEvent(QShowEvent * e)
{
    QWidget::showEvent(e);
    applyVis();
    if (!m_playing)
        m_idleTimer->start();
}

void PortholeWidget::hideEvent(QHideEvent * e)
{
    QWidget::hideEvent(e);
    applyVis();
    m_idleTimer->stop();
}

void PortholeWidget::clear()
{
    for (int b = 0; b < 2; ++b)
        std::fill(m_pcm[b], m_pcm[b] + kPcm, 0.0f);
    update();
}

void PortholeWidget::render_mono_pcm(const float * pcm)
{
    const int w = 1 - m_pcmRead.load(std::memory_order_relaxed);
    std::memcpy(m_pcm[w], pcm, sizeof(float) * kPcm);
    m_pcmRead.store(w, std::memory_order_release);
    update();
}

SonarWidget::SonarWidget(const Theme & theme, QWidget * parent)
    : QWidget(parent), Visualizer(Visualizer::Freq), m_theme(theme)
{
    Visualizer::compute_log_xscale(m_xscale, kBands);
}

SonarWidget::~SonarWidget()
{
    if (m_visActive)
        aud_visualizer_remove(this);
}

void SonarWidget::setVisualizerEnabled(bool enabled)
{
    m_userEnabled = enabled;
    applyVis();
    update();
}

void SonarWidget::applyVis()
{
    const bool want = m_userEnabled && isVisible();
    if (want == m_visActive)
        return;
    m_visActive = want;
    if (want)
        aud_visualizer_add(this);
    else
    {
        aud_visualizer_remove(this);
        clear();
    }
}

void SonarWidget::showEvent(QShowEvent * e)
{
    QWidget::showEvent(e);
    applyVis();
}

void SonarWidget::hideEvent(QHideEvent * e)
{
    QWidget::hideEvent(e);
    applyVis();
}

void SonarWidget::clear()
{
    std::fill(m_levels, m_levels + kBands, 0.f);
    std::fill(m_peaks, m_peaks + kBands, 0.f);
    update();
}

void SonarWidget::render_freq(const float * freq)
{
    if (!m_visActive)
        return;
    for (int i = 0; i < kBands; ++i)
    {
        float v = 40.f + compute_freq_band(freq, m_xscale, i, kBands);
        v = std::clamp(v, 0.f, 40.f);
        m_levels[i] = v;
        m_peaks[i] = std::max(v, m_peaks[i] - 1.5f);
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

    static const qreal ringF[4] = {0.30, 0.55, 0.80, 0.97};
    static const int alphas[4] = {60, 45, 30, 20};
    p.setBrush(Qt::NoBrush);
    for (int i = 0; i < 4; ++i)
    {
        const QColor ring(m_theme.teal.red(), m_theme.teal.green(),
                          m_theme.teal.blue(), alphas[i]);
        p.setPen(QPen(ring, 1));
        p.drawEllipse(center, radius * ringF[i], radius * ringF[i]);
    }
    p.setPen(QPen(m_theme.seam, 1));
    for (int i = 0; i < 24; ++i)
    {
        p.save();
        p.translate(center);
        p.rotate(i * 15.0);
        p.drawLine(QPointF(0, -radius * 0.95), QPointF(0, -radius));
        p.restore();
    }

    p.setPen(Qt::NoPen);
    p.setBrush(m_theme.teal);
    p.drawEllipse(center, 3.0, 3.0);

    if (m_visActive)
    {
        constexpr int kDrawBars = 64;
        const qreal r0 = radius * 0.28;
        for (int k = 0; k < kDrawBars; ++k)
        {
            const int band = k;
            const qreal level = std::clamp(m_levels[band], 0.f, 40.f) / 40.0;
            const qreal peak = std::clamp(m_peaks[band], 0.f, 40.f) / 40.0;
            const qreal angle = -1.5707963 + 6.2831853 * (k + 0.5) / kDrawBars;
            const qreal dx = std::cos(angle);
            const qreal dy = std::sin(angle);
            const qreal r1 = r0 + radius * 0.66 * level;

            QColor bar = m_theme.teal;
            bar.setAlpha(70 + int(150 * level));
            p.setPen(QPen(bar, qMax(1.5, radius * 0.012)));
            p.drawLine(QPointF(center.x() + r0 * dx, center.y() + r0 * dy),
                       QPointF(center.x() + r1 * dx, center.y() + r1 * dy));

            const qreal rp = r0 + radius * 0.66 * peak + 2.0;
            QColor dot = m_theme.hero;
            dot.setAlpha(180);
            p.setPen(Qt::NoPen);
            p.setBrush(dot);
            p.drawEllipse(QPointF(center.x() + rp * dx, center.y() + rp * dy),
                          1.0, 1.0);
        }
    }
    p.setPen(Qt::NoPen);
    p.setBrush(m_theme.teal);
    p.drawEllipse(center, 3.0, 3.0);

    QFont labelFont = font();
    labelFont.setPointSize(7);
    labelFont.setCapitalization(QFont::AllUppercase);
    p.setFont(labelFont);
    p.setPen(m_theme.muted);
    p.drawText(rect().adjusted(8, 0, -8, -4),
               Qt::AlignLeft | Qt::AlignBottom, QStringLiteral("SONAR"));
}
