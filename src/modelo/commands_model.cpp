#include "commands_model.h"

#include "command_keys.h"
#include "fontes/process_launcher.h"
#include "records.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>

namespace {

QString trimmed(const QString &text)
{
    // Só os espaços das pontas (mod: o trimmed de Commit, 53467).
    qsizetype first = 0, last = text.size();
    while (first < last && text[first] == u' ')
        ++first;
    while (last > first && text[last - 1] == u' ')
        --last;
    return text.mid(first, last - first);
}

// "https:" e "ms-settings:": um nome de dois ou mais caracteres e dois pontos (um "C:" é uma
// letra de unidade; mod: CommandIconPath, 52701).
bool schemeOf(const QString &path)
{
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9+.-]{2,}:"));
    return re.match(path).hasMatch();
}

} // namespace

CommandsModel::CommandsModel(QObject *parent)
    : QObject(parent)
{
    m_ranTimer.setSingleShot(true);
    m_ranTimer.setInterval(kRanSeconds);
    connect(&m_ranTimer, &QTimer::timeout, this, [this] {
        m_ranId = 0;
        emit ranChanged();
    });
}

QString CommandsModel::expanded(const QString &target, bool unquote)
{
    QString text = target;
    // (As aspas em volta saem: um caminho com espaços; numa linha de comando não, que as usa para
    // juntar as palavras.)
    if (unquote && text.size() >= 2 && text.front() == u'"' && text.back() == u'"')
        text = text.mid(1, text.size() - 2);
    if (text == QLatin1String("~") || text.startsWith(QLatin1String("~/")))
        text = QDir::homePath() + text.mid(1);
    static const QRegularExpression variable(QStringLiteral("\\$(?:\\{(\\w+)\\}|(\\w+))"));
    QString out;
    qsizetype at = 0;
    for (auto it = variable.globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch m = it.next();
        out += text.mid(at, m.capturedStart() - at);
        const QString name = m.captured(1).isEmpty() ? m.captured(2) : m.captured(1);
        // (Uma variável que não existe fica como está.)
        out += qEnvironmentVariableIsSet(name.toLocal8Bit().constData()) ? qEnvironmentVariable(name.toLocal8Bit().constData())
                                                                           : m.captured();
        at = m.capturedEnd();
    }
    return out + text.mid(at);
}

QString CommandsModel::droppedName(const QString &target)
{
    // Um link: o site, sem "www." (mod 67942).
    if (const qsizetype scheme = target.indexOf(QLatin1String("://")); scheme >= 0) {
        const qsizetype start = scheme + 3;
        qsizetype end = start;
        while (end < target.size() && !QStringLiteral("/?#:").contains(target[end]))
            ++end;
        QString site = target.mid(start, end - start);
        if (site.startsWith(QLatin1String("www."), Qt::CaseInsensitive))
            site.remove(0, 4);
        return site.isEmpty() ? target : site;
    }
    QString path = target;
    while (path.size() > 1 && path.endsWith(u'/'))
        path.chop(1);
    QString name = path.mid(path.lastIndexOf(u'/') + 1);
    if (name.isEmpty() || name.size() == path.size())
        return target;
    // Só um arquivo tem extensão para tirar (mod 67961).
    const QFileInfo info(path);
    if (info.isFile()) {
        const qsizetype dot = name.lastIndexOf(u'.');
        if (dot > 0)
            name.truncate(dot);
    }
    return name;
}

// ---- A lista guardada ---------------------------------------------------------------------

void CommandsModel::setText(const QString &text)
{
    QList<UserCommand> read;
    for (QStringView line : QStringView(text).split(u'\n', Qt::SkipEmptyParts)) {
        const QList<QStringView> parts = line.split(u'\t');
        if (parts.size() < 6)
            continue;
        UserCommand command;
        command.id = Records::unescape(parts[0]).toLongLong();
        command.terminal = parts[1] == u"1";
        command.pinned = parts[2] == u"1";
        command.name = Records::unescape(parts[3]);
        command.target = Records::unescape(parts[4]);
        command.arguments = Records::unescape(parts[5]);
        if (parts.size() > 6)
            command.shortcut = CommandKeys::clean(Records::unescape(parts[6]).toInt());
        command.icon = iconOf(command);
        read << command;
    }
    if (read == m_commands)
        return;
    m_commands = read;
    changedList();
}

QString CommandsModel::text() const
{
    QList<QStringList> records;
    for (const UserCommand &c : m_commands) {
        QStringList record{QString::number(c.id), c.terminal ? QStringLiteral("1") : QStringLiteral("0"),
                           c.pinned ? QStringLiteral("1") : QStringLiteral("0"), c.name, c.target, c.arguments};
        if (c.shortcut)
            record << QString::number(c.shortcut);
        records << record;
    }
    return Records::format(records);
}

void CommandsModel::setIconResolver(std::function<QString(const QString &, bool)> resolver)
{
    m_icons = std::move(resolver);
    for (UserCommand &c : m_commands)
        c.icon = iconOf(c);
    emit changed();
}

QString CommandsModel::iconOf(const UserCommand &command) const
{
    return m_icons && !command.terminal && !command.target.isEmpty() ? m_icons(expanded(command.target), command.terminal) : QString();
}

QList<int> CommandsModel::shortcuts() const
{
    QList<int> keys;
    for (const UserCommand &c : m_commands)
        if (c.shortcut && keys.size() < kMaxShortcuts)
            keys << c.shortcut;
    return keys;
}

QVariantList CommandsModel::commands() const
{
    QVariantList list;
    for (const UserCommand &c : m_commands) {
        list << QVariantMap{
            {QStringLiteral("id"), double(c.id)},
            {QStringLiteral("name"), c.name},
            {QStringLiteral("target"), c.target},
            {QStringLiteral("arguments"), c.arguments},
            {QStringLiteral("terminal"), c.terminal},
            {QStringLiteral("pinned"), c.pinned},
            {QStringLiteral("shortcut"), c.shortcut},
            {QStringLiteral("shortcutText"), c.shortcut ? CommandKeys::text(c.shortcut, false) : QString()},
            {QStringLiteral("icon"), c.icon.isEmpty() ? QString() : QStringLiteral("image://app/") + QString::fromLatin1(QUrl::toPercentEncoding(c.icon))},
            // Mod: kGlyphCommand e kGlyphOpenCommand (52663).
            {QStringLiteral("glyph"), c.terminal ? QStringLiteral("commands") : QStringLiteral("open-in-new-window")},
            {QStringLiteral("what"), c.arguments.isEmpty() ? c.target : c.target + u' ' + c.arguments},
        };
    }
    return list;
}

QVariantList CommandsModel::pinnedButtons() const
{
    QVariantList list;
    for (qsizetype i = 0; i < m_commands.size(); ++i) {
        const UserCommand &c = m_commands[i];
        if (!c.pinned)
            continue;
        list << QVariantMap{
            {QStringLiteral("index"), int(i)},
            {QStringLiteral("name"), c.name},
            {QStringLiteral("icon"), c.icon.isEmpty() ? QString() : QStringLiteral("image://app/") + QString::fromLatin1(QUrl::toPercentEncoding(c.icon))},
            {QStringLiteral("glyph"), c.terminal ? QStringLiteral("commands") : QStringLiteral("open-in-new-window")},
            // A dica: o nome, com as teclas embaixo se tem (mod 110782).
            {QStringLiteral("tip"), c.shortcut ? c.name + u'\n' + CommandKeys::text(c.shortcut) : c.name},
        };
    }
    return list;
}

UserCommand *CommandsModel::find(qint64 id)
{
    const auto it = std::find_if(m_commands.begin(), m_commands.end(), [id](const UserCommand &c) { return c.id == id; });
    return it == m_commands.end() ? nullptr : &*it;
}

const UserCommand *CommandsModel::find(qint64 id) const
{
    return const_cast<CommandsModel *>(this)->find(id);
}

qint64 CommandsModel::newId()
{
    m_lastId = std::max(QDateTime::currentMSecsSinceEpoch(), m_lastId + 1);
    return m_lastId;
}

void CommandsModel::changedList(bool shortcutsToo)
{
    emit changed();
    if (shortcutsToo)
        emit shortcutsChanged();
}

// ---- Rodar ---------------------------------------------------------------------------------

// Aspas simples em volta, para o shell ler como uma palavra só.
QString CommandsModel::shellQuoted(const QString &text)
{
    QString quoted = text;
    return u'\'' + quoted.replace(u'\'', QStringLiteral("'\\''")) + u'\'';
}

// A linha de comando como o mod a roda (KomorebiThreadProc, 40870-40950, e StartKomorebiCommand,
// 40955): sem janela, com o que ela imprimir indo para um arquivo (2>&1), e, só se ela sai com erro,
// esse arquivo num terminal na tela que espera uma tecla (`type arquivo & del arquivo & pause`) e o
// apaga; se o arquivo não se faz, ela roda uma vez no terminal, que espera se ela falha (`|| pause`).
// O KIO não diz como o comando saiu, então quem espera a saída é o próprio shell da linha.
QString CommandsModel::lineScript(const QString &line)
{
    const QString quoted = shellQuoted(line);
    const QString wait = shellQuoted(tr("Pressione Enter para fechar."));
    return QStringLiteral("f=$(mktemp \"${XDG_RUNTIME_DIR:-/tmp}/ilha-comando.XXXXXX\") || exec konsole -e sh -c "
                          "'sh -c \"$1\" || { echo; echo \"$2\"; read -r _; }' sh %1 %2; "
                          "sh -c %1 >\"$f\" 2>&1 && { rm -f \"$f\"; exit 0; }; "
                          "konsole -e sh -c 'cat \"$1\"; rm -f \"$1\"; echo; echo \"$2\"; read -r _' sh \"$f\" %2 || rm -f \"$f\"")
        .arg(quoted, wait);
}

// Um rodar (mod: RunUserCommand, 52942). No mod, abrir é um ShellExecute (o que a caixa Executar
// abre) e uma linha de comando roda no cmd, sem janela, mostrando o que imprimiu num terminal se
// falha (lineScript). Aqui, a linha vai ao shell como está (pipes, &&, ~ e $VAR valem, como os
// %VAR% do cmd); o que é arquivo, pasta ou link abre no app que a pessoa escolheu para o tipo, um
// .desktop como app, e um programa com argumentos roda direto (QProcess::splitCommand).
// shortcut: o mod espera a linha por 60 s e depois desiste de mostrar o que ela imprimiu
// (kKomorebiCommandMs, 40879); o shell daqui espera até ela acabar. Trocar se uma linha muito
// longa que falha tarde incomodar.
bool CommandsModel::start(const UserCommand &command)
{
    if (!m_launcher || command.target.isEmpty())
        return false;
    // Nem um caminho de dispositivo: o mod recusa \\.\ e \\?\ (52958); aqui, o do kernel.
    const QString target = expanded(command.target, !command.terminal);
    if (target.isEmpty() || target.startsWith(QLatin1String("/dev/")) || target.startsWith(QLatin1String("/proc/")))
        return false;
    auto program = [&](const QString &name) {
        return name.contains(u'/') ? (QFileInfo(name).isExecutable() ? name : QString()) : QStandardPaths::findExecutable(name);
    };
    if (command.terminal)
        return m_launcher->runCommandLine(lineScript(command.target));
    const QStringList args = QProcess::splitCommand(command.arguments);
    if (schemeOf(target))
        return m_launcher->openUrl(QUrl(target));
    QString path = target;
    if (!QDir::isAbsolutePath(path) && path.contains(u'/'))
        path = QDir::home().filePath(path);
    const QFileInfo info(path);
    if (info.exists()) {
        if (info.isDir())
            return m_launcher->openUrl(QUrl::fromLocalFile(info.absoluteFilePath()));
        if (info.suffix() == QLatin1String("desktop"))
            return m_launcher->openApp(info.absoluteFilePath());
        if (info.isExecutable())
            return m_launcher->run(info.absoluteFilePath(), args);
        return m_launcher->openUrl(QUrl::fromLocalFile(info.absoluteFilePath()));
    }
    // Um programa pelo nome ("notepad", "firefox"), como a caixa Executar acha (o PATH).
    if (!path.contains(u'/')) {
        const QString exe = program(path);
        return !exe.isEmpty() && m_launcher->run(exe, args);
    }
    return false;
}

bool CommandsModel::run(double id)
{
    const UserCommand *command = find(qint64(id));
    if (!command)
        return false;
    const bool ok = start(*command);
    if (ok) {
        m_ranId = command->id;
        m_ranTimer.start();
        m_status.clear();
        emit ranChanged();
    } else {
        setStatus(tr("Não deu para começar."));
        return false;
    }
    emit formChanged();
    return true;
}

bool CommandsModel::runPinned(int index)
{
    return index >= 0 && index < m_commands.size() && start(m_commands[index]);
}

bool CommandsModel::runShortcut(int combo)
{
    for (const UserCommand &c : m_commands)
        if (c.shortcut && c.shortcut == combo)
            return start(c);
    return false;
}

void CommandsModel::togglePin(double id)
{
    if (UserCommand *c = find(qint64(id))) {
        c->pinned = !c->pinned;
        changedList(false);
        emit edited();
    }
}

void CommandsModel::remove(double id)
{
    if (!m_commands.removeIf([id](const UserCommand &c) { return c.id == qint64(id); }))
        return;
    changedList();
    emit edited();
}

// ---- O formulário ----------------------------------------------------------------------------

QString CommandsModel::shortcutText() const
{
    return m_recording ? tr("Pressione as teclas")
        : m_shortcutForm ? CommandKeys::text(m_shortcutForm) : tr("Gravar atalho");
}

void CommandsModel::setStatus(const QString &status)
{
    m_status = status;
    emit formChanged();
}

void CommandsModel::setName(const QString &name)
{
    if (name == m_name)
        return;
    // (Uma quebra de linha vira espaço: mod 53230.)
    m_name = QString(name).replace(u'\n', u' ').left(kMaxText);
    emit formChanged();
}

void CommandsModel::setTarget(const QString &target)
{
    if (target == m_target)
        return;
    m_target = QString(target).replace(u'\n', u' ').left(kMaxText);
    emit formChanged();
}

void CommandsModel::setArguments(const QString &arguments)
{
    if (arguments == m_arguments)
        return;
    m_arguments = QString(arguments).replace(u'\n', u' ').left(kMaxText);
    emit formChanged();
}

void CommandsModel::setTerminal(bool terminal)
{
    if (terminal == m_terminalForm)
        return;
    m_terminalForm = terminal;
    emit formChanged();
}

void CommandsModel::setPinOnPill(bool pin)
{
    if (pin == m_pinForm)
        return;
    m_pinForm = pin;
    emit formChanged();
}

void CommandsModel::setOpen(bool open)
{
    if (!open) {
        stopRecording();
        return;
    }
    m_status.clear();
    stopTyping();
}

void CommandsModel::startTyping(double id)
{
    m_typing = true;
    m_editingId = qint64(id);
    m_name.clear();
    m_target.clear();
    m_arguments.clear();
    m_terminalForm = false;
    m_pinForm = false;
    m_shortcutForm = 0;
    if (const UserCommand *c = find(m_editingId)) {
        m_name = c->name;
        m_target = c->target;
        m_arguments = c->arguments;
        m_terminalForm = c->terminal;
        m_pinForm = c->pinned;
        m_shortcutForm = c->shortcut;
    }
    m_recording = false;
    m_status.clear();
    emit formChanged();
}

void CommandsModel::stopTyping()
{
    const bool was = m_typing || m_recording || m_shortcutForm || !m_name.isEmpty() || !m_target.isEmpty() || !m_arguments.isEmpty();
    m_typing = false;
    m_recording = false;
    m_editingId = 0;
    m_shortcutForm = 0;
    m_name.clear();
    m_target.clear();
    m_arguments.clear();
    if (was)
        emit formChanged();
}

bool CommandsModel::escape()
{
    if (m_recording) {
        stopRecording();
        m_status.clear();
        emit formChanged();
        return true;
    }
    if (!m_typing)
        return false;
    stopTyping();
    return true;
}

bool CommandsModel::commit()
{
    const QString target = trimmed(m_target);
    if (target.isEmpty()) {
        setStatus(m_terminalForm ? tr("Digite a linha de comando.") : tr("Digite o que ele abre."));
        return false;
    }
    // (As teclas da ilha podem ter mudado desde que foram gravadas: mod 53484.)
    if (m_shortcutForm) {
        const Clash clash = clashOf(m_shortcutForm, m_editingId);
        if (clash != None) {
            const int combo = m_shortcutForm;
            m_shortcutForm = 0;
            setStatus(clashText(clash, combo));
            return false;
        }
    }
    UserCommand command;
    command.name = trimmed(m_name).isEmpty() ? target : trimmed(m_name);
    command.target = target;
    command.arguments = m_terminalForm ? QString() : trimmed(m_arguments);
    command.terminal = m_terminalForm;
    command.pinned = m_pinForm;
    command.shortcut = m_shortcutForm;
    if (UserCommand *old = m_editingId ? find(m_editingId) : nullptr) {
        command.id = old->id;
        command.icon = iconOf(command);
        *old = command;
    } else {
        command.id = newId();
        command.icon = iconOf(command);
        m_commands << command;
    }
    stopTyping();
    changedList();
    emit edited();
    return true;
}

void CommandsModel::choose(const QUrl &file)
{
    const QString path = file.toLocalFile();
    if (path.isEmpty() || !m_typing || m_terminalForm)
        return;
    m_target = path;
    if (m_name.isEmpty()) {
        // O nome do arquivo sem o que vem depois do último ponto (mod 53266).
        const QString file = QFileInfo(path).fileName();
        const qsizetype dot = file.lastIndexOf(u'.');
        m_name = dot > 0 ? file.left(dot) : file;
    }
    emit formChanged();
}

// ---- As teclas ---------------------------------------------------------------------------------

void CommandsModel::stopRecording()
{
    if (!m_recording)
        return;
    m_recording = false;
    emit formChanged();
}

void CommandsModel::toggleRecording()
{
    m_recording = !m_recording;
    m_status.clear();
    emit formChanged();
}

void CommandsModel::clearShortcut()
{
    m_recording = false;
    m_shortcutForm = 0;
    m_status.clear();
    emit formChanged();
}

// As teclas da ilha ligadas (mod: o gancho olha as dela antes das dos comandos, 104513-104532).
bool CommandsModel::islandHolds(int combo) const
{
    const bool meta = (combo >> 8) == CommandKeys::kMeta;
    const int vk = combo & 0xFF;
    return (meta && ((vk == 'N' && m_islandKeys.metaN) || (vk == 'A' && m_islandKeys.metaA)))
        || (m_islandKeys.minimize && combo == m_islandKeys.minimize) || (m_islandKeys.clickThrough && combo == m_islandKeys.clickThrough);
}

// Para recusar uma tecla da ilha que um comando já usa (mod: SetIslandShortcut, 104678).
bool CommandsModel::usesShortcut(int combo) const
{
    return combo && std::any_of(m_commands.begin(), m_commands.end(), [combo](const UserCommand &c) { return c.shortcut == combo; });
}

CommandsModel::Clash CommandsModel::clashOf(int combo, qint64 id) const
{
    using namespace CommandKeys;
    const bool meta = (combo >> 8) == kMeta;
    const int vk = combo & 0xFF;
    if (meta && vk == 'L')
        return MetaL;
    if (meta && ((vk == 'N' && m_islandKeys.metaN) || (vk == 'A' && m_islandKeys.metaA)))
        return MetaNA;
    if ((m_islandKeys.minimize && combo == m_islandKeys.minimize) || (m_islandKeys.clickThrough && combo == m_islandKeys.clickThrough))
        return IslandKey;
    int others = 0;
    for (const UserCommand &c : m_commands) {
        if (c.id == id || !c.shortcut)
            continue;
        if (c.shortcut == combo)
            return OtherCommand;
        ++others;
    }
    return others >= kMaxShortcuts ? Full : None;
}

QString CommandsModel::clashText(Clash clash, int combo)
{
    switch (clash) {
    case MetaL:
        return tr("Meta+L fica com o Plasma (ele bloqueia a tela)");
    case Full:
        return tr("Só 16 comandos podem ter atalho.");
    case MetaNA:
        return CommandKeys::text(combo) + u' ' + tr("já usado pelo Meta+N ou Meta+A da ilha");
    case IslandKey:
        return CommandKeys::text(combo) + u' ' + tr("já usado por outro atalho da ilha");
    case OtherCommand:
        return CommandKeys::text(combo) + u' ' + tr("já usado por outro comando");
    default:
        return {};
    }
}

void CommandsModel::recordKey(int qtKey, int qtModifiers)
{
    if (!m_recording)
        return;
    // Só o Esc sozinho desiste; com Ctrl, Alt ou Meta é uma tecla (mod: escape = ESC sem modificadores, 104586).
    if (qtKey == Qt::Key_Escape && !(Qt::KeyboardModifiers(qtModifiers) & (Qt::MetaModifier | Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier))) {
        stopRecording();
        m_status.clear();
        emit formChanged();
        return;
    }
    if (qtKey == Qt::Key_Meta || qtKey == Qt::Key_Super_L || qtKey == Qt::Key_Super_R || qtKey == Qt::Key_Control
        || qtKey == Qt::Key_Alt || qtKey == Qt::Key_AltGr || qtKey == Qt::Key_Shift)
        return; // os modificadores sozinhos esperam a tecla
    const Qt::KeyboardModifiers modifiers(qtModifiers);
    // Sem Meta, Ctrl ou Alt tomaria aquela tecla de todos os apps: espera por outras (mod 53376).
    if (!(modifiers & (Qt::MetaModifier | Qt::ControlModifier | Qt::AltModifier))) {
        setStatus(tr("use Meta, Ctrl ou Alt com uma tecla"));
        return;
    }
    const int combo = CommandKeys::comboOf(qtKey, modifiers);
    if (!combo) {
        // (O mod grava qualquer tecla que não seja modificador; sobram as sem código, como as de mídia.)
        setStatus(tr("essa tecla não dá para usar"));
        return;
    }
    m_recording = false;
    m_status.clear();
    if (const Clash clash = clashOf(combo, m_editingId); clash != None) {
        setStatus(clashText(clash, combo));
        return;
    }
    m_shortcutForm = combo;
    // O Plasma ou outro programa com as mesmas teclas: elas ficam com ele (mod 53393 diz o
    // contrário: lá a ilha pega antes).
    if (const QString owner = m_takenBy ? m_takenBy(combo) : QString(); !owner.isEmpty())
        m_status = tr("%1 também usa; a ilha fica sem elas").arg(owner);
    emit formChanged();
}

// ---- Soltar ------------------------------------------------------------------------------------

int CommandsModel::addDropped(const QList<QUrl> &urls)
{
    QStringList targets;
    QStringList links;
    for (const QUrl &url : urls) {
        if (url.isLocalFile())
            targets << url.toLocalFile();
        // Só os links da web (mod: DraggedLink, 67931).
        else if (url.scheme() == QLatin1String("http") || url.scheme() == QLatin1String("https"))
            links << url.toString();
    }
    targets += links;
    QList<UserCommand> commands = m_commands;
    int added = 0;
    for (const QString &target : std::as_const(targets)) {
        if (added >= kMaxDropped)
            break;
        if (target.isEmpty() || target.size() > kMaxText)
            continue;
        // shortcut: os caminhos comparados com maiúsculas (Linux), não sem elas como o mod no
        // Windows (_wcsicmp, 117482).
        const auto there = std::find_if(commands.begin(), commands.end(), [&](const UserCommand &c) {
            return !c.terminal && c.arguments.isEmpty() && c.target == target;
        });
        if (there != commands.end()) {
            if (!there->pinned) {
                there->pinned = true;
                ++added;
            }
            continue;
        }
        UserCommand command;
        command.id = newId();
        command.pinned = true;
        command.target = target;
        command.name = droppedName(target);
        command.icon = iconOf(command);
        commands << command;
        ++added;
    }
    if (!added)
        return 0;
    m_commands = commands;
    changedList();
    emit edited();
    return added;
}
