// O modo do método de entrada do fcitx5 (中/英, あ/A, 가/A), pela interface pública dele no barramento
// da sessão (org.fcitx.Fcitx5, /controller, org.fcitx.Fcitx.Controller1: State, CurrentInputMethod,
// CurrentInputMethodGroup, InputMethodGroupInfo e AvailableInputMethods), no lugar do que o mod
// pergunta à janela do método de entrada e ao TSF (AskInputMethod, 59520-59580). O fcitx5 não avisa
// quando o modo muda, então pergunta de novo a cada 500 ms enquanto alguém quer e ele está lá (mod:
// kInputMethodPollMs, 59444). Sem o fcitx5, ou sem método de chinês, japonês ou coreano no grupo
// dele, não há modo: a ilha só mostra a língua do layout (mod: o `default` de 110591).
//
// O ibus não entra: o ibus-daemon fala por um barramento próprio, e o que ele guarda por motor (o
// modo de cada um) não tem interface pública de leitura; fica como roteiro manual.
//
// Quem pede o barramento é quem constrói: o aplicativo passa o da sessão; os testes, um barramento
// privado com um fcitx5 simulado, e o modo do fcitx5 de verdade nunca é mudado (só se lê).
#pragma once

#include "modelo/keyboard_state.h"

#include <QDBusConnection>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QTimer>

class InputMethod : public QObject {
    Q_OBJECT
public:
    explicit InputMethod(const QDBusConnection &bus, QObject *parent = nullptr);

    // O modo de agora (`language` vazio sem método de CJK).
    InputMode mode() const { return m_mode; }

    // Lê só enquanto alguém quer (a mesma opção do idioma do teclado, mod 110471).
    void setWanted(QObject *client, bool wanted);

signals:
    void changed();

private:
    void setPresent(bool present);
    void poll();
    void finish(const InputMode &mode);

    QDBusConnection m_bus;
    QSet<QObject *> m_clients;
    bool m_present = false;
    bool m_asking = false;
    // O código de língua de cada método instalado ("pinyin" → "zh_CN"), lido uma vez por fcitx5.
    QHash<QString, QString> m_languages;
    InputMode m_mode;
    QTimer m_timer;
};
