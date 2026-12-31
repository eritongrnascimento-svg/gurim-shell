// O cartão "Perfis" (aba Geral; mod: a linha de perfis, 84470-84646): um botão por perfil,
// o em uso em azul, um clique aplica; "+" salva o atual (até 10). O lápis abre o perfil:
// o nome, "Salvar o atual nele", "Excluir" (dois cliques), e o que o liga sozinho: um
// estilo, os apps em primeiro plano e o que fazer depois do app.
import QtQuick
import "gurim.js" as Gurim

Column {
    id: cartao

    required property QtObject perfis // Profiles, ou nada
    property int editando: -1
    property bool excluir: false
    readonly property var lista: perfis ? perfis.list : []
    readonly property var regras: { lista; return perfis && editando >= 0 ? perfis.rules(editando) : null }
    readonly property bool editandoExiste: lista.some(p => p.id === editando)

    spacing: 8
    topPadding: 8

    // Uma pílula que liga e desliga (mod: os botões de perfil e as escolhas do lápis).
    component Ficha: Rectangle {
        id: ficha
        property string texto
        property bool ligada: false
        property bool perigo: false
        signal clicada()
        width: rotulo.implicitWidth + 20
        height: 26
        radius: Gurim.raio(13, width, height)
        color: perigo ? Qt.rgba(0.86, 0.2, 0.18, 0.9) : ligada ? Gurim.destaque() : Gurim.veu(toque.containsMouse ? 0.14 : 0.08)
        Texto {
            id: rotulo
            anchors.centerIn: parent
            text: ficha.texto
            color: ficha.perigo ? "white" : ficha.ligada ? Gurim.sobre(Gurim.destaque()) : Gurim.tinta()
            font.pixelSize: 12
        }
        MouseArea {
            id: toque
            anchors.fill: parent
            hoverEnabled: true
            onClicked: ficha.clicada()
        }
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: clicada()
    }

    Flow {
        width: cartao.width
        spacing: 6
        Repeater {
            model: cartao.lista
            Row {
                required property var modelData
                spacing: 2
                Ficha {
                    objectName: "perfil:" + modelData.name
                    texto: modelData.name
                    ligada: modelData.id === cartao.perfis.active
                    onClicada: cartao.perfis.apply(modelData.id)
                }
                Ficha {
                    objectName: "lapis:" + modelData.name
                    texto: "✎"
                    ligada: cartao.editando === modelData.id
                    Accessible.name: qsTr("Editar %1").arg(modelData.name)
                    onClicada: {
                        cartao.excluir = false
                        cartao.editando = cartao.editando === modelData.id ? -1 : modelData.id
                    }
                }
            }
        }
        Ficha {
            objectName: "adicionarPerfil"
            visible: cartao.perfis !== null && cartao.perfis.canAdd
            texto: "+"
            Accessible.name: qsTr("Salvar as configurações atuais como um perfil")
            onClicada: cartao.perfis.add()
        }
    }

    // O lápis.
    Column {
        visible: cartao.editandoExiste
        width: cartao.width
        spacing: 6

        Row {
            spacing: 6
            Rectangle {
                width: 180
                height: 26
                radius: Gurim.raio(6, width, height)
                color: Gurim.veu(0.08)
                TextInput {
                    id: campo
                    objectName: "nomeDoPerfil"
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: TextInput.AlignVCenter
                    color: Gurim.tinta()
                    font.pixelSize: 13
                    maximumLength: 32
                    clip: true
                    text: { const p = cartao.lista.find(p => p.id === cartao.editando); return p ? p.name : "" }
                    onEditingFinished: cartao.perfis.rename(cartao.editando, text)
                    Accessible.role: Accessible.EditableText
                    Accessible.name: qsTr("Nome do perfil")
                }
            }
            Ficha {
                texto: qsTr("Salvar o atual nele")
                onClicada: cartao.perfis.update(cartao.editando)
            }
            Ficha {
                objectName: "excluirPerfil"
                texto: cartao.excluir ? qsTr("Excluir mesmo?") : qsTr("Excluir")
                perigo: cartao.excluir
                onClicada: {
                    if (!cartao.excluir) {
                        cartao.excluir = true
                        return
                    }
                    cartao.perfis.remove(cartao.editando)
                    cartao.excluir = false
                    cartao.editando = -1
                }
            }
            Ficha {
                texto: qsTr("Pronto")
                onClicada: cartao.editando = -1
            }
        }

        // Liga sozinho com um estilo (mod: StyleSegmentStyle: Ilha 0, Fixo 2, Barra 1).
        Flow {
            width: cartao.width
            spacing: 6
            Repeater {
                model: [{estilo: 0, texto: qsTr("Com o estilo Ilha")}, {estilo: 2, texto: qsTr("Com o estilo Fixo")},
                        {estilo: 1, texto: qsTr("Com o estilo Barra")}]
                Ficha {
                    required property var modelData
                    objectName: "estiloDoPerfil:" + modelData.estilo
                    texto: modelData.texto
                    ligada: cartao.regras !== null && cartao.regras.styles.indexOf(modelData.estilo) >= 0
                    onClicada: cartao.perfis.setStyleRule(cartao.editando, modelData.estilo, !ligada)
                }
            }
        }
        // E com os apps em primeiro plano: o último usado entra com "+".
        Flow {
            width: cartao.width
            spacing: 6
            Repeater {
                model: cartao.regras ? cartao.regras.apps : []
                Ficha {
                    required property string modelData
                    objectName: "tirarApp:" + modelData
                    texto: modelData + "  ×"
                    ligada: true
                    onClicada: cartao.perfis.setAppRule(cartao.editando, modelData, false)
                }
            }
            Ficha {
                readonly property string app: cartao.perfis ? cartao.perfis.lastApp : ""
                objectName: "adicionarApp:" + app
                visible: app !== "" && cartao.regras !== null && cartao.regras.apps.indexOf(app) < 0
                texto: "+ " + app
                onClicada: cartao.perfis.setAppRule(cartao.editando, app, true)
            }
        }
        Row {
            visible: cartao.regras !== null && cartao.regras.apps.length > 0
            spacing: 6
            Ficha {
                objectName: "depoisDoApp:0"
                texto: qsTr("Depois do app: o de antes")
                ligada: cartao.regras !== null && !cartao.regras.stays
                onClicada: cartao.perfis.setStays(cartao.editando, false)
            }
            Ficha {
                objectName: "depoisDoApp:1"
                texto: qsTr("Depois do app: fica")
                ligada: cartao.regras !== null && cartao.regras.stays
                onClicada: cartao.perfis.setStays(cartao.editando, true)
            }
        }
    }

    // Mod: ProfilesHint (80549).
    Texto {
        width: cartao.width
        wrapMode: Text.WordWrap
        elide: Text.ElideNone
        font.pixelSize: 12
        color: Gurim.veu(0.75)
        text: cartao.lista.length === 0 ? qsTr("+ salva as configurações atuais como um perfil, para voltar a elas depois.")
            : cartao.perfis.active < 0 ? qsTr("Nenhum perfil em uso: clique num para aplicar")
            : qsTr("As mudanças ficam salvas no perfil em uso · o lápis renomeia, salva ou exclui")
    }
}
