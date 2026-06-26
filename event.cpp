#include "event.h"
#include "participant.h"
#include "timeslot.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

void Event::setTitle(const QString &title)
{
    m_title = title;
}

void Event::setCreator(const QString &creator)
{
    m_creator = creator;
}

void Event::setSelectedDates(const QList<QDate> &dates)
{
    m_selectedDates = dates;
}

void Event::setTimeRange(const QTime &startTime,const QTime &endTime)
{
    m_startTime = startTime;
    m_endTime = endTime;
}

void Event::addParticipant(const QString &name)
{
    Participant participant(name);
    m_participants.append(participant);
}

void Event::addTimeSlot(const QString &time)
{
    TimeSlot slot(time);
    m_timeSlots.append(slot);
}

void Event::vote(const QString &user,const QString &time)
{
    for (Participant &participant : m_participants)
    {
        if (participant.name() == user)
        {
            participant.vote(time);
        }
    }
    for (TimeSlot &slot : m_timeSlots)
    {
        if (slot.getTime() == time)
        {
            slot.addVote(user);
        }
    }
}

void Event::clearUserVotes(const QString &user)
{
    // 1. Clear the timeslot records from the participant object
    for (Participant &participant : m_participants)
    {
        if (participant.name() == user)
        {
            participant.clearVotes();
            break; // Found the user, exit loop early
        }
    }

    // 2. Remove the user's vote from every individual TimeSlot in the event
    for (TimeSlot &slot : m_timeSlots)
    {
        slot.removeVote(user);
    }

    qDebug() << "[Event] Cleared all previous votes for user:" << user;
}

QStringList Event::getBestTimes() const
{
    QStringList bestTimes;
    int bestScore = -1;

    for(const TimeSlot &slot : m_timeSlots)
    {
        if(slot.getVoteCount() > bestScore)
        {
            bestScore = slot.getVoteCount();

            bestTimes.clear();
            bestTimes.append(slot.getTime());
        }
        else if(slot.getVoteCount() == bestScore)
        {
            bestTimes.append(slot.getTime());
        }
    }

    return bestTimes;
}
QString Event::getTitle() const
{
    return m_title;
}

QString Event::getCreator() const
{
    return m_creator;
}

QList<QDate> Event::getSelectedDates() const
{
    return m_selectedDates;
}

QTime Event::getStartTime() const
{
    return m_startTime;
}

QTime Event::getEndTime() const
{
    return m_endTime;
}

QList<Participant> Event::getParticipants() const
{
    return m_participants;
}

QList<TimeSlot> Event::getTimeslots() const
{
    return m_timeSlots;
}

int Event::getMaxVoteCount() const
{
    int maxVotes = 0;
    for (const TimeSlot &slot : m_timeSlots)
    {
        if (slot.getVoteCount() > maxVotes)
        {
            maxVotes = slot.getVoteCount();
        }
    }
    return maxVotes;
}

QByteArray Event::toJson() const
{
    QJsonObject root;
    root["title"] = m_title;
    root["creator"] = m_creator;
    root["startTime"] = m_startTime.toString("HH:mm");
    root["endTime"] = m_endTime.toString("HH:mm");

    // Serialize dates
    QJsonArray datesArray;
    for (const QDate &date : m_selectedDates) {
        datesArray.append(date.toString("yyyy-MM-dd"));
    }
    root["dates"] = datesArray;

    // Serialize participants with their votes
    QJsonArray participantsArray;
    for (const Participant &p : m_participants) {
        QJsonObject pObj;
        pObj["name"] = p.name();

        QJsonArray timesArray;
        for (const QString &t : p.availableTimes()) {
            timesArray.append(t);
        }
        pObj["availableTimes"] = timesArray;
        participantsArray.append(pObj);
    }
    root["participants"] = participantsArray;

    // Serialize timeslots with their voters
    QJsonArray slotsArray;
    for (const TimeSlot &slot : m_timeSlots) {
        QJsonObject sObj;
        sObj["time"] = slot.getTime();

        QJsonArray votersArray;
        for (const QString &voter : slot.getVoters()) {
            votersArray.append(voter);
        }
        sObj["voters"] = votersArray;
        slotsArray.append(sObj);
    }
    root["slots"] = slotsArray;

    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

bool Event::fromJson(const QByteArray &data)
{
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        qWarning() << "[Event] Invalid JSON data";
        return false;
    }

    QJsonObject obj = doc.object();

    m_title = obj.value("title").toString();
    m_creator = obj.value("creator").toString();

    m_startTime = QTime::fromString(obj.value("startTime").toString(), "HH:mm");
    m_endTime = QTime::fromString(obj.value("endTime").toString(), "HH:mm");

    // Deserialize dates
    m_selectedDates.clear();
    QJsonArray datesArray = obj.value("dates").toArray();
    for (const QJsonValue &val : datesArray) {
        QDate date = QDate::fromString(val.toString(), "yyyy-MM-dd");
        if (date.isValid()) {
            m_selectedDates.append(date);
        }
    }

    // Deserialize participants
    m_participants.clear();
    QJsonArray participantsArray = obj.value("participants").toArray();
    for (const QJsonValue &val : participantsArray) {
        QJsonObject pObj = val.toObject();
        QString name = pObj.value("name").toString();

        Participant p(name);
        QJsonArray timesArray = pObj.value("availableTimes").toArray();
        for (const QJsonValue &tVal : timesArray) {
            p.vote(tVal.toString());
        }
        m_participants.append(p);
    }

    // Deserialize timeslots
    m_timeSlots.clear();
    QJsonArray slotsArray = obj.value("slots").toArray();
    for (const QJsonValue &val : slotsArray) {
        QJsonObject sObj = val.toObject();
        QString time = sObj.value("time").toString();

        TimeSlot slot(time);
        QJsonArray votersArray = sObj.value("voters").toArray();
        for (const QJsonValue &vVal : votersArray) {
            slot.addVote(vVal.toString());
        }
        m_timeSlots.append(slot);
    }

    return true;
}

