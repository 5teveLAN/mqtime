#include "timeslot.h"

TimeSlot::TimeSlot(const QString &time)
    : m_time(time)
{
}

void TimeSlot::addVote(const QString &user)
{
    if (!m_voters.contains(user)) {
        m_voters.append(user);
    }
}

void TimeSlot::removeVote(const QString &user)
{
    // Remove the user from this specific timeslot's voter list
    m_voters.removeAll(user);
}

QString TimeSlot::getTime() const
{
    return m_time;
}

QStringList TimeSlot::getVoters() const
{
    return m_voters;
}

int TimeSlot::getVoteCount() const
{
    return m_voters.size();
}
