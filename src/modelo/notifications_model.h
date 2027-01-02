// As notificações observadas: os aplicativos com notificações não lidas na pílula, o sino
// com o ponto vermelho, os avisos e a lista do sino. Não fala com o sistema: a ação padrão
// sai por defaultActionRequested e a troca do "Não incomodar" por doNotDisturbRequested.
//
// Os avisos: o de uma notificação, os da própria ilha (os de estado, o do Caps Lock) e o
// lembrete de um evento. A fila, um recorte da do mod (Island::ShowBanner, 107791): o mais
// novo toma o lugar do que está à mostra; uma chamada, um alarme ou um lembrete vem primeiro
// e segura os outros, que esperam atrás dele (até 8, sai o mais antigo); o lembrete fica até
// ser fechado.
// Com um painel aberto todos esperam ele fechar; em tela cheia, só os que seguram.
#pragma once

#include "notification_state.h"

#include <QList>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QRectF>
#include <functional>
#include <optional>

class NotificationsModel : public QObject {
    Q_OBJECT
    // Dá para observar as notificações do Plasma nesta sessão.
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool bellShown READ bellShown NOTIFY changed)
    // O ponto vermelho do sino: chegou notificação desde a última vez que a lista abriu, e
    // ainda há alguma não lida.
    Q_PROPERTY(bool unseen READ unseen NOTIFY changed)
    // Os aplicativos com notificações não lidas: {key, name, initial, count}, na ordem em que
    // chegaram; vazio sem a opção.
    Q_PROPERTY(QVariantList apps READ apps NOTIFY changed)
    Q_PROPERTY(bool appsShown READ appsShown NOTIFY changed)
    // islandFoldApps: os aplicativos recolhidos numa seta (que só aparece com algum), e se
    // estão para fora dela agora; o mouse neles os segura do lado de fora.
    Q_PROPERTY(bool appsFolded READ appsFolded NOTIFY changed)
    Q_PROPERTY(bool appsOpen READ appsOpen NOTIFY changed)
    Q_PROPERTY(bool pointerOnApps MEMBER m_pointerOnApps)
    // A lista do sino, a mais nova primeiro: {id, app, summary, body, image, unread}.
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)
    // O aviso à mostra: {id, kind, app, initial, summary, body, image, glyph, color, draft}; vazio
    // sem aviso. `kind`: "notification", "notice" (da ilha) ou "reminder"; `id` 0 nos da ilha.
    Q_PROPERTY(QVariantMap banner READ banner NOTIFY changed)
    Q_PROPERTY(bool bannerShown READ bannerShown NOTIFY changed)
    // O mouse no aviso segura o tempo dele.
    Q_PROPERTY(bool pointerOnBanner MEMBER m_pointerOnBanner)
    // Escrevendo uma resposta no aviso: as novas esperam atrás dele (só uma chamada ou um
    // alarme toma o lugar), para a resposta não ir a outra pessoa.
    Q_PROPERTY(bool replying MEMBER m_replying)
    // O que está escrito na resposta agora (o aviso o diz a cada letra): se uma chamada, um
    // alarme ou um lembrete tomar o lugar do aviso, o texto volta com ele (mod: IslandToast::draft, 12290).
    Q_PROPERTY(QString replyDraft MEMBER m_replyDraft)
    // "Não incomodar" do Plasma: o sino vira uma lua; sem a interface, não troca.
    Q_PROPERTY(bool doNotDisturb READ doNotDisturb NOTIFY changed)
    Q_PROPERTY(bool doNotDisturbAvailable READ doNotDisturbAvailable NOTIFY changed)
    // A engrenagem da lista e a aba Avisos.
    Q_PROPERTY(bool bannerEnabled READ bannerEnabled NOTIFY changed)
    Q_PROPERTY(bool bannerMinimized READ bannerMinimized NOTIFY changed)
    Q_PROPERTY(bool showContent READ showContent NOTIFY changed)
    // O texto longo numa linha que rola sob o mouse, em vez de abrir em até três linhas.
    Q_PROPERTY(bool bannerMarquee READ bannerMarquee NOTIFY changed)
    // O tamanho (0,5 a 2), a largura em pixels a 100% e os cantos (a fração do raio dos
    // painéis) do aviso, e o lugar: 0 saindo da pílula, 1 a 9 um ponto da tela.
    Q_PROPERTY(double bannerScale READ bannerScale NOTIFY changed)
    Q_PROPERTY(int bannerWidth READ bannerWidth NOTIFY changed)
    Q_PROPERTY(double bannerCorners READ bannerCorners NOTIFY changed)
    Q_PROPERTY(int bannerPlace READ bannerPlace NOTIFY changed)
public:
    using QObject::QObject;

    // A aba Avisos e a engrenagem da lista, com os índices das escolhas do mod.
    struct BannerOptions {
        bool enabled = true;    // bannerEnabled
        bool minimized = false; // bannerMinimized
        bool content = true;    // notificationContent
        bool marquee = false;   // islandBannerMarquee
        int size = 2;           // islandBannerSize: kBannerSizes
        int width = 1;          // islandBannerWidth: kBannerWidths
        int corners = 0;        // islandBannerCorners: kBannerCornerShares
        int place = 0;          // islandBannerPlace
        bool operator==(const BannerOptions &) const = default;
    };
    // Onde um aviso pode sair agora: já; esperando um painel fechar; com a ilha afastada
    // (tela cheia); ou com a pílula minimizada.
    enum class Room { Now, Wait, Away, Minimized };

    // Mod: kBannerShownMs, kBannerSnoozeSeconds, kMaxUnreadApps, kMaxNotifications.
    static constexpr double kBannerSeconds = 5;
    static constexpr double kIgnoreSeconds = 60;
    static constexpr int kMaxApps = 12;
    static constexpr int kMaxListed = 50;
    static constexpr int kMaxWaiting = 8;
    // O som de um alarme de novo até o Parar, por um minuto no máximo (mod: kUrgentSoundMaxMs, 28009).
    static constexpr double kAlarmSoundSeconds = 60;
    // Os aplicativos recolhidos saem por 1,2 s com o mouse ou o clique na seta (kAppsFoldMs),
    // e por 3 s com uma notificação nova (mod: 114769).
    static constexpr double kAppsOutSeconds = 1.2;
    static constexpr double kAppsNewSeconds = 3;

    bool available() const { return m_available; }
    bool bellWanted() const { return m_bellWanted; }
    bool appsWanted() const { return m_appsWanted; }
    bool bellShown() const { return m_available && m_bellWanted; }
    bool unseen() const { return m_unseen; }
    QVariantList apps() const;
    bool appsShown() const { return m_available && m_appsWanted && !appKeys().isEmpty(); }
    bool appsFolded() const { return m_foldApps && appsShown(); }
    bool appsOpen() const { return m_appsSeconds > 0; }
    QVariantList list() const;
    QVariantMap banner() const;
    bool bannerShown() const { return m_current.has_value(); }
    bool doNotDisturb() const { return m_dndAvailable && m_dnd; }
    bool doNotDisturbAvailable() const { return m_dndAvailable; }
    bool bannerEnabled() const { return m_options.enabled; }
    bool bannerMinimized() const { return m_options.minimized; }
    bool showContent() const { return m_options.content; }
    bool bannerMarquee() const { return m_options.marquee; }
    double bannerScale() const;
    int bannerWidth() const;
    double bannerCorners() const;
    int bannerPlace() const { return m_options.place; }

    void setAvailable(bool available);
    void setBellWanted(bool on);  // islandBell
    void setAppsWanted(bool on);  // islandApps
    void setGroupApps(bool on);   // islandGroupApps: um ícone por .desktop, não por nome
    void setFoldApps(bool on);    // islandFoldApps
    void setScreenshotFolder(bool on) { m_screenshotFolder = on; } // islandScreenshotFolder
    void setBannerOptions(const BannerOptions &options);
    void setDoNotDisturb(bool available, bool on);
    // A ilha cuida das notificações: ela toca os sons. islandDndSilent: com "Não incomodar",
    // chamadas, alarmes e lembretes também ficam quietos (mod: QuietSilencesAll, 27344).
    void setPlaysSounds(bool on) { m_playsSounds = on; }
    void setDndSilent(bool on) { m_dndSilent = on; }
    // Quem diz onde um aviso pode sair agora (a ilha).
    void setBannerRoom(std::function<Room()> room) { m_room = std::move(room); }
    // Que avisos esta ilha mostra (aba Monitores): os das notificações dos aplicativos, e os da
    // própria ilha (os de estado, os lembretes, os urgentes), que só a principal mostra.
    void setBannerScope(bool notifications, bool own)
    {
        m_scopeNotifications = notifications;
        m_scopeOwn = own;
    }
    // O lugar mudou (um painel fechou, a ilha voltou): o próximo que espera sai.
    void roomChanged();
    // Um painel abriu, no lugar de onde o aviso sai: o que segura volta a esperar, os outros
    // saem; a lista leva também as notificações que esperavam, que ela mostra.
    void panelOpened(bool list);

    // Um aviso da própria ilha (os de estado, o do Caps Lock): um ícone pelo nome, na cor.
    // `clickKey`: o que o clique no aviso pede (noticeActionRequested), como o pendrive conectado
    // que o clique abre (mod: IslandToast::openPath, 12293, e o clique, 118261).
    void notice(const QString &glyph, const QString &color, const QString &title, const QString &text,
                double seconds = kBannerSeconds, const QString &clickKey = QString());
    // O aviso das novidades de uma versão nova (mod: ShowWhatsNewNotice, 114317): segura a fila
    // até ser fechado, como um alarme; o clique pede a aba Novidades (whatsNewOpened).
    // shortcut: o clique é o "Novidades" e o "x" o "Depois" do mod; botões de ação no aviso, se fizerem falta.
    void whatsNew(const QString &version);
    // Um alarme ou o fim de um timer (mod: CheckAlarms e CheckTimer, 114175 e 114238): segura a
    // fila até ser fechado, e toca `sound` (vazio, nada) mesmo sem a ilha cuidar das
    // notificações; `quietable`: o "Não incomodar" com islandDndSilent cala (QuietSilencesAll).
    // `actions`: os botões, {text, key}; `looping`: o som de novo até o aviso sair, por
    // kAlarmSoundSeconds no máximo.
    void alarm(const QString &glyph, const QString &color, const QString &title, const QString &text,
               const QString &sound, bool quietable, const QVariantList &actions = {}, bool looping = false);
    // O lembrete de um evento: segura a fila até ser aberto ou fechado. Vazio, ele sai.
    void setReminder(const QString &title, const QString &text, bool missed);

    void add(const Notification &notification);
    // Retirada pelo aplicativo.
    void remove(uint id);
    void advance(double seconds);
    // A lista do sino abriu: o ponto vermelho sai.
    void listOpened();

    // O clique no aviso: a ação padrão, e a notificação fica lida; no lembrete, abre o dia.
    Q_INVOKABLE void clickBanner();
    // A resposta escrita no aviso (Enter manda; Shift+Enter é nova linha): vai ao aplicativo,
    // e a notificação sai do aviso, lida. Vazia, ou sem a resposta, nada sai.
    Q_INVOKABLE void replyToBanner(const QString &text);
    // O rascunho guardado no aviso que voltou depois de uma chamada (o campo o mostra como dica
    // e o pega ao receber o foco, mod: StartBannerTyping, 107710): devolve e esquece.
    Q_INVOKABLE QString takeBannerDraft();
    // O "x" do aviso (no lembrete, ele fica dispensado).
    Q_INVOKABLE void closeBanner();
    // Um botão de um aviso da ilha (o Parar de um alarme, o Repetir de um timer...): o aviso sai,
    // o som do alarme para, e a chave dele vai em noticeActionRequested.
    Q_INVOKABLE void pressBannerAction(int index);
    // A seta do aviso: o aplicativo não mostra avisos por um minuto.
    Q_INVOKABLE void ignoreBannerApp();
    // O clique no ícone de um aplicativo na pílula: a ação padrão da notificação mais nova
    // dele, e as dele ficam lidas.
    Q_INVOKABLE void clickApp(const QString &key);
    // O mouse ou o clique na seta: os aplicativos recolhidos saem (mod: OpenFoldedApps, 114786).
    Q_INVOKABLE void openApps() { openApps(kAppsOutSeconds); }
    // O clique em uma notificação da lista.
    Q_INVOKABLE void activate(uint id);
    // Limpar na Ilha não fecha nada no Plasma; com a ilha cuidando, avisa o aplicativo.
    Q_INVOKABLE void clear(uint id);
    // Gurim OS: a resposta escrita na lista do menu de apps (a de um aviso é replyToBanner).
    Q_INVOKABLE void reply(uint id, const QString &text);
    Q_INVOKABLE void clearAll();
    // O botão do meio no sino e a engrenagem da lista.
    Q_INVOKABLE void toggleDoNotDisturb();
    // A engrenagem da lista: bannerEnabled, bannerMinimized ou notificationContent.
    Q_INVOKABLE void setOption(const QString &key, const QVariant &value) { emit optionRequested(key, value); }
    // O aviso num ponto da tela (mod: Island::PlacedBannerRect, 107537): a 16 da borda da
    // área, as linhas de cima e de baixo sem cobrir a pílula. `pill` é a pílula na tela.
    Q_INVOKABLE QRectF placedBanner(const QSizeF &banner, const QSizeF &screen, const QRectF &pill,
                                    bool atBottom) const;

signals:
    void changed();
    void defaultActionRequested(uint id);
    void senderRequested(const QString &desktopEntry, const QString &appName);
    // Gurim OS: a ação padrão foi pedida; se nada mudar na tela, o aplicativo vem para a frente.
    // No Wayland ele não consegue levantar a própria janela só com o clique num aviso.
    void senderExpected(const QString &desktopEntry, const QString &appName);
    void replyRequested(uint id, const QString &text);
    void dismissed(uint id); // a pessoa limpou, ou a lista cheia deixou a mais antiga
    // O som de uma notificação nova: um arquivo, um nome do tema de sons ou vazio (o de sempre);
    // `looping`, de novo até soundStopRequested.
    void soundRequested(const QString &sound, bool looping);
    void soundStopRequested();
    // O botão de um aviso da ilha, pela chave (mod: OnOwnNoticeAction, 114289).
    void noticeActionRequested(const QString &key);
    void doNotDisturbRequested(bool on);
    void optionRequested(const QString &key, const QVariant &value);
    // islandScreenshotFolder: a imagem de uma captura (file://), para o gerenciador de arquivos
    // mostrar no lugar da ação padrão.
    void fileShowRequested(const QString &file);
    void reminderOpened();
    void reminderClosed();
    void whatsNewOpened();

private:
    struct Entry {
        Notification notification;
        bool unread = true;
    };
    enum class Kind { Notification, Notice, Reminder };
    struct Banner {
        Kind kind = Kind::Notification;
        uint id = 0; // o da notificação
        QString glyph, color, title, text;
        bool urgent = false;
        bool whatsNew = false; // o clique leva à aba Novidades
        QString clickKey;      // o clique pede isto (noticeActionRequested)
        double seconds = kBannerSeconds; // 0: fica até ser fechado
        QVariantList actions; // os botões, {text, key}
        QString draft;         // a resposta que se escrevia quando uma chamada tomou o lugar
        bool ringing = false;  // o som da chamada repete enquanto este aviso está à mostra
    };
    static bool isNotification(const Banner &banner, uint id = 0);
    static bool isAlarm(const Banner &banner);
    void stopAlarmSound();
    double m_alarmSoundSeconds = 0; // quanto ainda toca o som de um alarme
    QString keyOf(const Notification &n) const;
    QStringList appKeys() const; // os aplicativos com não lidas, na ordem em que chegaram
    Entry *find(uint id);
    void runDefault(Entry &entry);
    QVariantMap describe(const Notification &n) const;
    void offer(const Banner &banner);
    bool m_scopeNotifications = true;
    bool m_scopeOwn = true;
    void wait(const Banner &banner, bool interrupted = false);
    void hushRing(); // o aviso que tocava vai sair: o som para
    void show(const Banner &banner);
    void next(); // o aviso à mostra saiu: o próximo que espera
    bool fits(const Banner &banner, Room room) const;
    Room room() const { return m_room ? m_room() : Room::Now; }

    QList<Entry> m_entries; // a mais antiga primeiro
    std::optional<Banner> m_current;
    QList<Banner> m_waiting; // os que seguram primeiro
    double m_bannerSeconds = 0;
    BannerOptions m_options;
    bool m_dndAvailable = false;
    bool m_dnd = false;
    bool m_playsSounds = false;
    bool m_dndSilent = false;
    QList<QPair<QString, double>> m_ignored; // aplicativo, segundos que faltam
    bool m_available = false;
    bool m_bellWanted = true;
    bool m_appsWanted = true;
    bool m_groupApps = true;
    bool m_foldApps = false;
    bool m_screenshotFolder = false;
    double m_appsSeconds = 0; // quanto falta para os recolhidos voltarem à seta
    bool m_pointerOnApps = false;
    void openApps(double seconds);
    bool m_unseen = false;
    bool m_pointerOnBanner = false;
    bool m_replying = false;
    QString m_replyDraft;
    std::function<Room()> m_room;
};
