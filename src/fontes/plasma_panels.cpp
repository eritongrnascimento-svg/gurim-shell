#include "plasma_panels.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>

#include <algorithm>
#include <memory>
#include <unistd.h>

namespace plasmapanels {
namespace {
// Corta o texto nos grupos (da linha "[...]" até a próxima) e separa os que `takes` escolhe.
Cut cut(const QString &text, const std::function<bool(const QString &header)> &takes)
{
    Cut result;
    bool taking = false;
    for (const QString &line : text.split(QLatin1Char('\n'))) {
        if (line.startsWith(QLatin1Char('[')))
            taking = takes(line.trimmed());
        (taking ? result.taken : result.rest) += line + QLatin1Char('\n');
    }
    // O split dá um pedaço vazio depois da última quebra de linha.
    QString &last = taking ? result.taken : result.rest;
    last.chop(1);
    return result;
}

// O cabeçalho é o grupo `prefix` ou um de dentro dele.
bool under(const QString &header, const QString &prefix)
{
    return header.startsWith(prefix) && (header.size() == prefix.size() || header.at(prefix.size()) == QLatin1Char('['));
}

const QRegularExpression kId(QStringLiteral(R"(\[(Containments|Applets)\]\[(\d+)\])"));

QString read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

bool write(const QString &path, const QString &text)
{
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(text.toUtf8()) >= 0 && file.commit();
}

// O resto e os grupos devolvidos, com uma linha em branco entre eles.
QString joined(QString rest, const QString &groups)
{
    while (rest.endsWith(QLatin1Char('\n')))
        rest.chop(1);
    return (rest.isEmpty() ? QString() : rest + QStringLiteral("\n\n")) + groups.trimmed() + QLatin1Char('\n');
}

bool running()
{
    QProcess pgrep;
    pgrep.setStandardOutputFile(QProcess::nullDevice()); // senão o número do processo vai para o registro da Ilha
    pgrep.start(QStringLiteral("pgrep"), {QStringLiteral("-x"), QStringLiteral("-u"), QString::number(getuid()), QStringLiteral("plasmashell")});
    return pgrep.waitForFinished(5000) && pgrep.exitStatus() == QProcess::NormalExit && pgrep.exitCode() == 0;
}
} // namespace

Cut cutPanels(const QString &applets, const QList<int> &ids)
{
    return cut(applets, [&ids](const QString &header) {
        return std::any_of(ids.begin(), ids.end(), [&header](int id) { return under(header, QStringLiteral("[Containments][%1]").arg(id)); });
    });
}

Cut cutViews(const QString &views, const QList<int> &ids)
{
    return cut(views, [&ids](const QString &header) {
        return std::any_of(ids.begin(), ids.end(), [&header](int id) { return under(header, QStringLiteral("[PlasmaViews][Panel %1]").arg(id)); });
    });
}

QList<int> idsIn(const QString &applets)
{
    QList<int> ids;
    for (const QString &line : applets.split(QLatin1Char('\n'))) {
        if (!line.startsWith(QLatin1Char('[')))
            continue;
        for (auto match = kId.globalMatch(line); match.hasNext();) {
            const int id = match.next().captured(2).toInt();
            if (!ids.contains(id))
                ids << id;
        }
    }
    return ids;
}

QList<int> panelIds(const QString &taken)
{
    QList<int> ids;
    static const QRegularExpression top(QStringLiteral(R"(^\[Containments\]\[(\d+)\])"));
    for (const QString &line : taken.split(QLatin1Char('\n'))) {
        const auto match = top.match(line);
        if (match.hasMatch() && !ids.contains(match.captured(1).toInt()))
            ids << match.captured(1).toInt();
    }
    return ids;
}

Backup renumbered(const Backup &backup, const QList<int> &used)
{
    QList<int> own = idsIn(backup.applets);
    if (std::none_of(own.begin(), own.end(), [&used](int id) { return used.contains(id); }))
        return backup;
    std::sort(own.begin(), own.end());
    int next = own.last();
    for (int id : used)
        next = std::max(next, id);
    QHash<int, int> to;
    for (int id : own)
        to.insert(id, ++next);
    const auto renamed = [&to](const QString &number) {
        const int id = number.toInt();
        return QString::number(to.value(id, id));
    };

    Backup result;
    QStringList lines;
    for (QString line : backup.applets.split(QLatin1Char('\n'))) {
        if (line.startsWith(QLatin1Char('['))) {
            QString header;
            qsizetype from = 0;
            for (auto match = kId.globalMatch(line); match.hasNext();) {
                const auto m = match.next();
                header += line.mid(from, m.capturedStart(2) - from) + renamed(m.captured(2));
                from = m.capturedEnd(2);
            }
            line = header + line.mid(from);
        } else if (line.startsWith(QLatin1String("AppletOrder="))) {
            // A chave que aponta para os widgets pelo número.
            const qsizetype equals = line.indexOf(QLatin1Char('='));
            QStringList numbers = line.mid(equals + 1).split(QLatin1Char(';'));
            for (QString &number : numbers)
                if (!number.isEmpty())
                    number = renamed(number);
            line = line.left(equals + 1) + numbers.join(QLatin1Char(';'));
        }
        lines << line;
    }
    result.applets = lines.join(QLatin1Char('\n'));

    static const QRegularExpression panel(QStringLiteral(R"(^\[PlasmaViews\]\[Panel (\d+)\])"));
    lines.clear();
    for (QString line : backup.views.split(QLatin1Char('\n'))) {
        const auto match = panel.match(line);
        if (match.hasMatch())
            line = QStringLiteral("[PlasmaViews][Panel %1]").arg(renamed(match.captured(1))) + line.mid(match.capturedEnd(0));
        lines << line;
    }
    result.views = lines.join(QLatin1Char('\n'));
    return result;
}

// Só lê. Também os de uma tela desligada (screen < 0): voltariam com ela.
const QString kQuery = QStringLiteral("print(panels().map(function (p) { return p.id; }).join('\\n'));");

QList<int> reportedPanels(const QString &reply)
{
    QList<int> ids;
    for (const QString &line : reply.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        bool ok = false;
        const int id = line.trimmed().toInt(&ok);
        if (ok && !ids.contains(id))
            ids << id;
    }
    return ids;
}

Files systemFiles()
{
    const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    return {config + QStringLiteral("/plasma-org.kde.plasma.desktop-appletsrc"), config + QStringLiteral("/plasmashellrc"),
            QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/ilha/painel-do-plasma")};
}

Shell systemShell()
{
    const QString unit = QStringLiteral("plasma-plasmashell.service");
    // Como ele estava: pelo systemd, solto, ou parado (aí nada a parar nem a iniciar).
    enum How { Stopped, Systemd, Loose };
    auto how = std::make_shared<How>(Stopped);
    Shell shell;
    shell.stop = [unit, how] {
        const QStringList user{QStringLiteral("--user")};
        // "activating" também: no início da sessão a Ilha chega antes de o plasmashell terminar de subir.
        QProcess state;
        state.start(QStringLiteral("systemctl"), user + QStringList{QStringLiteral("show"), QStringLiteral("-p"), QStringLiteral("ActiveState"),
                                                                    QStringLiteral("--value"), unit});
        state.waitForFinished(5000);
        const QString active = QString::fromUtf8(state.readAllStandardOutput()).trimmed();
        if (!running()) {
            // Parado porque o systemd desistiu dele ("failed"): a troca seguinte o traz de volta.
            *how = active == QLatin1String("failed") ? Systemd : Stopped;
            return true;
        }
        if (active == QLatin1String("active") || active == QLatin1String("activating") || active == QLatin1String("reloading")) {
            *how = Systemd;
            QProcess::execute(QStringLiteral("systemctl"), user + QStringList{QStringLiteral("stop"), unit});
        } else {
            *how = Loose;
            QProcess::execute(QStringLiteral("kquitapp6"), {QStringLiteral("plasmashell")});
        }
        // Só com o processo fora os arquivos estão gravados.
        for (int i = 0; i < 100 && running(); ++i)
            QThread::msleep(100);
        return !running();
    };
    shell.start = [unit, how] {
        if (*how == Systemd) {
            // A unidade só aceita 3 partidas por minuto: trocas seguidas a deixavam parada, sem área de
            // trabalho. O reset-failed zera essa conta.
            QProcess::execute(QStringLiteral("systemctl"), {QStringLiteral("--user"), QStringLiteral("reset-failed"), unit});
            QProcess::execute(QStringLiteral("systemctl"), {QStringLiteral("--user"), QStringLiteral("start"), unit});
        }
        else if (*how == Loose)
            QProcess::startDetached(QStringLiteral("kstart"), {QStringLiteral("plasmashell")});
    };
    return shell;
}

bool hidden(const Files &files)
{
    return QFile::exists(files.backup + QStringLiteral("/applets"));
}

bool hide(const Files &files, const QList<int> &ids, const Shell &shell)
{
    if (hidden(files) || ids.isEmpty())
        return true;
    bool done = false;
    if (shell.stop()) {
        const Cut applets = cutPanels(read(files.applets), ids);
        const Cut views = cutViews(read(files.views), ids);
        // O guardado primeiro, e conferido: só então o painel sai dos arquivos do Plasma.
        // shortcut: no formato antigo a bandeja é um grupo à parte, apontado por SystrayContainmentId; aí
        // nada sai. Cortar também esse grupo se alguém aparecer com um Plasma assim.
        if (!panelIds(applets.taken).isEmpty() && !applets.taken.contains(QLatin1String("SystrayContainmentId=")) && QDir().mkpath(files.backup)
            && write(files.backup + QStringLiteral("/views"), views.taken) && write(files.backup + QStringLiteral("/applets"), applets.taken)
            && read(files.backup + QStringLiteral("/applets")) == applets.taken) {
            done = write(files.applets, applets.rest);
            if (done)
                write(files.views, views.rest); // se falhar, sobra só a moldura de um painel que não existe
            else
                QDir(files.backup).removeRecursively(); // o painel continua no arquivo: nada a devolver
        }
    }
    shell.start();
    return done;
}

bool restore(const Files &files, const Shell &shell)
{
    if (!hidden(files))
        return true;
    bool done = false;
    if (shell.stop()) {
        const Backup backup{read(files.backup + QStringLiteral("/applets")), read(files.backup + QStringLiteral("/views"))};
        const QString applets = read(files.applets);
        const QList<int> panels = panelIds(backup.applets);
        if (cutPanels(applets, panels).taken.trimmed() == backup.applets.trimmed()) {
            done = true; // o painel já está lá, igual: não chegou a sair
        } else if (!panels.isEmpty()) {
            // Os números do painel podem ter sido dados a outro painel ou widget criado na falta dele.
            const Backup fresh = renumbered(backup, idsIn(applets));
            done = write(files.applets, joined(applets, fresh.applets));
            if (done && !fresh.views.trimmed().isEmpty())
                write(files.views, joined(cutViews(read(files.views), panelIds(fresh.applets)).rest, fresh.views));
        }
        if (done)
            QDir(files.backup).removeRecursively();
    }
    shell.start();
    return done;
}
} // namespace plasmapanels

namespace {
const QString kService = QStringLiteral("org.kde.plasmashell");
}

SystemPlasmaPanels::SystemPlasmaPanels(QObject *parent)
    : PlasmaPanels(parent)
{
    // Para tirar é preciso perguntar ao plasmashell quais são os painéis: a Ilha inicia antes dele.
    auto *watcher = new QDBusServiceWatcher(kService, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForRegistration, this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, [this] {
        if (m_wanted == true && m_tried != true)
            apply();
    });
}

SystemPlasmaPanels::~SystemPlasmaPanels()
{
    if (m_job)
        m_job->wait();
}

void SystemPlasmaPanels::hide()
{
    if (m_wanted == true)
        return;
    m_wanted = true;
    apply();
}

void SystemPlasmaPanels::restore()
{
    if (m_wanted == false)
        return;
    m_wanted = false;
    apply();
}

void SystemPlasmaPanels::apply()
{
    if (m_job || !m_wanted || m_tried == m_wanted)
        return;
    const bool hiding = *m_wanted;
    const plasmapanels::Files files = plasmapanels::systemFiles();
    QList<int> ids;
    if (hiding) {
        if (plasmapanels::hidden(files)) {
            m_tried = true;
            return;
        }
        if (!QDBusConnection::sessionBus().interface()->isServiceRegistered(kService))
            return; // o serviceRegistered chama de novo
        QDBusMessage call = QDBusMessage::createMethodCall(kService, QStringLiteral("/PlasmaShell"), QStringLiteral("org.kde.PlasmaShell"),
                                                           QStringLiteral("evaluateScript"));
        call << plasmapanels::kQuery;
        const QDBusReply<QString> reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 5000);
        ids = plasmapanels::reportedPanels(reply.isValid() ? reply.value() : QString());
        // O nome do plasmashell aparece antes de os painéis dele estarem carregados: sem painel na
        // resposta, pergunta de novo algumas vezes antes de aceitar que não há nenhum.
        if (ids.isEmpty() && m_asked++ < 5) {
            QTimer::singleShot(2000, this, &SystemPlasmaPanels::apply);
            return;
        }
    }
    m_asked = 0;
    m_tried = hiding;
    if (hiding ? ids.isEmpty() : !plasmapanels::hidden(files))
        return;
    // Parar o plasmashell leva segundos: fora do fio da interface.
    m_job = QThread::create([hiding, files, ids] {
        const plasmapanels::Shell shell = plasmapanels::systemShell();
        const bool ok = hiding ? plasmapanels::hide(files, ids, shell) : plasmapanels::restore(files, shell);
        if (!ok)
            qWarning("ilha: não deu para %s o painel do Plasma", hiding ? "tirar" : "devolver");
    });
    connect(m_job, &QThread::finished, this, [this] {
        m_job->deleteLater();
        m_job = nullptr;
        apply(); // o que foi pedido durante a troca
    });
    m_job->start();
}
