#include "mqttBrige.h"
#include "mqttClient.h"
#include <QMetaObject>

MqttBridge::MqttBridge(QObject* parent) : QObject(parent)
{
    m_worker = new MqttWorker();                 // 先创建对象
    m_worker->moveToThread(&m_thread);           // 移到子线程

    // 线程启动后让 worker 在子线程里创建 QMqttClient
    connect(&m_thread, &QThread::started,  m_worker, &MqttWorker::start);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);

    // 子线程 → 主线程（自动 Queued）
    connect(m_worker, &MqttWorker::connected,        this, &MqttBridge::onWorkerConnected,    Qt::QueuedConnection);
    connect(m_worker, &MqttWorker::disconnected,     this, &MqttBridge::onWorkerDisconnected, Qt::QueuedConnection);
    connect(m_worker, &MqttWorker::messageArrived,   this, &MqttBridge::onWorkerMessageArrived, Qt::QueuedConnection);
    connect(m_worker, &MqttWorker::log,              this, &MqttBridge::onWorkerLog,          Qt::QueuedConnection);

    m_thread.start(); // 开启子线程事件循环
}

MqttBridge::~MqttBridge()
{
    // 先让 worker 在其线程里优雅停下，再关线程
    QMetaObject::invokeMethod(m_worker, "stop", Qt::BlockingQueuedConnection);
    m_thread.quit();
    m_thread.wait();
}

void MqttBridge::init(const QString& host, int port,
                      const QString& clientId, bool cleanSession, int keepAliveSec,
                      const QString& username, const QString& password)
{
    m_host = host; m_port = port; m_clientId = clientId;
    m_cleanSession = cleanSession; m_keepAlive = keepAliveSec;
    m_user = username; m_pass = password;

    QMetaObject::invokeMethod(m_worker, "setup", Qt::QueuedConnection,
                              Q_ARG(QString, m_host),
                              Q_ARG(quint16, quint16(m_port)),
                              Q_ARG(QString, m_clientId),
                              Q_ARG(bool, m_cleanSession),
                              Q_ARG(quint16, quint16(m_keepAlive)),
                              Q_ARG(QString, m_user),
                              Q_ARG(QString, m_pass));
}

void MqttBridge::connectToBroker()
{
    QMetaObject::invokeMethod(m_worker, "connectToBroker", Qt::QueuedConnection);
}

void MqttBridge::disconnectFromBroker()
{
    QMetaObject::invokeMethod(m_worker, "disconnectFromBroker", Qt::QueuedConnection);
}

void MqttBridge::subscribeTopic(const QString& topic, int qos)
{
    QMetaObject::invokeMethod(m_worker, "subscribeTopic", Qt::QueuedConnection,
                              Q_ARG(QString, topic),
                              Q_ARG(quint8, quint8(qos)));
}

void MqttBridge::publishText(const QString& topic, const QString& text, int qos, bool retain)
{
    QMetaObject::invokeMethod(m_worker, "publishText", Qt::QueuedConnection,
                              Q_ARG(QString, topic),
                              Q_ARG(QString, text),
                              Q_ARG(quint8, quint8(qos)),
                              Q_ARG(bool, retain));
}

// ===== 子线程回来的信号（在主线程执行） =====
void MqttBridge::onWorkerConnected()
{
    m_connected = true;
    emit connectedChanged();
    emit log("bridge: connected");
}

void MqttBridge::onWorkerDisconnected()
{
    m_connected = false;
    emit connectedChanged();
    emit log("bridge: disconnected");
}

void MqttBridge::onWorkerMessageArrived(QString topic, QByteArray payload)
{
    emit messageArrived(topic, QString::fromUtf8(payload));
}

void MqttBridge::onWorkerLog(QString line)
{
    emit log(line);
}
