// Um ícone do módulo Ícones (`icones`, um IconResolver): pelo nome, pelo código ou pela
// constante do mod, na cor dada. Redesenha quando o pacote, a pasta ou uma troca muda.
import QtQuick

Image {
    property string nome
    property color cor: "white"
    property real tamanho: 15

    width: tamanho
    height: tamanho
    sourceSize: Qt.size(Math.ceil(tamanho * Screen.devicePixelRatio),
                        Math.ceil(tamanho * Screen.devicePixelRatio))
    source: { icones.revision; return nome.length > 0 ? icones.source(nome, cor) : "" }
}
