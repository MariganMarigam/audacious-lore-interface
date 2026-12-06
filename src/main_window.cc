/*
 * main_window.cc - main window for the Lore Audacious interface
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#include "main_window.h"

#include "click_focus_guard.h"
#include "station_widgets.h"
#include "theme.h"
#include "watch_log.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDockWidget>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QPolygon>
#include <QProxyStyle>
#include <QResizeEvent>
#include <QScreen>
#include <QSettings>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <cstring>
#include <functional>

#include <libaudcore/audstrings.h>
#include <libaudcore/drct.h>
#include <libaudcore/i18n.h>
#include <libaudcore/interface.h>
#include <libaudcore/playlist.h>
#include <libaudcore/plugins.h>
#include <libaudcore/runtime.h>
#include <libaudqt/libaudqt.h>
#include <libaudqt/menu.h>

class ElidedLabel final : public QLabel
{
public:
    explicit ElidedLabel(QWidget * parent = nullptr) : QLabel(parent)
    {
        setTextFormat(Qt::PlainText);
        setMinimumWidth(0);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        m_timer = new QTimer(this);
        m_timer->setInterval(30);
        connect(m_timer, &QTimer::timeout, this, [this] { tick(); });
    }

    void setFullText(const QString & text)
    {
        m_full = text;
        setToolTip(text);
        m_offset = 0;
        m_dir = 1;
        m_pause = 0;
        updateMarquee();
        update();
    }

    QString fullText() const { return m_full; }

protected:
    void paintEvent(QPaintEvent *) override
    {
        if (m_full.isEmpty())
            return;
        QPainter painter(this);
        painter.setFont(font());
        painter.setPen(palette().color(QPalette::WindowText));
        painter.setClipRect(contentsRect());
        const QRect r(contentsRect().left() - m_offset, contentsRect().top(),
                      m_textW, contentsRect().height());
        painter.drawText(r, Qt::AlignLeft | Qt::AlignVCenter, m_full);
    }

    void resizeEvent(QResizeEvent * event) override
    {
        updateMarquee();
        QLabel::resizeEvent(event);
    }

    void showEvent(QShowEvent * event) override
    {
        updateMarquee();
        QLabel::showEvent(event);
    }

    void hideEvent(QHideEvent * event) override
    {
        m_timer->stop();
        m_offset = 0;
        m_dir = 1;
        m_pause = 0;
        QLabel::hideEvent(event);
    }

    void changeEvent(QEvent * event) override
    {
        if (event->type() == QEvent::FontChange
            || event->type() == QEvent::StyleChange)
            updateMarquee();
        QLabel::changeEvent(event);
    }

private:
    void updateMarquee()
    {
        m_textW = fontMetrics().horizontalAdvance(m_full);
        m_maxOffset = std::max(0, m_textW - contentsRect().width());
        if (m_maxOffset <= 0 || !isVisible())
        {
            m_timer->stop();
            m_offset = 0;
        }
        else if (!m_timer->isActive())
        {
            m_timer->start();
        }
    }

    void tick()
    {
        if (m_pause > 0)
        {
            --m_pause;
            return;
        }
        m_offset += m_dir;
        if (m_offset >= m_maxOffset)
        {
            m_offset = m_maxOffset;
            m_dir = -1;
            m_pause = 30;
        }
        else if (m_offset <= 0)
        {
            m_offset = 0;
            m_dir = 1;
            m_pause = 30;
        }
        update();
    }

    QString m_full;
    QTimer * m_timer = nullptr;
    int m_offset = 0;
    int m_dir = 1;
    int m_pause = 0;
    int m_textW = 0;
    int m_maxOffset = 0;
};

class StatusIndicator final : public QWidget
{
public:
    enum class State { Standby, Playing, Paused, Loading };

    explicit StatusIndicator(const Theme & theme, QWidget * parent = nullptr)
        : QWidget(parent), m_theme(theme)
    {
        setFixedSize(18, 18);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setAutoFillBackground(false);
        m_timer = new QTimer(this);
        m_timer->setInterval(80);
        QObject::connect(m_timer, &QTimer::timeout, this, [this] {
            m_angle = (m_angle + 30) % 360;
            update();
        });
        setState(State::Standby);
    }

    void setState(State state)
    {
        m_state = state;
        if (state == State::Loading)
            m_timer->start();
        else
            m_timer->stop();
        update();
        updateAccessibility();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QRectF box = rect();
        const QPointF c = box.center();
        const qreal r = qMin(box.width(), box.height()) / 2.0 - 2.5;

        switch (m_state)
        {
        case State::Playing:
        {
            p.setPen(Qt::NoPen);
            p.setBrush(m_theme.teal);
            QPolygonF triangle;
            triangle << QPointF(c.x() - r * 0.55, c.y() - r * 0.80)
                     << QPointF(c.x() - r * 0.55, c.y() + r * 0.80)
                     << QPointF(c.x() + r * 0.85, c.y());
            p.drawPolygon(triangle);
            break;
        }
        case State::Paused:
        {
            p.setPen(Qt::NoPen);
            p.setBrush(m_theme.teal);
            const qreal barWidth = r * 0.42;
            const qreal barHeight = r * 1.55;
            const qreal gap = r * 0.35;
            p.drawRoundedRect(
                QRectF(c.x() - gap - barWidth, c.y() - barHeight / 2,
                       barWidth, barHeight),
                barWidth * 0.4, barWidth * 0.4);
            p.drawRoundedRect(
                QRectF(c.x() + gap, c.y() - barHeight / 2, barWidth, barHeight),
                barWidth * 0.4, barWidth * 0.4);
            break;
        }
        case State::Loading:
        {
            p.setBrush(Qt::NoBrush);
            QColor ring = m_theme.teal;
            ring.setAlpha(55);
            p.setPen(QPen(ring, 1));
            p.drawEllipse(c, r, r);
            p.setPen(QPen(m_theme.teal, 2.0, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(QRectF(c.x() - r, c.y() - r, r * 2, r * 2),
                      m_angle * 16, 90 * 16);
            break;
        }
        case State::Standby:
        default:
        {
            QColor dim = m_theme.muted;
            dim.setAlpha(150);
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(dim, 1.5));
            p.drawEllipse(c, r * 0.78, r * 0.78);
            p.setPen(Qt::NoPen);
            p.setBrush(dim);
            p.drawEllipse(c, r * 0.30, r * 0.30);
            break;
        }
        }
    }

private:
    void updateAccessibility()
    {
        QString name;
        switch (m_state)
        {
        case State::Playing: name = QStringLiteral("PLAYING"); break;
        case State::Paused:  name = QStringLiteral("PAUSED");  break;
        case State::Loading: name = QStringLiteral("LOADING"); break;
        case State::Standby:
        default:             name = QStringLiteral("STANDBY"); break;
        }
        setAccessibleName(name);
        setToolTip(name);
    }

    Theme m_theme;
    State m_state = State::Standby;
    int m_angle = 0;
    QTimer * m_timer = nullptr;
};

static void setThemedIcon(QToolButton * button, const char * iconName,
                          const QString & fallbackText)
{
    const QIcon icon = QIcon::fromTheme(QString::fromLatin1(iconName));
    if (icon.isNull())
    {
        button->setIcon(QIcon());
        button->setText(fallbackText);
    }
    else
    {
        button->setText(QString());
        button->setIcon(icon);
    }
}

static QIcon makePlayPauseIcon(bool showPause, const QColor & glyphColor,
                               qreal dpr)
{
    const int deviceSize = qRound(22 * dpr);
    QPixmap pixmap(deviceSize, deviceSize);
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.scale(dpr, dpr);
    painter.setPen(Qt::NoPen);
    painter.setBrush(glyphColor);

    if (showPause)
    {
        painter.drawRect(QRectF(0.32 * 22, 0.22 * 22, 0.12 * 22, 0.56 * 22));
        painter.drawRect(QRectF(0.56 * 22, 0.22 * 22, 0.12 * 22, 0.56 * 22));
    }
    else
    {
        QPolygonF triangle;
        triangle << QPointF(0.30 * 22, 0.15 * 22)
                 << QPointF(0.80 * 22, 0.50 * 22)
                 << QPointF(0.30 * 22, 0.85 * 22);
        painter.drawPolygon(triangle);
    }

    return QIcon(pixmap);
}

class SeekProxyStyle : public QProxyStyle
{
public:
    SeekProxyStyle()
    {
        audqt::setup_proxy_style(this);
    }

    int styleHint(StyleHint hint, const QStyleOption * option = nullptr,
                  const QWidget * widget = nullptr,
                  QStyleHintReturn * returnData = nullptr) const override
    {
        if (hint == QStyle::SH_Slider_AbsoluteSetButtons)
            return QProxyStyle::styleHint(hint, option, widget, returnData) |
                   Qt::LeftButton;
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }
};

static QString formatTime(int ms)
{
    const int clamped = ms < 0 ? 0 : ms;
    StringBuf b = str_format_time(clamped);
    return QString::fromUtf8((const char *) b);
}

static QAction * addCommand(QMenu * menu, QWidget * owner, const QString & text,
                            const char * iconName, const QKeySequence & shortcut,
                            std::function<void()> callback)
{
    auto * a = new QAction(owner);
    a->setText(text);
    if (iconName)
        a->setIcon(QIcon::fromTheme(QString::fromLatin1(iconName)));
    if (!shortcut.isEmpty())
    {
        a->setShortcut(shortcut);
        a->setShortcutContext(Qt::WindowShortcut);
    }
    QObject::connect(a, &QAction::triggered, owner,
                     [callback = std::move(callback)] {
                         if (callback)
                             callback();
                     });
    owner->addAction(a);
    menu->addAction(a);
    return a;
}

static QAction * addToggle(QMenu * menu, QWidget * owner, const QString & text,
                           const char * iconName, const QKeySequence & shortcut,
                           bool checked, std::function<void(bool)> callback)
{
    auto * a = new QAction(owner);
    a->setText(text);
    if (iconName)
        a->setIcon(QIcon::fromTheme(QString::fromLatin1(iconName)));
    if (!shortcut.isEmpty())
    {
        a->setShortcut(shortcut);
        a->setShortcutContext(Qt::WindowShortcut);
    }
    a->setCheckable(true);
    a->setChecked(checked);
    QObject::connect(a, &QAction::toggled, owner,
                     [callback = std::move(callback)](bool on) {
                         if (callback)
                             callback(on);
                     });
    owner->addAction(a);
    menu->addAction(a);
    return a;
}

static QAction * addConfigToggle(QMenu * menu, QWidget * owner,
                                 const audqt::MenuItem & item)
{
    QAction * a = audqt::menu_action(item, "audacious", owner);
    menu->addAction(a);
    return a;
}

static const audqt::MenuItem kRepeatItem =
    audqt::MenuToggle({N_("_Repeat"), "media-playlist-repeat", "Ctrl+R"},
                      {nullptr, "repeat", "set repeat"});
static const audqt::MenuItem kShuffleItem =
    audqt::MenuToggle({N_("S_huffle"), "media-playlist-shuffle", "Ctrl+S"},
                      {nullptr, "shuffle", "set shuffle"});
static const audqt::MenuItem kAlbumShuffleItem =
    audqt::MenuToggle({N_("Shuffle by Albu_m")},
                      {nullptr, "album_shuffle", "set album_shuffle"});
static const audqt::MenuItem kNoAdvanceItem =
    audqt::MenuToggle({N_("N_o Playlist Advance"), nullptr, "Ctrl+N"},
                      {nullptr, "no_playlist_advance", "set no_playlist_advance"});
static const audqt::MenuItem kStopAfterItem =
    audqt::MenuToggle({N_("Stop A_fter This Song"), nullptr, "Ctrl+M"},
                      {nullptr, "stop_after_current_song",
                       "set stop_after_current_song"});

class LoreDockWidget final : public QDockWidget
{
public:
    LoreDockWidget(QWidget * parent, audqt::DockItem * item)
        : QDockWidget(parent), m_item(item)
    {
        setObjectName(QStringLiteral("loreDock_") +
                      QString::fromLatin1(item->id()));
        setWindowTitle(QString::fromUtf8(item->name()));
        setWindowRole(QStringLiteral("plugin-") +
                      QString::fromLatin1(item->id()));
        setWidget(item->widget());
        setContextMenuPolicy(Qt::PreventContextMenu);
        item->set_host_data(this);
    }

    void requestDestroy()
    {
        if (m_inClose)
            deleteLater();
        else
            delete this;
    }

protected:
    void closeEvent(QCloseEvent * event) override
    {
        m_inClose = true;
        m_item->user_close();
        m_inClose = false;
        event->accept();
    }

private:
    audqt::DockItem * m_item;
    bool m_inClose = false;
};

MainWindow::MainWindow(QWidget * parent)
    : QMainWindow(parent),
      m_hRepeat(this, &MainWindow::syncRepeatShuffle),
      m_hShuffle(this, &MainWindow::syncRepeatShuffle),
      m_hPlaybackReady(this, &MainWindow::refreshAlbumArt),
      m_hArtReady(this, &MainWindow::refreshAlbumArt)
{
    const Theme theme = Theme::fromSystem();

    setWindowTitle(QStringLiteral("Lore Interface"));
    setMinimumSize(550, 300);
    resize(760, 340);

    m_station = new StationSurface(theme, this);
    m_station->setMinimumHeight(300);
    setCentralWidget(m_station);

    m_watchDock = new QDockWidget(QStringLiteral("WATCH LOG"), this);
    m_watchDock->setObjectName(QStringLiteral("watchLogDock"));
    m_watchDock->setAllowedAreas(Qt::BottomDockWidgetArea);
    m_watchDock->setFeatures(QDockWidget::DockWidgetClosable |
                             QDockWidget::DockWidgetMovable |
                             QDockWidget::DockWidgetFloatable);
    addDockWidget(Qt::BottomDockWidgetArea, m_watchDock);
    m_watchDock->installEventFilter(this);

    m_watchLog = new WatchLogWidget(theme, m_watchDock);
    m_watchLog->setOnSelectionChanged([this] { m_bridge.refreshNow(); });
    m_watchLog->setOnCloseRequested([this] { setWatchLogVisible(false); });
    m_watchLog->setMinimumHeight(120);
    m_watchDock->setWidget(m_watchLog);
    m_watchDock->hide();

    auto * root = new QVBoxLayout(m_station);
    root->setContentsMargins(18, 14, 18, 12);
    root->setSpacing(8);

    auto * topBar = new QWidget(m_station);
    topBar->setFixedHeight(26);

    auto * stationMark =
        new QLabel(QStringLiteral("LEVIATHAN // DECK 01"), topBar);
    stationMark->setObjectName(QStringLiteral("stationMark"));

    m_status = new StatusIndicator(theme, topBar);

    m_logButton = new QToolButton(topBar);
    m_logButton->setObjectName(QStringLiteral("logButton"));
    m_logButton->setText(QStringLiteral("PL"));
    m_logButton->setCheckable(true);
    m_logButton->setFixedSize(48, 22);
    m_logButton->setAccessibleName(QStringLiteral("Show or hide the playlist"));
    m_logButton->setToolTip(QStringLiteral("Show or hide the playlist"));

    m_systemButton = new QToolButton(topBar);
    m_systemButton->setObjectName(QStringLiteral("systemButton"));
    m_systemButton->setText(QStringLiteral("SYSTEM"));
    m_systemButton->setPopupMode(QToolButton::InstantPopup);
    m_systemButton->setFixedSize(76, 22);
    m_systemButton->setAccessibleName(QStringLiteral("System menu"));
    m_systemButton->setToolTip(QStringLiteral("System menu"));

    auto * topLayout = new QGridLayout(topBar);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setHorizontalSpacing(8);
    topLayout->setColumnStretch(0, 1);
    topLayout->setColumnStretch(1, 1);
    topLayout->setColumnStretch(2, 1);

    auto * rightGroup = new QWidget(topBar);
    auto * rightLayout = new QHBoxLayout(rightGroup);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(8);
    rightLayout->addWidget(m_logButton);
    rightLayout->addWidget(m_status);

    topLayout->addWidget(m_systemButton, 0, 0, Qt::AlignLeft | Qt::AlignVCenter);
    topLayout->addWidget(stationMark,    0, 1, Qt::AlignCenter);
    topLayout->addWidget(rightGroup,     0, 2, Qt::AlignRight | Qt::AlignVCenter);
    root->addWidget(topBar);

    m_centerRow = new QWidget(m_station);
    m_centerRow->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto * centerLayout = new QHBoxLayout(m_centerRow);
    centerLayout->setContentsMargins(0, 0, 0, 0);
    centerLayout->setSpacing(24);

    m_porthole = new PortholeWidget(theme, m_centerRow);
    m_porthole->setMinimumSize(90, 90);
    centerLayout->addWidget(m_porthole);

    auto * centerColumn = new QWidget(m_centerRow);
    auto * columnLayout = new QVBoxLayout(centerColumn);
    columnLayout->setContentsMargins(0, 0, 0, 0);
    columnLayout->setSpacing(6);
    columnLayout->setAlignment(Qt::AlignVCenter);

    m_artist = new ElidedLabel(centerColumn);
    m_artist->setObjectName(QStringLiteral("trackArtist"));
    m_artist->setFixedHeight(26);
    m_title = new ElidedLabel(centerColumn);
    m_title->setObjectName(QStringLiteral("trackTitle"));
    m_title->setFixedHeight(46);
    columnLayout->addWidget(m_artist);
    columnLayout->addWidget(m_title);

    auto * spacer = new QWidget(centerColumn);
    spacer->setFixedHeight(4);
    columnLayout->addWidget(spacer);

    auto * seekRow = new QWidget(centerColumn);
    auto * seekLayout = new QHBoxLayout(seekRow);
    seekLayout->setContentsMargins(0, 0, 0, 0);
    seekLayout->setSpacing(10);

    m_seek = new QSlider(Qt::Horizontal, seekRow);
    m_seek->setObjectName(QStringLiteral("seekSlider"));
    m_seek->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_timeLabel = new QLabel(seekRow);
    m_timeLabel->setObjectName(QStringLiteral("timeLabel"));
    m_timeLabel->setFixedWidth(128);
    m_timeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    seekLayout->addWidget(m_seek);
    seekLayout->addWidget(m_timeLabel);
    columnLayout->addWidget(seekRow);

    centerLayout->addWidget(centerColumn, 1);

    m_sonar = new SonarWidget(theme, m_centerRow);
    m_sonar->setMinimumSize(90, 90);
    centerLayout->addWidget(m_sonar);

    root->addWidget(m_centerRow, 1);

    auto * transportBar = new QWidget(m_station);
    transportBar->setFixedHeight(52);
    auto * transportLayout = new QHBoxLayout(transportBar);
    transportLayout->setContentsMargins(0, 0, 0, 0);
    transportLayout->setSpacing(0);

    m_deckLabel = new QLabel(QStringLiteral("HYDROPHONE // CH 01"),
                             transportBar);
    m_deckLabel->setObjectName(QStringLiteral("deckLabel"));
    m_deckLabel->setFixedWidth(220);
    transportLayout->addWidget(m_deckLabel);
    transportLayout->addStretch();

    auto * cluster = new QWidget(transportBar);
    auto * clusterLayout = new QHBoxLayout(cluster);
    clusterLayout->setContentsMargins(0, 0, 0, 0);
    clusterLayout->setSpacing(8);

    m_prev = new QToolButton(cluster);
    m_prev->setObjectName(QStringLiteral("transportButton"));
    m_playPause = new QToolButton(cluster);
    m_playPause->setObjectName(QStringLiteral("transportPrimary"));
    m_stop = new QToolButton(cluster);
    m_stop->setObjectName(QStringLiteral("transportButton"));
    m_next = new QToolButton(cluster);
    m_next->setObjectName(QStringLiteral("transportButton"));

    m_repeat = new QToolButton(cluster);
    m_shuffle = new QToolButton(cluster);
    for (QToolButton * b : {m_repeat, m_shuffle})
    {
        b->setObjectName(QStringLiteral("transportToggle"));
        b->setCheckable(true);
        b->setFocusPolicy(Qt::StrongFocus);
        b->setIconSize(QSize(16, 16));
    }
    setThemedIcon(m_repeat, "media-playlist-repeat", QStringLiteral("REP"));
    setThemedIcon(m_shuffle, "media-playlist-shuffle", QStringLiteral("SHU"));
    m_repeat->setToolTip(QStringLiteral("Repeat"));
    m_repeat->setAccessibleName(QStringLiteral("Toggle repeat"));
    m_shuffle->setToolTip(QStringLiteral("Shuffle"));
    m_shuffle->setAccessibleName(QStringLiteral("Toggle shuffle"));

    auto configureTransportButton = [](QToolButton * button,
                                       const char * iconName,
                                       const QString & fallbackText,
                                       const QString & accessibleName,
                                       const QString & toolTip) {
        button->setAutoRaise(false);
        button->setFocusPolicy(Qt::StrongFocus);
        button->setIconSize(QSize(18, 18));
        button->setAccessibleName(accessibleName);
        button->setToolTip(toolTip);
        setThemedIcon(button, iconName, fallbackText);
    };

    configureTransportButton(m_prev, "media-skip-backward", QStringLiteral("|<"),
                             QStringLiteral("Previous track"),
                             QStringLiteral("Previous track"));
    configureTransportButton(m_stop, "media-playback-stop", QStringLiteral("[]"),
                             QStringLiteral("Stop"), QStringLiteral("Stop"));
    configureTransportButton(m_next, "media-skip-forward", QStringLiteral(">"),
                             QStringLiteral("Next track"),
                             QStringLiteral("Next track"));

    m_playPause->setAutoRaise(false);
    m_playPause->setIconSize(QSize(22, 22));
    m_playPause->setAccessibleName(QStringLiteral("Play or pause"));
    m_playPause->setIcon(makePlayPauseIcon(false,
                                          QColor(QStringLiteral("#051014")),
                                          m_playPause->devicePixelRatioF()));

    clusterLayout->addWidget(m_prev);
    clusterLayout->addWidget(m_playPause);
    clusterLayout->addWidget(m_stop);
    clusterLayout->addWidget(m_next);
    clusterLayout->addSpacing(6);
    clusterLayout->addWidget(m_repeat);
    clusterLayout->addWidget(m_shuffle);
    transportLayout->addWidget(cluster);
    transportLayout->addStretch();

    auto * volumeGroup = new QWidget(transportBar);
    volumeGroup->setFixedWidth(220);
    auto * volumeLayout = new QHBoxLayout(volumeGroup);
    volumeLayout->setContentsMargins(0, 0, 0, 0);
    volumeLayout->setSpacing(8);

    m_mute = new QToolButton(volumeGroup);
    m_mute->setObjectName(QStringLiteral("volumeButton"));
    m_volume = new QSlider(Qt::Horizontal, volumeGroup);
    m_volume->setObjectName(QStringLiteral("volumeSlider"));
    m_volume->setFixedWidth(110);
    m_volumeLabel = new QLabel(volumeGroup);
    m_volumeLabel->setObjectName(QStringLiteral("volumeLabel"));
    m_volumeLabel->setFixedWidth(34);
    m_volumeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_volume->setRange(0, 100);
    m_volume->setPageStep(5);
    m_volume->setSingleStep(1);
    m_volume->setFixedWidth(110);
    m_volume->setToolTip(QStringLiteral("Volume"));
    m_mute->setAccessibleName(QStringLiteral("Mute or unmute"));

    volumeLayout->addWidget(m_mute);
    volumeLayout->addWidget(m_volume);
    volumeLayout->addWidget(m_volumeLabel);
    transportLayout->addWidget(volumeGroup);

    root->addWidget(transportBar);

    m_station->installEventFilter(this);

    auto applyHeaderFont = [](QLabel * label) {
        QFont headerFont = label->font();
        headerFont.setCapitalization(QFont::AllUppercase);
        headerFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.5);
        headerFont.setBold(true);
        label->setFont(headerFont);
    };
    applyHeaderFont(stationMark);
    applyHeaderFont(m_deckLabel);

    auto * seekStyle = new SeekProxyStyle;
    seekStyle->setParent(m_seek);
    m_seek->setStyle(seekStyle);
    m_seek->setFocusPolicy(Qt::NoFocus);

    auto * volumeStyle = new SeekProxyStyle;
    volumeStyle->setParent(m_volume);
    m_volume->setStyle(volumeStyle);
    m_volume->setFocusPolicy(Qt::NoFocus);

    m_bridge.setCallbacks(
        [this](const TrackSnapshot & s) { refreshTrack(s); },
        [this](const TrackSnapshot & s) { refreshState(s); },
        [this](int time, int length) { refreshPosition(time, length); },
        [this](int volume, bool muted) { refreshVolume(volume, muted); });
    m_bridge.refreshNow();

    connect(m_prev, &QToolButton::clicked, this,
            [this] { m_bridge.previous(); });
    connect(m_playPause, &QToolButton::clicked, this,
            [this] { m_bridge.playPause(); });
    connect(m_stop, &QToolButton::clicked, this,
            [this] { m_bridge.stopPlayback(); });
    connect(m_next, &QToolButton::clicked, this,
            [this] { m_bridge.next(); });

    m_hPlaybackReady.connect("playback ready");
    m_hArtReady.connect("art ready");
    refreshAlbumArt();

    connect(m_repeat, &QToolButton::clicked, this, [this] {
        aud_set_bool("repeat", m_repeat->isChecked());
    });
    connect(m_shuffle, &QToolButton::clicked, this, [this] {
        aud_set_bool("shuffle", m_shuffle->isChecked());
    });
    syncRepeatShuffle();
    m_hRepeat.connect("set repeat");
    m_hShuffle.connect("set shuffle");

    connect(m_seek, &QSlider::sliderPressed, this,
            &MainWindow::onSeekPressed);
    connect(m_seek, &QSlider::sliderMoved, this, &MainWindow::onSeekMoved);
    connect(m_seek, &QSlider::sliderReleased, this,
            &MainWindow::onSeekReleased);

    connect(m_volume, &QSlider::valueChanged, this,
            &MainWindow::onVolumeChanged);
    connect(m_mute, &QToolButton::clicked, this, &MainWindow::onMuteClicked);
    connect(m_volume, &QSlider::sliderReleased, this,
            [this] { m_bridge.refreshNow(); });

    connect(m_logButton, &QToolButton::toggled, this,
            [this](bool on) { setWatchLogVisible(on); });
    connect(m_watchDock, &QDockWidget::visibilityChanged, this,
            [this](bool) {
                const bool on = !m_watchDock->isHidden();
                if (m_logButton->isChecked() != on)
                {
                    const QSignalBlocker blocker(m_logButton);
                    m_logButton->setChecked(on);
                }
                refreshShellState();
            });

    setStyleSheet(theme.styleSheet());
    buildSystemMenu();
    audqt::register_dock_host(this);
    m_dockHostRegistered = true;
    restoreSettings();

    for (auto * button : findChildren<QAbstractButton *>())
        new ClickFocusGuard(button);
}

MainWindow::~MainWindow()
{
    saveSettings();
    m_shuttingDown = true;
    if (m_dockHostRegistered)
    {
        audqt::unregister_dock_host();
        m_dockHostRegistered = false;
    }
    m_bridge.stop();
    m_bridge.setCallbacks({}, {}, {}, {});
}

void MainWindow::add_dock_item(audqt::DockItem * item)
{
    auto * w = new LoreDockWidget(this, item);

    const bool eq = !std::strcmp(item->id(), "equalizer") ||
                    !std::strcmp(item->id(), "eq_presets");
    if (!restoreDockWidget(w))
    {
        if (eq)
        {
            w->setFloating(true);
            w->resize(w->sizeHint());
        }
        else
            addDockWidget(Qt::RightDockWidgetArea, w);
    }

    w->show();
    refreshShellState();
}

void MainWindow::focus_dock_item(audqt::DockItem * item)
{
    auto * w = static_cast<LoreDockWidget *>(item->host_data());
    if (!w)
        return;
    w->show();
    if (w->isFloating())
    {
        w->raise();
        w->activateWindow();
    }
}

void MainWindow::remove_dock_item(audqt::DockItem * item)
{
    auto * w = static_cast<LoreDockWidget *>(item->host_data());
    if (w)
        w->requestDestroy();
    refreshShellState();
}

void MainWindow::setEqualizerVisible(bool visible)
{
    if (!m_dockHostRegistered)
        return;
    if (visible)
        audqt::equalizer_show();
    else
        audqt::equalizer_hide();
    refreshShellState();
}

void MainWindow::setVisualizerVisible(bool visible)
{
    m_visPreferred = visible;
    if (m_sonar)
        m_sonar->setVisualizerEnabled(visible);
    if (m_porthole)
        m_porthole->setVisualizerEnabled(visible);
    QSettings s("LoreStation", "LoreInterface");
    s.setValue("view/sonarVisualizer", visible);
    s.sync();
    refreshShellState();
}

void MainWindow::buildSystemMenu()
{
    m_systemMenu = new QMenu(this);
    m_systemMenu->setObjectName(QStringLiteral("systemMenu"));

    QAction * h =
        m_systemMenu->addAction(QStringLiteral("LEVIATHAN // SYSTEMS"));
    h->setEnabled(false);
    h->setObjectName(QStringLiteral("systemMenuHeader"));

    QMenu * file = m_systemMenu->addMenu(QStringLiteral("&File"));
    addCommand(file, this, QStringLiteral("&Open Files ..."), "document-open",
               QKeySequence(QStringLiteral("Ctrl+O")),
               [] { audqt::fileopener_show(audqt::FileMode::Open); });
    addCommand(file, this, QStringLiteral("Open F&older ..."), "document-open",
               QKeySequence(QStringLiteral("Ctrl+K")),
               [] { audqt::fileopener_show(audqt::FileMode::OpenFolder); });
    addCommand(file, this, QStringLiteral("Open &URL ..."), "folder-remote",
               QKeySequence(QStringLiteral("Ctrl+L")),
               [] { audqt::urlopener_show(true); });
    addCommand(file, this, QStringLiteral("&Add Files ..."), "list-add",
               QKeySequence(QStringLiteral("Ctrl+Shift+O")),
               [] { audqt::fileopener_show(audqt::FileMode::Add); });
    addCommand(file, this, QStringLiteral("Add F&older ..."), "list-add",
               QKeySequence(QStringLiteral("Ctrl+Shift+K")),
               [] { audqt::fileopener_show(audqt::FileMode::AddFolder); });
    addCommand(file, this, QStringLiteral("Add U&RL ..."), "folder-remote",
               QKeySequence(QStringLiteral("Ctrl+Shift+L")),
               [] { audqt::urlopener_show(false); });
    file->addSeparator();
    addCommand(file, this, QStringLiteral("&Quit"), "application-exit",
               QKeySequence(QStringLiteral("Ctrl+Q")), [] { aud_quit(); });

    QMenu * playback = m_systemMenu->addMenu(QStringLiteral("&Playback"));
    addCommand(playback, this, QStringLiteral("&Play"), "media-playback-start",
               QKeySequence(QStringLiteral("Ctrl+Return")),
               [] { aud_drct_play(); });
    addCommand(playback, this, QStringLiteral("Paus&e"), "media-playback-pause",
               QKeySequence(QStringLiteral("Ctrl+,")),
               [] { aud_drct_pause(); });
    m_playPauseAction =
        addCommand(playback, this, QStringLiteral("Play / &Pause"), nullptr,
                   QKeySequence(), [this] { m_bridge.playPause(); });
    m_playPauseAction->setCheckable(true);
    m_stopAction =
        addCommand(playback, this, QStringLiteral("&Stop"),
                   "media-playback-stop", QKeySequence(QStringLiteral("Ctrl+.")),
                   [this] { m_bridge.stopPlayback(); });
    playback->addSeparator();
    addCommand(playback, this, QStringLiteral("Pre&vious"),
               "media-skip-backward", QKeySequence(QStringLiteral("Alt+Up")),
               [this] { m_bridge.previous(); });
    addCommand(playback, this, QStringLiteral("&Next"), "media-skip-forward",
               QKeySequence(QStringLiteral("Alt+Down")),
               [this] { m_bridge.next(); });
    addCommand(playback, this, QStringLiteral("Previous &Album"), nullptr,
               QKeySequence(), [] { aud_drct_pl_prev_album(); });
    addCommand(playback, this, QStringLiteral("Next A&lbum"), nullptr,
               QKeySequence(), [] { aud_drct_pl_next_album(); });
    playback->addSeparator();
    addConfigToggle(playback, this, kRepeatItem);
    addConfigToggle(playback, this, kShuffleItem);
    addConfigToggle(playback, this, kAlbumShuffleItem);
    addConfigToggle(playback, this, kNoAdvanceItem);
    addConfigToggle(playback, this, kStopAfterItem);
    playback->addSeparator();
    addCommand(playback, this, QStringLiteral("Song &Info ..."),
               "dialog-information", QKeySequence(QStringLiteral("Ctrl+I")),
               [] { audqt::infowin_show_current(); });

    QMenu * view = m_systemMenu->addMenu(QStringLiteral("&View"));
    m_watchLogAction = addToggle(
        view, this, QStringLiteral("&Watch Log"), "view-list-details",
        QKeySequence(), m_watchDock && !m_watchDock->isHidden(),
        [this](bool on) { setWatchLogVisible(on); });
    m_eqAction = addToggle(
        view, this, QStringLiteral("&Equalizer"), "multimedia-volume-control",
        QKeySequence(QStringLiteral("Ctrl+E")),
        aud_get_bool("audqt", "equalizer_visible"),
        [this](bool on) { setEqualizerVisible(on); });
    m_visAction = addToggle(
        view, this, QStringLiteral("Sonar &Visualization"),
        "utilities-system-monitor", QKeySequence(), m_visPreferred,
        [this](bool on) { setVisualizerVisible(on); });
    addCommand(view, this, QStringLiteral("&Visualizations ..."),
               "preferences-system", QKeySequence(),
               [] { audqt::prefswin_show_plugin_page(PluginType::Vis); });

    QMenu * settings = m_systemMenu->addMenu(QStringLiteral("&Settings"));
    addCommand(settings, this, QStringLiteral("&Audacious Settings ..."),
               nullptr, QKeySequence(), [] { audqt::prefswin_show(); });
    addCommand(settings, this, QStringLiteral("&Audio Settings ..."), nullptr,
               QKeySequence(), [] {
                   audqt::prefswin_show_plugin_page(PluginType::Output);
               });
    addCommand(settings, this, QStringLiteral("&Effects ..."), nullptr,
               QKeySequence(), [] {
                   audqt::prefswin_show_plugin_page(PluginType::Effect);
               });
    addCommand(settings, this, QStringLiteral("&Plugins ..."), nullptr,
               QKeySequence(), [] {
                   audqt::prefswin_show_plugin_page(PluginType::General);
               });

    QMenu * plugins = m_systemMenu->addMenu(QStringLiteral("&Plugins"));
    auto * shared = new QAction(QStringLiteral("Plugin &Commands"), this);
    shared->setMenu(audqt::menu_get_by_id(AudMenuID::Main));
    plugins->addAction(shared);

    QMenu * help = m_systemMenu->addMenu(QStringLiteral("&Help"));
    addCommand(help, this, QStringLiteral("&About ..."), nullptr,
               QKeySequence(), [] { audqt::aboutwindow_show(); });
    addCommand(help, this, QStringLiteral("&Jump to Song ..."), nullptr,
               QKeySequence(QStringLiteral("Ctrl+J")),
               [] { audqt::songwin_show(); });
    addCommand(help, this, QStringLiteral("&Log Inspector ..."), nullptr,
               QKeySequence(), [] { audqt::log_inspector_show(); });

    m_systemButton->setMenu(m_systemMenu);
}

void MainWindow::refreshShellState()
{
    if (m_shuttingDown)
        return;

    const TrackSnapshot s = m_bridge.snapshot();

    if (m_playPauseAction)
    {
        const bool active = s.playing && !s.paused;
        const QSignalBlocker blocker(m_playPauseAction);
        m_playPauseAction->setText(active ? QStringLiteral("&Pause")
                                          : QStringLiteral("&Play"));
        m_playPauseAction->setChecked(active);
        m_playPauseAction->setIcon(QIcon::fromTheme(
            active ? QStringLiteral("media-playback-pause")
                   : QStringLiteral("media-playback-start")));
    }

    if (m_stopAction)
        m_stopAction->setEnabled(s.playing);

    if (m_watchLogAction)
    {
        const QSignalBlocker blocker(m_watchLogAction);
        m_watchLogAction->setChecked(m_watchDock && !m_watchDock->isHidden());
    }

    if (m_eqAction)
    {
        const QSignalBlocker blocker(m_eqAction);
        m_eqAction->setChecked(aud_get_bool("audqt", "equalizer_visible"));
    }

    if (m_visAction)
    {
        const QSignalBlocker blocker(m_visAction);
        m_visAction->setChecked(m_visPreferred);
    }
}

void MainWindow::restoreSettings()
{
    QSettings s("LoreStation", "LoreInterface");
    m_watchLogHeight = s.value("main/watchLogHeight", 0).toInt();
    const QByteArray geo = s.value("main/geometry").toByteArray();
    if (!geo.isEmpty())
        restoreGeometry(geo);
    const QByteArray state = s.value("main/state").toByteArray();
    if (!state.isEmpty())
        restoreState(state);
    if (m_watchDock && !m_watchDock->isHidden() && m_watchLogHeight > 0)
    {
        m_dockSizing = true;
        resizeDocks({m_watchDock},
                    {qBound(120, m_watchLogHeight, qMax(120, height() - 160))},
                    Qt::Vertical);
        QTimer::singleShot(0, this, [this] { m_dockSizing = false; });
    }
    for (auto * dock : findChildren<QDockWidget *>())
        if (dock->objectName().startsWith(QStringLiteral("loreDock_")))
            dock->show();
    // a dock may be restored floating on a monitor that no longer exists
    if (m_watchDock && m_watchDock->isFloating() &&
        QGuiApplication::screenAt(m_watchDock->frameGeometry().center()) ==
            nullptr)
    {
        const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();
        m_watchDock->move(avail.center() - m_watchDock->rect().center());
    }
    // multi-monitor sanity for the main window
    if (QGuiApplication::screenAt(frameGeometry().center()) == nullptr)
    {
        const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();
        resize(std::min(width(), avail.width()), std::min(height(), avail.height()));
        move(avail.center() - rect().center());
    }
    if (m_logButton)
    {
        const QSignalBlocker blocker(m_logButton);
        m_logButton->setChecked(m_watchDock && !m_watchDock->isHidden());
    }
    m_visPreferred = s.value("view/sonarVisualizer", true).toBool();
    refreshShellState();
}

void MainWindow::saveSettings()
{
    if (!m_watchDock)
        return;
    QSettings s("LoreStation", "LoreInterface");
    s.setValue("main/geometry", saveGeometry());
    s.setValue("main/state", saveState());   // dock geometry, visibility, floating flag
    s.setValue("main/watchLogHeight", m_watchLogHeight);
    s.setValue("view/sonarVisualizer", m_visPreferred);
    s.sync();
}

void MainWindow::setWatchLogVisible(bool visible)
{
    if (!m_watchDock)
        return;
    if (m_logButton->isChecked() != visible)
    {
        const QSignalBlocker blocker(m_logButton);
        m_logButton->setChecked(visible);
    }
    if (visible)
    {
        m_dockSizing = true;
        m_watchDock->show();
        if (height() < 300 + 120)
            resize(width(), 420);
        int target;
        if (m_watchLogHeight > 0)
            target = qBound(120, m_watchLogHeight, qMax(120, height() - 160));
        else
            target = qBound(160, int(height() * 0.6), qMax(160, height() - 160));
        resizeDocks({m_watchDock}, {target}, Qt::Vertical);
        QTimer::singleShot(0, this, [this] { m_dockSizing = false; });
        if (m_watchLog)
            m_watchLog->refreshNow();
        refreshShellState();
    }
    else
    {
        m_watchDock->hide();
        refreshShellState();
    }
}

void MainWindow::updateVisualSizes()
{
    if (!m_centerRow || !m_porthole || !m_sonar)
        return;

    const int side = std::clamp(std::min(m_centerRow->height(), width() / 5), 90, 240);

    if (m_deckLabel)
        m_deckLabel->setVisible(width() >= 800);

    if (side == m_visualSide)
        return;

    m_visualSide = side;
    refreshAlbumArt();
    m_porthole->setFixedSize(side, side);
    m_sonar->setFixedSize(side, side);
}

void MainWindow::resizeEvent(QResizeEvent * event)
{
    QMainWindow::resizeEvent(event);
    updateVisualSizes();
}

void MainWindow::showEvent(QShowEvent * event)
{
    QMainWindow::showEvent(event);
    QTimer::singleShot(0, this, [this] { updateVisualSizes(); });
}

bool MainWindow::eventFilter(QObject * object, QEvent * event)
{
    if (object == m_station && event->type() == QEvent::Resize)
        updateVisualSizes();
    if (object == m_watchDock && event->type() == QEvent::Resize)
    {
        if (!m_dockSizing && m_watchDock->isVisible() &&
            !m_watchDock->isFloating() && m_watchDock->height() > 0)
            m_watchLogHeight = m_watchDock->height();
    }
    return QMainWindow::eventFilter(object, event);
}

void MainWindow::startLiveUpdates()
{
    m_bridge.start();
    m_bridge.refreshNow();
    refreshAlbumArt();
    if (m_sonar)
        m_sonar->setVisualizerEnabled(m_visPreferred);
    if (m_porthole)
        m_porthole->setVisualizerEnabled(m_visPreferred);
    refreshShellState();
}

void MainWindow::stopLiveUpdates()
{
    m_bridge.stop();
    if (m_sonar)
        m_sonar->setVisualizerEnabled(false);
    if (m_porthole)
        m_porthole->setVisualizerEnabled(false);
    refreshShellState();
}

void MainWindow::refreshTrack(const TrackSnapshot & snapshot)
{
    m_title->setFullText(snapshot.title);
    m_artist->setFullText(snapshot.artist);
    refreshAlbumArt();
}

void MainWindow::refreshState(const TrackSnapshot & snapshot)
{
    StatusIndicator::State state = StatusIndicator::State::Standby;
    if (!snapshot.playing)
        state = StatusIndicator::State::Standby;
    else if (snapshot.paused)
        state = StatusIndicator::State::Paused;
    else if (!snapshot.ready)
        state = StatusIndicator::State::Loading;
    else
        state = StatusIndicator::State::Playing;
    m_status->setState(state);

    if (m_porthole)
        m_porthole->setPlaying(snapshot.playing && !snapshot.paused);

    const bool showPause = snapshot.playing && !snapshot.paused;
    m_playPause->setIcon(makePlayPauseIcon(showPause,
                                          QColor(QStringLiteral("#051014")),
                                          m_playPause->devicePixelRatioF()));
    m_playPause->setToolTip(showPause ? QStringLiteral("Pause")
                                      : QStringLiteral("Play"));
    m_playPause->setAccessibleName(showPause ? QStringLiteral("Pause")
                                             : QStringLiteral("Play"));

    m_stop->setEnabled(snapshot.playing);

    refreshShellState();
}

void MainWindow::refreshPosition(int timeMs, int lengthMs)
{
    if (m_dragActive)
        return;

    const bool seekable = m_bridge.isSeekable();

    if (lengthMs > 0)
    {
        m_seek->setRange(0, lengthMs);
        m_seek->setEnabled(seekable);
        if (!m_seek->isSliderDown())
            m_seek->setValue(std::clamp(timeMs, 0, lengthMs));
        m_timeLabel->setText(formatTime(timeMs) + QStringLiteral(" / ") +
                             formatTime(lengthMs));
    }
    else
    {
        m_seek->setRange(0, 0);
        m_seek->setValue(0);
        m_seek->setEnabled(false);
        m_timeLabel->setText(formatTime(timeMs) + QStringLiteral(" / --:--"));
    }
}

void MainWindow::onSeekPressed()
{
    m_dragActive = true;
    m_dragEntry = m_bridge.currentEntry();
}

void MainWindow::onSeekMoved(int value)
{
    m_timeLabel->setText(formatTime(value) + QStringLiteral(" / ") +
                         formatTime(m_bridge.snapshot().lengthMs));
}

void MainWindow::onSeekReleased()
{
    const int value = m_seek->value();
    m_dragActive = false;

    if (m_bridge.currentEntry() == m_dragEntry && m_bridge.isSeekable())
        m_bridge.seek(value);
    else
        m_bridge.refreshNow();

    m_dragEntry = -1;
}

void MainWindow::refreshVolume(int volume, bool muted)
{
    m_updatingVolume = true;

    if (!m_volume->isSliderDown())
        m_volume->setValue(volume);
    m_volumeLabel->setText(QString::number(volume) + QStringLiteral("%"));

    setThemedIcon(m_mute,
                  muted || volume == 0
                      ? "audio-volume-muted"
                      : volume < 34
                            ? "audio-volume-low"
                            : volume < 67 ? "audio-volume-medium"
                                          : "audio-volume-high",
                  QStringLiteral("VOL"));
    m_mute->setToolTip(muted ? QStringLiteral("Unmute")
                             : QStringLiteral("Mute"));

    m_updatingVolume = false;
}

void MainWindow::onVolumeChanged(int value)
{
    if (m_updatingVolume)
        return;

    m_bridge.setVolume(value);
    m_volumeLabel->setText(QString::number(value) + QStringLiteral("%"));
}

void MainWindow::onMuteClicked() { m_bridge.toggleMute(); }

void MainWindow::syncRepeatShuffle()
{
    if (!m_repeat || !m_shuffle)
        return;
    const QSignalBlocker br(m_repeat);
    const QSignalBlocker bs(m_shuffle);
    m_repeat->setChecked(aud_get_bool("repeat"));
    m_shuffle->setChecked(aud_get_bool("shuffle"));
}

void MainWindow::refreshAlbumArt()
{
    if (m_shuttingDown)
        return;

    const int side = m_visualSide > 0 ? m_visualSide : 120;

    QString filename;
    if (aud_drct_get_ready() || aud_drct_get_playing())
    {
        const String current = aud_drct_get_filename();
        if (current)
            filename = QString::fromUtf8((const char *) current);
        if (filename.isEmpty())
        {
            const Playlist pl = Playlist::playing_playlist();
            if (pl.exists() && pl.get_position() >= 0)
                filename = QString::fromUtf8(
                    (const char *) pl.entry_filename(pl.get_position()));
        }
    }
    if (filename.isEmpty())
    {
        const Playlist pl = Playlist::active_playlist();
        int idx = pl.get_focus();
        if (idx < 0)
            idx = pl.get_position();
        if (pl.exists() && idx >= 0 && idx < pl.n_entries())
            filename = QString::fromUtf8((const char *) pl.entry_filename(idx));
    }

    const QString key = filename + QLatin1Char('@') + QString::number(side);
    if (key == m_artKey && !m_albumArt.isNull())
        return;
    m_artKey = key;

    QPixmap art;
    if (!filename.isEmpty())
    {
        const QByteArray fn = filename.toUtf8();
        bool queued = false;
        const QImage img = audqt::art_request(fn.constData(), &queued);
        if (img.isNull())
        {
            // Art not cached yet: do NOT store the QIcon placeholder that
            // art_request(fn, w, h) would return. Keep m_albumArt null so the
            // "art ready" / "playback ready" hooks retry later.
            m_albumArt = QPixmap();
            if (m_porthole)
                m_porthole->setAlbumArt(QPixmap());
            if (m_station)
                m_station->setBackdrop(QPixmap());
            return;
        }
        art = audqt::art_scale(img, side, side, true);
    }

    m_albumArt = art;
    if (m_porthole)
        m_porthole->setAlbumArt(art);
    if (m_station)
        m_station->setBackdrop(art);
}

void MainWindow::closeEvent(QCloseEvent * event)
{
    saveSettings();
    stopLiveUpdates();
    event->accept();
    aud_quit();
}
