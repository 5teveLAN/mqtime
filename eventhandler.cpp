#include "eventhandler.h"
#include "mqtthandler.h"
#include "session.h"
#include <QRandomGenerator>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <algorithm> // Required for std::sort

EventHandler::EventHandler(Session *session, QObject *parent)
    : QObject{parent}
    , m_event(new Event())
    , m_session(session)
    , m_joinTimeoutTimer(new QTimer(this))
    , m_retainedMessageReceived(false)
{
    if (!m_session)
    {
        qWarning() << "[EventHandler] Warning: Initialized with a null Session pointer!";
    }

    // Configure the 5-second timeout timer for guest join flow
    m_joinTimeoutTimer->setSingleShot(true);
    connect(m_joinTimeoutTimer, &QTimer::timeout, this, [this]() {
        if (!m_retainedMessageReceived) {
            qWarning() << "[EventHandler] Timeout: No retained message received within 5s for invite code:" << m_inviteCode;
            emit eventJoinFailed();
        }
    });
}


void EventHandler::onCreateEventSubmitted(QString eventName, QStringList dates, QTime startTime, QTime endTime)
{
    // 1. Convert QStringList of dates to QList<QDate>
    QList<QDate> convertedDates;
    QString currentUser = m_session->getCurrentUser();

    for (const QString &dateStr : std::as_const(dates)) {
        QDate date = QDate::fromString(dateStr, "yyyy-MM-dd");
        if (date.isValid()) {
            convertedDates.append(date);
        }
    }

    // 2. Sort the dates chronologically using standard C++ algorithms
    std::sort(convertedDates.begin(), convertedDates.end());

    // 3. Populate your m_event object using its setters (Now safely ordered!)
    if (!m_event) {
        m_event = new Event();
    }
    m_event->setTitle(eventName);
    m_event->setSelectedDates(convertedDates); // Model stores ordered collection
    m_event->setTimeRange(startTime, endTime);
    m_event->setCreator(currentUser);

    // 4. Generate hourly TimeSlots (Will also be appended sequentially)
    for (const QDate &date : std::as_const(convertedDates))
    {
        QTime currentSlotTime = startTime;
        while (currentSlotTime < endTime)
        {
            QString slotString = QString("%1 %2")
            .arg(date.toString("yyyy-MM-dd"), currentSlotTime.toString("HH:mm"));

            m_event->addTimeSlot(slotString);
            currentSlotTime = currentSlotTime.addSecs(3600);
        }
    }

    // 5. Generate the invite code and notify the MainWindow
    m_inviteCode = this->generateInviteCode();

    emit eventCreationSuccessed(m_inviteCode, m_event);
}


void EventHandler::onJoinEventSubmitted(QString inviteCode)
{
    m_inviteCode = inviteCode;

    // Reset the retained message flag and prepare a fresh blank event
    m_retainedMessageReceived = false;

    if (!m_event) {
        m_event = new Event();
    }

    // Notify Session to set up the MQTT topic mapping and subscribe
    // (Session will call setupTopicMapping which subscribes the handler)
    // After subscribing, the broker will push the retained message if it exists.

    // Start the 5-second timeout timer to detect if no retained message arrives
    m_joinTimeoutTimer->start(5000);

    qDebug() << "[EventHandler] Waiting for retained message on invite code:" << inviteCode;
}

void EventHandler::onTimeSelectionChanged(QStringList timeSlots)
{
    if (!m_event)
    {
        qWarning() << "[EventHandler] Cannot update time selection: m_event is null.";
        return;
    }

    QString currentUser = m_session->getCurrentUser();

    // FIRST: Clear all previous data records for this user across the entire event
    m_event->clearUserVotes(currentUser);

    // SECOND: Append the fresh selection state sequentially
    for (const QString &slotTime : timeSlots)
    {
        m_event->vote(currentUser, slotTime);
    }

    qDebug() << "[EventHandler] Overwrote selection matrix successfully for user:" << currentUser;

    // Broadcast the local UI update
    emit eventMatrixUpdated();

    // Publish the updated state over MQTT so other participants receive it
    publishEventState();
}

void EventHandler::onMqttMessageReceived(const QString &topic, const QString &message)
{
    qDebug() << "[EventHandler] MQTT message on topic:" << topic;

    // Parse the JSON payload
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
    if (!doc.isObject()) {
        qWarning() << "[EventHandler] Received invalid JSON from MQTT";
        return;
    }

    QJsonObject root = doc.object();
    QString type = root.value("type").toString();

    if (type == "event_state") {
        // This is a full event state snapshot (initial sync or full update)
        QByteArray eventData = QJsonDocument(root.value("event").toObject()).toJson();
        if (deserializeEventFromJson(eventData)) {
            qDebug() << "[EventHandler] Applied full event state from MQTT";

            // If we were waiting for a retained message to complete the join flow,
            // mark it as received and emit eventJoinSuccessed
            if (!m_retainedMessageReceived) {
                m_retainedMessageReceived = true;
                m_joinTimeoutTimer->stop(); // Cancel the timeout
                qDebug() << "[EventHandler] Retained message received, join successful for invite code:" << m_inviteCode;
                emit eventJoinSuccessed(m_inviteCode, m_event);
            } else {
                // Normal runtime update from another participant
                emit eventMatrixUpdated();
            }
        }
    } else if (type == "vote_update") {
        // This is an incremental vote update from another participant
        QString user = root.value("user").toString();
        QJsonArray slotsArray = root.value("slots").toArray();

        // Clear existing votes for this user and re-apply
        m_event->clearUserVotes(user);
        for (const QJsonValue &slotVal : slotsArray) {
            m_event->vote(user, slotVal.toString());
        }

        qDebug() << "[EventHandler] Applied vote update from user:" << user;
        emit eventMatrixUpdated();
    } else {
        qWarning() << "[EventHandler] Unknown message type:" << type;
    }
}

void EventHandler::publishEventState()
{
    if (!m_session || !m_event) {
        qWarning() << "[EventHandler] Cannot publish: missing session or event";
        return;
    }

    MqttHandler *mqtt = m_session->getMqttHandler();
    if (!mqtt) {
        qWarning() << "[EventHandler] Cannot publish: MqttHandler is null";
        return;
    }

    QString topic = mqtt->getTopic();
    if (topic.isEmpty()) {
        qWarning() << "[EventHandler] Cannot publish: topic is empty";
        return;
    }

    // Publish the full event state as a retained JSON message
    QByteArray jsonData = serializeEventToJson();
    mqtt->publishMessage(topic, QString::fromUtf8(jsonData));

    qDebug() << "[EventHandler] Published full event state to topic:" << topic;
}

QByteArray EventHandler::serializeEventToJson() const
{
    if (!m_event) {
        return QByteArray("{}");
    }

    QJsonObject root;
    root["type"] = "event_state";

    QJsonObject eventObj;
    eventObj["title"] = m_event->getTitle();
    eventObj["creator"] = m_event->getCreator();
    eventObj["startTime"] = m_event->getStartTime().toString("HH:mm");
    eventObj["endTime"] = m_event->getEndTime().toString("HH:mm");

    // Serialize dates
    QJsonArray datesArray;
    for (const QDate &date : m_event->getSelectedDates()) {
        datesArray.append(date.toString("yyyy-MM-dd"));
    }
    eventObj["dates"] = datesArray;

    // Serialize participants
    QJsonArray participantsArray;
    for (const Participant &p : m_event->getParticipants()) {
        QJsonObject pObj;
        pObj["name"] = p.name();

        QJsonArray timesArray;
        for (const QString &t : p.availableTimes()) {
            timesArray.append(t);
        }
        pObj["availableTimes"] = timesArray;
        participantsArray.append(pObj);
    }
    eventObj["participants"] = participantsArray;

    // Serialize timeslots with their voters
    QJsonArray slotsArray;
    for (const TimeSlot &slot : m_event->getTimeslots()) {
        QJsonObject sObj;
        sObj["time"] = slot.getTime();

        QJsonArray votersArray;
        for (const QString &voter : slot.getVoters()) {
            votersArray.append(voter);
        }
        sObj["voters"] = votersArray;
        slotsArray.append(sObj);
    }
    eventObj["slots"] = slotsArray;

    root["event"] = eventObj;

    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

bool EventHandler::deserializeEventFromJson(const QByteArray &data)
{
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        return false;
    }

    if (!m_event) {
        m_event = new Event();
    }

    // Delegate the full reconstruction to Event::fromJson, which
    // clears and repopulates all internal lists from scratch.
    // This is critical for runtime MQTT updates: it prevents
    // duplicate vote accumulation that would occur if we just
    // called vote() on top of existing data.
    bool success = m_event->fromJson(data);

    if (success) {
        qDebug() << "[EventHandler] Deserialized event:" << m_event->getTitle();
    }
    return success;
}


QString EventHandler::generateInviteCode()
{
    const QString possibleCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
    const int codeLength = 5;
    QString inviteCode;

    // Optimization: Pre-allocate memory for 5 characters
    inviteCode.reserve(codeLength);

    for (int i = 0; i < codeLength; ++i) {
        // Generate a secure random index
        quint32 index = QRandomGenerator::global()->bounded(static_cast<quint32>(possibleCharacters.length()));
        inviteCode.append(possibleCharacters.at(index));
    }

    return inviteCode;
}

Event *EventHandler::joinEvent(QString inviteCode)
{
    return m_event;
}

