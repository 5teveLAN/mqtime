#ifndef SESSION_H
#define SESSION_H

#include <QObject>
#include <QString>
#include "eventhandler.h"
#include "mqtthandler.h"
class MainWindow;
class EventHandler; // for initConnections(MainWindow *window)
class Session : public QObject
{
    Q_OBJECT
private:
    QString m_username;
    EventHandler *m_eventHandler;
    MqttHandler *m_mqttHandler;
    QString m_inviteCode;
    MainWindow *m_mainWindow;
    bool m_isHost;
    void setRole(bool isHost);

    void initConnections();

public:
    Session(MainWindow *window);
    QString getCurrentUser();
    MqttHandler *getMqttHandler() const;
signals:
    // Page 1
    void roleSetupSuccessed(bool isHost);
    // MQTT Notification
    void voteUpdated();
    void eventCompleted();

public slots:
    // Page 1
    void onRoleSelected(QString username, bool isHost);
    void onMqttMessageReceived(const QString &topic,const QString &message );

};

#endif // SESSION_H
