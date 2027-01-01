// As notificações observadas na cena: os aplicativos com não lidas na pílula, o sino e o
// ponto vermelho, o aviso, a lista do sino e o entalhe que volta, contra a fonte simulada.
// Números do mod: o aviso fica 5 s (kBannerShownMs, 27740), o aplicativo ignorado 60 s
// (kBannerSnoozeSeconds, 114818), até 12 aplicativos (kMaxUnreadApps) e 50 notificações
// (kMaxNotifications, 14906).
#include "aplicativo/notifications_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_notification_source.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/profiles.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"
#include "modelo/pill_order.h"

#include <QSignalSpy>
#include <QTemporaryDir>

class TesteNotificacoesNaIlha : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        FakeNotificationSource fonte;
        NotificationsModel *n = modelo.notifications();
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindNotificationSource(fonte, modelo);
            fonte.setAvailable(true);
        }
        void opcao(const char *chave, const QVariant &valor) { opcoes.setValue(QLatin1String(chave), valor); }
        void chega(uint id, const QString &app) { fonte.send(FakeNotificationSource::notification(id, app)); }
        // Os aplicativos na pílula: "nome contagem".
        QStringList apps() const
        {
            QStringList out;
            for (const QVariant &app : n->apps())
                out << app.toMap().value(QStringLiteral("name")).toString() + QLatin1Char(' ')
                        + app.toMap().value(QStringLiteral("count")).toString();
            return out;
        }
        QList<uint> lista() const
        {
            QList<uint> out;
            for (const QVariant &item : n->list())
                out << item.toMap().value(QStringLiteral("id")).toUInt();
            return out;
        }
        uint aviso() const { return n->banner().value(QStringLiteral("id")).toUInt(); }
    };
    std::unique_ptr<Ilha> nova() { return std::make_unique<Ilha>(m_pasta.filePath(QString::number(++m_arquivos))); }
    int m_arquivos = 0;

private slots:
    // Ligar a fonte, receber notificações e o tempo passar nunca executam ação nenhuma.
    void semGestoNenhumNadaEPedido()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->fonte.revoke(1);
        ilha->chega(2, QStringLiteral("Correio"));
        ilha->modelo.advanceTime(10);
        QVERIFY(ilha->fonte.invoked.isEmpty());
    }

    // As notificações não fazem parte dos perfis (tarefa 28): aplicar um perfil, ou
    // redefinir, deixa a lista e os aplicativos com não lidas como estavam.
    void aplicarUmPerfilNaoMexeNasNotificacoes()
    {
        auto ilha = nova();
        Profiles perfis(&ilha->opcoes, profileKeys(), resetKeys());
        const int um = perfis.add();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->chega(2, QStringLiteral("Correio"));
        perfis.add();
        ilha->opcao("islandBar", 2);
        QVERIFY(perfis.apply(um));
        QCOMPARE(ilha->opcoes.value(QStringLiteral("islandBar")), QVariant(0));
        QCOMPARE(ilha->lista(), (QList<uint>{2, 1}));
        QCOMPARE(ilha->apps().size(), 2);
        perfis.resetSettings();
        QCOMPARE(ilha->lista(), (QList<uint>{2, 1}));
    }

    void oSinoEOsAplicativosSoAparecemComAObservacaoDisponivel()
    {
        auto ilha = nova();
        QVERIFY(ilha->n->bellShown());
        QVERIFY(ilha->modelo.items().contains(QStringLiteral("bell")));
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(ilha->modelo.items().contains(QStringLiteral("apps")));
        ilha->fonte.setAvailable(false);
        QVERIFY(!ilha->n->bellShown());
        QVERIFY(!ilha->n->appsShown());
        QVERIFY(!ilha->modelo.items().contains(QStringLiteral("bell")));
        QVERIFY(!ilha->modelo.items().contains(QStringLiteral("apps")));
        // A ilha continua: o relógio segue lá.
        QVERIFY(ilha->modelo.items().contains(QStringLiteral("clock")));
    }

    void osAplicativosComNaoLidasAparecemComSuaContagem()
    {
        auto ilha = nova();
        QVERIFY(!ilha->n->appsShown());
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->chega(2, QStringLiteral("Correio"));
        ilha->chega(3, QStringLiteral("Mensagens"));
        QCOMPARE(ilha->apps(), (QStringList{QStringLiteral("Mensagens 2"), QStringLiteral("Correio 1")}));
        QVERIFY(ilha->n->appsShown());
        // Os aplicativos vêm antes do relógio, como no mod (PillGroup::Apps é o primeiro).
        const QStringList itens = ilha->modelo.items();
        QVERIFY(itens.indexOf(QStringLiteral("apps")) < itens.indexOf(QStringLiteral("clock")));
        QVERIFY(itens.indexOf(QStringLiteral("clock")) < itens.indexOf(QStringLiteral("bell")));
    }

    // islandFoldApps (mod: 105326, OpenFoldedApps 114786): os aplicativos recolhidos numa
    // seta, que só aparece com algum; saem 3 s com uma notificação nova (114769) e 1,2 s com o
    // mouse ou o clique na seta (kAppsFoldMs), sem voltar enquanto o mouse está neles.
    void osAplicativosRecolhidosNumaSeta()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(!ilha->n->appsFolded()); // sem a opção, sempre à mostra
        ilha->fonte.revoke(1);
        ilha->opcao("islandFoldApps", 1);
        QVERIFY(!ilha->n->appsFolded()); // sem aplicativos, nem a seta
        ilha->chega(2, QStringLiteral("Mensagens"));
        QVERIFY(ilha->n->appsFolded());
        QVERIFY(ilha->n->appsOpen());
        ilha->modelo.advanceTime(2.9);
        QVERIFY(ilha->n->appsOpen());
        ilha->modelo.advanceTime(0.2);
        QVERIFY(!ilha->n->appsOpen());
        // A que substitui outra não é novidade.
        ilha->chega(2, QStringLiteral("Mensagens"));
        QVERIFY(!ilha->n->appsOpen());

        ilha->n->openApps();
        QVERIFY(ilha->n->appsOpen());
        ilha->n->setProperty("pointerOnApps", true);
        ilha->modelo.advanceTime(10);
        QVERIFY(ilha->n->appsOpen());
        ilha->n->setProperty("pointerOnApps", false);
        ilha->modelo.advanceTime(1.1);
        QVERIFY(ilha->n->appsOpen());
        ilha->modelo.advanceTime(0.2);
        QVERIFY(!ilha->n->appsOpen());
    }

    void vinteAplicativosViramOsDozeMaisNovos()
    {
        auto ilha = nova();
        for (uint i = 1; i <= 20; ++i)
            ilha->chega(i, QStringLiteral("App %1").arg(i));
        QCOMPARE(ilha->apps().size(), 12);
        QCOMPARE(ilha->apps().first(), QStringLiteral("App 9 1"));
    }

    void variosNomesDoMesmoAplicativoViramUmIconeSo()
    {
        auto ilha = nova();
        Notification zap = FakeNotificationSource::notification(1, QStringLiteral("WhatsApp"));
        zap.desktopEntry = QStringLiteral("org.kde.kdeconnect.daemon");
        Notification tele = FakeNotificationSource::notification(2, QStringLiteral("Telegram"));
        tele.desktopEntry = QStringLiteral("org.kde.kdeconnect.daemon");
        ilha->fonte.send(zap);
        ilha->fonte.send(tele);
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Telegram 2")});
        ilha->opcao("islandGroupApps", 0);
        QCOMPARE(ilha->apps(), (QStringList{QStringLiteral("WhatsApp 1"), QStringLiteral("Telegram 1")}));
    }

    void asOpcoesEscondemOSinoEOsAplicativos()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->opcao("islandApps", 0);
        QVERIFY(!ilha->n->appsShown());
        QVERIFY(ilha->apps().isEmpty());
        ilha->opcao("islandBell", 0);
        QVERIFY(!ilha->n->bellShown());
        QVERIFY(!ilha->modelo.items().contains(QStringLiteral("bell")));
        // Sem o sino, o clique nele não abre nada.
        ilha->modelo.clickItem(QStringLiteral("bell"), 10);
        QCOMPARE(ilha->modelo.openPanel(), QString());
    }

    void oSinoGanhaUmPontoVermelhoAteAListaAbrir()
    {
        auto ilha = nova();
        QVERIFY(!ilha->n->unseen());
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(ilha->n->unseen());
        ilha->modelo.clickItem(QStringLiteral("bell"), 10);
        QCOMPARE(ilha->modelo.openPanel(), QStringLiteral("notifications"));
        QVERIFY(!ilha->n->unseen());
        // Abrir a lista não lê as notificações: os aplicativos continuam na pílula.
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Mensagens 1")});
        ilha->modelo.closePanel();
        ilha->chega(2, QStringLiteral("Correio"));
        QVERIFY(ilha->n->unseen());
    }

    // O aplicativo retira as que mandou: sem nenhuma não lida, o ponto sai junto (mod:
    // DropGoneUnread, 114911); com uma ainda não lida, fica.
    void oPontoSaiQuandoNaoSobraNenhumaNaoLida()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->chega(2, QStringLiteral("Correio"));
        ilha->fonte.revoke(1);
        QVERIFY(ilha->n->unseen());
        ilha->fonte.revoke(2);
        QVERIFY(!ilha->n->unseen());
    }

    void aNovaSaiComoAvisoPorCincoSegundos()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(ilha->n->bannerShown());
        QCOMPARE(ilha->aviso(), 1u);
        QCOMPARE(ilha->n->banner().value(QStringLiteral("summary")).toString(), QStringLiteral("Oi"));
        ilha->modelo.advanceTime(4.9);
        QVERIFY(ilha->n->bannerShown());
        ilha->modelo.advanceTime(0.1);
        QVERIFY(!ilha->n->bannerShown());
        // Sumir do aviso não lê nada.
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Mensagens 1")});
    }

    // Aba Monitores: uma ilha que não mostra as notificações fica com os ícones e a lista, sem
    // o aviso (mod: ShowToasts, 107811).
    void aIlhaQueNaoMostraAsNotificacoesNaoTemAviso()
    {
        auto ilha = nova();
        ilha->modelo.setShowsNotifications(false);
        ilha->chega(1, QStringLiteral("Kate"));
        QVERIFY(!ilha->n->bannerShown());
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Kate 1")});
        QCOMPARE(ilha->lista(), QList<uint>{1});
        ilha->modelo.setShowsNotifications(true);
        ilha->chega(2, QStringLiteral("Kate"));
        QCOMPARE(ilha->aviso(), 2u);
    }

    // A principal com as notificações desligadas ainda mostra os avisos da própria ilha (os de
    // estado, os lembretes); a de outra tela, só os das notificações (mod: ShowToasts, 107888).
    void osAvisosDaPropriaIlhaSoSaemDaPrincipal()
    {
        auto principal = nova();
        principal->modelo.setShowsNotifications(false);
        principal->n->notice(QStringLiteral("battery"), QString(), QStringLiteral("Carregando"), QString());
        QVERIFY(principal->n->bannerShown());

        auto outra = nova();
        outra->modelo.setShowsNotifications(true, false);
        outra->n->notice(QStringLiteral("battery"), QString(), QStringLiteral("Carregando"), QString());
        QVERIFY(!outra->n->bannerShown());
        outra->n->setReminder(QStringLiteral("Reunião"), QString(), false);
        QVERIFY(!outra->n->bannerShown());
        outra->chega(1, QStringLiteral("Kate"));
        QCOMPARE(outra->aviso(), 1u);
    }

    void oMouseNoAvisoSeguraOTempo()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->n->setProperty("pointerOnBanner", true);
        ilha->modelo.advanceTime(10);
        QVERIFY(ilha->n->bannerShown());
        ilha->n->setProperty("pointerOnBanner", false);
        ilha->modelo.advanceTime(5);
        QVERIFY(!ilha->n->bannerShown());
    }

    void outraNovaTomaOLugarDoAviso()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->modelo.advanceTime(3);
        ilha->chega(2, QStringLiteral("Correio"));
        QCOMPARE(ilha->aviso(), 2u);
        ilha->modelo.advanceTime(3);
        QCOMPARE(ilha->aviso(), 2u); // o tempo recomeça
    }

    void aFotoDeQuemEnviouVaiNoAviso()
    {
        auto ilha = nova();
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.image = QStringLiteral("file:///tmp/ana.png");
        ilha->fonte.send(n);
        QCOMPARE(ilha->n->banner().value(QStringLiteral("image")).toString(), QStringLiteral("file:///tmp/ana.png"));
    }

    void oXFechaOAviso()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->n->closeBanner();
        QVERIFY(!ilha->n->bannerShown());
        QVERIFY(ilha->fonte.invoked.isEmpty());
        ilha->chega(2, QStringLiteral("Mensagens"));
        QVERIFY(ilha->n->bannerShown()); // fechar não ignora o aplicativo
    }

    void aSetaIgnoraOAplicativoPorUmMinuto()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->n->ignoreBannerApp();
        QVERIFY(!ilha->n->bannerShown());
        ilha->chega(2, QStringLiteral("Mensagens"));
        QVERIFY(!ilha->n->bannerShown());
        // Ignorado, ele ainda conta na pílula e na lista.
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Mensagens 2")});
        QCOMPARE(ilha->lista(), (QList<uint>{2, 1}));
        ilha->chega(3, QStringLiteral("Correio"));
        QCOMPARE(ilha->aviso(), 3u);
        ilha->n->closeBanner();
        ilha->modelo.advanceTime(59.9);
        ilha->chega(4, QStringLiteral("Mensagens"));
        QVERIFY(!ilha->n->bannerShown());
        ilha->modelo.advanceTime(0.1);
        ilha->chega(5, QStringLiteral("Mensagens"));
        QCOMPARE(ilha->aviso(), 5u);
    }

    void cliqueSemAcaoPedeRemetenteEmTodasAsSuperficies()
    {
        auto ilha = nova();
        QStringList pedidos;
        QObject::connect(ilha->n, &NotificationsModel::senderRequested, ilha->n,
                         [&pedidos](const QString &desktop, const QString &app) { pedidos << desktop + app; });
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Correio"));
        n.hasDefault = false;
        n.desktopEntry = QStringLiteral("org.exemplo.Correio");
        ilha->fonte.send(n);
        ilha->n->clickBanner();
        n.id = 2;
        ilha->fonte.send(n);
        ilha->n->activate(2);
        n.id = 3;
        n.desktopEntry.clear();
        ilha->fonte.send(n);
        ilha->n->clickApp(QStringLiteral("Correio"));
        QCOMPARE(pedidos, (QStringList{QStringLiteral("org.exemplo.CorreioCorreio"),
                                       QStringLiteral("org.exemplo.CorreioCorreio"), QStringLiteral("Correio")}));
        // Com ação padrão, ela é pedida e o aplicativo é esperado na frente.
        QStringList esperados;
        QObject::connect(ilha->n, &NotificationsModel::senderExpected, ilha->n,
                         [&esperados](const QString &desktop, const QString &app) { esperados << desktop + app; });
        n.id = 4;
        n.hasDefault = true;
        ilha->fonte.send(n);
        ilha->n->activate(4);
        QCOMPARE(pedidos.size(), 3);
        QCOMPARE(esperados, QStringList{QStringLiteral("Correio")});
        QCOMPARE(ilha->fonte.invoked, QList<uint>{4});
    }

    void oCliqueNoAvisoExecutaAAcaoPadrao()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->chega(7, QStringLiteral("Mensagens"));
        ilha->n->clickBanner();
        QCOMPARE(ilha->fonte.invoked, QList<uint>{7});
        QVERIFY(!ilha->n->bannerShown());
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Mensagens 1")}); // a do aviso foi lida

        Notification semAcao = FakeNotificationSource::notification(8, QStringLiteral("Correio"));
        semAcao.hasDefault = false;
        ilha->fonte.send(semAcao);
        ilha->n->clickBanner();
        QCOMPARE(ilha->fonte.invoked, QList<uint>{7});
        QVERIFY(!ilha->n->bannerShown());
    }

    void oCliqueNoIconeDoAplicativoExecutaAAcaoPadraoDaMaisNova()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->chega(2, QStringLiteral("Correio"));
        ilha->chega(3, QStringLiteral("Mensagens"));
        ilha->n->clickApp(QStringLiteral("Mensagens"));
        QCOMPARE(ilha->fonte.invoked, QList<uint>{3});
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Correio 1")});
        // Lidas, continuam na lista.
        QCOMPARE(ilha->lista(), (QList<uint>{3, 2, 1}));
    }

    void oCliqueNaListaExecutaAAcaoPadrao()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->n->activate(1);
        QCOMPARE(ilha->fonte.invoked, QList<uint>{1});
        QVERIFY(ilha->apps().isEmpty());
    }

    void comUmPainelAbertoNaoHaAviso()
    {
        auto ilha = nova();
        ilha->modelo.clickItem(QStringLiteral("clock"), 10);
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(!ilha->n->bannerShown());
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Mensagens 1")});
        ilha->modelo.closePanel();
        ilha->chega(2, QStringLiteral("Mensagens"));
        QVERIFY(ilha->n->bannerShown());
        // O painel que abre leva o aviso embora.
        ilha->modelo.clickItem(QStringLiteral("bell"), 10);
        QVERIFY(!ilha->n->bannerShown());
    }

    void comAIlhaMinimizadaNaoHaAviso()
    {
        auto ilha = nova();
        ilha->modelo.clickArrow();
        QVERIFY(ilha->modelo.minimized());
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(!ilha->n->bannerShown());
        QVERIFY(ilha->n->unseen());
    }

    void oAvisoSaiDoEntalheDoSino()
    {
        auto ilha = nova();
        ilha->opcao("islandPillNotches", 3);
        ilha->opcao("islandNotchSides", PillOrder::withSide(QString(), IslandModel::Bell, 2));
        ilha->modelo.clickItem(QStringLiteral("clock"), 10);
        ilha->modelo.closePanel();
        QCOMPARE(ilha->modelo.panelPart(), ilha->modelo.notch(1));
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(ilha->n->bannerShown());
        QCOMPARE(ilha->modelo.panelPart(), ilha->modelo.notch(2));
    }

    void retiradaPeloAplicativoSaiDaPilulaDaListaEDoAviso()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->chega(2, QStringLiteral("Correio"));
        ilha->fonte.revoke(2);
        QVERIFY(!ilha->n->bannerShown());
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Mensagens 1")});
        QCOMPARE(ilha->lista(), QList<uint>{1});
    }

    // islandScreenshotFolder (mod: OpenNotification, 92364): o clique no aviso de uma captura
    // do Spectacle mostra a imagem no gerenciador de arquivos em vez da ação padrão; sem a
    // opção, ou sem o arquivo, a ação padrão de sempre.
    void oAvisoDeUmaCapturaMostraAImagemComAOpcao()
    {
        auto ilha = nova();
        QSignalSpy mostrar(ilha->n, &NotificationsModel::fileShowRequested);
        const QString imagem = m_pasta.filePath(QStringLiteral("Captura de tela.png"));
        QFile arquivo(imagem);
        QVERIFY(arquivo.open(QIODevice::WriteOnly));
        arquivo.write("png");
        arquivo.close();
        auto captura = [&ilha](uint id, const QString &caminho) {
            Notification n = FakeNotificationSource::notification(id, QStringLiteral("Spectacle"));
            n.desktopEntry = QStringLiteral("org.kde.spectacle");
            n.file = QUrl::fromLocalFile(caminho).toString();
            ilha->fonte.send(n);
        };

        captura(1, imagem);
        ilha->n->clickBanner();
        QCOMPARE(ilha->fonte.invoked, QList<uint>{1});
        QCOMPARE(mostrar.count(), 0);

        ilha->opcao("islandScreenshotFolder", 1);
        captura(2, imagem);
        ilha->n->clickBanner();
        QCOMPARE(ilha->fonte.invoked, QList<uint>{1});
        QCOMPARE(mostrar.count(), 1);
        QCOMPARE(mostrar.first().first().toString(), QUrl::fromLocalFile(imagem).toString());

        // O arquivo não existe mais (apagado, movido): a ação padrão.
        captura(3, m_pasta.filePath(QStringLiteral("sumiu.png")));
        ilha->n->clickBanner();
        QCOMPARE(ilha->fonte.invoked, (QList<uint>{1, 3}));
        // Outro aplicativo com uma imagem: a ação padrão.
        Notification outra = FakeNotificationSource::notification(4, QStringLiteral("Fotos"));
        outra.file = QUrl::fromLocalFile(imagem).toString();
        ilha->fonte.send(outra);
        ilha->n->clickBanner();
        QCOMPARE(ilha->fonte.invoked, (QList<uint>{1, 3, 4}));
        QCOMPARE(mostrar.count(), 1);
    }

    // A foto baixada depois (bannerWebPictures) só atualiza: limpa na ilha antes de ela chegar,
    // a notificação não volta, nem com aviso nem com som.
    void aFotoQueChegaDepoisNaoTrazDeVoltaUmaLimpa()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Chat"));
        ilha->n->clear(1);
        Notification comFoto = FakeNotificationSource::notification(1, QStringLiteral("Chat"));
        comFoto.image = QStringLiteral("data:image/png;base64,AA==");
        comFoto.updateOnly = true;
        ilha->fonte.send(comFoto);
        QVERIFY(ilha->lista().isEmpty());
        ilha->chega(2, QStringLiteral("Chat"));
        comFoto.id = 2;
        ilha->fonte.send(comFoto);
        QCOMPARE(ilha->n->list().first().toMap().value(QStringLiteral("image")).toString(), comFoto.image);
    }

    void aQueSubstituiOutraSoAtualizaOQueDiz()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->n->closeBanner();
        ilha->fonte.send(FakeNotificationSource::notification(1, QStringLiteral("Mensagens"), QStringLiteral("Novo")));
        QCOMPARE(ilha->lista(), QList<uint>{1});
        QCOMPARE(ilha->n->list().first().toMap().value(QStringLiteral("summary")).toString(), QStringLiteral("Novo"));
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Mensagens 1")});
    }

    void aListaTemAMaisNovaPrimeiroELimpaUmaOuTodas()
    {
        auto ilha = nova();
        for (uint i = 1; i <= 3; ++i)
            ilha->chega(i, QStringLiteral("Mensagens"));
        QCOMPARE(ilha->lista(), (QList<uint>{3, 2, 1}));
        ilha->n->clear(2);
        QCOMPARE(ilha->lista(), (QList<uint>{3, 1}));
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Mensagens 2")});
        ilha->n->clearAll();
        QVERIFY(ilha->lista().isEmpty());
        QVERIFY(!ilha->n->appsShown());
        QVERIFY(!ilha->n->bannerShown());
        // Limpar na Ilha não pede nada ao Plasma.
        QVERIFY(ilha->fonte.invoked.isEmpty());
    }

    void aListaGuardaAsCinquentaMaisNovas()
    {
        auto ilha = nova();
        for (uint i = 1; i <= 60; ++i)
            ilha->chega(i, QStringLiteral("Mensagens"));
        QCOMPARE(ilha->lista().size(), 50);
        QCOMPARE(ilha->lista().last(), 11u);
    }

    // O plasmashell reiniciado recomeça os números: o que a Ilha guardava não vale mais.
    void semAObservacaoAsNotificacoesGuardadasSaem()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->n->ignoreBannerApp();
        ilha->fonte.setAvailable(false);
        QVERIFY(ilha->lista().isEmpty());
        QVERIFY(!ilha->n->unseen());
        ilha->fonte.setAvailable(true);
        ilha->chega(1, QStringLiteral("Mensagens"));
        QCOMPARE(ilha->aviso(), 1u);
        QVERIFY(ilha->n->unseen());
        QCOMPARE(ilha->apps(), QStringList{QStringLiteral("Mensagens 1")});
    }

    void comAListaAbertaANovaNaoDeixaOPontoVermelho()
    {
        auto ilha = nova();
        ilha->modelo.clickItem(QStringLiteral("bell"), 10);
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(!ilha->n->unseen());
        QCOMPARE(ilha->lista(), QList<uint>{1});
    }

    // Mod, BannerRect (107067): na Barra de lado o aviso sai ao lado dela, como os painéis.
    void naBarraDeLadoOAvisoAparece()
    {
        auto ilha = nova();
        ilha->opcao("islandBar", 1);
        ilha->opcao("islandBarSide", 1);
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(ilha->n->bannerShown());
    }

    // A pendência da tarefa 10: o entalhe vazio volta quando chega uma notificação.
    void oEntalheVazioVoltaQuandoChegaUmaNotificacao()
    {
        auto ilha = nova();
        ilha->opcao("islandPillNotches", 3);
        ilha->opcao("islandNotchHideEmpty", 1);
        IslandPart *esquerda = ilha->modelo.notch(0);
        QCOMPARE(ilha->modelo.notchOf(IslandModel::Apps), 0);
        QVERIFY(esquerda->gone());
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(!esquerda->gone());
        QCOMPARE(esquerda->items(), QStringList{QStringLiteral("apps")});
        ilha->n->clearAll();
        QVERIFY(esquerda->gone());
    }

    void semAObservacaoAsOpcoesFicamEsmaecidasComOMotivo()
    {
        auto ilha = nova();
        OptionsCatalog catalogo(&ilha->opcoes);
        bindNotificationOptions(ilha->modelo, catalogo);
        const QStringList ids{QStringLiteral("pref:Bell"), QStringLiteral("pref:NotificationApps"),
                              QStringLiteral("pref:GroupApps")};
        for (const QString &id : ids)
            QVERIFY2(!catalogo.state(id).value(QStringLiteral("dimmed")).toBool(), qPrintable(id));
        ilha->fonte.setAvailable(false);
        for (const QString &id : ids) {
            QVERIFY2(catalogo.state(id).value(QStringLiteral("dimmed")).toBool(), qPrintable(id));
            QCOMPARE(catalogo.state(id).value(QStringLiteral("reason")).toString(),
                     QStringLiteral("Esta versão do Plasma não deixa observar as notificações"));
        }
    }
};

ILHA_TEST_MAIN(TesteNotificacoesNaIlha)
#include "teste_notificacoes_na_ilha.moc"
