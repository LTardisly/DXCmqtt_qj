import QtQuick
import QtQuick.Controls
import SXCM 1.0

ApplicationWindow {
    width: 840; height: 560; visible: true
    title: "MQTT + QML (threaded minimal, no lambdas)"

    MqttBridge {
        id: mqtt
        onLog: (line) => logArea.append(line)
        onMessageArrived: (topic, text) => logArea.append(`[${topic}] ${text}`)
    }

    Column {
        anchors.fill: parent; anchors.margins: 12; spacing: 8

        Row {
            spacing: 8
            TextField { id: host; placeholderText: "host"; text: "test.mosquitto.org"; width: 240 }
            TextField { id: port; placeholderText: "port"; text: "1883"; width: 90 }
            TextField { id: clientId; placeholderText: "clientId"; text: "qml-client"; width: 160 }
            Button {
                text: mqtt.connected ? "Disconnect" : "Connect"
                onClicked: {
                    if (mqtt.connected) {
                        mqtt.disconnectFromBroker()
                    } else {
                        mqtt.init(host.text, parseInt(port.text), clientId.text, true, 60, "", "")
                        mqtt.connectToBroker()
                    }
                }
            }
        }

        Row {
            spacing: 8
            TextField { id: subTopic; placeholderText: "subscribe topic"; text: "chat/room1"; width: 480 }
            Button { text: "Subscribe"; onClicked: mqtt.subscribeTopic(subTopic.text, 0) }
        }

        Row {
            spacing: 8
            TextField { id: pubTopic; placeholderText: "publish topic"; text: "chat/room1"; width: 320 }
            TextField { id: pubText; placeholderText: "message"; text: "hello from QML"; width: 320 }
            Button { text: "Publish"; onClicked: mqtt.publishText(pubTopic.text, pubText.text, 0, false) }
        }

        TextArea {
            id: logArea
            readOnly: true
            wrapMode: TextArea.WrapAnywhere
            font.family: "Consolas"
            height: parent.height - 220
            width: parent.width - 24
        }
    }
}
