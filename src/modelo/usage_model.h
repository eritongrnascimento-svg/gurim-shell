// O uso do processador, da memória e da memória de vídeo e a velocidade da rede na ilha (usageCpu,
// usageRam, usageVram e islandNetSpeed; mod: UsageDetails, 49931, o item, 105697 e 105802, o desenho,
// 109361 e 109403, UsagePanel, 50381, OnUsage, 101552, e UsageText, 101591): o item dos três (um nome
// pequeno sobre o valor, que conta até o novo em 0,8 s), o da velocidade da rede (o enviado sobre o
// recebido) e o painel com uma aba para cada um: gráficos das últimas 60 medidas, que andam um passo a
// cada nova, e os números em retângulos. Quem mede é o UsageSource (usage_binding.h); aqui só se
// guarda e se mostra, e se diz o que o painel e as opções precisam que se meça.
#pragma once

#include "usage_state.h"

#include <QColor>
#include <QObject>
#include <QVariantList>

#include <functional>

class UsageModel : public QObject {
    Q_OBJECT
    // Os três do item, na ordem do mod (CPU, RAM, VRAM), só os ligados: {kind, name, icon, text}.
    Q_PROPERTY(QVariantList usages READ usages NOTIFY valuesChanged)
    Q_PROPERTY(bool usageShown READ usageShown NOTIFY optionsChanged)
    Q_PROPERTY(bool netShown READ netShown NOTIFY optionsChanged)
    // A velocidade da rede: "↑ 12K" sobre "↓ 3.4M" (mod: 105804), e a dica (110742).
    Q_PROPERTY(QString netUp READ netUp NOTIFY valuesChanged)
    Q_PROPERTY(QString netDown READ netDown NOTIFY valuesChanged)
    Q_PROPERTY(QString netTip READ netTip CONSTANT)
    // O painel: a aba (0 CPU, 1 RAM, 2 VRAM, 3 rede), o título, os gráficos, os números, e quanto os
    // gráficos ainda têm de andar (1 a 0).
    Q_PROPERTY(int kind READ kind NOTIFY panelChanged)
    Q_PROPERTY(QString title READ title NOTIFY panelChanged)
    Q_PROPERTY(QVariantList tabs READ tabs NOTIFY panelChanged)
    Q_PROPERTY(QVariantList graphs READ graphs NOTIFY panelChanged)
    Q_PROPERTY(QVariantList tiles READ tiles NOTIFY panelChanged)
    Q_PROPERTY(double shift READ shift NOTIFY panelChanged)
    // Algo ainda anda (um número contando, os gráficos andando): quem desenha pede quadros.
    Q_PROPERTY(bool animating READ animating NOTIFY valuesChanged)
    // Gurim OS: o "CPU 12%" da barra do layout Gurim 11 (sem contar: o número muda direto).
    Q_PROPERTY(QString cpuText READ cpuText NOTIFY valuesChanged)
    Q_PROPERTY(QString ramText READ ramText NOTIFY valuesChanged)
    Q_PROPERTY(QString vramText READ vramText NOTIFY valuesChanged)
    Q_PROPERTY(QVariantList meters READ meters NOTIFY metersChanged)

public:
    enum Kind { Cpu = 0, Ram = 1, Gpu = 2, Net = 3 };
    Q_ENUM(Kind)
    using QObject::QObject;

    // Quanto leva um valor a contar até o novo (mod: kUsageChangeSeconds, 49927), e o passo dos gráficos
    // (AnimateContents, 50495).
    static constexpr double kChangeSeconds = 0.8;
    static constexpr double kShiftSeconds = 0.45;

    // As quatro opções.
    void setOptions(bool cpu, bool ram, bool vram, bool net);
    // O grupo está na pílula: alguma opção ligada (mod: AnyUsageShown, 42160), ou o lugar próprio do app em
    // foco o mostra (mod: GroupWanted, 101340, place->own).
    bool usageShown() const { return optionsOn() || m_forApp; }
    // Alguma das três opções ligada; sem nenhuma, o app em foco mostra as três (mod: 105700).
    bool optionsOn() const { return m_cpu || m_ram || m_vram; }
    void setForApp(bool on);
    // Gurim OS: a barra do Gurim 11 mostra o processador, então ele é medido mesmo fora da ilha.
    void setForBar(bool usage, bool gpu, bool net);
    // Gurim OS: o cartão do monitor no menu de apps, enquanto está à vista.
    Q_INVOKABLE void setForMenu(bool on);
    bool menuOpen() const { return m_menu; }
    // As linhas dele: {key, name, percent (-1, não se sabe), detail}.
    QVariantList meters() const;
    QString cpuText() const;
    QString ramText() const { return valueText(Ram); }
    QString vramText() const { return valueText(Gpu); }
    bool netShown() const { return m_net; }
    bool cpuOn() const { return m_cpu; }
    bool ramOn() const { return m_ram; }
    bool vramOn() const { return m_vram; }
    // As animações (mod: AnimationSeconds, 2956): sem elas o valor salta; só com as parciais também.
    void setAnimations(int level, int speed);

    // O que se mediu (mod: OnUsage, 101552, e OnNetSpeedTimer, 101794).
    void setDetails(const UsageDetails &details);
    void setNet(const NetUsage &net);
    const UsageDetails &details() const { return m_details; }
    const NetUsage &net() const { return m_netData; }

    QVariantList usages() const;
    QString netUp() const;
    QString netDown() const;
    QString netTip() const;
    // O valor de um dos três como se mostra agora, contando (mod: UsageText, 101591).
    Q_INVOKABLE QString valueText(int index) const;

    // O painel (mod: UsagePanel).
    int kind() const { return m_kind; }
    QString title() const;
    QVariantList tabs() const;
    QVariantList graphs() const;
    QVariantList tiles() const;
    double shift() const;
    // O painel abriu ou fechou: o que se mede o segue (mod: OnOpen e OnClose, 50441 e 50451).
    void setPanelOpen(bool open);
    bool panelOpen() const { return m_open; }
    // O botão do painel da rede (mod: OpenTaskManager, 50487): o Monitor do Sistema.
    Q_INVOKABLE void setKind(int kind);
    Q_INVOKABLE void openSystemMonitor() { emit systemMonitorRequested(); }

    // O que o sistema precisa medir (mod: UpdateUsageWatch, 101463, e UpdateNetSpeedWatch, 101762).
    bool wantsUsage() const { return usageShown() || m_barUsage || m_menu || (m_open && m_kind != Net); }
    bool wantsGpu() const { return m_vram || m_barGpu || m_menu || (m_forApp && !optionsOn()) || (m_open && m_kind == Gpu); }
    bool fast() const { return m_menu || (m_open && m_kind != Net); }
    bool wantsNet() const { return m_net || m_barNet || (m_open && m_kind == Net); }

    // O tempo é o do relógio (em segundos, o dos testes é trocado por setClock): o que conta e o que anda é
    // função dele, de modo que cada quadro de cada pílula o lê sem avançá-lo (há um por entalhe).
    bool animating() const;
    void setClock(std::function<double()> clock) { m_clock = std::move(clock); }

signals:
    void valuesChanged();
    void metersChanged();
    void optionsChanged();
    void panelChanged();
    // O que se mede mudou: a opção, a aba ou o painel.
    void demandChanged();
    void systemMonitorRequested();

private:
    float change(int index) const;
    double shown(int index) const;
    double changeSeconds() const;
    double now() const;

    bool m_cpu = false;
    bool m_ram = false;
    bool m_vram = false;
    bool m_net = false;
    bool m_forApp = false;
    bool m_barUsage = false;
    bool m_menu = false;
    bool m_barGpu = false;
    bool m_barNet = false;
    UsageDetails m_details;
    NetUsage m_netData;
    // O valor de cada um (por cento, por cento, megabytes), de onde conta e para onde, e quando mudou
    // (-1: sem contar, os desconhecidos vão direto).
    double m_from[3] = {-1, -1, -1};
    double m_to[3] = {-1, -1, -1};
    double m_changedAt[3] = {-1, -1, -1};
    std::function<double()> m_clock;
    int m_kind = Cpu;
    bool m_open = false;
    // Quando os gráficos começaram a andar (-1: parados).
    double m_shiftAt = -1;
    double m_shownAt = 0;
    int m_level = 0;
    int m_speed = 125; // como o da ilha (IslandModel::m_animationSpeed)
};
