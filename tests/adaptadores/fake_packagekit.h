// Um PackageKit simulado, para o barramento privado dos testes: CreateTransaction abre uma transação
// que sabe GetUpdates, Resolve e SetHints (o que a ilha lê) e diz o que o teste mandou dizer, pelos
// sinais Package, ErrorCode e Finished; e UpdatePackages (a atualização, só ao clique), que anota
// as flags e os ids e segue o roteiro do teste: a propriedade Percentage/Status por
// PropertiesChanged e depois Finished (ou ErrorCode e Finished). Nada de verdade é lido, baixado nem
// instalado; cada chamada fica em `calls`, e o teste confere o que veio (`soLeitura`, `updateCalls`).
// Os nomes, as assinaturas e os valores seguem os XMLs do PackageKit 1.4.1
// (/usr/share/dbus-1/interfaces/org.freedesktop.PackageKit*.xml e pk-enum.h): UpdatePackages(t, as),
// Percentage e Status são propriedades u (Percentage 101 = não sei), Finished(u exit, u runtime).
#pragma once

#include "fake_dbus_service.h"

#include <QDBusObjectPath>
#include <QTimer>

namespace {
const QString kPkServico = QStringLiteral("org.freedesktop.PackageKit");
const QString kPkTransacao = QStringLiteral("org.freedesktop.PackageKit.Transaction");

QDBusConnection conexaoPackageKit(const QString &nome)
{
    return QDBusConnection::connectToBus(QDBusConnection::SessionBus, nome);
}
} // namespace

struct FakeUpdate {
    QString name;
    QString installed;
    QString available;
};

struct FakePackageKit : FakeDbusService {
    FakePackageKit()
        : FakeDbusService(conexaoPackageKit(QStringLiteral("packagekit")), kPkServico)
    {
        methods[kPkServico + QStringLiteral(".CreateTransaction")] = [this](const QDBusMessage &m) {
            ++transacoes;
            if (recusaCriar)
                return m.createErrorReply(QStringLiteral("org.freedesktop.PackageKit.Failed"), QStringLiteral("recusou"));
            return m.createReply(QVariant::fromValue(QDBusObjectPath(QStringLiteral("/tx_%1").arg(transacoes))));
        };
        methods[kPkTransacao + QStringLiteral(".SetHints")] = [this](const QDBusMessage &m) {
            hints << m.arguments().value(0).toStringList();
            return m.createReply(QVariantList());
        };
        methods[kPkTransacao + QStringLiteral(".UpdatePackages")] = [this](const QDBusMessage &m) {
            updateCalls.append(m.arguments());
            if (recusaAtualizar)
                return m.createErrorReply(QStringLiteral("org.freedesktop.DBus.Error.AccessDenied"), QStringLiteral("senha negada"));
            const QString caminho = m.path();
            QTimer::singleShot(0, this, [this, caminho] { andaAAtualizacao(caminho); });
            return m.createReply(QVariantList());
        };
        methods[kPkTransacao + QStringLiteral(".GetUpdates")] = [this](const QDBusMessage &m) {
            const QString caminho = m.path();
            QTimer::singleShot(0, this, [this, caminho] { respondeAtualizacoes(caminho); });
            return m.createReply(QVariantList());
        };
        methods[kPkTransacao + QStringLiteral(".Resolve")] = [this](const QDBusMessage &m) {
            const QString caminho = m.path();
            const QStringList nomes = m.arguments().value(1).toStringList();
            QTimer::singleShot(0, this, [this, caminho, nomes] { respondeInstalados(caminho, nomes); });
            return m.createReply(QVariantList());
        };
    }

    QList<FakeUpdate> atualizacoes;
    int transacoes = 0;
    // O que o teste quer ver dar errado.
    bool recusaCriar = false;
    bool erroNaLista = false;
    bool calada = false;        // GetUpdates nunca acaba
    bool erroNoResolve = false; // Resolve acaba com erro: as versões instaladas ficam em branco
    // A atualização: cada UpdatePackages (flags, ids) e as dicas (SetHints) que vieram.
    QList<QVariantList> updateCalls;
    QList<QStringList> hints;
    bool recusaAtualizar = false;     // UpdatePackages volta erro
    bool falhaAtualizar = false;      // a transação acaba com ErrorCode (não autorizado) e Finished falho
    bool seguraAtualizacao = false;   // a transação para em 40% até o teste chamar `terminaAtualizacao`
    QString transacaoSegura;

    // Quantas vezes veio o método (de qualquer transação).
    int vezes(const QString &membro) const
    {
        int n = 0;
        for (const QString &c : calls)
            if (c.endsWith(QLatin1Char('.') + membro))
                ++n;
        return n;
    }
    // Só métodos de leitura: nada de RefreshCache, UpdatePackages, InstallPackages... (o que a pessoa
    // não pediu). Uma atualização pedida de propósito aparece em `updateCalls` e quebra isto.
    bool soLeitura() const
    {
        static const QStringList lidos = {QStringLiteral("CreateTransaction"), QStringLiteral("SetHints"), QStringLiteral("GetUpdates"),
                                          QStringLiteral("Resolve")};
        for (const QString &c : calls)
            if (!lidos.contains(c.section(u'.', -1)))
                return false;
        return true;
    }

    void terminaAtualizacao()
    {
        seguraAtualizacao = false;
        fimDaAtualizacao(transacaoSegura);
    }

private:
    void andaAAtualizacao(const QString &caminho)
    {
        // Status 8 é baixando, 9 instalando (PkStatusEnum).
        setProperties(caminho, kPkTransacao, {{QStringLiteral("Status"), uint(8)}, {QStringLiteral("Percentage"), uint(40)}});
        if (seguraAtualizacao) {
            transacaoSegura = caminho;
            return;
        }
        setProperties(caminho, kPkTransacao, {{QStringLiteral("Status"), uint(9)}, {QStringLiteral("Percentage"), uint(80)}});
        fimDaAtualizacao(caminho);
    }
    void fimDaAtualizacao(const QString &caminho)
    {
        if (falhaAtualizar) {
            emitSignal(caminho, kPkTransacao, QStringLiteral("ErrorCode"), {uint(48), QStringLiteral("sem permissão")});
            emitSignal(caminho, kPkTransacao, QStringLiteral("Finished"), {uint(2), uint(3)});
            return;
        }
        emitSignal(caminho, kPkTransacao, QStringLiteral("Finished"), {uint(1), uint(3)});
    }
    void respondeAtualizacoes(const QString &caminho)
    {
        if (calada)
            return;
        if (erroNaLista) {
            emitSignal(caminho, kPkTransacao, QStringLiteral("ErrorCode"), {uint(1), QStringLiteral("sem lista")});
            emitSignal(caminho, kPkTransacao, QStringLiteral("Finished"), {uint(2), uint(5)});
            return;
        }
        for (const FakeUpdate &u : std::as_const(atualizacoes))
            emitSignal(caminho, kPkTransacao, QStringLiteral("Package"),
                       {uint(5), u.name + QStringLiteral(";") + u.available + QStringLiteral(";x86_64;repo"), QStringLiteral("resumo")});
        emitSignal(caminho, kPkTransacao, QStringLiteral("Finished"), {uint(1), uint(10)});
    }
    void respondeInstalados(const QString &caminho, const QStringList &nomes)
    {
        if (erroNoResolve) {
            emitSignal(caminho, kPkTransacao, QStringLiteral("ErrorCode"), {uint(1), QStringLiteral("sem resolver")});
            emitSignal(caminho, kPkTransacao, QStringLiteral("Finished"), {uint(2), uint(5)});
            return;
        }
        for (const FakeUpdate &u : std::as_const(atualizacoes))
            if (nomes.contains(u.name))
                emitSignal(caminho, kPkTransacao, QStringLiteral("Package"),
                           {uint(1), u.name + QStringLiteral(";") + u.installed + QStringLiteral(";x86_64;installed"), QStringLiteral("resumo")});
        emitSignal(caminho, kPkTransacao, QStringLiteral("Finished"), {uint(1), uint(10)});
    }
};
