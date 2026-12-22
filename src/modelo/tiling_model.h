// O mosaico do KWin na ilha, no lugar do komorebi do mod: o layout e as áreas de trabalho do
// monitor na pílula (mod: PillGroup::KomorebiLayout, 105986), o menu que troca o layout
// (KomorebiPanel, 65320) e a seção com os botões iniciar, parar e recarregar (ControlId::Komorebi,
// 40559 e 88635). O estado vem do script do KWin (tiling_state.h); o que se pede volta por sinais,
// que a ligação leva à fonte. Nada aqui toca o KWin.
#pragma once

#include "tiling_state.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVariantList>

class TilingModel : public QObject {
    Q_OBJECT
    // O item está à mostra: a opção ligada e o monitor da ilha no relato do KWin (mod: 101408).
    Q_PROPERTY(bool shown READ shown NOTIFY changed)
    // A bolinha de cada área de trabalho deste monitor, com mais de uma e sem as vazias se a
    // opção pede (mod: 106005): {index, id, text, here, windows}; text é a dica.
    Q_PROPERTY(QVariantList dots READ dots NOTIFY changed)
    // O que a pílula mostra do monitor (mod: KomorebiLayoutName, 64770) e o ícone dele
    // (KomorebiIconOf, 64797; -1 sem um, o layout personalizado).
    Q_PROPERTY(QString layoutName READ layoutName NOTIFY changed)
    // O nome e o ícone juntos ({name, icon}), para o desenho trocar um e outro de uma vez só.
    Q_PROPERTY(QVariantMap look READ look NOTIFY changed)
    Q_PROPERTY(int layoutIcon READ layoutIcon NOTIFY changed)
    // A dica do item (mod: 110710).
    Q_PROPERTY(QString tip READ tip NOTIFY changed)
    // As linhas do menu (mod: KomorebiPanel::Layout, 65414): {id, name, icon, checked, enabled,
    // reason, separator}; os layouts, e depois o mosaico, o monocle e a pausa.
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    // A seção do mosaico na Central (mod: 88637): se o KWin o oferece, se está ligado, o botão
    // que roda, o texto sob os botões e quais botões servem (mod: KomorebiEnabled, 75996).
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool running READ running NOTIFY changed)
    Q_PROPERTY(int busy READ busy NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QVariantList buttons READ buttons NOTIFY changed)
public:
    // Os ícones das linhas depois dos layouts, como no mod (64761): o mosaico, o monocle, a
    // pausa e o mosaico desligado (flutuante).
    enum Icon { Columns, Rows, Grid, Bsp, VerticalStack, HorizontalStack, Ultrawide, RightMain, Scrolling,
                RowTiling, RowMonocle, RowPause, Floating };
    Q_ENUM(Icon)
    // Os botões da seção (mod: kGlyphs, 88641): iniciar, parar, recarregar.
    enum Button { Start, Stop, Reload };
    Q_ENUM(Button)

    explicit TilingModel(QObject *parent = nullptr);

    // As opções: o layout na pílula (islandKomorebiLayout), as áreas sem janelas de fora
    // (islandKomorebiHideEmpty), e o que os botões levam junto (komorebiWhkd e komorebiMasir).
    void setOptions(bool layout, bool hideEmpty, bool whkd, bool masir);
    bool layoutWanted() const { return m_layoutWanted; }
    // O KWin oferece o mosaico, o monitor desta ilha no relato (ou nenhum), e se algum monitor
    // está com ele ligado.
    void setState(bool available, const TilingMonitor *monitor, bool anyTiling);

    bool shown() const { return m_layoutWanted && m_present; }
    // Há o monitor desta ilha no relato, com a opção ligada ou não.
    bool present() const { return m_present; }
    QVariantList dots() const;
    QString layoutName() const;
    QVariantMap look() const { return {{QStringLiteral("name"), layoutName()}, {QStringLiteral("icon"), layoutIcon()}}; }
    int layoutIcon() const;
    QString tip() const;
    QVariantList rows() const;
    bool available() const { return m_available; }
    bool running() const { return m_running; }
    int busy() const { return m_busy; }
    QString status() const;
    QVariantList buttons() const;

    // A dica da bolinha (mod: KomorebiWorkspaceName, 64969).
    QString dotTip(int index) const;
    // O nome de um layout na lista do mod (kKomorebiLayouts, 64743), ou "" se não o conhece.
    static QString layoutTitle(const QString &id);

    // O clique numa linha do menu (mod: KomorebiPanel::OnMouseUp, 65388): troca o layout, liga ou
    // desliga o mosaico, ou toma o monitor com a janela em foco.
    Q_INVOKABLE void chooseRow(int row);
    // O clique na bolinha: outra área de trabalho neste monitor; a mostrada, nada (mod: 118613).
    Q_INVOKABLE void chooseDot(int index);
    // O clique num botão da seção (mod: ControlPanel::RunKomorebi, 76002).
    Q_INVOKABLE void runButton(int button);

signals:
    void changed();
    // Os pedidos à fonte (a ligação os leva): o monitor `screen` e o que mudar.
    void layoutRequested(const QString &screen, const QString &layout);
    void tilingRequested(const QString &screen, bool on);
    void monocleRequested(const QString &screen);
    void desktopRequested(const QString &id);
    void allRequested(bool on);
    void editorRequested();
    void focusFollowsMouseRequested(bool on);
    // A linha escolhida fecha o menu (mod: 65398).
    void closeRequested();

private:
    void settle();

    bool m_layoutWanted = false;
    bool m_hideEmpty = true; // islandKomorebiHideEmpty vale 1 sem nada guardado (mod: 121100)
    bool m_whkd = false;
    bool m_masir = false;
    bool m_available = false;
    bool m_present = false;
    bool m_focusChecked = false;
    bool m_running = false;
    TilingMonitor m_monitor;
    // O botão que rodou e espera o estado dizer que deu certo (mod: m_komorebiBusy, 76013), com
    // quanto faz; -1 nenhum.
    int m_busy = -1;
    QElapsedTimer m_busySince;
    QTimer m_busyTimer;
};
