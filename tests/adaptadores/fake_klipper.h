// O Klipper simulado (org.kde.klipper, /klipper, interface org.kde.klipper.klipper, a que a introspecção
// do Klipper da sessão mostrou: `getClipboardContents` devolve `s` e o sinal `clipboardHistoryUpdated`
// não leva argumentos), para o barramento privado dos testes. Só responde `getClipboardContents`, com o
// texto que o teste mandou (`copia`); qualquer outro método (o histórico, limpar, trocar o conteúdo)
// fica em `unhandled` e volta erro. O Klipper e a área de transferência da sessão nunca são lidos:
// o simulado está no barramento privado e os textos são inventados pelos testes.
#pragma once

#include "fake_dbus_service.h"

namespace {
const QString kCaminhoDoKlipper = QStringLiteral("/klipper");
const QString kInterfaceDoKlipper = QStringLiteral("org.kde.klipper.klipper");

QDBusConnection conexaoDoKlipper(const QString &nome)
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome);
}
} // namespace

struct FakeKlipper : FakeDbusService {
    // O item de cima do histórico.
    QString topo;
    // Quantas vezes a ilha leu o item de cima.
    int leituras = 0;

    FakeKlipper()
        : FakeDbusService(conexaoDoKlipper(QStringLiteral("klipper")), QStringLiteral("org.kde.klipper"))
    {
        methods[kInterfaceDoKlipper + QStringLiteral(".getClipboardContents")] = [this](const QDBusMessage &m) {
            ++leituras;
            return m.createReply(topo);
        };
    }

    // O usuário copiou algo, sem a ilha: o item de cima muda e o Klipper avisa.
    void copia(const QString &texto)
    {
        topo = texto;
        emitSignal(kCaminhoDoKlipper, kInterfaceDoKlipper, QStringLiteral("clipboardHistoryUpdated"), {});
    }
};
