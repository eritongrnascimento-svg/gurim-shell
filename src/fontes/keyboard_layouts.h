// O idioma do teclado pelo Plasma (org.kde.keyboard, /Layouts, interface org.kde.KeyboardLayouts, a
// mesma do miniaplicativo do Plasma): a lista (`getLayoutsList`, a(sss)), o atual (`getLayout`, o
// índice na lista) e os sinais `layoutChanged` e `layoutListChanged`, no lugar do que o mod pergunta
// ao Windows (InputMethodJob, 59436, GetKeyboardLayout e GetKeyboardLayoutList, 59461 e 59576, e os
// eventos do Windows que mandam olhar de novo, 110471). Trocar é `setLayout(índice)` (mod: o pedido
// WM_INPUTLANGCHANGEREQUEST, 64563). Quem pede o barramento é quem constrói: o aplicativo passa o
// da sessão; os testes, um barramento privado com um serviço simulado, e nenhum layout de verdade é
// trocado. Sem o serviço no barramento, não está disponível (decisão 0002). A língua de cada layout
// ("PT", mod 110591-110598) vem do evdev.xml do xkeyboard-config, no caminho que quem constrói passa.
#pragma once

#include "layout_languages.h"
#include "modelo/keyboard_state.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QObject>
#include <QSet>

Q_DECLARE_METATYPE(KeyboardLayoutInfo)
Q_DECLARE_METATYPE(QList<KeyboardLayoutInfo>)

inline QDBusArgument &operator<<(QDBusArgument &argument, const KeyboardLayoutInfo &data)
{
    argument.beginStructure();
    argument << data.shortName << data.displayName << data.longName;
    argument.endStructure();
    return argument;
}
inline const QDBusArgument &operator>>(const QDBusArgument &argument, KeyboardLayoutInfo &data)
{
    argument.beginStructure();
    argument >> data.shortName >> data.displayName >> data.longName;
    argument.endStructure();
    return argument;
}

class KeyboardLayouts : public QObject {
    Q_OBJECT
public:
    KeyboardLayouts(const QDBusConnection &bus, const QString &evdevPath, QObject *parent = nullptr);

    // O serviço do teclado está no barramento (e, lendo, respondeu à última leitura).
    bool available() const { return m_state.available; }
    KeyboardState state() const { return m_state; }

    // Lê só enquanto alguém quer (mod: UpdateInputMethodWatch, 110471: sem a opção em nenhuma ilha
    // o vigia sai e o texto esvazia): `state()` fica sem layouts.
    void setWanted(QObject *client, bool wanted);
    bool watching() const { return !m_clients.isEmpty(); }

    // Troca para o layout da posição `index` da lista (mod: 64563).
    void setLayout(int index);

signals:
    void changed();
    void availableChanged();

private slots:
    void refresh();

private:
    void setAvailable(bool available);
    void finish(const KeyboardState &state);

    QDBusConnection m_bus;
    LayoutLanguages m_languages;
    KeyboardState m_state;
    QSet<QObject *> m_clients;
    bool m_loading = false;
    bool m_again = false;
};
