// O movimento das linhas de uma lista, como no mod (RowMotion 51175-51231, RowY 52094-52115): a
// linha nova cresce do nada (0,42 s, com quique), a apagada encolhe esmaecendo (0,3 s) e só então
// sai, e cada linha desliza até a sua altura (0,5 s). As molas ficam aqui, pelo id, e não nas
// linhas: a lista refeita a cada mudança do modelo não as perde. Quem as avança é a superfície
// dos painéis (avancar), no nível, na velocidade e no limite de quadros das animações.
import QtQuick
import Ilha

QtObject {
    id: movimento

    property int nivel: 0
    property bool animando: false
    // A linha que saía acabou de encolher: agora ela sai do modelo.
    signal saiu(double id)

    property var salas: ({})
    property var alturas: ({})
    property int versaoDasSalas: 0
    property int versaoDasAlturas: 0
    readonly property Component mola: Component { Mola {} }
    function nova(valor, alvo, segundos, amortecimento) {
        return mola.createObject(movimento, { value: valor, target: alvo, seconds: segundos, damping: amortecimento,
                                              level: Qt.binding(() => movimento.nivel) })
    }

    // Quanto a linha ocupa, de 0 (fora) a 1 (mod: RowRoom, 51182).
    function sala(id) {
        versaoDasSalas
        const m = salas[id]
        return m ? Math.max(0, Math.min(1, m.value)) : 1
    }
    function saindo(id) {
        versaoDasSalas
        const m = salas[id]
        return m !== undefined && m.target === 0
    }
    // Mod: RowArrives (51195).
    function chega(id) {
        const m = nova(0, 1, 0.42, 1)
        m.damping = m.bounceDamping
        salas[id] = m
        versaoDasSalas++
        animando = true
    }
    // Mod: RowLeaves (51199).
    function sai(id) {
        let m = salas[id]
        if (!m) {
            m = nova(1, 1, 0.3, 1)
            salas[id] = m
        }
        m.seconds = 0.3
        m.damping = 1
        m.target = 0
        versaoDasSalas++
        animando = true
    }

    // Onde a linha é desenhada: desliza até a altura dada a ela por `poe`.
    function altura(id, alvo) {
        versaoDasAlturas
        const m = alturas[id]
        return m ? m.value : alvo
    }
    // Uma linha nova já começa no seu lugar (mod: FindRowY, 52100).
    function poe(id, alvo) {
        const m = alturas[id]
        if (!m) {
            alturas[id] = nova(alvo, alvo, 0.5, 0.92)
            versaoDasAlturas++
        } else if (m.target !== alvo) {
            m.target = alvo
            animando = true
        }
    }
    // Larga as alturas das linhas fora de `ficam` (um objeto pelos ids); sem ele, todas (mod:
    // OnOpen, 51940, e Layout, 52315).
    function largaAlturas(ficam) {
        let largou = false
        for (const id in alturas) {
            if (ficam && id in ficam)
                continue
            alturas[id].destroy()
            delete alturas[id]
            largou = true
        }
        if (largou)
            versaoDasAlturas++
    }
    // O painel fechou: as que saíam saem de vez, e as que chegavam já chegaram.
    function termina() {
        for (const id in salas) {
            if (salas[id].target === 0)
                saiu(Number(id))
            salas[id].destroy()
        }
        salas = {}
        versaoDasSalas++
    }

    function avancar(segundos) {
        let mexendo = false
        const paradas = []
        for (const id in salas) {
            salas[id].advance(segundos)
            if (salas[id].moving)
                mexendo = true
            else
                paradas.push(id)
        }
        for (const id in alturas) {
            alturas[id].advance(segundos)
            mexendo = mexendo || alturas[id].moving
        }
        animando = mexendo
        // A que saiu deixa o modelo ainda sem sala: largada antes, ela voltaria a ocupar a
        // linha inteira por um instante e empurraria as de baixo.
        for (const id of paradas) {
            if (salas[id].target === 0)
                saiu(Number(id))
            salas[id].destroy()
            delete salas[id]
            versaoDasSalas++
        }
    }
}
