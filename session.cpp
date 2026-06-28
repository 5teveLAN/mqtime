#include "session.h"
#include <QRandomGenerator>
#include <QDebug>
#include <QCryptographicHash>
#include "mainwindow.h"

Session::Session(MainWindow *window)
    : m_username("ggd")
    , m_mainWindow(window)
    , m_isHost(false)
{
    m_eventHandler = new EventHandler(this);
    m_mqttHandler = new MqttHandler(this);

    this->initConnections();
    this->initMqtt();
}

Session::~Session()
{
    if (m_mqttHandler) {
        m_mqttHandler->disconnectFromBroker();
    }
}

QString Session::getCurrentUser()
{
    return m_username;
}

MqttHandler* Session::getMqttHandler() const
{
    return m_mqttHandler;
}

void Session::initMqtt()
{
    // Connect to the public HiveMQ broker by default
    // In a production app, this would be configurable via UI
    m_mqttHandler->setBrokerAddress("broker.hivemq.com");
    m_mqttHandler->setBrokerPort(1883);

    // Connect MQTT signals to session-level handlers
    connect(m_mqttHandler, &MqttHandler::mqttConnectionEstablished,
            this, [this]() {
                qDebug() << "[Session] MQTT connected, subscribing to event topic...";
                m_mqttHandler->subscribeToTopic();
            });

    connect(m_mqttHandler, &MqttHandler::mqttConnectionLost,
            this, [this]() {
                qDebug() << "[Session] MQTT connection lost.";
            });

    connect(m_mqttHandler, &MqttHandler::mqttErrorOccurred,
            this, [this](const QString &error) {
                qWarning() << "[Session] MQTT Error:" << error;
            });

    // Forward received messages to EventHandler for processing
    connect(m_mqttHandler, &MqttHandler::mqttMessageReceived,
            m_eventHandler, &EventHandler::onMqttMessageReceived);

    // Connect to broker (auto-reconnect timer handles reconnection)
    m_mqttHandler->connectToBroker();
}

void Session::setupTopicMapping(const QString &inviteCode)
{
    // Generate a deterministic, unique topic from the 5-character invite code
    // Topic format: "mqtime/{hash_prefix}/{invite_code}"
    // The hash prefix adds an extra layer to prevent topic collisions
    QByteArray hash = QCryptographicHash::hash(
        inviteCode.toUtf8(),
        QCryptographicHash::Sha256
    ).toHex().left(8);

    QString topic = QString("mqtime/%1/%2").arg(QString(hash), inviteCode);
    m_mqttHandler->setTopic(topic);
    m_mqttHandler->subscribeToTopic();

    qDebug() << "[Session] Mapped invite code" << inviteCode << "to MQTT topic:" << topic;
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
        this, [this](QString inviteCode, Event *event) {
            // When the host creates an event:
            // 1. Set up the MQTT topic mapping (subscribe to topic)
            setupTopicMapping(inviteCode);
            // 2. Publish the initial event state as a retained message
            //    so any Guest who later joins via this invite code
            //    will immediately receive the full event data.
            m_eventHandler->publishEventState();
            // 3. Notify the UI
            m_mainWindow->onEventCreationSuccessed(inviteCode, event);
        });


    // ==========================================
    // Page 2 (Guest): Join Event
    // ==========================================
    connect(
        m_mainWindow, &MainWindow::joinEventSubmitted,
        this, [this](QString inviteCode) {
            // Guest flow:
            // 1. Save the invite code
            m_inviteCode = inviteCode;
            // 2. Set up MQTT topic mapping FIRST so we're subscribed before
            //    EventHandler starts waiting for the retained message.
            setupTopicMapping(inviteCode);
            // 3. Now tell EventHandler to start waiting for the retained message
            m_eventHandler->onJoinEventSubmitted(inviteCode);
        });

    connect(
        m_eventHandler, &EventHandler::eventJoinSuccessed,
        m_mainWindow, &MainWindow::onEventJoinSuccessed
        );

    connect(
        m_eventHandler, &EventHandler::eventJoinFailed,
        m_mainWindow, &MainWindow::onEventJoinFailed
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
}


void Session::onRoleSelected(QString username, bool isHost)
{
    m_username = username;
    m_isHost = isHost;
    emit roleSetupSuccessed(isHost);
}


void Session::setRole(bool isHost)
{
    m_isHost = isHost;
}