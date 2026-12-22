// Liga o visualizador de uma ilha à fonte de níveis de áudio, que é uma só para todas: os
// picos vão a cada ilha, e a fonte ouve enquanto alguma quer. A ilha principal (`main`) anota os apps
// ouvidos na lista vizApps de `store`, a da ilha principal para todas (mod: NoteHeardApps só na
// principal, 114056). Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "fontes/audio_level_source.h"
#include "modelo/island_model.h"

#include <QCoreApplication>

#include <algorithm>

// Quem quer ouvir: a fonte ouve enquanto alguma ilha quer (mod: cada ilha tem o seu medidor,
// m_vizMeter, 113637). Um por fonte, filho dela.
class VisualizerListeners : public QObject {
public:
    static VisualizerListeners &of(AudioLevelSource &source)
    {
        // Sem Q_OBJECT (arquivo só de cabeçalho): achado pelo nome, não por qobject_cast.
        auto *found = static_cast<VisualizerListeners *>(source.findChild<QObject *>(QStringLiteral("ouvintes"), Qt::FindDirectChildrenOnly));
        return found ? *found : *new VisualizerListeners(source);
    }

    void add(VisualizerModel *visualizer)
    {
        m_all.append(visualizer);
        connect(visualizer, &VisualizerModel::listeningChanged, this, &VisualizerListeners::update);
        connect(visualizer, &QObject::destroyed, this, [this, visualizer] {
            m_all.removeOne(visualizer);
            update();
        });
        update();
    }

private:
    explicit VisualizerListeners(AudioLevelSource &source) : QObject(&source), m_source(source) { setObjectName(QStringLiteral("ouvintes")); }

    void update()
    {
        m_source.setListening(std::any_of(m_all.begin(), m_all.end(), [](const VisualizerModel *v) { return v->listening(); }));
    }

    AudioLevelSource &m_source;
    QList<VisualizerModel *> m_all;
};

inline void bindVisualizer(SettingsStore &store, AudioLevelSource &source, IslandModel &model, bool main)
{
    VisualizerModel *visualizer = model.visualizer();
    QObject::connect(&source, &AudioLevelSource::peaks, visualizer, &VisualizerModel::setPeaks);
    const QString key = QStringLiteral("vizApps");
    QObject::connect(&store, &SettingsStore::valueChanged, visualizer, [&store, visualizer, key](const QString &changed) {
        if (changed == key)
            visualizer->setApps(store.value(key).toString());
    });
    visualizer->setApps(store.value(key).toString());
    VisualizerListeners::of(source).add(visualizer);
    if (!main)
        return;
    visualizer->setNotesApps(true);
    QObject::connect(visualizer, &VisualizerModel::appsChosen, &store,
                     [&store, key](const QString &text) { store.setValue(key, text); });
}

// Sem ouvir a saída padrão, as opções do visualizador ficam esmaecidas com o motivo (decisão
// 0002).
inline void bindVisualizerOptions(AudioLevelSource &source, OptionsCatalog &catalog)
{
    auto apply = [&source, &catalog] {
        catalog.setSourceMissing({QStringLiteral("pref:Visualizer"), QStringLiteral("slider:18"), QStringLiteral("slider:20"),
                                  QStringLiteral("slider:21"), QStringLiteral("slider:22"), QStringLiteral("lyricsApps:1"),
                                  QStringLiteral("choice:VisualizerColor"), QStringLiteral("pref:VisualizerSmooth")},
                                 source.available() ? QString()
                                                    : QCoreApplication::translate("bindings", "O servidor de som não deixa ouvir a saída"));
    };
    QObject::connect(&source, &AudioLevelSource::availableChanged, &catalog, apply);
    apply();
}
