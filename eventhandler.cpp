#include "eventhandler.h"
#include <QRandomGenerator>
#include <algorithm> // Required for std::sort
#include <QJsonDocument>
#include <QJsonObject>

EventHandler::EventHandler(Session *session, QObject *parent)
    : QObject{parent}
    , m_event(new Event())
    , m_session(session)
{
    if (!m_session)
    {
        qWarning() << "[EventHandler] Warning: Initialized with a null Session pointer!";
    }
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
    // std::sort rearranges elements from earliest to latest automatically for QDate structures
    std::sort(convertedDates.begin(), convertedDates.end());

    // 3. Populate your m_event object using its setters (Now safely ordered!)
    if (!m_event) {
        m_event = new Event();
    }
    m_event->setTitle(eventName);
    m_event->setSelectedDates(convertedDates); // Model stores ordered collection
    m_event->setTimeRange(startTime, endTime);
    m_event->setCreator(currentUser);
    m_event->setTargetParticipants(1);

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
    m_event = this->joinEvent(m_inviteCode);

    if (m_event)
    {
        m_event->setTargetParticipants(m_event->targetParticipants() + 1);
        qDebug() << "Participants:"<< m_event->targetParticipants();
        emit eventJoinSuccessed(m_event);
    }
    else
    {
        emit eventJoinFailed();
    }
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
    m_event->addVotedUser(currentUser);

    qDebug() << "Voted Users:"
             << m_event->votedUserCount()
             << "/"
             << m_event->targetParticipants();

    QJsonObject obj;

    if (m_event->votedUserCount() == m_event->targetParticipants())
    {
        obj["type"] = "event_complete";
    }
    else
    {
        obj["type"] = "vote_update";
    }

    QJsonDocument doc(obj);

    m_session->getMqttHandler()->publishMessage(
        "mqtime/event",
        QString(doc.toJson(QJsonDocument::Compact))
        );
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

