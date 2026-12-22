// A bandeja na ilha: os ícones dos aplicativos no grupo da bandeja da pílula (mod:
// PillGroup::Tray) e os pedidos de cada gesto. Não fala com o sistema: recebe o estado e
// emite pedidos; quem os liga à fonte da bandeja é aplicativo/tray_binding.h.
#pragma once

#include "tray_state.h"

#include <QObject>
#include <QStringList>
#include <QVariantList>

class TrayModel : public QObject {
    Q_OBJECT
    // O grupo na pílula: com a opção ligada e algum ícone à mostra (fixado ou não: "⋯").
    Q_PROPERTY(bool itemShown READ itemShown NOTIFY changed)
    // Os ícones fixados, na pílula, e os outros, que abrem de "⋯", na ordem guardada (os que
    // ela não tem, na ordem em que chegaram): {id, key, name, icon, pinned}; `icon` é o
    // endereço da imagem ("image://bandeja/..."), que muda quando o ícone muda.
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)
    Q_PROPERTY(QVariantList more READ more NOTIFY changed)
    // Como os outros abrem de "⋯" (islandTrayStyle): 0 de lado na pílula, 1 em uma grade sob
    // ela (islandTrayColumns colunas), 2 em uma lista com os nomes.
    Q_PROPERTY(int style READ style NOTIFY changed)
    Q_PROPERTY(int columns READ columns NOTIFY changed)
    // Na pílula: abertos ou não, e os à mostra, até trayListIsland por vez, rolados pela roda.
    Q_PROPERTY(bool listOpen READ listOpen NOTIFY changed)
    Q_PROPERTY(QVariantList openMore READ openMore NOTIFY changed)
    // O ícone que mostra o seu alfinete (o id), depois de dois segundos com o mouse nele.
    Q_PROPERTY(QString pinShown READ pinShown NOTIFY changed)
    // O menu aberto de um aplicativo, no nível mostrado: {id, label, enabled, separator,
    // toggle (0 nenhuma, 1 marca, 2 rádio), checked, submenu}; o título (o nome do aplicativo,
    // ou o do submenu) e quantos submenus abaixo do primeiro nível.
    Q_PROPERTY(QVariantList menu READ menu NOTIFY changed)
    Q_PROPERTY(QString menuTitle READ menuTitle NOTIFY changed)
    Q_PROPERTY(int menuDepth READ menuDepth NOTIFY changed)
public:
    using QObject::QObject;

    void setState(const TrayState &state);
    void setItemWanted(bool wanted); // islandTray
    // Os fixados e a ordem como o mod os guarda (trayPinned, trayOrder): uma chave por linha.
    void setArrangement(const QString &pinned, const QString &order);
    // islandTrayStyle, islandTrayColumns, trayListIsland e trayKeepOpen.
    void setListOptions(int style, int columns, int listCount, bool keepOpen);

    bool itemWanted() const { return m_wanted; }
    bool itemShown() const;
    QVariantList items() const;
    QVariantList more() const;
    int style() const { return m_style; }
    int columns() const { return m_columns; }
    bool listOpen() const { return m_listOpen; }
    QVariantList openMore() const;
    QString pinShown() const { return m_pinShown; }

    // "⋯": os outros abrem (ou fecham) na pílula, ou no painel sob ela, saindo de `anchor`.
    Q_INVOKABLE void clickMore(double anchor = 0);
    // A roda sobre a lista aberta na pílula: verdadeiro se ela rolou (então não vai ao aplicativo).
    Q_INVOKABLE bool wheelList(int dy);
    // O mouse sobre um ícone ("" nenhum); o tempo passa pela ilha (IslandModel::advanceTime).
    Q_INVOKABLE void hoverIcon(const QString &id);
    void advance(double seconds);
    // A imagem de um ícone, para o desenho; nula para um id desconhecido.
    QImage icon(const QString &id) const;

    // Gestos sobre um ícone, com o ponto da tela e o meio dele a partir da ponta esquerda da
    // pílula (de onde o menu sai). A roda: o ângulo do Qt, cada eixo à parte.
    // O clique vai ao aplicativo; o que é só menu (ItemIsMenu) abre o menu.
    Q_INVOKABLE void activate(const QString &id, int x, int y, double anchor = 0);
    // O clique direito: o menu do aplicativo, desenhado pela ilha; sem menu, o pedido vai a ele.
    Q_INVOKABLE void contextClick(const QString &id, int x, int y, double anchor = 0);
    // Fixar ou soltar: o botão do meio, ou o alfinete (mod: ToggleTrayPin).
    Q_INVOKABLE void togglePin(const QString &id);
    // Arrastado: antes do ícone `before` ("" no fim), na pílula (fixado) ou na lista.
    Q_INVOKABLE void move(const QString &id, const QString &before, bool pinned);
    Q_INVOKABLE void wheel(const QString &id, int dx, int dy);

    QVariantList menu() const;
    QString menuTitle() const;
    int menuDepth() const { return int(m_menuPath.size()); }
    // Uma linha do menu: o submenu abre no lugar; a linha comum vai ao aplicativo e fecha o
    // menu; a desativada e o separador não fazem nada.
    Q_INVOKABLE void clickMenuEntry(int entry);
    Q_INVOKABLE void menuBack();
    // O painel do menu fechou (IslandModel).
    void menuClosed();

signals:
    void changed();
    void activateRequested(const QString &id, int x, int y);
    void scrollRequested(const QString &id, int delta, Qt::Orientation orientation);
    void contextMenuRequested(const QString &id, int x, int y);
    void menuRequested(const QString &id, int parent);
    void menuEntryRequested(const QString &id, int entry);
    void menuCloseRequested();
    // Um painel da bandeja a abrir ("trayMenu") sob o ponto `anchor`, ou o aberto a fechar.
    void panelWanted(const QString &panel, double anchor);
    void panelDone();
    // Os fixados ou a ordem mudaram pela ilha: para gravar (trayPinned, trayOrder).
    void arrangementChosen(const QString &pinned, const QString &order);

private:
    const TrayItem *find(const QString &id) const;
    // Os à mostra (não passivos), na ordem guardada.
    QList<const TrayItem *> shown() const;
    QVariantList list(bool pinned) const;
    void arrangementChanged();
    void showMenu(const TrayItem &item, double anchor);
    // As linhas do nível mostrado.
    const QList<TrayMenuEntry> *menuLevel() const;

    TrayState m_state;
    QString m_menuItem;     // o item cujo menu a ilha mostra
    QList<int> m_menuPath;  // os submenus abertos, do primeiro nível para baixo
    void setListOpen(bool open);
    int listOverflow() const;

    int m_style = 0;
    int m_columns = 6;
    int m_listCount = 12;
    bool m_keepOpen = false;
    bool m_listOpen = false;
    int m_listScroll = 0; // o primeiro dos outros à mostra na pílula
    QString m_hover;
    double m_hoverSeconds = 0;
    QString m_pinShown;
    QStringList m_pinned; // chaves
    QStringList m_order;  // chaves, também de aplicativos que não estão abertos agora
    bool m_wanted = true;
    int m_revision = 0; // cresce a cada estado novo: o endereço dos ícones muda com ele
};
