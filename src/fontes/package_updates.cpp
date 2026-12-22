#include "package_updates.h"

#include "dbus_calls.h"

#include <QDBusArgument>
#include <QDBusError>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDateTime>
#include <QProcess>
#include <QRegularExpression>

#include <algorithm>
#include <climits>

namespace {
// Tudo o que se sabe do PackageKit, num lugar só (assinaturas e valores conferidos nos XMLs e em
// pk-enum.h do PackageKit 1.4.1). Só UpdatePackages escreve, e só por updatePackages() (o clique);
// nunca RefreshCache nem InstallPackages.
const QString kService = QStringLiteral("org.freedesktop.PackageKit");
const QString kRoot = QStringLiteral("/org/freedesktop/PackageKit");
const QString kTransaction = QStringLiteral("org.freedesktop.PackageKit.Transaction");
// Os filtros são um conjunto de bits (t), um por valor de PkFilterEnum: NONE é 1, INSTALLED é 2.
constexpr qulonglong kFilterNone = qulonglong(1) << 1;
constexpr qulonglong kFilterInstalled = qulonglong(1) << 2;
// PK_INFO_ENUM_INSTALLED e PK_EXIT_ENUM_SUCCESS.
constexpr uint kInfoInstalled = 1;
constexpr uint kExitSuccess = 1;
// PK_TRANSACTION_FLAG_ENUM_ONLY_TRUSTED é 1, e a máscara é 1 << valor (pk_bitfield_value): só
// pacotes de fontes confiáveis, como o Discover.
constexpr qulonglong kFlagOnlyTrusted = qulonglong(1) << 1;
const QString kProperties = QStringLiteral("org.freedesktop.DBus.Properties");
// O polkit só abre a janela da senha com `interactive=true` (o Discover faz o mesmo).
const QStringList kUpdateHints = {QStringLiteral("background=false"), QStringLiteral("interactive=true")};
// UpdatePackages só responde depois de a pessoa digitar a senha: espera muito mais que os 25 s do Qt.
constexpr int kUpdateCallTimeoutMs = 10 * 60 * 1000;
const QStringList kSignals = {QStringLiteral("Package"), QStringLiteral("ErrorCode"), QStringLiteral("Finished")};
// Sem janela e sem pedir nada à pessoa: a lista é só leitura (o mod a roda escondida, 58116).
const QStringList kHints = {QStringLiteral("background=true"), QStringLiteral("interactive=false")};

// "nome;versão;arquitetura;dados": o nome e a versão.
bool splitId(const QString &id, QString *name, QString *version)
{
    const QStringList parts = id.split(u';');
    if (parts.size() < 2 || parts.first().isEmpty())
        return false;
    *name = parts.first();
    *version = parts.at(1);
    return true;
}
} // namespace

PackageUpdates::PackageUpdates(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
    m_schedule.setSingleShot(true);
    connect(&m_schedule, &QTimer::timeout, this, &PackageUpdates::scheduleFired);
    // Desistir de uma olhada que não acaba (mod: 58117).
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(2 * 60 * 1000);
    connect(&m_timeout, &QTimer::timeout, this, [this] { finish(UpdatesOutcome::Failed); });

    auto *watcher = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) {
                setAvailable(!owner.isEmpty());
                // O PackageKit saiu no meio de uma atualização: nenhum Finished virá.
                if (owner.isEmpty() && m_updating && !m_updateTransaction.isEmpty())
                    endUpdate(UpdateResult::Failed, QStringLiteral("PackageKit saiu do barramento"));
            });
    // Rodando agora, ou que o barramento inicia sob demanda (o packagekitd sai quando ninguém o usa).
    const QString dbus = QStringLiteral("org.freedesktop.DBus");
    DBusCalls::call(m_bus, dbus, QStringLiteral("/org/freedesktop/DBus"), dbus, QStringLiteral("NameHasOwner"), {kService}, this,
                    [this](const QDBusMessage &reply) { setAvailable(reply.arguments().value(0).toBool() || m_available); });
    DBusCalls::call(m_bus, dbus, QStringLiteral("/org/freedesktop/DBus"), dbus, QStringLiteral("ListActivatableNames"), {}, this,
                    [this](const QDBusMessage &reply) {
                        setAvailable(reply.arguments().value(0).toStringList().contains(kService) || m_available);
                    });
}

void PackageUpdates::setAvailable(bool available)
{
    if (available == m_available)
        return;
    m_available = available;
    emit availableChanged();
}

void PackageUpdates::setChecking(bool checking)
{
    if (checking == m_checking)
        return;
    m_checking = checking;
    emit checkingChanged();
}

qint64 PackageUpdates::now() const
{
    return m_clock ? m_clock() : QDateTime::currentMSecsSinceEpoch();
}

void PackageUpdates::setTiming(int startDelayMs, int timeoutMs)
{
    m_startDelayMs = startDelayMs;
    m_timeout.setInterval(timeoutMs);
}

void PackageUpdates::setWanted(QObject *client, bool wanted)
{
    const bool was = watching();
    if (wanted && !m_clients.contains(client)) {
        m_clients.insert(client);
        connect(client, &QObject::destroyed, this, [this](QObject *gone) { setWanted(gone, false); });
    } else if (!wanted) {
        m_clients.remove(client);
    }
    if (watching() && !was) {
        // Um instante depois que a opção liga (mod: 101755).
        m_schedule.start(m_startDelayMs);
    } else if (!watching() && was) {
        // Ninguém quer: o relógio para, e uma olhada em curso é largada (mod: 101748 e 58127).
        m_schedule.stop();
        if (m_checking) {
            ++m_generation;
            m_timeout.stop();
            if (!m_transaction.isEmpty())
                listen(m_transaction, false);
            m_transaction.clear();
            setChecking(false);
        }
    }
}

void PackageUpdates::setEvery(int index)
{
    index = std::clamp(index, 0, int(std::size(kUpdatesEveryHours)) - 1);
    if (index == m_every)
        return;
    m_every = index;
    if (watching())
        m_schedule.start(1000);
}

// O relógio tocou: olha, se já é hora; senão espera o que falta (mod: kUpdatesTimerId, 119232).
void PackageUpdates::scheduleFired()
{
    if (!watching())
        return;
    const qint64 interval = qint64(kUpdatesEveryHours[m_every]) * 60 * 60 * 1000;
    const qint64 since = now() - m_checkedAt;
    if (m_checkedAt != 0 && since >= 0 && since < interval) {
        m_schedule.start(int(std::min<qint64>(interval - since + 1000, INT_MAX)));
        return;
    }
    m_schedule.start(int(std::min<qint64>(interval, INT_MAX)));
    check();
}

void PackageUpdates::useGurimUpdate(const QString &program)
{
    m_command = program;
    setAvailable(!program.isEmpty() || m_available);
}

QList<PackageUpdate> PackageUpdates::parseGurimList(const QString &text)
{
    static const QRegularExpression item(QStringLiteral("^ {3}(\\S+) {2}(.+?) -> (\\S+)\\s*$"));
    QList<PackageUpdate> found;
    QSet<QString> seen;
    for (const QString &line : text.split(u'\n')) {
        const QRegularExpressionMatch m = item.match(line);
        if (!m.hasMatch() || seen.contains(m.captured(1)))
            continue;
        seen.insert(m.captured(1));
        const QString version = m.captured(2).trimmed();
        found.append({m.captured(1), version == QLatin1String("(novo)") ? QString() : version, m.captured(3), m.captured(1)});
    }
    return found;
}

// A olhada pelo Gurim Update: um processo, que não pede senha nem baixa nada.
void PackageUpdates::checkWithCommand()
{
    const quint64 generation = m_generation;
    auto *process = new QProcess(this);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C.UTF-8"));
    process->setProcessEnvironment(env);
    connect(process, &QProcess::finished, this, [this, process, generation](int code, QProcess::ExitStatus status) {
        process->deleteLater();
        if (generation != m_generation || !m_checking)
            return;
        if (status != QProcess::NormalExit || code != 0) {
            finish(UpdatesOutcome::Failed);
            return;
        }
        for (const PackageUpdate &update : parseGurimList(QString::fromUtf8(process->readAllStandardOutput()))) {
            m_found.append(update);
            m_installed.insert(update.name, update.version);
        }
        finish(UpdatesOutcome::Ok);
    });
    connect(process, &QProcess::errorOccurred, this, [this, process, generation](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        if (generation == m_generation && m_checking)
            finish(UpdatesOutcome::Missing);
    });
    process->start(m_command, {QStringLiteral("--listar")});
}

void PackageUpdates::check()
{
    // Uma olhada de cada vez (mod: 102268); e não no meio de uma atualização.
    if (m_checking || m_updating)
        return;
    if (!m_command.isEmpty()) {
        setChecking(true);
        ++m_generation;
        m_found.clear();
        m_installed.clear();
        m_timeout.start();
        checkWithCommand();
        return;
    }
    setChecking(true);
    ++m_generation;
    m_errored = false;
    m_found.clear();
    m_foundNames.clear();
    m_installed.clear();
    m_transaction.clear();
    // Não olha `m_available` (que vem de uma pergunta ao barramento ainda a caminho): pedir a transação
    // inicia o PackageKit se o barramento sabe e diz "sem dono" se não há.
    m_timeout.start();
    begin(Stage::Updates);
}

// Abre uma transação (cada uma serve a uma só) e pede a leitura dela; os sinais vêm antes de a
// pergunta sair, para nenhum se perder.
void PackageUpdates::begin(Stage stage)
{
    m_stage = stage;
    const quint64 generation = m_generation;
    QDBusMessage create = QDBusMessage::createMethodCall(kService, kRoot, kService, QStringLiteral("CreateTransaction"));
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(create), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, generation, stage](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (generation != m_generation)
            return;
        const QDBusPendingReply<QDBusObjectPath> reply = *w;
        if (reply.isError()) {
            // Sem dono e sem como iniciá-lo: não há PackageKit; qualquer outro erro, ele não listou.
            const auto type = reply.error().type();
            const bool missing = type == QDBusError::ServiceUnknown || type == QDBusError::NoServer;
            if (stage == Stage::Resolve)
                finish(UpdatesOutcome::Ok); // as versões instaladas são um enfeite
            else
                finish(missing ? UpdatesOutcome::Missing : UpdatesOutcome::Failed);
            return;
        }
        m_transaction = reply.value().path();
        listen(m_transaction, true);
        QDBusMessage hints = QDBusMessage::createMethodCall(kService, m_transaction, kTransaction, QStringLiteral("SetHints"));
        hints << kHints;
        m_bus.asyncCall(hints); // uma dica recusada não impede a leitura
        QDBusMessage read;
        if (stage == Stage::Updates) {
            read = QDBusMessage::createMethodCall(kService, m_transaction, kTransaction, QStringLiteral("GetUpdates"));
            read << QVariant::fromValue(kFilterNone);
        } else {
            QStringList names;
            for (const PackageUpdate &update : std::as_const(m_found))
                names << update.name;
            read = QDBusMessage::createMethodCall(kService, m_transaction, kTransaction, QStringLiteral("Resolve"));
            read << QVariant::fromValue(kFilterInstalled) << names;
        }
        auto *started = new QDBusPendingCallWatcher(m_bus.asyncCall(read), this);
        connect(started, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *s) {
            s->deleteLater();
            if (generation == m_generation && s->isError())
                stageDone(false);
        });
    });
}

void PackageUpdates::listen(const QString &path, bool on)
{
    for (const QString &name : kSignals) {
        if (on)
            m_bus.connect(kService, path, kTransaction, name, this, SLOT(onTransactionSignal(QDBusMessage)));
        else
            m_bus.disconnect(kService, path, kTransaction, name, this, SLOT(onTransactionSignal(QDBusMessage)));
    }
}

void PackageUpdates::onTransactionSignal(const QDBusMessage &message)
{
    if (!m_checking || message.path() != m_transaction)
        return;
    const QList<QVariant> args = message.arguments();
    const QString member = message.member();
    if (member == QLatin1String("Package")) {
        QString name, version;
        if (!splitId(args.value(1).toString(), &name, &version))
            return;
        if (m_stage == Stage::Updates) {
            if (!m_foundNames.contains(name)) {
                m_foundNames.insert(name);
                m_found.append({name, QString(), version, args.value(1).toString()});
            }
        } else if (args.value(0).toUInt() == kInfoInstalled && !m_installed.contains(name)) {
            m_installed.insert(name, version);
        }
    } else if (member == QLatin1String("ErrorCode")) {
        m_errored = true;
    } else if (member == QLatin1String("Finished")) {
        stageDone(args.value(0).toUInt() == kExitSuccess && !m_errored);
    }
}

// Uma transação acabou: a lista dos que esperam, e então as versões que eles trocam.
void PackageUpdates::stageDone(bool success)
{
    if (!m_checking)
        return;
    listen(m_transaction, false);
    m_transaction.clear();
    if (m_stage == Stage::Updates) {
        if (!success)
            finish(UpdatesOutcome::Failed);
        else if (m_found.isEmpty())
            finish(UpdatesOutcome::Ok);
        else
            begin(Stage::Resolve);
        return;
    }
    // Sem as versões instaladas, a linha mostra só a nova.
    finish(UpdatesOutcome::Ok);
}

void PackageUpdates::finish(UpdatesOutcome outcome)
{
    if (!m_checking)
        return;
    m_timeout.stop();
    ++m_generation;
    if (!m_transaction.isEmpty())
        listen(m_transaction, false);
    m_transaction.clear();
    QList<PackageUpdate> found;
    if (outcome == UpdatesOutcome::Ok) {
        found = m_found;
        for (PackageUpdate &update : found)
            update.version = m_installed.value(update.name);
        std::sort(found.begin(), found.end(),
                  [](const PackageUpdate &a, const PackageUpdate &b) { return a.name.compare(b.name, Qt::CaseInsensitive) < 0; });
    }
    m_checkedAt = now();
    m_found.clear();
    setChecking(false);
    emit checked(outcome, found);
}

// No Gurim OS: `gurim-update --instalar nome...` instala sem abrir a janela, com a mesma senha (polkit),
// a mesma simulação e as mesmas travas dela, e conta o andamento em linhas "gurim-progresso: <0-100>
// <texto>". Código 3: precisa da janela (risco alto, remoção, outro grupo): Unresponsive, e o modelo
// abre o Gurim Update, como antes. Outro código diferente de 0: falhou, com a última "gurim-erro:".
void PackageUpdates::updateWithCommand(const QStringList &ids)
{
    m_updating = true;
    m_updateError.clear();
    const quint64 generation = ++m_updateGeneration;
    auto *process = new QProcess(this);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C.UTF-8"));
    process->setProcessEnvironment(env);
    process->setProcessChannelMode(QProcess::MergedChannels);
    auto lerLinhas = [this, process, generation] {
        while (process->canReadLine()) {
            const QString line = QString::fromUtf8(process->readLine()).trimmed();
            if (generation != m_updateGeneration)
                continue;
            if (line.startsWith(QLatin1String("gurim-progresso: "))) {
                bool ok = false;
                const int percent = line.mid(17).section(u' ', 0, 0).toInt(&ok);
                if (ok) {
                    m_updatePercent = percent;
                    emit updateProgress(m_updatePercent, m_updateStatus);
                }
            } else if (line.startsWith(QLatin1String("gurim-erro: "))) {
                m_updateError = line.mid(12);
            }
        }
    };
    connect(process, &QProcess::readyRead, this, lerLinhas);
    connect(process, &QProcess::finished, this, [this, process, generation, lerLinhas](int code, QProcess::ExitStatus status) {
        lerLinhas();
        process->deleteLater();
        if (generation != m_updateGeneration || !m_updating)
            return;
        if (status == QProcess::NormalExit && code == 0)
            endUpdate(UpdateResult::Ok, QString());
        else if (status == QProcess::NormalExit && code == 3)
            endUpdate(UpdateResult::Unresponsive, m_updateError);
        else
            endUpdate(UpdateResult::Failed, m_updateError.isEmpty() ? tr("Não atualizou") : m_updateError);
    });
    connect(process, &QProcess::errorOccurred, this, [this, process, generation](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        if (generation == m_updateGeneration && m_updating)
            endUpdate(UpdateResult::Unresponsive, QString());
    });
    process->start(m_command, QStringList{QStringLiteral("--instalar")} + ids);
}

// Atualiza os pacotes escolhidos (mod: UpdateInTerminal, 58065). Só o clique chega aqui (ver o .h).
void PackageUpdates::updatePackages(const QStringList &ids)
{
    if (m_updating || ids.isEmpty())
        return;
    if (!m_command.isEmpty()) {
        updateWithCommand(ids);
        return;
    }
    m_updating = true;
    m_updateError.clear();
    const quint64 generation = ++m_updateGeneration;
    QDBusMessage create = QDBusMessage::createMethodCall(kService, kRoot, kService, QStringLiteral("CreateTransaction"));
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(create), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, generation, ids](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (generation != m_updateGeneration || !m_updating)
            return;
        const QDBusPendingReply<QDBusObjectPath> reply = *w;
        if (reply.isError()) {
            // Sem PackageKit (ou mudo): o Discover faz; recusa dele: falhou.
            const auto type = reply.error().type();
            const bool silent = type == QDBusError::ServiceUnknown || type == QDBusError::NoServer || type == QDBusError::NoReply
                || type == QDBusError::TimedOut;
            endUpdate(silent ? UpdateResult::Unresponsive : UpdateResult::Failed, reply.error().message());
            return;
        }
        m_updateTransaction = reply.value().path();
        listenUpdate(m_updateTransaction, true);
        QDBusMessage hints = QDBusMessage::createMethodCall(kService, m_updateTransaction, kTransaction, QStringLiteral("SetHints"));
        hints << kUpdateHints;
        m_bus.asyncCall(hints);
        QDBusMessage run = QDBusMessage::createMethodCall(kService, m_updateTransaction, kTransaction, QStringLiteral("UpdatePackages"));
        run << QVariant::fromValue(kFlagOnlyTrusted) << ids;
        auto *started = new QDBusPendingCallWatcher(m_bus.asyncCall(run, kUpdateCallTimeoutMs), this);
        connect(started, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *s) {
            s->deleteLater();
            // O erro do método (a senha negada pode vir assim): falhou, sem tentar de novo.
            if (generation == m_updateGeneration && m_updating && s->isError())
                endUpdate(UpdateResult::Failed, s->error().message());
        });
    });
}

void PackageUpdates::listenUpdate(const QString &path, bool on)
{
    // Percentage e Status são propriedades da transação: chegam por PropertiesChanged.
    const auto toggle = [&](const QString &iface, const QString &name) {
        if (on)
            m_bus.connect(kService, path, iface, name, this, SLOT(onUpdateSignal(QDBusMessage)));
        else
            m_bus.disconnect(kService, path, iface, name, this, SLOT(onUpdateSignal(QDBusMessage)));
    };
    toggle(kProperties, QStringLiteral("PropertiesChanged"));
    toggle(kTransaction, QStringLiteral("ErrorCode"));
    toggle(kTransaction, QStringLiteral("Finished"));
}

void PackageUpdates::onUpdateSignal(const QDBusMessage &message)
{
    if (!m_updating || message.path() != m_updateTransaction)
        return;
    const QList<QVariant> args = message.arguments();
    const QString member = message.member();
    if (member == QLatin1String("PropertiesChanged")) {
        if (args.value(0).toString() != kTransaction)
            return;
        const QVariantMap changed = qdbus_cast<QVariantMap>(args.value(1).value<QDBusArgument>());
        if (!changed.contains(QStringLiteral("Percentage")) && !changed.contains(QStringLiteral("Status")))
            return;
        m_updatePercent = changed.contains(QStringLiteral("Percentage"))
            ? (changed.value(QStringLiteral("Percentage")).toUInt() > 100 ? -1 : int(changed.value(QStringLiteral("Percentage")).toUInt()))
            : m_updatePercent;
        m_updateStatus = changed.contains(QStringLiteral("Status")) ? changed.value(QStringLiteral("Status")).toUInt() : m_updateStatus;
        emit updateProgress(m_updatePercent, m_updateStatus);
    } else if (member == QLatin1String("ErrorCode")) {
        m_updateError = args.value(1).toString();
        if (m_updateError.isEmpty())
            m_updateError = QString::number(args.value(0).toUInt());
    } else if (member == QLatin1String("Finished")) {
        const bool ok = args.value(0).toUInt() == kExitSuccess && m_updateError.isEmpty();
        endUpdate(ok ? UpdateResult::Ok : UpdateResult::Failed, m_updateError);
    }
}

void PackageUpdates::endUpdate(UpdateResult result, const QString &detail)
{
    if (!m_updating)
        return;
    if (!m_updateTransaction.isEmpty())
        listenUpdate(m_updateTransaction, false);
    m_updateTransaction.clear();
    ++m_updateGeneration;
    m_updating = false;
    m_updatePercent = -1;
    m_updateStatus = 0;
    emit updateEnded(result, detail);
}
