// Uma parte da ilha com pílula e linha próprias: a ilha inteira, ou um entalhe.
// O estado é de cada parte; as opções são da ilha.
#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

#include <optional>

class IslandModel;

class IslandPart : public QObject {
    Q_OBJECT
    // Pílula ou linha, e a seta de minimizar.
    Q_PROPERTY(bool minimized READ minimized NOTIFY minimizedChanged)
    Q_PROPERTY(bool lineGrown READ lineGrown NOTIFY lineGrownChanged)
    Q_PROPERTY(bool arrowKeepsOpen READ arrowKeepsOpen NOTIFY arrowChanged)
    Q_PROPERTY(bool keptOpen READ keptOpen NOTIFY arrowChanged)
    Q_PROPERTY(bool pointerOnPill MEMBER m_pointerOnPill WRITE setPointerOnPill)
    Q_PROPERTY(bool pointerOnLine MEMBER m_pointerOnLine WRITE setPointerOnLine)
    Q_PROPERTY(bool pointerOnGear MEMBER m_pointerOnGear)
    Q_PROPERTY(bool gearVisible READ gearVisible NOTIFY gearVisibleChanged)
    Q_PROPERTY(bool gearLeaving READ gearLeaving NOTIFY gearVisibleChanged)
    Q_PROPERTY(bool gearClickable READ gearClickable NOTIFY gearVisibleChanged)
    // Uma bolha de texto no lugar da engrenagem, no mesmo relógio dela (mod: ShowTextBubble, 110250,
    // e m_gearText): o texto, ainda escrito enquanto esmaece, e se ela está à mostra (falso:
    // esmaecendo ou fora).
    Q_PROPERTY(QString textBubble READ textBubble NOTIFY textBubbleChanged)
    Q_PROPERTY(bool textBubbleShown READ textBubbleShown NOTIFY textBubbleChanged)
    // Onde fica o meio dela na superfície, sob o item de quem a pediu (m_gearX); negativo: o meio da
    // pílula.
    Q_PROPERTY(qreal textBubbleX READ textBubbleX NOTIFY textBubbleChanged)
    // A linha: a opacidade (0 depois de apagar).
    Q_PROPERTY(qreal lineOpacity READ lineOpacity NOTIFY lineOpacityChanged)
    Q_PROPERTY(bool lineFaded READ lineFaded NOTIFY lineOpacityChanged)
    // O entalhe: -1 a ilha inteira, 0 esquerda, 1 meio, 2 direita; o que há nele.
    Q_PROPERTY(int place READ place CONSTANT)
    Q_PROPERTY(bool hasClock READ hasClock NOTIFY notchChanged)
    Q_PROPERTY(bool hasArrow READ hasArrow NOTIFY notchChanged)
    Q_PROPERTY(bool hasVolume READ hasVolume NOTIFY notchChanged)
    Q_PROPERTY(bool hasControlCenter READ hasControlCenter NOTIFY notchChanged)
    // Esta parte é a pílula inteira ou o entalhe da bateria (mod: InThisNotch(PillGroup::Battery), 73636).
    Q_PROPERTY(bool inBatteryNotch READ inBatteryNotch NOTIFY notchChanged)
    Q_PROPERTY(bool hasMedia READ hasMedia NOTIFY notchChanged)
    Q_PROPERTY(bool hasTray READ hasTray NOTIFY notchChanged)
    Q_PROPERTY(bool lineOpens READ lineOpens NOTIFY notchChanged)
    // Os itens à mostra aqui, na ordem escolhida: "apps", "tray", "controlCenter", "volume",
    // "clock", "bell", "media" e as linhas separadoras ("line:<número>") entre dois deles (mod:
    // PillSeparatorAmounts).
    Q_PROPERTY(QStringList items READ items NOTIFY notchChanged)
public:
    IslandPart(IslandModel *island, int place, QObject *parent);

    bool minimized() const { return m_minimized; }
    // A linha sob o mouse: 96 de largura e 3 a mais de altura.
    bool lineGrown() const { return m_minimized && m_pointerOnLine && lineOpens(); }
    // A seta mantém a ilha aberta em vez de minimizar (só vale com a opção de esconder).
    bool arrowKeepsOpen() const;
    bool keptOpen() const;
    // Deixada em paz pelo tempo de "Apagar a linha depois de" (islandLineFade).
    bool lineFaded() const;
    qreal lineOpacity() const;

    // A engrenagem sob a ilha, mostrada pelo botão direito; ela abre as Configurações.
    // Some sozinha no relógio da ilha (advanceTime), como no mod.
    bool gearVisible() const { return m_gearVisible; }
    // Escondida, ainda desenhada enquanto esmaece (mod: kGearBubbleOut).
    bool gearLeaving() const { return !m_gearVisible && m_gearSeconds > 0; }
    // Recebe o clique e o mouse só com mais da metade à mostra, entrando ou saindo (mod: HitTest,
    // 117750).
    bool gearClickable() const;
    // Quanto está à mostra, de 0 a 1 (um pouco mais ao quicar): GearAmount do mod (111930-111945).
    // `in`: os segundos desde que apareceu; `out`: desde que começou a sair (negativo: não saiu).
    // Os dois na velocidade das animações; o desenho conta os seus no relógio de quadros.
    Q_INVOKABLE double gearAmount(double in, double out) const;
    // O mesmo para a dica do ícone (TipAmount, 117064): `in` e `out` em segundos desde que entrou e saiu.
    Q_INVOKABLE double tipAmount(double in, double out) const;
    Q_INVOKABLE void showGear();
    Q_INVOKABLE void hideGear();
    QString textBubble() const { return m_textBubble; }
    // Mod: TextBubbleShown (74221).
    bool textBubbleShown() const { return m_gearVisible && !m_textBubble.isEmpty(); }
    // Por 1,6 s, no lugar da engrenagem, que a bolha troca sem entrar de novo (mod 110250-110273).
    // `x`: o meio sob o item, na superfície (mod: ShowTextBubble(text, x), 110250); -1, o da pílula.
    Q_INVOKABLE void showTextBubble(const QString &text, qreal x = -1);
    qreal textBubbleX() const { return m_textBubbleX; }
    // Esmaece agora, se é este o texto à mostra (mod: HideShelfBubble, 117569).
    Q_INVOKABLE void hideTextBubble(const QString &text);

    int place() const { return m_place; }
    bool hasClock() const;
    // Entalhes que escondem juntos têm uma só seta (mod: HasNotchArrow).
    bool hasArrow() const;
    // O item de volume fica aqui (quando à mostra).
    bool hasVolume() const;
    // O ícone da Central de controle fica aqui (quando à mostra).
    bool hasControlCenter() const;
    bool inBatteryNotch() const;
    // O item "o que está tocando" fica aqui (quando à mostra).
    bool hasMedia() const;
    // Os ícones da bandeja ficam aqui (quando à mostra).
    bool hasTray() const;
    QStringList items() const;
    // Onde cada item está na pílula: o meio dele, a partir da ponta da pílula (o mesmo `meio` do
    // clique). Quem desenha a pílula o diz a cada mudança (mod: IslandSlot::rect, 117897); item
    // fora da lista não está na pílula.
    Q_INVOKABLE void setItemMiddles(const QVariantMap &middles);
    std::optional<double> itemMiddle(const QString &item) const;
    // Sem itens além da seta.
    bool empty() const;
    // Escondido por estar vazio (islandNotchHideEmpty; mod: NotchGoneWanted).
    bool gone() const;
    // A linha deste entalhe aparece e abre a ilha (islandNotchOpen; mod: LineOpens).
    bool lineOpens() const;

    // O mouse sobre a pílula aberta, e sobre a linha (a faixa junto à borda da tela).
    void setPointerOnPill(bool on) { m_pointerOnPill = on; }
    void setPointerOnLine(bool on);

public slots:
    void clickLine();
    void clickArrow();

signals:
    void minimizedChanged();
    void lineGrownChanged();
    void arrowChanged();
    void gearVisibleChanged();
    void textBubbleChanged();
    void lineOpacityChanged();
    // Mudou o que há no entalhe, a seta ou a linha que abre.
    void notchChanged();

protected:
    void setMinimized(bool minimized);
    // O tempo que passou, para a espera de esconder desta parte e das que escondem com ela.
    void tick(double seconds);
    // A linha deixada em paz, para apagar depois de um tempo.
    void ageLine(double seconds);
    // A engrenagem à mostra, para sumir depois de um tempo.
    void ageGear(double seconds);

private:
    friend class IslandModel;

    // As partes que escondem e voltam juntas: os entalhes, ou só esta.
    QList<IslandPart *> group() const;
    // Em uso: o mouse nela, mantida pela seta, ou com a engrenagem (até acabar de sair) ou um
    // painel à mostra.
    bool inUse() const;
    void setGearVisible(bool visible);

    IslandModel *const m_island;
    const int m_place;
    bool m_minimized = false;
    bool m_keptOpen = false;
    bool m_pointerOnPill = false;
    bool m_pointerOnLine = false;
    bool m_gearVisible = false;
    bool m_pointerOnGear = false;
    double m_gearSeconds = 0; // o que falta para a engrenagem sair, ou acabar de esmaecer
    // Desde que ela apareceu e desde que começou a sair (-1: não saiu), na velocidade escolhida.
    double m_gearIn = 0;
    double m_gearOut = -1;
    QString m_textBubble;
    QHash<QString, double> m_itemMiddles;
    qreal m_textBubbleX = -1;
    double m_awaySeconds = 0;
    // Minimizada pela regra de esconder, e não pelo usuário: volta sozinha sem a janela.
    bool m_autoHidden = false;
    double m_lineAloneSeconds = 0;
};
