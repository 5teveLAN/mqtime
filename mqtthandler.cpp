#include "mqtthandler.h"
#include <QDebug>
#include <QUuid>
#include <QTimer>

MqttHandler::MqttHandler(QObject *parent)
    : QObject(parent)
    , m_brokerAddress("broker.hivemq.com")
    , m_brokerPort(1883)
    , m_clientId("")
    , m_username("")
    , m_password("")
    , m_topic("test_topic")
{
    m_client = new QMqttClient(this);

    // Generate a unique client ID
    m_clientId = QUuid::createUuid().toString().remove('{').remove('}');
    m_client->setClientId(m_clientId);

    // Connections
    connect(m_client, &QMqttClient::connected,
            this, &MqttHandler::onConnected);

    connect(m_client, &QMqttClient::disconnected,
            this, &MqttHandler::onDisconnected);

    connect(m_client, &QMqttClient::messageReceived,
            this, &MqttHandler::handleMessage);

    connect(m_client, &QMqttClient::errorChanged,
            this, [this](QMqttClient::ClientError error) {
                QString errorMsg;
                switch (error) {
                case QMqttClient::NoError:
                    return; // No error, nothing to emit
                case QMqttClient::InvalidProtocolVersion:
                    errorMsg = "Invalid protocol version";
                    break;
                case QMqttClient::IdRejected:
                    errorMsg = "Client ID rejected";
                    break;
                case QMqttClient::BadUsernameOrPassword:
                    errorMsg = "Bad username or password";
                    break;
                case QMqttClient::NotAuthorized:
                    errorMsg = "Not authorized";
                    break;
                case QMqttClient::ServerUnavailable:
                    errorMsg = "Server unavailable";
                    break;
                case QMqttClient::TransportInvalid:
                    errorMsg = "Transport invalid";
                    break;
                case QMqttClient::ProtocolViolation:
                    errorMsg = "Protocol violation";
                    break;
                case QMqttClient::UnknownError:
                    errorMsg = "Unknown error";
                    break;
                default:
                    errorMsg = QString("Error code: %1").arg(error);
                    break;
                }
                qWarning() << "[MqttHandler] Error:" << errorMsg;
                emit mqttErrorOccurred(errorMsg);
            });

    // Periodically check connection state and auto-reconnect if needed
    QTimer *reconnectTimer = new QTimer(this);
    connect(reconnectTimer, &QTimer::timeout, this, [this]() {
        if (m_client->state() == QMqttClient::Disconnected) {
            qDebug() << "[MqttHandler] Attempting auto-reconnect...";
            m_client->connectToHost();
        }
    });
    reconnectTimer->start(30000); // Check every 30 seconds
}

void MqttHandler::setBrokerAddress(const QString &address)
{
    if (m_brokerAddress != address) {
        m_brokerAddress = address;
        m_client->setHostname(m_brokerAddress);
        emit mqttSettingsChanged();
    }
}

void MqttHandler::setBrokerPort(quint16 port)
{
    if (m_brokerPort != port) {
        m_brokerPort = port;
        m_client->setPort(m_brokerPort);
        emit mqttSettingsChanged();
    }
}

void MqttHandler::setClientCredentials(const QString &user, const QString &pass)
{
    m_username = user;
    m_password = pass;
    m_client->setUsername(m_username);
    m_client->setPassword(m_password);
    emit mqttSettingsChanged();
}

void MqttHandler::setClientId(const QString &id)
{
    if (m_clientId != id) {
        m_clientId = id;
        m_client->setClientId(m_clientId);
        emit mqttSettingsChanged();
    }
}

void MqttHandler::setTopic(const QString &topic)
{
    if (m_topic != topic) {
        // Unsubscribe from old topic if currently subscribed
        if (m_client->state() == QMqttClient::Connected && !m_topic.isEmpty()) {
            m_client->unsubscribe(m_topic);
        }
        m_topic = topic;
        qDebug() << "[MqttHandler] Topic set to:" << m_topic;
        emit mqttSettingsChanged();
    }
}

void MqttHandler::connectToBroker()
{
    if (m_client->state() != QMqttClient::Disconnected) {
        qDebug() << "[MqttHandler] Already connected or connecting, state:" << m_client->state();
        return;
    }

    // Sync all settings before connecting
    m_client->setHostname(m_brokerAddress);
    m_client->setPort(m_brokerPort);
    m_client->setClientId(m_clientId);

    if (!m_username.isEmpty()) {
        m_client->setUsername(m_username);
    }
    if (!m_password.isEmpty()) {
        m_client->setPassword(m_password);
    }

    qDebug() << "[MqttHandler] Connecting to broker:" << m_brokerAddress << ":" << m_brokerPort;
    m_client->connectToHost();
}

void MqttHandler::disconnectFromBroker()
{
    if (m_client->state() != QMqttClient::Disconnected) {
        m_client->disconnectFromHost();
        qDebug() << "[MqttHandler] Disconnecting from broker.";
    }
}

void MqttHandler::subscribeToTopic()
{
    if (m_client->state() != QMqttClient::Connected) {
        qWarning() << "[MqttHandler] Cannot subscribe: not connected.";
        return;
    }

    // Subscribe with QoS 1 (at least once delivery) to ensure retained messages are received
    QMqttSubscription *subscription = m_client->subscribe(m_topic, 1);
    if (subscription) {
        qDebug() << "[MqttHandler] Subscribed to topic with QoS 1:" << m_topic;
        emit mqttTopicSubscribed(m_topic);
    } else {
        qWarning() << "[MqttHandler] Failed to create subscription for topic:" << m_topic;
        emit mqttErrorOccurred("Failed to create subscription");
    }
}

void MqttHandler::unsubscribeFromTopic()
{
    if (m_client->state() == QMqttClient::Connected) {
        m_client->unsubscribe(m_topic);
        qDebug() << "[MqttHandler] Unsubscribed from topic:" << m_topic;
    }
}

void MqttHandler::publishMessage(const QString &topic, const QString &message)
{
    if (m_client->state() != QMqttClient::Connected) {
        qWarning() << "[MqttHandler] Cannot publish: not connected.";
        return;
    }

    // Publish with QoS 1 and retained flag set to true
    // Retained messages ensure late-joining guests immediately receive the current state
    QMqttTopicName topicName(topic);

    qDebug() << "[MqttHandler] Publishing to topic:" << topic << "| Payload:" << message;
    m_client->publish(topicName, message.toUtf8(), 1, true);
}

void MqttHandler::handleMessage(const QByteArray &message, const QMqttTopicName &topic)
{
    qDebug() << "[MqttHandler] Message received on topic:" << topic.name()
             << "| Payload:" << QString::fromUtf8(message);

    emit mqttMessageReceived(topic.name(), QString::fromUtf8(message));
}

void MqttHandler::onConnected()
{
    qDebug() << "[MqttHandler] Connected to broker:" << m_brokerAddress << ":" << m_brokerPort;
    emit mqttConnectionEstablished();
}

void MqttHandler::onDisconnected()
{
    qDebug() << "[MqttHandler] Disconnected from broker:" << m_brokerAddress;
    emit mqttConnectionLost();
}
