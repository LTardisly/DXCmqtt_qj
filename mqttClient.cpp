#include "mqttClient.h"
#include <QThread>

MqttWorker::MqttWorker(QObject* parent) : QObject(parent) {}

void MqttWorker::start()
{
    if (m_client) { emit log("start() called but client already exists"); return; }
    m_client = new QMqttClient(this);

    connect(m_client, &QMqttClient::connected,        this, &MqttWorker::onClientConnected);
    connect(m_client, &QMqttClient::disconnected,     this, &MqttWorker::onClientDisconnected);
    connect(m_client, &QMqttClient::messageReceived,  this, &MqttWorker::onMessageReceived);
    connect(m_client, &QMqttClient::errorChanged,     this, &MqttWorker::onErrorChanged);

    emit log("MqttWorker started (QMqttClient created in worker thread)");
}

void MqttWorker::setup(const QString& host, quint16 port, const QString& clientId,
                       bool cleanSession, quint16 keepAliveSec,
                       const QString& username, const QString& password)
{
    if (!m_client) { emit log("setup() before start(), ignored"); return; }

    m_host = host; m_port = port; m_clientId = clientId;
    m_cleanSession = cleanSession; m_keepAlive = keepAliveSec;
    m_user = username; m_pass = password;

    m_client->setHostname(m_host);
    m_client->setPort(m_port);
    m_client->setClientId(m_clientId);
    m_client->setCleanSession(m_cleanSession);
    m_client->setKeepAlive(m_keepAlive);
    if (!m_user.isEmpty()) m_client->setUsername(m_user);
    if (!m_pass.isEmpty()) m_client->setPassword(m_pass);

    emit log(QString("configured host=%1 port=%2 clientId=%3").arg(m_host).arg(m_port).arg(m_clientId));
}

void MqttWorker::connectToBroker()
{
    if (!m_client) { emit log("connectToBroker(): client is null"); return; }
    m_client->connectToHost();
    emit log("connecting...");
}

void MqttWorker::disconnectFromBroker()
{
    if (!m_client) return;
    m_client->disconnectFromHost();
    emit log("disconnecting...");
}

void MqttWorker::subscribeTopic(const QString& topic, quint8 qos)
{
    if (!m_client) { emit log("subscribeTopic(): client is null"); return; }

    if (m_client->state() != QMqttClient::Connected) {
        if (!m_pendingSubs.contains(topic)) m_pendingSubs << topic;
        emit log(QString("queued subscribe until connected: %1").arg(topic));
        return;
    }

    auto sub = m_client->subscribe(topic, qos);
    if (!sub) emit log(QString("subscribe failed: %1").arg(topic));
    else emit log(QString("subscribed: %1 (qos=%2)").arg(topic).arg(qos));
}

void MqttWorker::publishText(const QString& topic, const QString& text, quint8 qos, bool retain)
{
    if (!m_client) { emit log("publishText(): client is null"); return; }
    const auto res = m_client->publish(topic, text.toUtf8(), qos, retain);
    if (res == -1) emit log("publish failed");
}

void MqttWorker::stop()
{
    if (m_client) {
        m_client->disconnectFromHost();
        m_client->deleteLater();
        m_client = nullptr;
    }
    emit log("MqttWorker stopped");
}

void MqttWorker::onClientConnected()
{
    emit log("connected");
    for (const auto& t : std::as_const(m_pendingSubs)) {
        auto sub = m_client->subscribe(t);
        if (!sub) emit log(QString("subscribe failed after connect: %1").arg(t));
    }
    m_pendingSubs.clear();
    emit connected();
}

void MqttWorker::onClientDisconnected()
{
    emit log("disconnected");
    emit disconnected();
}

void MqttWorker::onMessageReceived(const QByteArray& payload, const QMqttTopicName& topic)
{
    emit messageArrived(topic.name(), payload); // 信号参数“值传递”，跨线程安全
}

void MqttWorker::onErrorChanged(QMqttClient::ClientError e)
{
    const QString msg = QString("mqtt error=%1").arg(int(e));
    emit log(msg);
    emit errorOccured(msg);
}
