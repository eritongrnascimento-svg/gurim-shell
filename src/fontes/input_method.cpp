#include "input_method.h"

#include "dbus_calls.h"

#include <QDBusArgument>
#include <QDBusServiceWatcher>
#include <QRegularExpression>
#include <memory>

namespace {
const QString kService = QStringLiteral("org.fcitx.Fcitx5");
const QString kPath = QStringLiteral("/controller");
const QString kInterface = QStringLiteral("org.fcitx.Fcitx.Controller1");
constexpr int kPollMs = 500; // mod: kInputMethodPollMs, 59444

// "zh_CN" → "zh"; só chinês, japonês e coreano têm modo (mod: HasInputModes, 59468-59472).
QString cjk(const QString &code)
{
    const QString language = code.left(code.indexOf(QRegularExpression(QStringLiteral("[_-]")))).toLower();
    return language == u"zh" || language == u"ja" || language == u"ko" ? language : QString();
}

// O que o fcitx5 foi lendo numa rodada de perguntas.
struct Round {
    int state = 0;
    QString current;
    QString group;
};
} // namespace

InputMethod::InputMethod(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
    m_timer.setInterval(kPollMs);
    connect(&m_timer, &QTimer::timeout, this, &InputMethod::poll);
    auto *watcher = new QDBusServiceWatcher(kService, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this](const QString &, const QString &, const QString &owner) {
        setPresent(!owner.isEmpty());
    });
    const QString dbus = QStringLiteral("org.freedesktop.DBus");
    DBusCalls::call(m_bus, dbus, QStringLiteral("/org/freedesktop/DBus"), dbus, QStringLiteral("NameHasOwner"), {kService}, this,
                    [this](const QDBusMessage &reply) { setPresent(reply.arguments().value(0).toBool() || m_present); });
}

void InputMethod::setPresent(bool present)
{
    if (present == m_present)
        return;
    m_present = present;
    m_languages.clear(); // um fcitx5 novo pode ter outros métodos instalados
    if (!present)
        finish({});
    setWanted(nullptr, !m_clients.isEmpty()); // religa ou desliga o relógio
}

void InputMethod::setWanted(QObject *client, bool wanted)
{
    if (client && wanted && !m_clients.contains(client)) {
        m_clients.insert(client);
        connect(client, &QObject::destroyed, this, [this](QObject *gone) { setWanted(gone, false); });
    } else if (client && !wanted) {
        m_clients.remove(client);
    }
    const bool run = m_present && !m_clients.isEmpty();
    if (run && !m_timer.isActive()) {
        m_timer.start();
        poll();
    } else if (!run) {
        m_timer.stop();
        finish({}); // ninguém quer (ou ele saiu): sem modo (mod: 110484-110486)
    }
}

void InputMethod::finish(const InputMode &mode)
{
    m_asking = false;
    if (mode == m_mode)
        return;
    m_mode = mode;
    emit changed();
}

void InputMethod::poll()
{
    if (m_asking || !m_present || m_clients.isEmpty())
        return;
    m_asking = true;
    auto round = std::make_shared<Round>();
    const auto ask = [this](const QString &method, const QVariantList &args, std::function<void(const QDBusMessage &)> next) {
        DBusCalls::call(m_bus, kService, kPath, kInterface, method, args, this, [this, next](const QDBusMessage &reply) {
            if (!m_present || m_clients.isEmpty())
                m_asking = false; // ninguém mais quer: a resposta velha não vale
            else if (reply.type() != QDBusMessage::ReplyMessage)
                finish({}); // não respondeu: sem modo
            else
                next(reply);
        });
    };
    // Os métodos instalados e a língua de cada um (uma vez), depois o estado, o método atual e o grupo.
    const auto readState = [this, ask, round] {
        ask(QStringLiteral("State"), {}, [this, ask, round](const QDBusMessage &state) {
            round->state = state.arguments().value(0).toInt();
            ask(QStringLiteral("CurrentInputMethod"), {}, [this, ask, round](const QDBusMessage &current) {
                round->current = current.arguments().value(0).toString();
                ask(QStringLiteral("CurrentInputMethodGroup"), {}, [this, ask, round](const QDBusMessage &group) {
                    round->group = group.arguments().value(0).toString();
                    ask(QStringLiteral("InputMethodGroupInfo"), {round->group}, [this, round](const QDBusMessage &info) {
                        // O de chinês, japonês ou coreano do grupo; o atual, se for um deles.
                        QString code;
                        const QString currentCode = m_languages.value(round->current);
                        if (!cjk(currentCode).isEmpty()) {
                            code = currentCode;
                        } else {
                            for (const QVariant &argument : info.arguments()) {
                                if (!argument.canConvert<QDBusArgument>())
                                    continue;
                                const QDBusArgument items = argument.value<QDBusArgument>();
                                if (items.currentType() != QDBusArgument::ArrayType)
                                    continue;
                                items.beginArray();
                                while (!items.atEnd() && code.isEmpty()) {
                                    QString name;
                                    QString layout;
                                    items.beginStructure();
                                    items >> name >> layout;
                                    items.endStructure();
                                    if (!cjk(m_languages.value(name)).isEmpty())
                                        code = m_languages.value(name);
                                }
                                items.endArray();
                            }
                        }
                        InputMode mode;
                        if (!code.isEmpty()) {
                            mode.language = cjk(code);
                            mode.locale = code;
                            // 2 é o fcitx5 ativo (1, desligado: letras em inglês); mod: mode == 1, 59548-59552.
                            mode.native = round->state == 2 && code == m_languages.value(round->current);
                        }
                        finish(mode);
                    });
                });
            });
        });
    };
    if (!m_languages.isEmpty()) {
        readState();
        return;
    }
    ask(QStringLiteral("AvailableInputMethods"), {}, [this, readState](const QDBusMessage &available) {
        const QDBusArgument list = available.arguments().value(0).value<QDBusArgument>();
        list.beginArray();
        while (!list.atEnd()) {
            QString name, native, title, icon, label, language;
            bool configurable = false;
            list.beginStructure();
            list >> name >> native >> title >> icon >> label >> language >> configurable;
            list.endStructure();
            m_languages.insert(name, language);
        }
        list.endArray();
        if (m_languages.isEmpty())
            m_languages.insert(QString(), QString()); // nenhum método: não pergunta de novo a cada rodada
        readState();
    });
}
