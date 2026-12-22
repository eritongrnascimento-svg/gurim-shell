// Liga o idioma do teclado de uma ilha às fontes do sistema (o serviço de layouts do Plasma e o fcitx5), que só
// lê enquanto uma ilha quer: a lista vai ao modelo, trocar volta à fonte, e a bolha de uma troca é só
// da ilha principal, a que vigia no mod (OnInputMethod, 110621: `m_main`). A lista é uma só; cada
// ilha a recebe (mod: o WM_APP_INPUT_METHOD entrega a todas, 118889). O que abre as configurações de
// idioma entra como `settings`: o aplicativo passa o do sistema, os testes um que só anota. Usado
// pelo aplicativo e pelos testes.
#pragma once

#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "fontes/input_method.h"
#include "fontes/keyboard_layouts.h"
#include "modelo/island_model.h"

#include <QCoreApplication>

#include <functional>

inline void bindKeyboard(KeyboardLayouts &source, InputMethod &input, SettingsStore &store, IslandModel &model, bool main, std::function<void()> settings)
{
    KeyboardModel *keyboard = model.keyboard();
    // A fonte lê enquanto o item está ligado em alguma ilha (mod: UpdateInputMethodWatch, 110475).
    auto want = [&source, &input, &store, &model] {
        const bool on = store.value(QStringLiteral("islandInputMethod")).toInt() != 0;
        source.setWanted(&model, on);
        input.setWanted(&model, on);
    };
    QObject::connect(&store, &SettingsStore::valueChanged, &model, [want](const QString &key) {
        if (key == QLatin1String("islandInputMethod"))
            want();
    });
    want();
    QObject::connect(&source, &KeyboardLayouts::changed, keyboard, [&source, keyboard] { keyboard->setState(source.state()); });
    keyboard->setState(source.state());
    // O modo do método de entrada (fcitx5): sem ele, o modelo fica só com a língua do layout.
    QObject::connect(&input, &InputMethod::changed, keyboard, [&input, keyboard] { keyboard->setInputMode(input.mode()); });
    keyboard->setInputMode(input.mode());
    QObject::connect(keyboard, &KeyboardModel::layoutRequested, &source, &KeyboardLayouts::setLayout);
    QObject::connect(keyboard, &KeyboardModel::settingsRequested, &model, [settings = std::move(settings)] { settings(); });
    if (main)
        QObject::connect(keyboard, &KeyboardModel::announced, &model, &IslandModel::showKeyboardBubble);
}

// Sem o serviço de layouts do Plasma, a opção esmaece com o motivo (decisão 0002).
inline void bindKeyboardOptions(KeyboardLayouts &source, OptionsCatalog &catalog)
{
    auto apply = [&source, &catalog] {
        catalog.setSourceMissing({QStringLiteral("pref:InputMethod")},
                                 source.available() ? QString()
                                                    : QCoreApplication::translate("bindings", "O Plasma não respondeu sobre o layout do teclado"));
    };
    QObject::connect(&source, &KeyboardLayouts::availableChanged, &catalog, apply);
    apply();
}
