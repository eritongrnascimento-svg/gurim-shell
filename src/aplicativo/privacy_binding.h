// Liga os indicadores de privacidade de uma ilha às três fontes do sistema (as gravações do servidor
// de som, os processos com a câmera aberta e o GeoClue2), que só olham enquanto uma ilha quer (mod:
// UpdatePrivacyWatch, 110638, que liga o vigia se alguma ilha tem a opção): o que está em uso vai ao
// modelo (mod: g_privacy e OnPrivacy, 110663; cada ilha o recebe, 118916) e o clique num ícone volta
// ao aplicativo, que abre a página das Configurações do Sistema (mod: 118403). O que abre as
// configurações entra como `settings`: o aplicativo passa o do sistema, os testes um que só anota.
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "fontes/privacy_source.h"
#include "fontes/process_launcher.h"
#include "modelo/island_model.h"

#include <QCoreApplication>

#include <functional>

inline void bindPrivacy(PrivacySource &microphone, PrivacySource &camera, PrivacySource &location, SettingsStore &store, IslandModel &model,
                        std::function<void(const QString &)> settings)
{
    PrivacyModel *privacy = model.privacy();
    // As fontes olham enquanto o item está ligado em alguma ilha.
    auto want = [&microphone, &camera, &location, &store, &model] {
        const bool on = store.value(QStringLiteral("islandPrivacy")).toInt() != 0;
        microphone.setWanted(&model, on);
        camera.setWanted(&model, on);
        location.setWanted(&model, on);
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &model, [want](const QString &key) {
        if (key == QLatin1String("islandPrivacy"))
            want();
    });
    want();
    auto update = [&microphone, &camera, &location, privacy] {
        const QString separator = QStringLiteral(", ");
        privacy->setUse({microphone.apps().join(separator), camera.apps().join(separator), location.apps().join(separator)});
    };
    for (PrivacySource *source : {&microphone, &camera, &location})
        QObject::connect(source, &PrivacySource::changed, privacy, update);
    update();
    QObject::connect(privacy, &PrivacyModel::settingsRequested, &model, [settings = std::move(settings)](const QString &kind) { settings(kind); });
}

// O clique num ícone (mod: 118403-118415): o mod abre a página da coisa nas Configurações do Windows
// (ms-settings:privacy-microphone, -webcam e -location). No Plasma o microfone tem a dele (o Som,
// kcm_pulseaudio); a câmera e a localização não têm página própria, e o mais perto é a das permissões dos
// apps Flatpak (kcm_flatpak, do flatpak-kcm: o acesso de cada app aos dispositivos e ao portal), que nem
// toda instalação tem (`permissionsPage`: o aplicativo diz se o arquivo dela existe); sem ela abre a
// janela geral. Sempre pela porta ProcessLauncher.
inline void openPrivacySettings(ProcessLauncher &launcher, const QString &kind, bool permissionsPage)
{
    const QString page = kind == QLatin1String("microphone") ? QStringLiteral("kcm_pulseaudio")
        : permissionsPage                                    ? QStringLiteral("kcm_flatpak")
                                                             : QString();
    launcher.run(QStringLiteral("systemsettings"), page.isEmpty() ? QStringList{} : QStringList{page});
}

// Cada parte que não dá para observar diz o motivo, à mostra como o catálogo mostra o das outras opções
// (decisão 0002): com nenhuma observável, a opção esmaece com os três; com alguma, ela segue ligável e
// o aviso sob o nome dela diz o que falta (a parte que não acende e o que uma parte vê só em parte,
// como o nome do app da câmera pelo portal).
inline void bindPrivacyOptions(PrivacySource &microphone, PrivacySource &camera, PrivacySource &location, OptionsCatalog &catalog)
{
    auto apply = [&microphone, &camera, &location, &catalog] {
        QStringList reasons;
        QStringList limits;
        const struct {
            const char *name;
            const PrivacySource *source;
        } parts[] = {{"Microfone", &microphone}, {"Câmera", &camera}, {"Localização", &location}};
        for (const auto &part : parts) {
            const QString name = QCoreApplication::translate("bindings", part.name) + QStringLiteral(": ");
            if (!part.source->available())
                reasons << name + part.source->unavailable();
            else if (!part.source->limit().isEmpty())
                limits << name + part.source->limit();
        }
        const QStringList id{QStringLiteral("pref:Privacy")};
        const QString separator = QStringLiteral("; ");
        catalog.setSourceMissing(id, reasons.size() == 3 ? reasons.join(separator) : QString());
        // Com alguma parte observável, as que faltam também ficam escritas (nada some).
        const QStringList notes = reasons.size() == 3 ? QStringList{} : reasons + limits;
        catalog.setSourceNote(id, notes.isEmpty() ? QString()
                                                  : QCoreApplication::translate("bindings", "Sem ver tudo: ") + notes.join(separator));
    };
    for (PrivacySource *source : {&microphone, &camera, &location})
        QObject::connect(source, &PrivacySource::availableChanged, &catalog, apply);
    apply();
}
