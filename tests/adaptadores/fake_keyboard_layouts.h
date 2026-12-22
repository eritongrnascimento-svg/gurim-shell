// O serviço de layouts do teclado do Plasma simulado (org.kde.keyboard, /Layouts, interface
// org.kde.KeyboardLayouts), para o barramento privado dos testes: a lista (`getLayoutsList`,
// a(sss)), o atual (`getLayout`, o índice, uint) e `setLayout(uint)`, que devolve `b` (como o
// serviço de verdade, conferido no Plasma real) e só mexe no índice dele e anota o pedido.
// Como o serviço de verdade, avisa só pelos sinais dele (`layoutChanged(uint)` e `layoutListChanged()`), nunca por PropertiesChanged. Nenhum layout do teclado de verdade é trocado
// e o org.kde.keyboard da sessão nunca é chamado: o simulado está no barramento privado.
#pragma once

#include "fake_dbus_service.h"
#include "fontes/keyboard_layouts.h"

namespace {
const QString kCaminhoDosLayouts = QStringLiteral("/Layouts");
const QString kInterfaceDosLayouts = QStringLiteral("org.kde.KeyboardLayouts");

QDBusConnection conexaoDoTeclado(const QString &nome)
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome);
}
} // namespace

struct FakeKeyboardLayouts : FakeDbusService {
    QList<KeyboardLayoutInfo> layouts;
    int atual = 0;
    // Cada índice pedido a `setLayout`.
    QList<uint> pedidos;

    explicit FakeKeyboardLayouts(const QList<KeyboardLayoutInfo> &lista = {{QStringLiteral("us"), QString(), QStringLiteral("English (US)")},
                                                                           {QStringLiteral("br"), QString(), QStringLiteral("Portuguese (Brazil)")}})
        : FakeDbusService(conexaoDoTeclado(QStringLiteral("teclado")), QStringLiteral("org.kde.keyboard"))
        , layouts(lista)
    {
        qDBusRegisterMetaType<KeyboardLayoutInfo>();
        qDBusRegisterMetaType<QList<KeyboardLayoutInfo>>();
        methods[kInterfaceDosLayouts + QStringLiteral(".getLayoutsList")] = [this](const QDBusMessage &m) {
            return m.createReply(QVariant::fromValue(layouts));
        };
        methods[kInterfaceDosLayouts + QStringLiteral(".getLayout")] = [this](const QDBusMessage &m) {
            return m.createReply(QVariant::fromValue(uint(atual)));
        };
        methods[kInterfaceDosLayouts + QStringLiteral(".setLayout")] = [this](const QDBusMessage &m) {
            const uint indice = m.arguments().value(0).toUInt();
            pedidos << indice;
            const bool existe = int(indice) < layouts.size();
            if (existe)
                trocaPara(int(indice));
            return m.createReply(QVariant::fromValue(existe));
        };
    }

    // O usuário trocou de layout pelo teclado, sem a ilha.
    void trocaPara(int indice)
    {
        atual = indice;
        emitSignal(kCaminhoDosLayouts, kInterfaceDosLayouts, QStringLiteral("layoutChanged"), {uint(indice)});
    }
    // O usuário pôs ou tirou layouts nas Configurações do Sistema.
    void mudaALista(const QList<KeyboardLayoutInfo> &nova, int atualNovo)
    {
        layouts = nova;
        atual = atualNovo;
        emitSignal(kCaminhoDosLayouts, kInterfaceDosLayouts, QStringLiteral("layoutListChanged"), {});
    }
};
