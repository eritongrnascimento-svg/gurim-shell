// O controlador do fcitx5 simulado (org.fcitx.Fcitx5, /controller, org.fcitx.Fcitx.Controller1), para o
// barramento privado dos testes, só com o que a ilha lê: State (i), CurrentInputMethod (s),
// CurrentInputMethodGroup (s), InputMethodGroupInfo (s → s, a(ss)) e AvailableInputMethods
// (a(ssssssb)). Não tem nenhum método que mude o modo: o fcitx5 da sessão nunca é chamado, e o
// simulado está no barramento privado.
#pragma once

#include "fake_dbus_service.h"

#include <QDBusArgument>
#include <QMetaType>

struct FcitxMetodo {
    QString nome, nativo, titulo, icone, rotulo, lingua;
    bool configuravel = false;
};
struct FcitxPar {
    QString nome, layout;
};
Q_DECLARE_METATYPE(FcitxMetodo)
Q_DECLARE_METATYPE(QList<FcitxMetodo>)
Q_DECLARE_METATYPE(FcitxPar)
Q_DECLARE_METATYPE(QList<FcitxPar>)

inline QDBusArgument &operator<<(QDBusArgument &a, const FcitxMetodo &m)
{
    a.beginStructure();
    a << m.nome << m.nativo << m.titulo << m.icone << m.rotulo << m.lingua << m.configuravel;
    a.endStructure();
    return a;
}
inline const QDBusArgument &operator>>(const QDBusArgument &a, FcitxMetodo &m)
{
    a.beginStructure();
    a >> m.nome >> m.nativo >> m.titulo >> m.icone >> m.rotulo >> m.lingua >> m.configuravel;
    a.endStructure();
    return a;
}
inline QDBusArgument &operator<<(QDBusArgument &a, const FcitxPar &p)
{
    a.beginStructure();
    a << p.nome << p.layout;
    a.endStructure();
    return a;
}
inline const QDBusArgument &operator>>(const QDBusArgument &a, FcitxPar &p)
{
    a.beginStructure();
    a >> p.nome >> p.layout;
    a.endStructure();
    return a;
}

namespace {
const QString kInterfaceDoFcitx = QStringLiteral("org.fcitx.Fcitx.Controller1");
}

struct FakeFcitx5 : FakeDbusService {
    // O estado como `fcitx5-remote` o dá: 1 desligado, 2 ativo.
    int estado = 2;
    QString atual = QStringLiteral("pinyin");
    // Os métodos do grupo de agora, e a língua de cada método instalado.
    QStringList grupo{QStringLiteral("keyboard-us"), QStringLiteral("pinyin")};
    QHash<QString, QString> linguas{{QStringLiteral("keyboard-us"), QStringLiteral("en")},
                                    {QStringLiteral("pinyin"), QStringLiteral("zh_CN")},
                                    {QStringLiteral("mozc"), QStringLiteral("ja")},
                                    {QStringLiteral("hangul"), QStringLiteral("ko")}};

    FakeFcitx5()
        : FakeDbusService(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("fcitx")), QStringLiteral("org.fcitx.Fcitx5"))
    {
        qDBusRegisterMetaType<FcitxMetodo>();
        qDBusRegisterMetaType<QList<FcitxMetodo>>();
        qDBusRegisterMetaType<FcitxPar>();
        qDBusRegisterMetaType<QList<FcitxPar>>();
        methods[kInterfaceDoFcitx + QStringLiteral(".State")] = [this](const QDBusMessage &m) { return m.createReply(QVariant(estado)); };
        methods[kInterfaceDoFcitx + QStringLiteral(".CurrentInputMethod")] = [this](const QDBusMessage &m) { return m.createReply(atual); };
        methods[kInterfaceDoFcitx + QStringLiteral(".CurrentInputMethodGroup")] = [](const QDBusMessage &m) {
            return m.createReply(QStringLiteral("Default"));
        };
        methods[kInterfaceDoFcitx + QStringLiteral(".InputMethodGroupInfo")] = [this](const QDBusMessage &m) {
            QList<FcitxPar> itens;
            for (const QString &nome : std::as_const(grupo))
                itens.append({nome, QStringLiteral("us")});
            return m.createReply(QVariantList{QStringLiteral("us"), QVariant::fromValue(itens)});
        };
        methods[kInterfaceDoFcitx + QStringLiteral(".AvailableInputMethods")] = [this](const QDBusMessage &m) {
            QList<FcitxMetodo> todos;
            for (auto it = linguas.cbegin(); it != linguas.cend(); ++it)
                todos.append({it.key(), it.key(), it.key(), QString(), QString(), it.value(), false});
            return m.createReply(QVariant::fromValue(todos));
        };
    }
};
