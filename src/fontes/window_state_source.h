// Fonte do sistema: o estado das janelas (maximizada, sobre a ilha, tela cheia, aplicativo
// em primeiro plano). No Plasma vem de um script do KWin que avisa a Ilha por D-Bus
// (decisão 0002); ver kwin_window_state.h.
#pragma once

#include "modelo/dock_state.h"
#include "modelo/tiling_state.h"

#include <QList>
#include <QObject>
#include <QRect>
#include <QString>

// Uma janela comum, à mostra na área de trabalho atual. Coordenadas globais do compositor.
struct WindowInfo {
    QRect geometry;
    bool maximized = false;
    bool fullScreen = false;
    // O id do KWin (o que activate() pede) e o título; vazios numa fonte que não os dá.
    QString id;
    QString title;
};

// Um monitor e a parte dele que os painéis deixam livre. `name`: o do conector (QScreen::name).
struct ScreenInfo {
    QRect geometry;
    QRect usable;
    QString name;
};

// A janela ativa; com uma da própria Ilha ativa, a de antes. `appId` vazio: nenhuma.
struct ForegroundApp {
    QString appId;
    QString title;
    QRect geometry;
    bool maximized = false;
    bool fullScreen = false;
    // Uma janela comum de aplicativo; falso num menu ou painel do Plasma. `desktop`: a área de
    // trabalho (a janela do fundo do Plasma).
    bool normal = true;
    bool desktop = false;
    QString id; // o da janela, como em WindowInfo
};

class WindowStateSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    // Falso enquanto o script do KWin não respondeu: as opções que dependem dele ficam
    // esmaecidas com o motivo e a ilha segue sem elas.
    virtual bool available() const = 0;
    virtual QList<WindowInfo> windows() const = 0;
    virtual QList<ScreenInfo> screens() const = 0;
    virtual ForegroundApp foreground() const = 0;
    // Os painéis do Plasma à mostra ou escondidos, em coordenadas globais (o aviso da aba Dock,
    // decisão 0008); vazio sem a informação.
    virtual QList<QRect> plasmaPanels() const { return {}; }
    // O nome do monitor com o mouse; vazio sem a informação.
    virtual QString mouseScreen() const { return {}; }
    // Pede um relato novo: a área livre mudou sem nenhuma janela mudar (a faixa da ilha).
    virtual void refresh() {}
    // As janelas dos apps abertos, na ordem do KWin; vazio sem a informação.
    virtual QList<AppWindow> appWindows() const { return {}; }
    // Traz a janela de id `windowId` para a frente (mod: ActivateApp, 118622). Sem script, nada.
    virtual void activate(const QString &windowId) { Q_UNUSED(windowId) }
    // Minimiza e fecha a janela (a dock). Sem script, nada.
    virtual void minimize(const QString &windowId) { Q_UNUSED(windowId) }
    virtual void close(const QString &windowId) { Q_UNUSED(windowId) }

    // O mosaico do KWin (issue 86), no lugar do estado do komorebi: falso enquanto o KWin não o
    // oferece (sem script, ou um Plasma sem a API dos blocos).
    virtual bool tilingAvailable() const { return false; }
    // Um por monitor, com as áreas de trabalho e o layout (mod: KomorebiState, 64612).
    virtual QList<TilingMonitor> tiling() const { return {}; }
    // O que o menu do layout pede (mod: KomorebiMenuCommand, 64932): o layout do monitor `screen`
    // (nome da lista do mod, como Columns), o mosaico dele ligado ou desligado, e o monocle.
    virtual void setTilingLayout(const QString &screen, const QString &layout) { Q_UNUSED(screen) Q_UNUSED(layout) }
    virtual void setTiling(const QString &screen, bool on) { Q_UNUSED(screen) Q_UNUSED(on) }
    virtual void toggleMonocle(const QString &screen) { Q_UNUSED(screen) }
    // Os botões iniciar e parar (mod: KomorebiCommands, 40753): o mosaico de todos os monitores.
    virtual void setTilingAll(bool on) { Q_UNUSED(on) }
    // O editor de blocos do KWin, pelo atalho público dele (Meta+T): o que o whkd do mod dá, as
    // teclas do mosaico (KomorebiWhkd, 40755).
    virtual void openTileEditor() {}
    // O foco que segue o mouse do KWin, no lugar do masir (KomorebiMasir, 40758); desligado, o
    // foco volta a ser o do clique.
    virtual void setFocusFollowsMouse(bool on) { Q_UNUSED(on) }

signals:
    void changed();
};
