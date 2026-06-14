#include "participant.h"

Participant::Participant(const QString &name)
    : m_name(name)
{
}

void Participant::vote(const QString &time)
{
    m_availableTimes.append(time);
}

void Participant::clearVotes()
{
    // Clear the internal collection of voted time strings for this user
    m_availableTimes.clear();
}

QString Participant::name() const
{
    return m_name;
}

QStringList Participant::availableTimes() const
{
    return m_availableTimes;
}