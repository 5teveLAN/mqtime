#include "event.h"
#include "participant.h"
#include "timeslot.h"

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
int Event::targetParticipants() const
{
    return m_targetParticipants;
}

void Event::setTargetParticipants(int count)
{
    m_targetParticipants = count;
}

void Event::addVotedUser(const QString &user)
{
    m_votedUsers.insert(user);
}

int Event::votedUserCount() const
{
    return m_votedUsers.size();
}
