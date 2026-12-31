// Liga o uso do processador, da memória e da memória de vídeo e a velocidade da rede de uma ilha à fonte,
// que é uma só para todas as ilhas (mod: UpdateUsageWatch, 101463, que mede para todas as ilhas, e
// UpdateNetSpeedWatch, 101762): a fonte só mede o que alguma ilha quer, ou seja, o que o item mostra
// ou o painel aberto precisa (o processador e a memória, a placa, a cada segundo, a rede); o que ela
// mede vai ao modelo, e abrir o painel pede uma medida na hora (mod: OnUsagePanelChanged, 101524).
// O botão do painel da rede abre o monitor do sistema pelo próprio modelo da ilha.
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "catalogo/options_catalog.h"
#include "fontes/usage_source.h"
#include "modelo/island_model.h"

#include <QObject>

inline void bindUsage(UsageSource &source, IslandModel &model)
{
    UsageModel *usage = model.usage();
    // O cliente é a ilha, não o modelo do uso: ele sai antes dela, e o aviso de que ela saiu chega à fonte
    // com o modelo já desfeito.
    auto demand = [&source, &model, usage] {
        source.setDemand(&model, {usage->wantsUsage(), usage->wantsGpu(), usage->fast(), usage->wantsNet()});
    };
    QObject::connect(usage, &UsageModel::demandChanged, usage, [&source, usage, demand] {
        demand();
        if ((usage->panelOpen() || usage->menuOpen()) && usage->fast())
            source.wake();
    });
    QObject::connect(&source, &UsageSource::measured, usage, [&source, usage] { usage->setDetails(source.details()); });
    QObject::connect(&source, &UsageSource::netMeasured, usage, [&source, usage] { usage->setNet(source.net()); });
    demand();
    usage->setDetails(source.details());
    usage->setNet(source.net());
}

// A memória de vídeo só se lê nas placas AMD (os arquivos mem_info_vram_* do driver): sem eles a opção
// esmaece com o motivo (decisão 0002), e o resto segue.
inline void bindUsageOptions(UsageSource &source, OptionsCatalog &catalog)
{
    catalog.setSourceMissing({QStringLiteral("pref:UsageVram")}, source.vramUnavailable());
}
