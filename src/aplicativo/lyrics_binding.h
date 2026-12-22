// Liga as letras de uma ilha à fonte das letras, que é uma só para todas: o pedido do modelo vai
// à fonte e a resposta volta a cada ilha. A lista lyricsApps fica em `store`, as configurações
// da ilha principal, para todas as ilhas (mod: um valor da conta, não do perfil, 56118): lida
// dali e gravada ali quando um app novo toca. Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "fontes/lyrics_source.h"
#include "modelo/island_model.h"

inline void bindLyrics(SettingsStore &store, LyricsSource &source, IslandModel &model)
{
    LyricsModel *lyrics = model.lyrics();
    const QString key = QStringLiteral("lyricsApps");
    QObject::connect(lyrics, &LyricsModel::fetchRequested, &source, &LyricsSource::fetch);
    QObject::connect(&source, &LyricsSource::answered, lyrics, &LyricsModel::answer);
    QObject::connect(lyrics, &LyricsModel::appsChosen, &store,
                     [&store, key](const QString &text) { store.setValue(key, text); });
    QObject::connect(&store, &SettingsStore::valueChanged, lyrics, [&store, lyrics, key](const QString &changed) {
        if (changed == key)
            lyrics->setApps(store.value(key).toString());
    });
    lyrics->setApps(store.value(key).toString());
    // Uma música que já tocava antes da ligação: pedida agora, com a fonte ligada.
    lyrics->refresh();
}
