#ifndef MULTISELECTCALENDAR_H
#define MULTISELECTCALENDAR_H

#include <QCalendarWidget>
#include <QDate>

class MultiSelectCalendar : public QCalendarWidget {
    Q_OBJECT
    QSet<QDate> m_selectedDates;
public:
    explicit MultiSelectCalendar(QWidget *parent = nullptr);
    virtual ~MultiSelectCalendar() = default;
    QSet<QDate> getSelectedDates() {return m_selectedDates;}

private slots:
    void testClick(const QDate &date);

protected:
    // We override this to handle all the visual rendering ourselves
    void paintCell(QPainter *painter, const QRect &rect, QDate date) const override;

};
#endif // MULTISELECTCALENDAR_H