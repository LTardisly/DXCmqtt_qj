#pragma once
#include <QObject>
#include <QThread>
#include <QtQml/qqmlregistration.h>

class MqttWorker;

class MqttBridge : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
public:
    explicit MqttBridge(QObject* parent = nullptr);
    ~MqttBridge();

    Q_INVOKABLE void init(const QString& host, int port,
                          const QString& clientId = "qml-client",
                          bool cleanSession = true, int keepAliveSec = 60,
                          const QString& username = "", const QString& password = "");
    Q_INVOKABLE void connectToBroker();
    Q_INVOKABLE void disconnectFromBroker();
    Q_INVOKABLE void subscribeTopic(const QString& topic, int qos = 0);
    Q_INVOKABLE void publishText(const QString& topic, const QString& text, int qos = 0, bool retain = false);

    bool connected() const { return m_connected; }

signals:
    void connectedChanged();
    void messageArrived(QString topic, QString textUtf8);
    void log(QString line);

private slots:
    // 接收子线程 worker 的信号
    void onWorkerConnected();
    void onWorkerDisconnected();
    void onWorkerMessageArrived(QString topic, QByteArray payload);
    void onWorkerLog(QString line);

private:
    QThread m_thread;
    MqttWorker* m_worker = nullptr;
    bool m_connected = false;

    // 缓存配置（可选）
    QString m_host, m_clientId, m_user, m_pass;
    int m_port = 1883;
    bool m_cleanSession = true;
    int m_keepAlive = 60;
};
