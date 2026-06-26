#ifndef SESSION_H
#define SESSION_H

#include <QObject>
#include <QString>
#include "eventhandler.h"
#include "mqtthandler.h"

class MainWindow;
class EventHandler;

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
    void initMqtt();
    void setupTopicMapping(const QString &inviteCode);

public:
    Session(MainWindow *window);
    ~Session() override;

    QString getCurrentUser();
    MqttHandler* getMqttHandler() const;

signals:
    // Page 1
    void roleSetupSuccessed(bool isHost);

public slots:
    // Page 1
    void onRoleSelected(QString username, bool isHost);

};

#endif // SESSION_H
