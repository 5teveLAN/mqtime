#include "multiselectcalendar.h"
#include <QTextCharFormat>
#include <QDebug>
#include <QPainter>
MultiSelectCalendar::MultiSelectCalendar(QWidget *parent)
    : QCalendarWidget(parent) {
    this->setStyleSheet(
        "QCalendarWidget QAbstractItemView:enabled {"
        "  selection-background-color: transparent;"
        "  selection-color: none;"
        "}"
        "QCalendarWidget QAbstractItemView:focus {"
        "  outline: none;"
        "}"
        );
    // Connect the standard clicked signal to our test slot
    connect(this, &QCalendarWidget::clicked, this, &MultiSelectCalendar::testClick);
}

void MultiSelectCalendar::testClick(const QDate &date) {
    if (m_selectedDates.contains(date)) {
        m_selectedDates.remove(date);
    } else {
        m_selectedDates.insert(date);
    }

    this->update();

    qDebug() << "--- Currently Selected Dates ---";
    for (const QDate &storedDate : m_selectedDates) {
        qDebug() << storedDate.toString("yyyy-MM-dd");
    }
}

void MultiSelectCalendar::paintCell(QPainter *painter, const QRect &rect, QDate date) const {
    if (m_selectedDates.contains(date)) {
        // 1. If selected in our multi-select, draw a solid red background block
        painter->save();
        painter->fillRect(rect, Qt::white);
        painter->setPen(Qt::black);
        painter->drawText(rect, Qt::AlignCenter, QString::number(date.day()));
        painter->restore();
    } else {
        // 2. If deselected, but it matches Qt's active native focus date
        if (date == selectedDate()) {
            painter->save();

            // Draw standard black background to hide the default native highlight ring
            painter->fillRect(rect, Qt::black);

            // Check if the date is a weekend (6 = Saturday, 7 = Sunday)
            if (date.dayOfWeek() == 6 || date.dayOfWeek() == 7) {
                painter->setPen(Qt::red); // Keep weekend text red
            } else {
                painter->setPen(Qt::white); // Keep weekday text white
            }

            painter->drawText(rect, Qt::AlignCenter, QString::number(date.day()));
            painter->restore();
        } else {
            // 3. For all other unclicked cells, let Qt handle the rendering natively
            QCalendarWidget::paintCell(painter, rect, date);
        }
    }
}