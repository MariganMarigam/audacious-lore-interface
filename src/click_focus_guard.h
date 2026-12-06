#pragma once

#include <QAbstractButton>
#include <QEvent>
#include <QObject>
#include <QTimer>

class ClickFocusGuard final : public QObject
{
public:
    explicit ClickFocusGuard(QAbstractButton * button)
        : QObject(button), m_button(button)
    {
        button->installEventFilter(this);
    }

    bool eventFilter(QObject * object, QEvent * event) override
    {
        if (event->type() == QEvent::MouseButtonPress)
        {
            QTimer::singleShot(1500, m_button,
                               [b = m_button] { b->clearFocus(); });
        }
        return QObject::eventFilter(object, event);
    }

private:
    QAbstractButton * m_button;
};
