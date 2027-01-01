#include "notifications_model.h"

#include <QFileInfo>
#include <QUrl>
#include <algorithm>
#include <utility>

QString NotificationsModel::keyOf(const Notification &n) const
{
    // Agrupados, os nomes do mesmo .desktop (as notificações do celular no KDE Connect, um
    // nome por aplicativo do celular) viram um ícone só (mod: NotificationAppKey).
    if (m_groupApps && !n.desktopEntry.isEmpty())
        return n.desktopEntry;
    return !n.appName.isEmpty() ? n.appName : n.desktopEntry;
}

// O ícone do aplicativo: o que ele informa e, sem ele, o .desktop (a Ilha o resolve pelo
// provedor image://app/); vazio, a inicial.
static QString iconOf(const Notification &n)
{
    return !n.appIcon.isEmpty() ? n.appIcon : n.desktopEntry;
}

QStringList NotificationsModel::appKeys() const
{
    QStringList keys;
    for (const Entry &entry : m_entries)
        if (entry.unread && !keys.contains(keyOf(entry.notification)))
            keys.append(keyOf(entry.notification));
    // Os mais antigos saem primeiro (mod: kMaxUnreadApps).
    return keys.mid(std::max<qsizetype>(0, keys.size() - kMaxApps));
}

QVariantList NotificationsModel::apps() const
{
    QVariantList out;
    if (!m_available || !m_appsWanted)
        return out;
    for (const QString &key : appKeys()) {
        int count = 0;
        QString name, icon;
        for (const Entry &entry : m_entries)
            if (entry.unread && keyOf(entry.notification) == key) {
                ++count;
                name = entry.notification.appName; // o da mais nova
                if (!iconOf(entry.notification).isEmpty())
                    icon = iconOf(entry.notification);
            }
        if (name.isEmpty())
            name = key;
        out.append(QVariantMap{{QStringLiteral("key"), key},
                               {QStringLiteral("name"), name},
                               {QStringLiteral("initial"), name.left(1).toUpper()},
                               {QStringLiteral("icon"), icon},
                               {QStringLiteral("count"), count}});
    }
    return out;
}

// Mod: kBannerSizes, kBannerWidths e kBannerCornerShares (27800-27810).
double NotificationsModel::bannerScale() const
{
    constexpr int sizes[] = {50, 75, 100, 125, 150, 200};
    return sizes[std::clamp(m_options.size, 0, 5)] / 100.0;
}

int NotificationsModel::bannerWidth() const
{
    constexpr int widths[] = {80, 100, 130, 160};
    return 380 * widths[std::clamp(m_options.width, 0, 3)] / 100;
}

double NotificationsModel::bannerCorners() const
{
    constexpr int shares[] = {100, 50, 0};
    return shares[std::clamp(m_options.corners, 0, 2)] / 100.0;
}

// Sem mostrar o conteúdo, só que chegou uma (mod: g_showNotificationContent, 107221).
QVariantMap NotificationsModel::describe(const Notification &n) const
{
    const bool content = m_options.content;
    return {{QStringLiteral("id"), n.id},
            {QStringLiteral("kind"), QStringLiteral("notification")},
            {QStringLiteral("app"), n.appName},
            {QStringLiteral("initial"), n.appName.left(1).toUpper()},
            {QStringLiteral("icon"), iconOf(n)},
            {QStringLiteral("summary"), content ? n.summary : tr("Nova notificação")},
            {QStringLiteral("body"), content ? n.body : tr("Conteúdo oculto")},
            {QStringLiteral("image"), content ? n.image : QString()},
            {QStringLiteral("imageCircle"), n.imageCircle},
            {QStringLiteral("reply"), n.canReply},
            {QStringLiteral("placeholder"), n.replyPlaceholder}};
}

QVariantList NotificationsModel::list() const
{
    QVariantList out;
    for (auto it = m_entries.crbegin(); it != m_entries.crend(); ++it) {
        QVariantMap item = describe(it->notification);
        item.insert(QStringLiteral("unread"), it->unread);
        out.append(item);
    }
    return out;
}

QVariantMap NotificationsModel::banner() const
{
    if (!m_current)
        return {};
    if (m_current->kind == Kind::Notification) {
        for (const Entry &entry : m_entries)
            if (entry.notification.id == m_current->id) {
                QVariantMap item = describe(entry.notification);
                item.insert(QStringLiteral("draft"), m_current->draft);
                return item;
            }
        return {};
    }
    return {{QStringLiteral("id"), 0u},
            {QStringLiteral("kind"), m_current->kind == Kind::Reminder ? QStringLiteral("reminder") : QStringLiteral("notice")},
            {QStringLiteral("summary"), m_current->title},
            {QStringLiteral("body"), m_current->text},
            {QStringLiteral("glyph"), m_current->glyph},
            {QStringLiteral("color"), m_current->color},
            {QStringLiteral("actions"), m_current->actions}};
}

NotificationsModel::Entry *NotificationsModel::find(uint id)
{
    for (Entry &entry : m_entries)
        if (entry.notification.id == id)
            return &entry;
    return nullptr;
}

// Os avisos das notificações saem da fila; os da ilha ficam.
bool NotificationsModel::isNotification(const Banner &banner, uint id)
{
    return banner.kind == Kind::Notification && (id == 0 || banner.id == id);
}

void NotificationsModel::setAvailable(bool available)
{
    if (available == m_available)
        return;
    m_available = available;
    // Um serviço novo (o plasmashell reiniciado) recomeça os números: os guardados apontariam
    // para outras notificações.
    if (!available) {
        m_entries.clear();
        m_waiting.removeIf([](const Banner &b) { return isNotification(b); });
        m_ignored.clear();
        m_unseen = false;
        if (m_current && isNotification(*m_current))
            next();
    }
    emit changed();
}

void NotificationsModel::setBellWanted(bool on)
{
    if (on == m_bellWanted)
        return;
    m_bellWanted = on;
    emit changed();
}

void NotificationsModel::setAppsWanted(bool on)
{
    if (on == m_appsWanted)
        return;
    m_appsWanted = on;
    emit changed();
}

void NotificationsModel::setGroupApps(bool on)
{
    if (on == m_groupApps)
        return;
    m_groupApps = on;
    emit changed();
}

void NotificationsModel::setBannerOptions(const BannerOptions &options)
{
    if (options == m_options)
        return;
    m_options = options;
    emit changed();
}

void NotificationsModel::setDoNotDisturb(bool available, bool on)
{
    if (available == m_dndAvailable && on == m_dnd)
        return;
    m_dndAvailable = available;
    m_dnd = on;
    // As que esperavam também não aparecem mais.
    if (doNotDisturb())
        m_waiting.removeIf([](const Banner &b) { return isNotification(b) && !b.urgent; });
    emit changed();
}

void NotificationsModel::toggleDoNotDisturb()
{
    if (m_dndAvailable)
        emit doNotDisturbRequested(!m_dnd);
}

void NotificationsModel::add(const Notification &notification)
{
    // A que substitui outra (o mesmo número) só atualiza o que diz: não é novidade.
    if (Entry *same = find(notification.id)) {
        same->notification = notification;
        emit changed();
        return;
    }
    if (notification.updateOnly)
        return; // a foto chegou depois de a notificação sair da ilha
    m_entries.append({notification, true});
    if (m_entries.size() > kMaxListed) {
        const uint oldest = m_entries.first().notification.id;
        m_entries.removeFirst();
        m_waiting.removeIf([oldest](const Banner &b) { return isNotification(b, oldest); });
        if (m_current && isNotification(*m_current, oldest)) {
            hushRing();
            m_current.reset();
        }
        emit dismissed(oldest);
    }
    // O som (mod: 107838-107864): o das comuns, fora do "Não incomodar", da tela cheia e de uma
    // chamada tocando; o das chamadas e dos alarmes, a não ser que islandDndSilent os cale.
    const bool plays = m_playsSounds && notification.sound != QLatin1String("silent")
        && (notification.urgent ? !(doNotDisturb() && m_dndSilent)
                                : !doNotDisturb() && room() != Room::Away && !(m_current && m_current->ringing));
    m_unseen = true;
    openApps(kAppsNewSeconds);
    // Sem avisos na pílula, com "Não incomodar" ou com o aplicativo ignorado, fica só na
    // pílula e na lista; as chamadas e os alarmes passam pelos dois últimos.
    const QString key = keyOf(notification);
    const bool ignored = std::any_of(m_ignored.cbegin(), m_ignored.cend(),
                                     [&key](const auto &app) { return app.first == key; });
    if (m_options.enabled && (notification.urgent || (!ignored && !doNotDisturb()))) {
        Banner banner;
        banner.id = notification.id;
        // Some sozinha também: a ilha não sabe quando ela é dispensada no Plasma, e uma que
        // ficasse seguraria a fila para sempre. Só o lembrete fica até ser fechado.
        banner.urgent = notification.urgent;
        // A chamada fica enquanto toca, o minuto do som (o mod a deixa até ser atendida ou fechada).
        if (notification.loop)
            banner.seconds = kAlarmSoundSeconds;
        offer(banner);
    }
    // A chamada repete o som enquanto o aviso dela está na pílula, por um minuto no máximo (mod:
    // PlayUrgentSound, 108141-108160); fora dela, toca uma vez. Atender, fechar ou o aplicativo
    // retirar a chamada a calam (hushRing).
    if (plays) {
        const bool ring = notification.loop && m_current && isNotification(*m_current, notification.id);
        if (ring) {
            m_current->ringing = true;
            m_alarmSoundSeconds = kAlarmSoundSeconds;
        }
        emit soundRequested(notification.sound, ring);
    }
    emit changed();
}

void NotificationsModel::notice(const QString &glyph, const QString &color, const QString &title,
                                const QString &text, double seconds, const QString &clickKey)
{
    Banner banner;
    banner.kind = Kind::Notice;
    banner.glyph = glyph;
    banner.color = color;
    banner.title = title;
    banner.text = text;
    banner.seconds = seconds;
    banner.clickKey = clickKey;
    offer(banner);
    emit changed();
}

void NotificationsModel::whatsNew(const QString &version)
{
    Banner banner;
    banner.kind = Kind::Notice;
    banner.glyph = QStringLiteral("0xE789");
    banner.color = QStringLiteral("#0A84FF");
    banner.title = QStringLiteral("Ilha ") + version;
    banner.text = tr("Veja o que há de novo nesta versão");
    banner.urgent = true;
    banner.whatsNew = true;
    banner.seconds = 0;
    offer(banner);
    emit changed();
}

void NotificationsModel::alarm(const QString &glyph, const QString &color, const QString &title,
                               const QString &text, const QString &sound, bool quietable,
                               const QVariantList &actions, bool looping)
{
    Banner banner;
    banner.kind = Kind::Notice;
    banner.glyph = glyph;
    banner.color = color;
    banner.title = title;
    banner.text = text;
    banner.urgent = true;
    banner.seconds = 0;
    banner.actions = actions;
    offer(banner);
    if (!sound.isEmpty() && !(quietable && doNotDisturb() && m_dndSilent)) {
        emit soundRequested(sound, looping);
        // Mod 114183-114189: de novo até o Parar, um minuto no máximo (kUrgentSoundMaxMs).
        if (looping)
            m_alarmSoundSeconds = kAlarmSoundSeconds;
    }
    emit changed();
}

// Mod: IsAlarmNotice (108013), o aviso com o Parar de um alarme.
bool NotificationsModel::isAlarm(const Banner &banner)
{
    return std::any_of(banner.actions.cbegin(), banner.actions.cend(), [](const QVariant &action) {
        return action.toMap().value(QStringLiteral("key")) == QLatin1String("alarm-stop");
    });
}

// Mod: StopAlarmSound (114204).
void NotificationsModel::stopAlarmSound()
{
    if (m_alarmSoundSeconds <= 0)
        return;
    m_alarmSoundSeconds = 0;
    emit soundStopRequested();
}

// Mod: BannerAction (118326) e OnOwnNoticeAction (114289): o aviso sai e o botão faz o seu.
void NotificationsModel::pressBannerAction(int index)
{
    if (!m_current || index < 0 || index >= m_current->actions.size())
        return;
    const QString key = m_current->actions.at(index).toMap().value(QStringLiteral("key")).toString();
    const bool alarm = isAlarm(*m_current);
    next();
    if (alarm)
        stopAlarmSound();
    if (!key.isEmpty() && key != QLatin1String("alarm-stop"))
        emit noticeActionRequested(key);
    emit changed();
}

void NotificationsModel::setReminder(const QString &title, const QString &text, bool missed)
{
    auto isReminder = [](const Banner &b) { return b.kind == Kind::Reminder; };
    m_waiting.removeIf(isReminder);
    const bool shown = m_current && isReminder(*m_current);
    if (title.isEmpty()) {
        if (shown)
            next();
        emit changed();
        return;
    }
    Banner banner;
    banner.kind = Kind::Reminder;
    banner.glyph = QStringLiteral("bell");
    banner.color = missed ? QStringLiteral("#FF9F0A") : QString();
    banner.title = title;
    banner.text = text;
    banner.urgent = true;
    banner.seconds = 0;
    if (shown) {
        m_current = banner; // o mesmo lembrete, agora perdido
    } else {
        offer(banner);
        // Toca como um alarme, na hora; o perdido (a ilha não estava aberta) chega quieto.
        if (m_playsSounds && !missed && !(doNotDisturb() && m_dndSilent))
            emit soundRequested(QStringLiteral("alarm-clock-elapsed"), false);
    }
    emit changed();
}

void NotificationsModel::offer(const Banner &banner)
{
    const bool own = banner.kind != Kind::Notification || banner.urgent;
    if (own ? !m_scopeOwn : !m_scopeNotifications)
        return;
    switch (room()) {
    case Room::Wait:
        wait(banner);
        return;
    case Room::Away:
        if (banner.urgent)
            wait(banner);
        return;
    case Room::Minimized:
        if (!fits(banner, Room::Minimized))
            return;
        break;
    case Room::Now:
        break;
    }
    if (!m_current) {
        show(banner);
    } else if (m_current->urgent || (m_replying && !banner.urgent)) {
        wait(banner);
    } else {
        // Um que segura interrompe o que está à mostra, que volta depois dele, com o que se
        // escrevia na resposta (mod: 107951-107956).
        if (banner.urgent) {
            Banner interrupted = *m_current;
            if (m_replying)
                interrupted.draft = m_replyDraft;
            wait(interrupted, true);
        }
        show(banner);
    }
}

// `interrupted`: o que uma chamada tirou da pílula volta antes dos outros que esperam, depois das
// chamadas (mod: 108044-108052).
void NotificationsModel::wait(const Banner &banner, bool interrupted)
{
    const auto at = banner.urgent || interrupted ? std::find_if(m_waiting.begin(), m_waiting.end(), [](const Banner &b) { return !b.urgent; })
                                  : m_waiting.end();
    m_waiting.insert(at, banner);
    while (m_waiting.size() > kMaxWaiting) {
        const auto oldest = std::find_if(m_waiting.begin(), m_waiting.end(), [](const Banner &b) { return !b.urgent; });
        if (oldest == m_waiting.end())
            break;
        m_waiting.erase(oldest);
    }
}

void NotificationsModel::show(const Banner &banner)
{
    m_current = banner;
    m_bannerSeconds = 0;
}

// Minimizada, só o ícone do aplicativo aparece (sem "mesmo minimizada"); os avisos da ilha
// e o lembrete saem.
bool NotificationsModel::fits(const Banner &banner, Room room) const
{
    return room == Room::Now || (room == Room::Minimized && (!isNotification(banner) || m_options.minimized));
}

void NotificationsModel::hushRing()
{
    if (m_current && m_current->ringing) {
        m_current->ringing = false;
        stopAlarmSound();
    }
}

void NotificationsModel::next()
{
    hushRing();
    m_current.reset();
    if (!m_waiting.isEmpty() && fits(m_waiting.first(), room()))
        show(m_waiting.takeFirst());
}

void NotificationsModel::roomChanged()
{
    if (m_current || m_waiting.isEmpty() || !fits(m_waiting.first(), room()))
        return;
    next();
    emit changed();
}

void NotificationsModel::panelOpened(bool list)
{
    if (list)
        m_waiting.removeIf([](const Banner &b) { return isNotification(b); });
    if (m_current) {
        hushRing();
        const Banner current = *m_current;
        m_current.reset();
        if (current.urgent && !(list && isNotification(current)))
            wait(current);
    }
    emit changed();
}

void NotificationsModel::remove(uint id)
{
    const auto removed = m_entries.removeIf([id](const Entry &entry) { return entry.notification.id == id; });
    if (!removed)
        return;
    m_waiting.removeIf([id](const Banner &b) { return isNotification(b, id); });
    if (m_current && isNotification(*m_current, id))
        next();
    // Nada mais para ver: o ponto do sino sai também (mod: DropGoneUnread, 114911).
    if (std::none_of(m_entries.cbegin(), m_entries.cend(), [](const Entry &e) { return e.unread; }))
        m_unseen = false;
    emit changed();
}

void NotificationsModel::advance(double seconds)
{
    bool hidden = false;
    // O aviso que sumiu sob o mouse pode não avisar a saída dele.
    if (!m_current)
        m_pointerOnBanner = false;
    if (m_current && m_current->seconds > 0 && !m_pointerOnBanner) {
        m_bannerSeconds += seconds;
        if (m_bannerSeconds >= m_current->seconds - 1e-9) {
            next();
            hidden = true;
        }
    }
    // A espera recomeça quando o mouse sai deles (mod: 119336, 119764). Os que somem sob o
    // mouse podem não avisar a saída dele.
    if (!appsFolded())
        m_pointerOnApps = false;
    if (m_appsSeconds > 0 && m_pointerOnApps)
        m_appsSeconds = std::max(m_appsSeconds, kAppsOutSeconds);
    else if (m_appsSeconds > 0 && (m_appsSeconds -= seconds) <= 1e-9) {
        m_appsSeconds = 0;
        hidden = true;
    }
    if (m_alarmSoundSeconds > 0 && (m_alarmSoundSeconds -= seconds) <= 1e-9) {
        m_alarmSoundSeconds = 0;
        emit soundStopRequested();
    }
    for (auto &app : m_ignored)
        app.second -= seconds;
    m_ignored.removeIf([](const auto &app) { return app.second <= 1e-9; });
    if (hidden)
        emit changed();
}

void NotificationsModel::setFoldApps(bool on)
{
    if (on == m_foldApps)
        return;
    m_foldApps = on;
    m_appsSeconds = 0;
    emit changed();
}

void NotificationsModel::openApps(double seconds)
{
    if (!m_foldApps)
        return;
    const bool was = appsOpen();
    m_appsSeconds = seconds; // como o SetTimer do mod: recomeça a espera
    if (!was)
        emit changed();
}

void NotificationsModel::listOpened()
{
    if (!m_unseen)
        return;
    m_unseen = false;
    emit changed();
}

void NotificationsModel::runDefault(Entry &entry)
{
    entry.unread = false;
    // A captura do Spectacle, com a opção: a imagem no gerenciador de arquivos (mod:
    // OpenNotification e ShowNewestScreenshot, 92296-92367). O mod procura a mais nova da
    // pasta Capturas de tela; o Spectacle diz qual é (x-kde-urls). Sem o arquivo, ou sem uma
    // imagem, a ação padrão de sempre.
    const Notification &n = entry.notification;
    if (m_screenshotFolder && n.desktopEntry == QLatin1String("org.kde.spectacle")) {
        const QFileInfo file(QUrl(n.file).toLocalFile());
        static const QStringList pictures{QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
                                          QStringLiteral("gif"), QStringLiteral("webp")};
        if (file.isFile() && pictures.contains(file.suffix().toLower())) {
            emit fileShowRequested(n.file);
            return;
        }
    }
    if (entry.notification.hasDefault) {
        emit defaultActionRequested(entry.notification.id);
        emit senderExpected(n.desktopEntry, n.appName);
    } else if (!n.desktopEntry.isEmpty() || !n.appName.isEmpty())
        emit senderRequested(n.desktopEntry, n.appName);
}

void NotificationsModel::clickBanner()
{
    if (!m_current)
        return;
    const Banner current = *m_current;
    next();
    // Um alarme fechado de qualquer jeito para de tocar (mod: 108192).
    if (isAlarm(current))
        stopAlarmSound();
    // Só a notificação tem ação; os avisos da ilha nunca chegam ao Plasma.
    if (current.kind == Kind::Notification) {
        if (Entry *entry = find(current.id))
            runDefault(*entry);
    } else if (current.kind == Kind::Reminder) {
        emit reminderOpened();
    } else if (current.whatsNew) {
        emit whatsNewOpened();
    } else if (!current.clickKey.isEmpty()) {
        emit noticeActionRequested(current.clickKey);
    }
    emit changed();
}

QString NotificationsModel::takeBannerDraft()
{
    if (!m_current || m_current->draft.isEmpty())
        return {};
    const QString draft = std::exchange(m_current->draft, QString());
    emit changed(); // a dica do campo some
    return draft;
}

void NotificationsModel::replyToBanner(const QString &text)
{
    if (!m_current || m_current->kind != Kind::Notification || text.trimmed().isEmpty())
        return;
    Entry *entry = find(m_current->id);
    if (!entry || !entry->notification.canReply)
        return;
    entry->unread = false;
    emit replyRequested(entry->notification.id, text);
    next();
    emit changed();
}

void NotificationsModel::reply(uint id, const QString &text)
{
    Entry *entry = find(id);
    if (!entry || !entry->notification.canReply || text.trimmed().isEmpty())
        return;
    if (m_current && isNotification(*m_current, id)) {
        replyToBanner(text);
        return;
    }
    entry->unread = false;
    emit replyRequested(id, text);
    emit changed();
}

void NotificationsModel::closeBanner()
{
    if (!m_current)
        return;
    const bool reminder = m_current->kind == Kind::Reminder;
    const bool alarm = isAlarm(*m_current);
    next();
    if (alarm)
        stopAlarmSound();
    if (reminder)
        emit reminderClosed();
    emit changed();
}

void NotificationsModel::ignoreBannerApp()
{
    if (!m_current || m_current->kind != Kind::Notification)
        return;
    const Entry *entry = find(m_current->id);
    if (!entry)
        return;
    const QString key = keyOf(entry->notification);
    m_ignored.removeIf([&key](const auto &app) { return app.first == key; });
    m_ignored.append({key, kIgnoreSeconds});
    closeBanner();
}

void NotificationsModel::clickApp(const QString &key)
{
    Entry *newest = nullptr;
    for (Entry &entry : m_entries)
        if (entry.unread && keyOf(entry.notification) == key) {
            newest = &entry;
            entry.unread = false;
        }
    if (!newest)
        return;
    newest->unread = true; // runDefault a marca como lida e pede a ação
    runDefault(*newest);
    emit changed();
}

void NotificationsModel::activate(uint id)
{
    if (Entry *entry = find(id)) {
        runDefault(*entry);
        emit changed();
    }
}

void NotificationsModel::clear(uint id)
{
    if (find(id))
        emit dismissed(id);
    remove(id);
}

void NotificationsModel::clearAll()
{
    if (m_entries.isEmpty())
        return;
    for (const Entry &entry : std::as_const(m_entries))
        emit dismissed(entry.notification.id);
    m_entries.clear();
    m_waiting.removeIf([](const Banner &b) { return isNotification(b); });
    if (m_current && isNotification(*m_current))
        next();
    emit changed();
}

QRectF NotificationsModel::placedBanner(const QSizeF &banner, const QSizeF &screen, const QRectF &pill,
                                        bool atBottom) const
{
    const int point = std::clamp(m_options.place - 1, 0, 8);
    const int column = point % 3, row = point / 3;
    const double gap = 16, w = banner.width(), h = banner.height();
    const double left = column == 0 ? gap : column == 1 ? std::round((screen.width() - w) / 2) : screen.width() - gap - w;
    double top = row == 0 ? gap : row == 1 ? std::round((screen.height() - h) / 2) : screen.height() - gap - h;
    if (row == 0 && !atBottom)
        top = std::max(top, pill.bottom() + gap);
    else if (row == 2 && atBottom)
        top = std::min(top, pill.top() - gap - h);
    return {left, top, w, h};
}
