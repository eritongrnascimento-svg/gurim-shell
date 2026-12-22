// Gurim OS (sessão live): o gaturamo do logo entra voando pela esquerda, batendo as asas, com o botão
// "Instalar o Gurim OS" pendurado por um fio; solta o botão no meio da tela (ele quica e fica) e vai
// embora pela direita. O botão abre o instalador; o × o dispensa. Enquanto o pássaro voa, os cliques
// passam pela superfície (main.cpp só pega o mouse na área do botão depois do pouso).
import QtQuick
import QtQuick.Shapes

Item {
    id: voo
    width: 1920
    height: 1080

    // Quem roda: instalar() abre o instalador, fechar() encerra (main.cpp).
    property QtObject app: null
    // O botão já está no chão: a área dele recebe o mouse.
    property bool pousou: false
    readonly property rect areaDoBotao: Qt.rect(botao.x - 6, botao.y - 16, botao.width + 22, botao.height + 22)

    readonly property real aveL: Math.round(Math.min(170, width * 0.09))
    readonly property real aveA: aveL * 330 / 500
    readonly property real fio: 54
    readonly property real queda: 40
    // Onde o botão fica: no meio, um pouco abaixo do centro (acima da dock).
    readonly property real pousoX: Math.round(width / 2 - botao.width / 2)
    readonly property real pousoY: Math.round(height * 0.56)
    // Os pés do pássaro, de onde sai o fio (fração da imagem).
    readonly property real pes: 0.56

    property real t: 0       // o voo até o pouso (0 a 1)
    property real soltar: 0  // o botão caindo do fio (0 a 1)
    property real saida: 0   // o pássaro indo embora (0 a 1)
    property real onda: 0    // o bater das asas e o balanço

    // A curva do voo: entra pela esquerda, alto, desce em arco até em cima do lugar do botão.
    function curva(a, b, c, d, s) {
        const u = 1 - s
        return u * u * u * a + 3 * u * u * s * b + 3 * u * s * s * c + s * s * s * d
    }
    readonly property real fimX: pousoX + botao.width / 2 - aveL * pes
    readonly property real fimY: pousoY - queda - fio - aveA * 0.9
    readonly property real aveX: curva(-aveL - botao.width, width * 0.18, width * 0.30, fimX, t) + saida * width * 0.55
    readonly property real aveY: curva(height * 0.12, -height * 0.02, height * 0.62, fimY, t)
                                 + Math.sin(onda * 2) * 4 * (1 - saida) - saida * saida * height * 0.6

    NumberAnimation on onda {
        from: 0
        to: Math.PI * 2
        duration: 520
        loops: Animation.Infinite
        running: !voo.pousou || voo.saida < 1
    }

    SequentialAnimation {
        id: roteiro
        running: true
        PauseAnimation { duration: 400 }
        NumberAnimation { target: voo; property: "t"; to: 1; duration: 2800; easing.type: Easing.InOutSine }
        PauseAnimation { duration: 250 }
        ParallelAnimation {
            NumberAnimation { target: voo; property: "soltar"; to: 1; duration: 750; easing.type: Easing.OutBounce }
            NumberAnimation { target: voo; property: "saida"; to: 1; duration: 1500; easing.type: Easing.InQuad }
            SequentialAnimation {
                PauseAnimation { duration: 600 }
                ScriptAction { script: voo.pousou = true }
            }
        }
    }

    // O fio do pé do pássaro ao botão, até ele soltar.
    Shape {
        anchors.fill: parent
        opacity: 1 - Math.min(1, voo.soltar * 4)
        visible: opacity > 0
        ShapePath {
            strokeColor: Qt.rgba(1, 1, 1, 0.75)
            strokeWidth: 2
            fillColor: "transparent"
            startX: voo.aveX + voo.aveL * voo.pes
            startY: voo.aveY + voo.aveA * 0.9
            PathLine { x: botao.x + botao.width / 2; y: botao.y }
        }
    }

    // O botão: pendurado e balançando no voo; no chão, com um brilho que pulsa de tempos em tempos.
    Item {
        id: botao
        objectName: "botaoInstalar"
        width: 330
        height: 72
        x: voo.t < 1 ? voo.aveX + voo.aveL * voo.pes - width / 2 : voo.pousoX
        y: voo.t < 1 ? voo.aveY + voo.aveA * 0.9 + voo.fio
                     : voo.pousoY - voo.queda * (1 - voo.soltar)
        transformOrigin: Item.Top
        rotation: (1 - voo.soltar) * Math.sin(voo.onda) * 7
        scale: toque.pressed ? 0.97 : toque.containsMouse ? 1.04 : 1
        Behavior on scale { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }

        Rectangle {
            id: brilho
            anchors.centerIn: parent
            width: parent.width
            height: parent.height
            radius: height / 2
            color: "transparent"
            border.width: 2
            border.color: "#ffc21a"
            opacity: 0
            SequentialAnimation {
                running: voo.pousou
                loops: Animation.Infinite
                PauseAnimation { duration: 1200 }
                ParallelAnimation {
                    NumberAnimation { target: brilho; property: "opacity"; from: 0.9; to: 0; duration: 1400; easing.type: Easing.OutCubic }
                    NumberAnimation { target: brilho; property: "scale"; from: 1; to: 1.25; duration: 1400; easing.type: Easing.OutCubic }
                }
                PauseAnimation { duration: 1800 }
            }
        }
        // sombra
        Rectangle {
            x: 2
            y: 6
            width: parent.width
            height: parent.height
            radius: height / 2
            color: Qt.rgba(0, 0, 0, 0.30)
        }
        Rectangle {
            id: corpoDoBotao
            anchors.fill: parent
            radius: height / 2
            border.width: 1
            border.color: Qt.rgba(1, 1, 1, 0.28)
            gradient: Gradient {
                GradientStop { position: 0; color: toque.containsMouse ? "#3a6fe6" : "#2f5fd0" }
                GradientStop { position: 1; color: "#1d3c86" }
            }
            Item {
                id: marca
                x: 14
                anchors.verticalCenter: parent.verticalCenter
                width: 52
                height: width * 330 / 500
                Image { anchors.fill: parent; source: "corpo.svg"; sourceSize.width: 104; smooth: true }
                Image { anchors.fill: parent; source: "asa.svg"; sourceSize.width: 104; smooth: true }
            }
            Column {
                anchors.left: marca.right
                anchors.leftMargin: 12
                anchors.right: parent.right
                anchors.rightMargin: 24
                anchors.verticalCenter: parent.verticalCenter
                spacing: 1
                Text {
                    text: qsTr("Instalar o Gurim OS")
                    color: "white"
                    font.pixelSize: 19
                    font.weight: Font.DemiBold
                }
                Text {
                    text: qsTr("Leva poucos minutos")
                    color: Qt.rgba(1, 1, 1, 0.75)
                    font.pixelSize: 12
                }
            }
            MouseArea {
                id: toque
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                enabled: voo.pousou
                onClicked: if (voo.app) voo.app.instalar()
            }
        }
        // × para dispensar
        Rectangle {
            objectName: "fecharBotaoInstalar"
            visible: voo.pousou
            x: parent.width - width / 2 - 6
            y: -height / 2 + 4
            width: 24
            height: 24
            radius: 12
            color: toqueDoX.containsMouse ? "#e5484d" : Qt.rgba(0.05, 0.08, 0.18, 0.9)
            border.width: 1
            border.color: Qt.rgba(1, 1, 1, 0.35)
            Text {
                anchors.centerIn: parent
                text: "×"
                color: "white"
                font.pixelSize: 16
            }
            MouseArea {
                id: toqueDoX
                anchors.fill: parent
                hoverEnabled: true
                onClicked: if (voo.app) voo.app.fechar()
            }
        }
    }

    // O gaturamo: o corpo e a asa, que gira no ombro.
    Item {
        id: ave
        objectName: "gaturamo"
        x: voo.aveX
        y: voo.aveY
        width: voo.aveL
        height: voo.aveA
        opacity: 1 - voo.saida
        visible: opacity > 0
        rotation: -6 + Math.sin(voo.onda) * 3
        Image { anchors.fill: parent; source: "corpo.svg"; sourceSize.width: 340; smooth: true }
        Image {
            anchors.fill: parent
            source: "asa.svg"
            sourceSize.width: 340
            smooth: true
            transform: Rotation {
                origin.x: ave.width * 330 / 500
                origin.y: ave.height * (110 - 40) / 330
                angle: Math.sin(voo.onda * 2) * 32
            }
        }
    }
}
