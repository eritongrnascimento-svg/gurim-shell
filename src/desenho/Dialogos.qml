// Os seletores que as Configurações abrem: a pasta, a imagem e a cor de um ícone, as cores próprias, o backup e os
// logs. Só carregado no primeiro pedido, que é sempre um clique do usuário. São os do Qt no
// estilo do KDE (o seletor do KDE só vem para aplicativos de widgets), desenhados dentro da
// janela das Configurações: assim os botões deles podem ser alargados (seletores.js).
import QtQuick
import QtQuick.Dialogs
import QtQuick.Templates as T
import "seletores.js" as Seletores

Item {
    id: dialogos

    property string icone
    property QtObject perfis: null
    property QtObject registros: null
    property QtObject catalogo: null

    function abre(tipo, nome) {
        icone = nome
        if (tipo === "pasta") {
            // Começa na pasta que a Ilha oferece, na pasta de dados dela.
            if (icones.folder === "" && icones.ownFolder().toString() !== "")
                pasta.currentFolder = icones.ownFolder()
            pasta.open()
        }
        else if (tipo === "imagem")
            imagem.open()
        else if (tipo === "exportar")
            exportar.open()
        else if (tipo === "importar")
            importar.open()
        else if (tipo === "logs")
            logs.open()
        else if (tipo === "corPropria") {
            // Abre na cor de agora (mod: StartColorDialog, 76589).
            corPropria.selectedColor = nome === "letra" ? catalogo.lyricsColor()
                : nome === "visualizador" ? catalogo.visualizerColor()
                : String(nome).startsWith("preenchimento") ? catalogo.fillColor(Number(String(nome).slice(13)))
                : catalogo.customColor(Number(nome))
            corPropria.open()
        }
        else
            cor.open()
        Seletores.alargaOsBotoes(T.Overlay.overlay)
    }

    FolderDialog {
        id: pasta
        popupType: T.Popup.Item
        title: qsTr("Escolha a pasta dos seus ícones")
        onAccepted: {
            icones.chooseFolder(selectedFolder)
            icones.choosePack(12)
        }
    }
    FileDialog {
        id: imagem
        popupType: T.Popup.Item
        title: qsTr("Escolha a imagem do ícone %1").arg(dialogos.icone)
        nameFilters: [qsTr("Imagens") + " (*.png *.svg *.ico *.jpg *.jpeg *.webp *.bmp *.gif)", qsTr("Todos os arquivos") + " (*)"]
        onAccepted: icones.setPicture(dialogos.icone, selectedFile)
    }
    // O backup: um arquivo de texto com tudo (mod: "Export the island's backup").
    FileDialog {
        id: exportar
        popupType: T.Popup.Item
        title: qsTr("Exportar o backup da Ilha")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "txt"
        nameFilters: [qsTr("Backup da Ilha") + " (*.txt)", qsTr("Todos os arquivos") + " (*)"]
        onAccepted: dialogos.perfis.exportTo(selectedFile)
    }
    FileDialog {
        id: importar
        popupType: T.Popup.Item
        title: qsTr("Importar um backup da Ilha")
        nameFilters: [qsTr("Backup da Ilha") + " (*.txt)", qsTr("Todos os arquivos") + " (*)"]
        onAccepted: dialogos.perfis.importFrom(selectedFile)
    }
    // Os logs: só aqui, depois do clique em Salvar, algo vai para o disco.
    FileDialog {
        id: logs
        popupType: T.Popup.Item
        title: qsTr("Salvar os logs da Ilha")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "txt"
        nameFilters: [qsTr("Texto") + " (*.txt)", qsTr("Todos os arquivos") + " (*)"]
        onAccepted: dialogos.registros.save(selectedFile)
    }
    ColorDialog {
        id: cor
        popupType: T.Popup.Item
        title: qsTr("Escolha a cor do ícone %1").arg(dialogos.icone)
        onAccepted: icones.setColor(dialogos.icone, selectedColor)
    }
    // As cores próprias da linha "Cores próprias": `icone` é 0 fundo, 1 texto ou 2 ícones; "letra", a
    // cor própria da letra; "visualizador", a das barras; "preenchimento0" a "2", a de cada preenchimento da pílula.
    ColorDialog {
        id: corPropria
        objectName: "seletorDeCorPropria"
        popupType: T.Popup.Item
        title: dialogos.icone === "letra" ? qsTr("Escolha a cor da letra")
            : dialogos.icone === "visualizador" ? qsTr("Escolha a cor do visualizador")
            : String(dialogos.icone).startsWith("preenchimento") ? qsTr("Escolha a cor do preenchimento")
            : [qsTr("Escolha a cor do fundo da ilha"), qsTr("Escolha a cor dos textos da ilha"),
               qsTr("Escolha a cor dos ícones da ilha")][Number(dialogos.icone)] || ""
        onAccepted: dialogos.icone === "letra" ? dialogos.catalogo.setLyricsColor(selectedColor.toString())
            : dialogos.icone === "visualizador" ? dialogos.catalogo.setVisualizerColor(selectedColor.toString())
            : String(dialogos.icone).startsWith("preenchimento") ? dialogos.catalogo.setFillColor(Number(String(dialogos.icone).slice(13)), selectedColor.toString())
            : dialogos.catalogo.setCustomColor(Number(dialogos.icone), selectedColor.toString())
    }
}
