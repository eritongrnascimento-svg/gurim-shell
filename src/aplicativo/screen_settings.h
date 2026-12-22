// A ilha de outra tela com perfil próprio (aba Monitores; mod: LoadMonitorProfile, 100108): as
// configurações da principal com as do perfil por cima, num armazenamento só na memória; o que se muda nela e é do perfil volta a ele.
// Usado pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/known_options.h"
#include "armazenamento/profiles.h"
#include "armazenamento/settings_store.h"

class ScreenSettings : public QObject {
public:
    // `profileKeys`: o que é do perfil; o resto (eventos, agendas) é gravado na principal.
    ScreenSettings(SettingsStore &main, Profiles &profiles, int id, const QStringList &profileKeys,
                   QObject *parent = nullptr)
        : QObject(parent), m_main(main), m_profiles(profiles), m_id(id), m_keys(profileKeys),
          m_store(QString(), knownOptions())
    {
        QVariantHash all;
        for (const QString &key : main.keys())
            all.insert(key, main.value(key));
        all.insert(own());
        m_store.setValues(all);
        // O que vem de fora (a principal, o perfil) entra sem voltar ao perfil.
        auto fill = [this](const QVariantHash &values) {
            m_filling = true;
            m_store.setValues(values);
            m_filling = false;
        };
        // O perfil é lido de novo a cada mudança: "Salvar o atual nele" e o perfil em uso, que
        // guarda cada mudança, não avisam por outro caminho.
        connect(&main, &SettingsStore::valueChanged, this, [this, fill](const QString &key, const QVariant &value) {
            const QVariantHash values = own();
            fill(values);
            if (!values.contains(key)) {
                m_filling = true;
                m_store.setValue(key, value);
                m_filling = false;
            }
        });
        connect(&profiles, &Profiles::changed, this, [this, fill] { fill(own()); });
        // O que se muda nela e é do perfil (um arraste, a ordem) fica gravado no perfil dela, como
        // no mod (SaveOwnProfile, 100214); o resto vai para as da principal.
        connect(&m_store, &SettingsStore::valueChanged, this, [this](const QString &key, const QVariant &value) {
            if (m_filling)
                return;
            if (m_keys.contains(key))
                m_profiles.setValue(m_id, key, value);
            else
                m_main.setValue(key, value);
        });
    }

    SettingsStore &store() { return m_store; }

private:
    QVariantHash own() const
    {
        QVariantHash values = m_profiles.values(m_id);
        for (auto it = values.begin(); it != values.end();)
            it = m_keys.contains(it.key()) ? std::next(it) : values.erase(it);
        return values;
    }

    SettingsStore &m_main;
    Profiles &m_profiles;
    int m_id;
    bool m_filling = false;
    QStringList m_keys;
    SettingsStore m_store;
};
