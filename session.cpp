#include "session.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>
#include <QRandomGenerator>
#include "mainwindow.h"

Session::Session(MainWindow *window)
    : m_username("ggd"),
    m_mainWindow(window)
{
    m_eventHandler = new EventHandler(this);
    m_mqttHandler = new MqttHandler(this);
    this->initConnections();
    m_mqttHandler->connectToBroker();
}

QString Session::getCurrentUser()
{
    return m_username;
}

void Session::initConnections()
{
    // ==========================================
    // Page 1: Identity Setup
    // ==========================================
    connect(
        m_mainWindow, &MainWindow::roleSelected,
        this, &Session::onRoleSelected
        );

    connect(
        this, &Session::roleSetupSuccessed,
        m_mainWindow, &MainWindow::onRoleSetupSuccessed
        );


    // ==========================================
    // Page 2 (Host): Create Event
    // ==========================================
    connect(
        m_mainWindow, &MainWindow::createEventSubmitted,
        m_eventHandler, &EventHandler::onCreateEventSubmitted
        );

    connect(
        m_eventHandler, &EventHandler::eventCreationSuccessed,
        m_mainWindow, &MainWindow::onEventCreationSuccessed
        );


    // ==========================================
    // Page 2 (Guest): Join Event
    // ==========================================
    connect(
        m_mainWindow, &MainWindow::joinEventSubmitted,
        m_eventHandler, &EventHandler::onJoinEventSubmitted
        );

    connect(
        m_eventHandler, &EventHandler::eventJoinSuccessed,
        m_mainWindow, &MainWindow::onEventJoinSuccessed
        );
    connect(
        m_mqttHandler,&MqttHandler::mqttMessageReceived,this,&Session::onMqttMessageReceived
        );


    // ==========================================
    // Page 3: Time Matrix Grid
    // ==========================================
    connect(
        m_mainWindow, &MainWindow::timeSelectionChanged,
        m_eventHandler, &EventHandler::onTimeSelectionChanged
        );

    connect(
        m_eventHandler, &EventHandler::eventMatrixUpdated,
        m_mainWindow, &MainWindow::onEventMatrixUpdated
        );
    connect(
        m_mqttHandler,
        &MqttHandler::mqttConnectionEstablished,
        m_mqttHandler,
        &MqttHandler::subscribeToTopic
        );
    connect(
        this,
        &Session::voteUpdated,
        m_mainWindow,
        &MainWindow::onVoteUpdated
        );

    connect(
        this,
        &Session::eventCompleted,
        m_mainWindow,
        &MainWindow::onEventCompleted
        );
}


void Session::onRoleSelected(QString username, bool isHost)
{
    m_username = username;
    m_isHost = isHost;
    emit roleSetupSuccessed(isHost);
}
void Session::onMqttMessageReceived(const QString &topic,const QString &message)
{
    qDebug() << "[MQTT]";
    qDebug() << "Topic:" << topic;
    qDebug() << "Message:" << message;

    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());

    if (!doc.isObject())
        return;

    QJsonObject obj = doc.object();

    QString type = obj["type"].toString();

    if (type == "vote_update")
    {
        emit voteUpdated();
    }
    else if (type == "event_complete")
    {
        emit eventCompleted();
    }
}

void Session::setRole(bool isHost)
{
    m_isHost = isHost;
}
MqttHandler *Session::getMqttHandler() const
{
    return m_mqttHandler;
}