// Os layouts de teclado como o Plasma os informa (org.kde.keyboard, /Layouts), em valores simples: o
// que o modelo mostra. No mod são os teclados instalados do Windows (GetKeyboardLayoutList, 59576
// e 64412) e o do app em primeiro plano (64428); no Plasma o layout é um só para a sessão.
#pragma once

#include <QList>
#include <QMetaType>
#include <QString>

// Um layout da lista do Plasma (getLayoutsList, a(sss)): o nome curto ("br"), o nome de exibição
// que o usuário pôs ("" ou o próprio curto) e o nome longo ("Portuguese (Brazil)").
struct KeyboardLayoutInfo {
    QString shortName;
    QString displayName;
    QString longName;
    // A língua (ISO 639, "pt") e o país ("pt_BR") do layout, lidos do evdev.xml (layout_languages.h);
    // vazios se o xkeyboard-config não diz. Não vêm do serviço do Plasma.
    QString language;
    QString locale;
    bool operator==(const KeyboardLayoutInfo &) const = default;
};

struct KeyboardState {
    // O serviço do Plasma está no barramento e respondeu (sem ele, nenhum layout, e a opção
    // esmaece: decisão 0002).
    bool available = false;
    QList<KeyboardLayoutInfo> layouts;
    // A posição do atual na lista (getLayout), ou -1.
    int current = -1;
    bool operator==(const KeyboardState &) const = default;
};
Q_DECLARE_METATYPE(KeyboardState)

// O modo do método de entrada de quem digita chinês, japonês ou coreano (mod: o par língua e modo de
// OnInputMethod, 110576-110590, lido por AskInputMethod, 59520-59580). Sem método assim no
// barramento, `language` fica vazio e a ilha só mostra a língua do layout.
struct InputMode {
    QString language; // "zh", "ja" ou "ko", ou "" sem método de entrada dessas línguas
    QString locale;   // a língua e o país do método ("zh_CN"), para o nome nativo da bolha
    bool native = false; // digitando na língua (mod: mode == 1); senão, letras em inglês (mode == 2)
    bool operator==(const InputMode &) const = default;
};
Q_DECLARE_METATYPE(InputMode)
