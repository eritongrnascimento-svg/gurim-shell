// Os avisos na cena: a fila (o mais novo toma o lugar; chamadas, alarmes e lembretes vêm
// primeiro e seguram os outros; até 8 esperando), as regras de "Não incomodar", as opções da
// aba Avisos e os avisos de estado, contra fontes simuladas.
// Mod: ShowBanner (107791), QueueToasts e TrimWaitingToasts (kMaxWaitingToasts 8, 27758),
// CheckPowerNotices, NoteQuiet e CheckBluetoothOutputs (114477-114627).
#include "aplicativo/notices_binding.h"
#include "aplicativo/notifications_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_caps_lock_source.h"
#include "apoio/fake_notification_source.h"
#include "apoio/fake_system_sources.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "catalogo/options_catalog.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

// Um Bluetooth simulado, só o estado.
class FakeBluetooth : public BluetoothSource {
public:
    BluetoothState s{true, true, {}};
    BluetoothState state() const override { return s; }
    void setPowered(bool) override {}
    void connectDevice(const QString &) override {}
    void disconnectDevice(const QString &) override {}
    void set(const QList<BluetoothDevice> &devices)
    {
        s.devices = devices;
        emit changed();
    }
};

class TesteAvisos : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        FakeNotificationSource fonte;
        FakeSwitchSource naoIncomodar;
        FakePowerSource energia;
        FakeBluetooth bluetooth;
        FakeCapsLockSource capsLock;
        NotificationsModel *n = modelo.notifications();
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindNotificationSource(fonte, modelo);
            bindNoticeSources(naoIncomodar, energia, bluetooth, capsLock, modelo);
            fonte.setAvailable(true);
        }
        void opcao(const char *chave, const QVariant &valor) { opcoes.setValue(QLatin1String(chave), valor); }
        int valor(const char *chave) const { return opcoes.value(QLatin1String(chave)).toInt(); }
        void chega(uint id, const QString &app, bool urgente = false)
        {
            Notification n = FakeNotificationSource::notification(id, app);
            n.urgent = urgente;
            fonte.send(n);
        }
        void naoIncomodarLigado(bool on) { naoIncomodar.set({true, true, on}); }
        // O aviso à mostra: o número da notificação, ou o título de um aviso da ilha.
        QString aviso() const
        {
            if (!n->bannerShown())
                return {};
            const QVariantMap b = n->banner();
            return b.value(QStringLiteral("id")).toUInt() ? b.value(QStringLiteral("id")).toString()
                                                          : b.value(QStringLiteral("summary")).toString();
        }
        // Fecha os que estão à mostra, um a um, e diz a ordem em que apareceram.
        QStringList fila()
        {
            QStringList out;
            while (n->bannerShown()) {
                out << aviso();
                n->closeBanner();
            }
            return out;
        }
    };
    std::unique_ptr<Ilha> nova() { return std::make_unique<Ilha>(m_pasta.filePath(QString::number(++m_arquivos))); }
    int m_arquivos = 0;

private slots:
    // A fila de avisos.

    void oMaisNovoTomaOLugarDoQueEstaAMostra()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->n->notice(QStringLiteral("battery-charge"), QStringLiteral("#34C759"), QStringLiteral("Carregando"),
                        QStringLiteral("80%"));
        ilha->chega(2, QStringLiteral("Correio"));
        QCOMPARE(ilha->fila(), QStringList{QStringLiteral("2")});
    }

    void umaChamadaVemPrimeiroESeguraAsOutras()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->chega(2, QStringLiteral("Telefone"), true);
        // A que ela interrompeu volta depois, e as novas esperam atrás dela.
        QCOMPARE(ilha->aviso(), QStringLiteral("2"));
        ilha->chega(3, QStringLiteral("Correio"));
        ilha->chega(4, QStringLiteral("Despertador"), true);
        QCOMPARE(ilha->aviso(), QStringLiteral("2"));
        QCOMPARE(ilha->fila(), (QStringList{QStringLiteral("2"), QStringLiteral("4"), QStringLiteral("1"),
                                            QStringLiteral("3")}));
    }

    void oQueEsperaApareceQuandoOAvisoSomePorSiSo()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Telefone"), true);
        ilha->chega(2, QStringLiteral("Mensagens"));
        ilha->n->closeBanner();
        QCOMPARE(ilha->aviso(), QStringLiteral("2"));
        ilha->modelo.advanceTime(5);
        QVERIFY(!ilha->n->bannerShown());
    }

    void atrasDeUmaChamadaEsperamNoMaximoOito()
    {
        auto ilha = nova();
        ilha->chega(100, QStringLiteral("Telefone"), true);
        for (uint id = 1; id <= 10; ++id)
            ilha->chega(id, QStringLiteral("App ") + QString::number(id));
        QStringList esperado{QStringLiteral("100")};
        for (uint id = 3; id <= 10; ++id)
            esperado << QString::number(id);
        QCOMPARE(ilha->fila(), esperado);
    }

    void comUmPainelAbertoOsAvisosEsperamEleFechar()
    {
        auto ilha = nova();
        ilha->modelo.clickItem(QStringLiteral("clock"), 10);
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->n->notice(QStringLiteral("bluetooth"), QStringLiteral("#0A84FF"), QStringLiteral("Fones"),
                        QStringLiteral("Conectado"));
        QVERIFY(!ilha->n->bannerShown());
        ilha->modelo.closePanel();
        QCOMPARE(ilha->fila(), (QStringList{QStringLiteral("1"), QStringLiteral("Fones")}));
    }

    void aListaDoSinoAbertaLevaOsAvisosDasNotificacoes()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Telefone"), true);
        ilha->chega(2, QStringLiteral("Mensagens"));
        ilha->modelo.clickItem(QStringLiteral("bell"), 10);
        ilha->modelo.closePanel();
        QVERIFY(!ilha->n->bannerShown());
    }

    void emTelaCheiaSoAsChamadasEsperam()
    {
        auto ilha = nova();
        ilha->modelo.setFullscreen(true);
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->chega(2, QStringLiteral("Telefone"), true);
        ilha->n->notice(QStringLiteral("bluetooth"), QStringLiteral("#0A84FF"), QStringLiteral("Fones"),
                        QStringLiteral("Conectado"));
        ilha->modelo.setFullscreen(false);
        QCOMPARE(ilha->fila(), QStringList{QStringLiteral("2")});
    }

    void minimizadaSoComAOpcaoMasOsAvisosDaIlhaSaem()
    {
        auto ilha = nova();
        ilha->modelo.clickArrow();
        QVERIFY(ilha->modelo.minimized());
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(!ilha->n->bannerShown());
        ilha->n->notice(QStringLiteral("bluetooth"), QStringLiteral("#0A84FF"), QStringLiteral("Fones"),
                        QStringLiteral("Conectado"));
        QCOMPARE(ilha->fila(), QStringList{QStringLiteral("Fones")});
        ilha->opcao("bannerMinimized", 1);
        ilha->chega(2, QStringLiteral("Mensagens"));
        QCOMPARE(ilha->aviso(), QStringLiteral("2"));
    }

    void semAvisosNaPilulaSoOsAvisosDaIlha()
    {
        auto ilha = nova();
        ilha->opcao("bannerEnabled", 0);
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(!ilha->n->bannerShown());
        QVERIFY(ilha->n->unseen());
        ilha->n->notice(QStringLiteral("bluetooth"), QStringLiteral("#0A84FF"), QStringLiteral("Fones"),
                        QStringLiteral("Conectado"));
        QCOMPARE(ilha->aviso(), QStringLiteral("Fones"));
    }

    void osAvisosDaIlhaNaoEntramNaListaNemExecutamAcao()
    {
        auto ilha = nova();
        ilha->n->notice(QStringLiteral("bluetooth"), QStringLiteral("#0A84FF"), QStringLiteral("Fones"),
                        QStringLiteral("Conectado"));
        QVERIFY(ilha->n->list().isEmpty());
        QVERIFY(ilha->n->apps().isEmpty());
        QVERIFY(!ilha->n->unseen());
        ilha->n->clickBanner();
        ilha->n->notice(QStringLiteral("bluetooth"), QStringLiteral("#0A84FF"), QStringLiteral("Fones"),
                        QStringLiteral("Conectado"));
        ilha->n->ignoreBannerApp();
        QVERIFY(ilha->fonte.invoked.isEmpty());
        // O serviço de notificações que reinicia não leva os avisos da ilha.
        ilha->n->notice(QStringLiteral("bluetooth"), QStringLiteral("#0A84FF"), QStringLiteral("Fones"),
                        QStringLiteral("Conectado"));
        ilha->fonte.setAvailable(false);
        QCOMPARE(ilha->aviso(), QStringLiteral("Fones"));
    }

    // O aviso das novidades (mod: ShowWhatsNewNotice, 114317): fica até ser fechado, segura a
    // fila como um alarme, e o clique leva à aba Novidades; o "x" é o "Depois".
    void oAvisoDasNovidadesFicaAteOCliqueELevaAsNovidades()
    {
        auto ilha = nova();
        QSignalSpy novidades(ilha->n, &NotificationsModel::whatsNewOpened);
        ilha->n->whatsNew(QStringLiteral("1.2.3"));
        QVariantMap b = ilha->n->banner();
        QCOMPARE(b.value(QStringLiteral("kind")).toString(), QStringLiteral("notice"));
        QCOMPARE(b.value(QStringLiteral("summary")).toString(), QStringLiteral("Ilha 1.2.3"));
        QCOMPARE(b.value(QStringLiteral("body")).toString(), QStringLiteral("Veja o que há de novo nesta versão"));
        QCOMPARE(b.value(QStringLiteral("glyph")).toString(), QStringLiteral("0xE789"));
        QCOMPARE(b.value(QStringLiteral("color")).toString(), QStringLiteral("#0A84FF"));
        ilha->modelo.advanceTime(60);
        ilha->chega(1, QStringLiteral("Mensagens"));
        QCOMPARE(ilha->aviso(), QStringLiteral("Ilha 1.2.3"));
        ilha->n->clickBanner();
        QCOMPARE(novidades.size(), 1);
        QCOMPARE(ilha->aviso(), QStringLiteral("1"));

        ilha->n->closeBanner();
        ilha->n->whatsNew(QStringLiteral("1.2.3"));
        ilha->n->closeBanner();
        QCOMPARE(novidades.size(), 1);
        QVERIFY(!ilha->n->bannerShown());
        // Os outros avisos da ilha seguem sem levar a lugar nenhum.
        ilha->n->notice(QStringLiteral("bluetooth"), QStringLiteral("#0A84FF"), QStringLiteral("Fones"), QString());
        ilha->n->clickBanner();
        QCOMPARE(novidades.size(), 1);
    }

    void oAplicativoIgnoradoAindaMostraAsChamadas()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Telefone"));
        ilha->n->ignoreBannerApp();
        ilha->chega(2, QStringLiteral("Telefone"));
        QVERIFY(!ilha->n->bannerShown());
        ilha->chega(3, QStringLiteral("Telefone"), true);
        QCOMPARE(ilha->aviso(), QStringLiteral("3"));
    }

    void semMostrarOConteudoOAvisoEAListaSoDizemQueChegou()
    {
        auto ilha = nova();
        ilha->opcao("notificationContent", 0);
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.image = QStringLiteral("file:///foto.png");
        ilha->fonte.send(n);
        for (const QVariantMap &mostrado : {ilha->n->banner(), ilha->n->list().first().toMap()}) {
            QCOMPARE(mostrado.value(QStringLiteral("summary")).toString(), QStringLiteral("Nova notificação"));
            QCOMPARE(mostrado.value(QStringLiteral("body")).toString(), QStringLiteral("Conteúdo oculto"));
            QCOMPARE(mostrado.value(QStringLiteral("image")).toString(), QString());
        }
    }

    // O lembrete de um evento é um aviso que segura a fila (mod: o aviso fixo do lembrete).

    void oLembreteViraAvisoESeguraOsOutros()
    {
        auto ilha = nova();
        ilha->modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 0)));
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        ilha->modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 30)));
        QCOMPARE(ilha->aviso(), QStringLiteral("Jantar"));
        QCOMPARE(ilha->n->banner().value(QStringLiteral("kind")).toString(), QStringLiteral("reminder"));
        QCOMPARE(ilha->n->banner().value(QStringLiteral("body")).toString(), QStringLiteral("20:30"));
        QVERIFY(ilha->modelo.reminderShown());
        ilha->modelo.advanceTime(60);
        ilha->chega(2, QStringLiteral("Correio"));
        QCOMPARE(ilha->aviso(), QStringLiteral("Jantar"));
        // O "x" dispensa o lembrete; o que esperava sai.
        ilha->n->closeBanner();
        QVERIFY(ilha->modelo.calendar()->reminder().isEmpty());
        QCOMPARE(ilha->fila(), (QStringList{QStringLiteral("1"), QStringLiteral("2")}));
    }

    // Em tela cheia o lembrete espera; a ilha volta como linha (escondida sozinha): ele sai.
    void oLembreteQueEsperouATelaCheiaSaiComAPilulaMinimizada()
    {
        auto ilha = nova();
        ilha->modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 0)));
        ilha->modelo.setAutoHide(true);
        ilha->modelo.advanceTime(5);
        QVERIFY(ilha->modelo.minimized());
        ilha->modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        ilha->modelo.setFullscreen(true);
        ilha->modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 30)));
        QVERIFY(!ilha->n->bannerShown());
        ilha->modelo.setFullscreen(false);
        QCOMPARE(ilha->aviso(), QStringLiteral("Jantar"));
        QVERIFY(!ilha->modelo.minimized());
    }

    // A chamada observada some sozinha como as outras: a ilha não sabe quando ela é
    // dispensada no Plasma, e não seguraria a fila para sempre.
    void aChamadaSomeSozinhaEOQueEsperaSai()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Telefone"), true);
        ilha->chega(2, QStringLiteral("Mensagens"));
        ilha->modelo.advanceTime(5);
        QCOMPARE(ilha->aviso(), QStringLiteral("2"));
    }

    void oCliqueNoLembreteAbreOCalendarioNoDia()
    {
        auto ilha = nova();
        ilha->modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 0)));
        ilha->modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        ilha->modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(23, 0)));
        QCOMPARE(ilha->n->banner().value(QStringLiteral("body")).toString(), QStringLiteral("20:30  ·  Perdido"));
        ilha->n->clickBanner();
        QCOMPARE(ilha->modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(ilha->modelo.calendar()->reminder().isEmpty());
        QVERIFY(!ilha->n->bannerShown());
        QVERIFY(ilha->fonte.invoked.isEmpty());
    }

    void comNaoIncomodarOLembreteAindaAparece()
    {
        auto ilha = nova();
        ilha->naoIncomodarLigado(true);
        ilha->modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 0)));
        ilha->modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        ilha->modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 30)));
        QCOMPARE(ilha->aviso(), QStringLiteral("Jantar"));
    }

    // "Não incomodar".

    void comNaoIncomodarAsNotificacoesNaoViramAviso()
    {
        auto ilha = nova();
        ilha->naoIncomodarLigado(true);
        QVERIFY(ilha->n->doNotDisturb());
        ilha->chega(1, QStringLiteral("Mensagens"));
        QVERIFY(!ilha->n->bannerShown());
        // Continuam na pílula, no ponto vermelho e na lista.
        QVERIFY(ilha->n->unseen());
        QCOMPARE(ilha->n->list().size(), 1);
        // Chamadas, alarmes e lembretes passam, e os avisos da ilha também.
        ilha->chega(2, QStringLiteral("Telefone"), true);
        QCOMPARE(ilha->aviso(), QStringLiteral("2"));
    }

    void ligarNaoIncomodarTiraAsNotificacoesQueEsperavam()
    {
        auto ilha = nova();
        ilha->chega(1, QStringLiteral("Telefone"), true);
        ilha->chega(2, QStringLiteral("Mensagens"));
        ilha->n->notice(QStringLiteral("bluetooth"), QStringLiteral("#0A84FF"), QStringLiteral("Fones"),
                        QStringLiteral("Conectado"));
        ilha->naoIncomodarLigado(true);
        QCOMPARE(ilha->fila(), (QStringList{QStringLiteral("1"), QStringLiteral("Fones")}));
    }

    void semGestoNenhumNaoIncomodarNaoEPedido()
    {
        auto ilha = nova();
        ilha->naoIncomodarLigado(true);
        ilha->naoIncomodarLigado(false);
        ilha->chega(1, QStringLiteral("Mensagens"));
        ilha->modelo.advanceTime(10);
        QVERIFY(ilha->naoIncomodar.writes.isEmpty());
    }

    void oBotaoDoMeioNoSinoPedeParaTrocarNaoIncomodar()
    {
        auto ilha = nova();
        ilha->n->toggleDoNotDisturb();
        QCOMPARE(ilha->naoIncomodar.writes, QStringList{QStringLiteral("ligar")});
        // Só muda quando a fonte diz que mudou: o sino vira lua.
        QVERIFY(!ilha->n->doNotDisturb());
        ilha->naoIncomodarLigado(true);
        QVERIFY(ilha->n->doNotDisturb());
        ilha->n->toggleDoNotDisturb();
        QCOMPARE(ilha->naoIncomodar.writes, (QStringList{QStringLiteral("ligar"), QStringLiteral("desligar")}));
        // Sem a interface do Plasma, nada é pedido.
        ilha->naoIncomodar.set({false, true, false});
        QVERIFY(!ilha->n->doNotDisturbAvailable());
        ilha->n->toggleDoNotDisturb();
        QCOMPARE(ilha->naoIncomodar.writes.size(), 2);
    }

    void semAInterfaceDoPlasmaOAvisoDeNaoIncomodarFicaEsmaecido()
    {
        auto ilha = nova();
        OptionsCatalog catalogo(&ilha->opcoes);
        bindNotificationOptions(ilha->modelo, catalogo);
        const QString id = QStringLiteral("pref:NoticeDnd");
        ilha->opcao("islandStatusNotices", 1);
        QVERIFY(!catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
        ilha->naoIncomodar.set({false, true, false});
        QVERIFY(catalogo.state(id).value(QStringLiteral("dimmed")).toBool());
        QCOMPARE(catalogo.state(id).value(QStringLiteral("reason")).toString(),
                 QStringLiteral("Esta versão do Plasma não deixa ver o \u201cNão incomodar\u201d"));
    }

    void aEngrenagemDaListaMudaAsOpcoes()
    {
        auto ilha = nova();
        ilha->n->setOption(QStringLiteral("bannerEnabled"), 0);
        ilha->n->setOption(QStringLiteral("bannerMinimized"), 1);
        ilha->n->setOption(QStringLiteral("notificationContent"), 0);
        QCOMPARE(ilha->valor("bannerEnabled"), 0);
        QCOMPARE(ilha->valor("bannerMinimized"), 1);
        QCOMPARE(ilha->valor("notificationContent"), 0);
        QVERIFY(!ilha->n->bannerEnabled());
        QVERIFY(ilha->n->bannerMinimized());
        QVERIFY(!ilha->n->showContent());
    }

    // Os avisos de estado: cada um com a sua chave, sob "Avisos de status" (desligada por
    // padrão). A primeira leitura só anota o estado.

    void osAvisosDeEstadoPrecisamDaChaveGeral()
    {
        auto ilha = nova();
        ilha->energia.set({true, 50, true, {}, {}});
        ilha->naoIncomodarLigado(true);
        QVERIFY(!ilha->n->bannerShown());
    }

    void oCarregadorLigado()
    {
        auto ilha = nova();
        ilha->opcao("islandStatusNotices", 1);
        ilha->energia.set({true, 76, true, {}, {}});
        QCOMPARE(ilha->aviso(), QStringLiteral("Carregando"));
        QCOMPARE(ilha->n->banner().value(QStringLiteral("body")).toString(), QStringLiteral("76%"));
        ilha->n->closeBanner();
        ilha->opcao("islandNoticeCharger", 0);
        ilha->energia.set({true, 76, false, {}, {}});
        ilha->energia.set({true, 76, true, {}, {}});
        QVERIFY(!ilha->n->bannerShown());
    }

    void aBateriaAbaixoDeVinteEDeDezUmaVezCadaAteCarregar()
    {
        auto ilha = nova();
        ilha->opcao("islandStatusNotices", 1);
        QStringList vistos;
        auto em = [&](double p, bool carregando = false) {
            ilha->energia.set({true, p, carregando, {}, {}});
            if (ilha->n->bannerShown())
                vistos << ilha->aviso() + QLatin1Char(' ') + ilha->n->banner().value(QStringLiteral("body")).toString();
            ilha->n->closeBanner();
        };
        for (double p : {25, 20, 19, 15, 10, 9, 5})
            em(p);
        em(30, true);
        em(8);
        QCOMPARE(vistos, (QStringList{QStringLiteral("Bateria fraca 20%"), QStringLiteral("Bateria fraca 10%"),
                                      QStringLiteral("Carregando 30%"), QStringLiteral("Bateria fraca 8%")}));
    }

    // O que passou com a chave desligada fica anotado: não avisa depois.
    void aBateriaQueCaiuComAChaveDesligadaNaoAvisaDepois()
    {
        auto ilha = nova();
        ilha->energia.set({true, 15, false, {}, {}});
        ilha->opcao("islandStatusNotices", 1);
        ilha->energia.set({true, 14, false, {}, {}});
        QVERIFY(!ilha->n->bannerShown());
        ilha->energia.set({true, 10, false, {}, {}});
        QCOMPARE(ilha->aviso(), QStringLiteral("Bateria fraca"));
    }

    void semBateriaNaoHaAvisoDeEnergia()
    {
        auto ilha = nova();
        ilha->opcao("islandStatusNotices", 1);
        ilha->energia.set({false, 0, false, {}, {}});
        ilha->energia.set({false, 0, true, {}, {}});
        QVERIFY(!ilha->n->bannerShown());
    }

    void oAudioBluetoothConectadoUmaVezPorNome()
    {
        auto ilha = nova();
        ilha->opcao("islandStatusNotices", 1);
        const BluetoothDevice mouse{QStringLiteral("01"), QStringLiteral("Mouse"), {}, false, true, false};
        BluetoothDevice fones{QStringLiteral("02"), QStringLiteral("Fones"), {}, true, false, false};
        ilha->bluetooth.set({mouse, fones});
        QVERIFY(!ilha->n->bannerShown());
        fones.connected = true;
        ilha->bluetooth.set({mouse, fones});
        QCOMPARE(ilha->aviso(), QStringLiteral("Fones"));
        QCOMPARE(ilha->n->banner().value(QStringLiteral("body")).toString(), QStringLiteral("Conectado"));
        ilha->n->closeBanner();
        ilha->bluetooth.set({mouse, fones});
        QVERIFY(!ilha->n->bannerShown());
    }

    void osFonesJaConectadosAoIniciarNaoAvisam()
    {
        auto ilha = nova();
        ilha->bluetooth.set({{QStringLiteral("02"), QStringLiteral("Fones"), {}, true, true, false}});
        ilha->opcao("islandStatusNotices", 1);
        ilha->bluetooth.set({{QStringLiteral("02"), QStringLiteral("Fones"), {}, true, true, false}});
        QVERIFY(!ilha->n->bannerShown());
    }

    // O BlueZ responde depois de a ilha ligar: os fones já conectados não avisam.
    void osFonesConectadosQuandoOBluezRespondeNaoAvisam()
    {
        auto ilha = nova();
        ilha->opcao("islandStatusNotices", 1);
        ilha->bluetooth.s = {};
        ilha->bluetooth.set({});
        ilha->bluetooth.s.available = true;
        ilha->bluetooth.set({{QStringLiteral("02"), QStringLiteral("Fones"), {}, true, true, false}});
        QVERIFY(!ilha->n->bannerShown());
    }

    void naoIncomodarLigadoEDesligado()
    {
        auto ilha = nova();
        ilha->opcao("islandStatusNotices", 1);
        ilha->naoIncomodarLigado(true);
        QCOMPARE(ilha->aviso(), QStringLiteral("Não incomodar"));
        QCOMPARE(ilha->n->banner().value(QStringLiteral("body")).toString(), QStringLiteral("Ativado"));
        ilha->naoIncomodarLigado(false);
        QCOMPARE(ilha->n->banner().value(QStringLiteral("body")).toString(), QStringLiteral("Desativado"));
        ilha->n->closeBanner();
        ilha->opcao("islandNoticeDnd", 0);
        ilha->naoIncomodarLigado(true);
        QVERIFY(!ilha->n->bannerShown());
    }

    // Mod: ShowCapsLock (110233-110247): não é um aviso, é a bolha de texto "⇪  Caps Lock ligado" (110243),
    // por 1,6 s no relógio da ilha (110271), e só com a chave islandCapsLock.
    void oCapsLockTemASuaChaveEEUmaBolhaDeTexto()
    {
        auto ilha = nova();
        ilha->capsLock.set(true);
        QVERIFY(!ilha->modelo.textBubbleShown());
        ilha->opcao("islandCapsLock", 1);
        ilha->capsLock.set(false);
        QCOMPARE(ilha->modelo.textBubble(), QStringLiteral("⇪  Caps Lock desligado"));
        QVERIFY(ilha->modelo.textBubbleShown());
        ilha->capsLock.set(true);
        QCOMPARE(ilha->modelo.textBubble(), QStringLiteral("⇪  Caps Lock ligado"));
        QVERIFY(!ilha->n->bannerShown());
        ilha->modelo.advanceTime(1.5);
        QVERIFY(ilha->modelo.textBubbleShown());
        ilha->modelo.advanceTime(0.2);
        QVERIFY(!ilha->modelo.textBubbleShown());
        ilha->modelo.advanceTime(0.3);
        QCOMPARE(ilha->modelo.textBubble(), QString());
    }

    // Com entalhes, no do sino com dois, no do meio com um ou três (110236-110238); afastada
    // (fora de vista, 110239), nada.
    void comEntalhesOCapsLockSaiDoDoSinoOuDoMeio()
    {
        auto ilha = nova();
        ilha->opcao("islandCapsLock", 1);
        ilha->capsLock.set(false);
        ilha->modelo.advanceTime(2);
        ilha->modelo.setPillNotches(3);
        ilha->capsLock.set(true);
        QVERIFY(ilha->modelo.notch(1)->textBubbleShown());
        QVERIFY(!ilha->modelo.notch(0)->textBubbleShown() && !ilha->modelo.notch(2)->textBubbleShown());
        ilha->modelo.advanceTime(2);
        ilha->modelo.setPillNotches(2);
        ilha->capsLock.set(false);
        const int doSino = ilha->modelo.notchOf(IslandModel::Bell);
        QVERIFY(ilha->modelo.notch(doSino)->textBubbleShown());
        QVERIFY(!ilha->modelo.notch(2 - doSino)->textBubbleShown());
        ilha->modelo.advanceTime(2);
        ilha->modelo.setPillNotches(0);
        ilha->modelo.setFullscreen(true);
        ilha->capsLock.set(true);
        QVERIFY(!ilha->modelo.textBubbleShown());
    }
};

ILHA_TEST_MAIN(TesteAvisos)
#include "teste_avisos.moc"
