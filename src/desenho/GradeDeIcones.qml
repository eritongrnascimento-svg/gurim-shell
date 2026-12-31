// Os ícones de um grupo da aba Ícones, um por célula, com o nome embaixo. O clique na
// célula pede uma imagem própria para o ícone, o pincel (em cima, à esquerda) uma cor
// só dele, e o "x" (em cima, à direita, quando há troca) devolve o do pacote.
// Medidas do mod (kIconCell*, 56134-56143): células de 72 de altura, 92 ou mais de
// largura, 6 entre elas, o ícone uma vez e meia maior que em uma linha.
import QtQuick
import "gurim.js" as Gurim

Flow {
    id: grade

    required property string grupo
    signal pedeImagem(string icone)
    signal pedeCor(string icone)

    readonly property int colunas: Math.max(1, Math.floor((width + 6) / (92 + 6)))
    readonly property real larguraDaCelula: Math.floor((width - (colunas - 1) * 6) / colunas)

    spacing: 6

    Repeater {
        // Os nomes não mudam; o estado de cada ícone é lido na célula.
        model: icones.icons(grade.grupo)

        Rectangle {
            id: celula

            required property var modelData
            readonly property string nome: modelData.name
            readonly property var estado: { icones.revision; return icones.icon(nome) }
            readonly property bool trocado: estado.origin === "picture" || estado.color !== ""

            objectName: "icone:" + nome
            width: grade.larguraDaCelula
            height: 72
            radius: Gurim.raio(6, width, height)
            color: Gurim.veu(sobre.hovered ? 0.1 : 0.05)
            border.width: activeFocus ? 1.5 : 0
            border.color: Gurim.destaque()

            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: trocado ? qsTr("%1, com imagem ou cor própria").arg(nome) : nome
            Accessible.description: qsTr("Escolher uma imagem para este ícone")
            Accessible.onPressAction: grade.pedeImagem(nome)
            Keys.onSpacePressed: grade.pedeImagem(nome)
            Keys.onReturnPressed: grade.pedeImagem(nome)

            HoverHandler { id: sobre }
            MouseArea {
                anchors.fill: parent
                onClicked: grade.pedeImagem(celula.nome)
            }

            Icone {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 16
                tamanho: 24
                nome: celula.nome
            }
            Texto {
                x: 4
                y: 48
                width: parent.width - 8
                horizontalAlignment: Text.AlignHCenter
                text: celula.nome
                font.pixelSize: 11
                color: Gurim.veu(0.75)
            }

            Item {
                id: pincel
                objectName: "pincel:" + celula.nome
                width: 22
                height: 22

                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Cor do ícone %1").arg(celula.nome)
                Accessible.onPressAction: grade.pedeCor(celula.nome)
                Keys.onSpacePressed: grade.pedeCor(celula.nome)
                Keys.onReturnPressed: grade.pedeCor(celula.nome)

                Icone {
                    anchors.centerIn: parent
                    nome: "brush-size"
                    tamanho: 11
                    cor: pincel.activeFocus ? Gurim.legivel(Gurim.destaque()) : Gurim.tinta()
                    opacity: sobre.hovered || pincel.activeFocus || celula.estado.color !== "" ? 0.9 : 0.7
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: grade.pedeCor(celula.nome)
                }
            }

            Item {
                id: volta
                objectName: "x:" + celula.nome
                visible: celula.trocado
                anchors.right: parent.right
                width: 22
                height: 22

                activeFocusOnTab: visible
                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Voltar ao ícone do pacote: %1").arg(celula.nome)
                Accessible.onPressAction: icones.reset(celula.nome)
                Keys.onSpacePressed: icones.reset(celula.nome)
                Keys.onReturnPressed: icones.reset(celula.nome)

                Icone {
                    anchors.centerIn: parent
                    nome: "close"
                    tamanho: 11
                    cor: volta.activeFocus ? Gurim.legivel(Gurim.destaque()) : Gurim.tinta()
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: icones.reset(celula.nome)
                }
            }
        }
    }
}
