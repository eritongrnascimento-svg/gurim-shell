// O estado das janelas vindo do script do KWin (src/kwin/ilha-janelas).
//
// A Ilha oferece um objeto no D-Bus e pede ao KWin, por org.kde.kwin.Scripting, que
// carregue o script instalado junto com ela; o script chama Informar a cada mudança das
// janelas, com um relato em JSON. Carregar ao iniciar (em vez de ligar o script no kwinrc)
// faz o script mandar o estado inicial e dispensa mexer na configuração do KWin.
// A interface de scripts do KWin é interna (decisão 0002): se faltar, a fonte fica
// indisponível e a ilha segue sem ela.
#pragma once

#include "window_state_source.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>

class KWinWindowState : public WindowStateSource {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.ilha.Janelas")
public:
    static inline const QString kService = QStringLiteral("io.github.ilha");
    static inline const QString kPath = QStringLiteral("/Janelas");
    static inline const QString kInterface = QStringLiteral("io.github.ilha.Janelas");
    // O nome do pacote do script: o mesmo de metadata.json, para descarregar também a
    // cópia que o usuário tenha ligado nas Configurações do Sistema.
    // Não é o nome do pacote instalado ("ilha-janelas"): o Scripting.start() do KWin descarrega
    // todo script de pacote que não está habilitado no kwinrc, e a Ilha não o habilita (visto no
    // Plasma 6.8: carregado com o nome do pacote, saía logo depois do start).
    static inline const QString kScriptName = QStringLiteral("ilha-janelas-em-uso");

    // `scriptFile`: o main.js instalado; vazio, nada é carregado.
    KWinWindowState(const QDBusConnection &bus, const QString &scriptFile, QObject *parent = nullptr);
    ~KWinWindowState() override;

    bool available() const override { return m_available; }
    QList<WindowInfo> windows() const override { return m_windows; }
    QList<ScreenInfo> screens() const override { return m_screens; }
    ForegroundApp foreground() const override { return m_foreground; }
    QString mouseScreen() const override { return m_mouseScreen; }
    QList<QRect> plasmaPanels() const override { return m_panels; }
    QList<AppWindow> appWindows() const override { return m_appWindows; }
    void minimize(const QString &windowId) override { request({{QStringLiteral("op"), QStringLiteral("minimize")}, {QStringLiteral("id"), windowId}}); }
    void close(const QString &windowId) override { request({{QStringLiteral("op"), QStringLiteral("close")}, {QStringLiteral("id"), windowId}}); }
    // O KWin não avisa scripts quando a área livre muda: recarregado, o script relata de novo.
    void refresh() override { loadScript(); }
    void activate(const QString &windowId) override { request({{QStringLiteral("op"), QStringLiteral("activate")}, {QStringLiteral("id"), windowId}}); }
    // Um pedido ao script (decisão 0005): `op` e os argumentos dele, como em main.js. Vai na
    // próxima vez que o script perguntar (Pedir).
    void request(const QJsonObject &request);

    // O mosaico (issue 86): o que o script relata em `mosaic` e os pedidos dele (mosaicLayout,
    // mosaicTiling, mosaicAll e monocle).
    bool tilingAvailable() const override { return m_available && m_tilingReported; }
    QList<TilingMonitor> tiling() const override { return m_tiling; }
    void setTilingLayout(const QString &screen, const QString &layout) override;
    void setTiling(const QString &screen, bool on) override;
    void setTilingAll(bool on) override;
    void toggleMonocle(const QString &screen) override;
    // Meta+T: o atalho "Edit Tiles" do KWin, invocado pelo kglobalaccel (nunca registrado aqui).
    void openTileEditor() override;
    // kwinrc, [Windows] FocusPolicy: 1 o foco segue o mouse, 0 o do clique; o KWin relê pelo
    // reconfigure. O que havia antes fica no arquivo de estado da Ilha (setStateFile; sem ele, nada
    // se faz) e volta ao desligar, ao parar o mosaico e ao sair. `kwinConfig` vazio: o do usuário.
    void setFocusFollowsMouse(bool on) override;
    void setKWinConfigFile(const QString &file) { m_kwinConfigFile = file; }
    void setStateFile(const QString &file) { m_stateFile = file; }

public slots:
    // Chamado pelo script. Formato em src/kwin/ilha-janelas/contents/code/main.js.
    // Um relato que não se entende é ignorado.
    Q_SCRIPTABLE void Informar(const QString &json);
    // Chamado pelo script, que espera a resposta (a Ilha a dá quando houver pedidos, ou "[]"
    // depois de um tempo): um texto JSON com a lista dos pedidos.
    Q_SCRIPTABLE QString Pedir(const QDBusMessage &message);

private:
    void loadScript();
    void tryLoad(int attemptsLeft);
    void lose();

    QDBusConnection m_bus;
    QString m_scriptFile;
    bool m_available = false;
    QList<WindowInfo> m_windows;
    QList<ScreenInfo> m_screens;
    ForegroundApp m_foreground;
    QString m_mouseScreen;
    QList<QRect> m_panels;
    QList<AppWindow> m_appWindows;
    QList<TilingMonitor> m_tiling;
    bool m_tilingReported = false;
    QString m_kwinConfigFile;
    QString m_stateFile;
    QJsonObject m_saved;   // por monitor, a forma dos blocos de antes de desligar o mosaico (vem do script)
    QJsonObject m_monocle; // por monitor, a janela do monocle
    QJsonArray m_requests;
    QDBusMessage m_waiting; // a pergunta do script que espera resposta; sem argumentos, nenhuma
    bool m_isWaiting = false;
    QTimer m_keepAlive;
    void answer();
    QString takeRequests();
};
