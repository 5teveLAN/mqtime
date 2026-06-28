#ifndef EVENTHANDLER_H
#define EVENTHANDLER_H

#include <QObject>
#include <QTimer>
#include "event.h"
#include "session.h"

class Event;
class Session;
class EventHandler : public QObject
{
    Q_OBJECT
private:
    Event *m_event;
    Session *m_session;
    QString m_inviteCode;
    QTimer *m_joinTimeoutTimer; // 5-second timeout for guest join
    bool m_retainedMessageReceived; // Flag to track if retained message arrived
    QString generateInviteCode();
    Event *joinEvent(QString inviteCode);

    // JSON serialization helpers
    QByteArray serializeEventToJson() const;
    bool deserializeEventFromJson(const QByteArray &data);

public:
    explicit EventHandler(Session *session, QObject *parent = nullptr);

signals:
    // Page 2 (Host)
    void eventCreationSuccessed(QString inviteCode, Event *event);

    // Page 2 (Guest)
    void eventJoinSuccessed(QString inviteCode, Event *event);
    void eventJoinFailed();

    // Page 3
    void eventMatrixUpdated();

public slots:
    // Page 2 (Host)
    void onCreateEventSubmitted(QString eventName, QStringList dates, QTime startTime, QTime endTime);

    // Page 2 (Guest)
    void onJoinEventSubmitted(QString inviteCode);

    // Page 3
    void onTimeSelectionChanged(QStringList timeSlots);

    // MQTT
    void onMqttMessageReceived(const QString &topic, const QString &message);
    void publishEventState();
};
#endif // EVENTHANDLER_H

