// Um UDisks2 simulado, para o barramento privado dos testes: um disco do sistema e um loop (que não
// são pendrives) e um pendrive USB, com Mount, Unmount, Eject e PowerOff que só anotam a chamada
// (Unmount pode recusar como "em uso"). Nada de verdade é montado, desmontado nem ejetado.
#pragma once

#include "fake_dbus_service.h"

#include <QDBusObjectPath>

namespace {
const QString kRaiz = QStringLiteral("/org/freedesktop/UDisks2");
const QString kBloco = QStringLiteral("org.freedesktop.UDisks2.Block");
const QString kArquivos = QStringLiteral("org.freedesktop.UDisks2.Filesystem");
const QString kDisco = QStringLiteral("org.freedesktop.UDisks2.Drive");
const QString kPendrive = QStringLiteral("/org/freedesktop/UDisks2/drives/Pendrive");
const QString kVolume = QStringLiteral("/org/freedesktop/UDisks2/block_devices/sdb1");

QDBusConnection conexaoUdisks(const QString &nome)
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome);
}

QVariant pontos(const QString &ponto)
{
    QList<QByteArray> lista;
    if (!ponto.isEmpty())
        lista << ponto.toUtf8();
    return QVariant::fromValue(lista);
}

struct FakeUdisks : FakeDbusService {
    FakeUdisks()
        : FakeDbusService(conexaoUdisks(QStringLiteral("udisks")), QStringLiteral("org.freedesktop.UDisks2"))
    {
        qDBusRegisterMetaType<QList<QByteArray>>();
        // O disco do sistema e um loop: nenhum dos dois é pendrive.
        objects[QStringLiteral("/org/freedesktop/UDisks2/drives/Sistema")][kDisco] = {
            {QStringLiteral("ConnectionBus"), QStringLiteral("sata")}, {QStringLiteral("Removable"), false}};
        addVolume(QStringLiteral("sda1"), QStringLiteral("/org/freedesktop/UDisks2/drives/Sistema"), QStringLiteral("RAIZ"), 500000000000ull);
        addVolume(QStringLiteral("loop0"), QStringLiteral("/"), QString(), 100000000ull);
        usb(kPendrive, kVolume, QStringLiteral("FOTOS"), 16000000000ull);
        methods[kArquivos + QStringLiteral(".Mount")] = [this](const QDBusMessage &m) {
            const QString ponto = QStringLiteral("/run/media/teste/") + m.path().section(u'/', -1);
            setProperty(m.path(), kArquivos, QStringLiteral("MountPoints"), pontos(ponto));
            return m.createReply(ponto);
        };
        methods[kArquivos + QStringLiteral(".Unmount")] = [this](const QDBusMessage &m) {
            if (ocupado > 0) {
                --ocupado;
                return m.createErrorReply(QStringLiteral("org.freedesktop.UDisks2.Error.DeviceBusy"), QStringLiteral("ocupado"));
            }
            setProperty(m.path(), kArquivos, QStringLiteral("MountPoints"), pontos(QString()));
            return m.createReply(QVariantList());
        };
        methods[kDisco + QStringLiteral(".Eject")] = [](const QDBusMessage &m) { return m.createReply(QVariantList()); };
        methods[kDisco + QStringLiteral(".PowerOff")] = [](const QDBusMessage &m) { return m.createReply(QVariantList()); };
    }
    // Um volume com sistema de arquivos num disco.
    void addVolume(const QString &nome, const QString &disco, const QString &rotulo, qulonglong tamanho, const QString &ponto = QString())
    {
        const QString caminho = QStringLiteral("/org/freedesktop/UDisks2/block_devices/") + nome;
        objects[caminho][kBloco] = {{QStringLiteral("Drive"), QVariant::fromValue(QDBusObjectPath(disco))},
                                    {QStringLiteral("IdLabel"), rotulo},
                                    {QStringLiteral("Size"), tamanho},
                                    {QStringLiteral("HintIgnore"), false}};
        objects[caminho][kArquivos] = {{QStringLiteral("MountPoints"), pontos(ponto)}};
    }
    // Um pendrive: o disco removível, USB, e o volume dele.
    void usb(const QString &disco, const QString &volume, const QString &rotulo, qulonglong tamanho, const QString &ponto = QString())
    {
        objects[disco][kDisco] = {{QStringLiteral("ConnectionBus"), QStringLiteral("usb")},
                                  {QStringLiteral("Removable"), true},
                                  {QStringLiteral("Ejectable"), true},
                                  {QStringLiteral("CanPowerOff"), true}};
        addVolume(volume.section(u'/', -1), disco, rotulo, tamanho, ponto);
    }
    void chega(const QString &volume)
    {
        emitSignal(kRaiz, QStringLiteral("org.freedesktop.DBus.ObjectManager"), QStringLiteral("InterfacesAdded"),
                   {QVariant::fromValue(QDBusObjectPath(volume)), QVariant::fromValue(objects.value(volume))});
    }
    void sai(const QString &volume)
    {
        objects.remove(volume);
        emitSignal(kRaiz, QStringLiteral("org.freedesktop.DBus.ObjectManager"), QStringLiteral("InterfacesRemoved"),
                   {QVariant::fromValue(QDBusObjectPath(volume)), QStringList{kBloco, kArquivos}});
    }
    int vezes(const QString &chamada) const
    {
        return int(calls.filter(chamada).size());
    }
    int ocupado = 0;
};

} // namespace
