// A lista de pacotes de ícones da aba Ícones: uma linha em pílula por pacote, o nome à
// esquerda, a origem e a licença à direita, a lixeira nos baixados; a escolhida com
// contorno azul. Um pacote online enche a linha enquanto baixa (mod: 86896-86930).
// Os pacotes e o que acontece ao escolher vêm de `icones` (IconResolver).
import QtQuick
import "gurim.js" as Gurim

Column {
    id: lista

    property bool inerte: false
    // "Sua pasta…" sem pasta escolhida: primeiro é preciso escolher uma.
    signal pedePasta()

    spacing: 4

    Repeater {
        model: icones.packs

        Rectangle {
            LuzDoCartao {}
            id: linha

            required property var modelData
            readonly property string nome: modelData.downloading
                ? qsTr("Baixando… %1%").arg(Math.round(modelData.progress * 100)) : modelData.name
            readonly property string detalhe: modelData.failed
                ? qsTr("Não veio tudo: clique para tentar de novo") : modelData.detail
            readonly property real progresso: modelData.progress
            readonly property bool escolhido: modelData.chosen

            function escolhe() {
                if (lista.inerte)
                    return
                if (modelData.kind === "folder" && icones.folder === "")
                    lista.pedePasta()
                else
                    icones.choosePack(modelData.value)
            }

            objectName: "pacote" + modelData.value
            width: Math.min(470, lista.width)
            height: 32
            radius: Gurim.raio(16, width, height)
            color: Gurim.veu(0.08)
            border.width: escolhido || activeFocus ? 1.5 : 0
            border.color: Gurim.destaque()

            activeFocusOnTab: !lista.inerte
            Accessible.role: Accessible.RadioButton
            Accessible.name: nome + ", " + detalhe
            Accessible.checkable: true
            Accessible.checked: escolhido
            Accessible.onPressAction: escolhe()
            Keys.onSpacePressed: escolhe()
            Keys.onReturnPressed: escolhe()

            // A linha enchendo durante o download.
            Rectangle {
                LuzDoCartao {}
                objectName: "enchimento"
                visible: linha.modelData.downloading
                width: Math.max(height, parent.width * linha.progresso)
                height: parent.height
                radius: parent.radius
                color: Qt.alpha(Gurim.destaque(), 0.35)
            }

            MouseArea {
                anchors.fill: parent
                onClicked: linha.escolhe()
            }

            Texto {
                x: 14
                width: Math.min(implicitWidth, parent.width - 28)
                anchors.verticalCenter: parent.verticalCenter
                text: linha.nome
            }
            Texto {
                anchors.right: parent.right
                anchors.rightMargin: lixeira.visible ? 40 : 14
                anchors.verticalCenter: parent.verticalCenter
                text: linha.detalhe
                font.pixelSize: 12
                color: Gurim.veu(0.75)
            }

            Item {
                id: lixeira
                objectName: "apagar" + linha.modelData.value
                visible: linha.modelData.removable
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                width: 26
                height: 26

                activeFocusOnTab: visible
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Apagar o pacote %1").arg(linha.modelData.name)
                Accessible.onPressAction: icones.removePack(linha.modelData.value)
                Keys.onSpacePressed: icones.removePack(linha.modelData.value)
                Keys.onReturnPressed: icones.removePack(linha.modelData.value)

                Icone {
                    anchors.centerIn: parent
                    nome: "recycle-bin"
                    tamanho: 14
                    cor: lixeira.activeFocus ? Gurim.legivel(Gurim.destaque()) : Gurim.tinta()
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: icones.removePack(linha.modelData.value)
                }
            }
        }
    }
}
