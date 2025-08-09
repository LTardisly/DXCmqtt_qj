#pragma once
#include <QObject>
#include <QMqttClient>
#include <QString>
#include <QByteArray>

class MqttWorker : public QObject
{
    Q_OBJECT
public:
    explicit MqttWorker(QObject* parent = nullptr);

public slots:
    void start();

    void setup(const QString& host,
               quint16 port,
               const QString& clientId,
               bool cleanSession,
               quint16 keepAliveSec,
               const QString& username = QString(),
               const QString& password = QString());

    void connectToBroker();
    void disconnectFromBroker();

    void subscribeTopic(const QString& topic, quint8 qos = 0);
    void publishText(const QString& topic, const QString& text,
                     quint8 qos = 0, bool retain = false);

    void stop();

private slots:
    void onClientConnected();
    void onClientDisconnected();
    void onMessageReceived(const QByteArray& payload, const QMqttTopicName& topic);
    void onErrorChanged(QMqttClient::ClientError e);

signals:
    void connected();
    void disconnected();
    void messageArrived(QString topic, QByteArray payload);
    void log(QString line);
    void errorOccured(QString err);

private:
    QMqttClient* m_client = nullptr;
    QString m_host;
    quint16 m_port = 1883;
    QString m_clientId;
    bool m_cleanSession = true;
    quint16 m_keepAlive = 60;
    QString m_user, m_pass;
    QStringList m_pendingSubs;
};
