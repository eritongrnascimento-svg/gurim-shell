// A ilha cuidando das notificações, na cena: a resposta escrita no aviso, a limpeza que chega
// ao aplicativo, os sons (mod: Island::ShowBanner, 107838-107864, e QuietSilencesAll, 27344)
// e a troca entre observar o Plasma e ser o serviço, contra fontes simuladas.
#include "aplicativo/notices_binding.h"
#include "aplicativo/notifications_binding.h"
#include "aplicativo/options_binding.h"
#include "apoio/fake_caps_lock_source.h"
#include "apoio/fake_notification_source.h"
#include "apoio/fake_system_sources.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QTemporaryDir>

class SemBluetooth : public BluetoothSource {
public:
    BluetoothState state() const override { return {}; }
    void setPowered(bool) override {}
    void connectDevice(const QString &) override {}
    void disconnectDevice(const QString &) override {}
};

class TesteAIlhaCuidaNaCena : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        FakeNotificationSource plasma; // a observação do Plasma
        FakeNotificationSource propria; // a ilha como serviço
        FakeSwitchSource naoIncomodar;
        FakePowerSource energia;
        SemBluetooth bluetooth;
        FakeCapsLockSource capsLock;
        NotificationsModel *n = modelo.notifications();
        QStringList sons;
        QList<bool> repetem; // de cada som: de novo até parar
        int parados = 0;
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindNotificationSource(plasma, modelo, &propria);
            bindNoticeSources(naoIncomodar, energia, bluetooth, capsLock, modelo);
            QObject::connect(n, &NotificationsModel::soundRequested, n, [this](const QString &som, bool repete) {
                sons << som;
                repetem << repete;
            });
            QObject::connect(n, &NotificationsModel::soundStopRequested, n, [this] { ++parados; });
            propria.setAvailable(true);
        }
        void chega(uint id, bool urgente = false, const QString &som = QString())
        {
            Notification nova = FakeNotificationSource::notification(id, QStringLiteral("Mensagens"));
            nova.urgent = urgente;
            nova.sound = som;
            propria.send(nova);
        }
        // Uma chamada chegando: urgente e com o som que repete (category "call.incoming").
        void ligacao(uint id)
        {
            Notification nova = FakeNotificationSource::notification(id, QStringLiteral("Telefone"));
            nova.urgent = true;
            nova.loop = true;
            nova.sound = QStringLiteral("phone-incoming-call");
            propria.send(nova);
        }
        uint aviso() const { return n->banner().value(QStringLiteral("id")).toUInt(); }
        void naoIncomodarLigado(bool on) { naoIncomodar.set({true, true, on}); }
    };
    std::unique_ptr<Ilha> nova() { return std::make_unique<Ilha>(m_pasta.filePath(QString::number(++m_arquivos))); }
    int m_arquivos = 0;

private slots:
    void aRespostaEscritaNoAvisoVaiAoAplicativo()
    {
        auto ilha = nova();
        Notification n = FakeNotificationSource::notification(7, QStringLiteral("Mensagens"));
        n.canReply = true;
        n.replyPlaceholder = QStringLiteral("Responder a Ana");
        ilha->propria.send(n);
        QVERIFY(ilha->n->banner().value(QStringLiteral("reply")).toBool());
        QCOMPARE(ilha->n->banner().value(QStringLiteral("placeholder")).toString(), QStringLiteral("Responder a Ana"));

        ilha->n->replyToBanner(QStringLiteral("Tudo bem\ne você?"));
        QCOMPARE(ilha->propria.replies, QStringList{QStringLiteral("7 Tudo bem\ne você?")});
        // Respondida, ela sai do aviso e fica lida.
        QVERIFY(!ilha->n->bannerShown());
        QVERIFY(!ilha->n->list().first().toMap().value(QStringLiteral("unread")).toBool());
        QVERIFY(ilha->propria.invoked.isEmpty());
    }

    void escrevendoUmaRespostaAsNovasEsperam()
    {
        auto ilha = nova();
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.canReply = true;
        ilha->propria.send(n);
        ilha->n->setProperty("replying", true);
        ilha->chega(2);
        QCOMPARE(ilha->n->banner().value(QStringLiteral("id")).toUInt(), 1u);
        ilha->n->setProperty("replying", false);
        ilha->n->replyToBanner(QStringLiteral("oi"));
        QCOMPARE(ilha->propria.replies, QStringList{QStringLiteral("1 oi")});
        QCOMPARE(ilha->n->banner().value(QStringLiteral("id")).toUInt(), 2u);
        // Uma chamada toma o lugar mesmo assim.
        ilha->n->setProperty("replying", true);
        ilha->chega(3, true);
        QCOMPARE(ilha->n->banner().value(QStringLiteral("id")).toUInt(), 3u);
    }

    // Issue 124. Mod 108141-108160 e 108185-108192: o som da chamada repete enquanto o aviso dela
    // está na pílula, por um minuto no máximo (kUrgentSoundMaxMs); atender, fechar ou o
    // aplicativo retirar a chamada o cala. O tempo é o relógio falso do modelo (advance).
    void oToqueDaChamadaRepeteAteUmMinuto()
    {
        auto ilha = nova();
        ilha->ligacao(1);
        QCOMPARE(ilha->sons, QStringList{QStringLiteral("phone-incoming-call")});
        QCOMPARE(ilha->repetem, QList<bool>{true});
        // A chamada fica enquanto toca (as comuns saem em 5 s).
        ilha->n->advance(59.9);
        QVERIFY(ilha->n->bannerShown());
        QCOMPARE(ilha->parados, 0);
        ilha->n->advance(0.2);
        QCOMPARE(ilha->parados, 1);
        QVERIFY(!ilha->n->bannerShown());
        ilha->n->advance(120);
        QCOMPARE(ilha->parados, 1); // um minuto só, uma parada só
    }

    void atenderFecharOuRetirarACalaAChamada()
    {
        auto ilha = nova();
        ilha->ligacao(1);
        ilha->n->clickBanner(); // atender
        QCOMPARE(ilha->parados, 1);
        ilha->ligacao(2);
        ilha->n->closeBanner();
        QCOMPARE(ilha->parados, 2);
        ilha->ligacao(3);
        ilha->n->remove(3); // o aplicativo a retirou: quem ligou desistiu
        QCOMPARE(ilha->parados, 3);
        // Sem uma chamada à mostra, fechar não para som nenhum.
        ilha->chega(4);
        ilha->n->closeBanner();
        QCOMPARE(ilha->parados, 3);
    }

    void aChamadaQueEsperaToca1VezEAsComunsNaoTocamSobreElaTocando()
    {
        auto ilha = nova();
        ilha->ligacao(1);
        // Outra chamada espera atrás da primeira: fora da pílula, toca uma vez só.
        ilha->ligacao(2);
        QCOMPARE(ilha->repetem, (QList<bool>{true, false}));
        ilha->n->closeBanner();
        ilha->n->closeBanner();
        // Uma comum sobre a chamada tocando fica quieta (mod: !m_urgentRinging, 107859).
        ilha->ligacao(3);
        const int tocados = ilha->sons.size();
        ilha->chega(4);
        QCOMPARE(ilha->sons.size(), tocados);
        // Uma comum comum, fora de qualquer chamada, toca.
        ilha->n->closeBanner();
        ilha->chega(5);
        QCOMPARE(ilha->sons.size(), tocados + 1);
        QCOMPARE(ilha->repetem.last(), false);
    }

    void comNaoIncomodarCaladoAChamadaNaoToca()
    {
        auto ilha = nova();
        ilha->naoIncomodarLigado(true);
        ilha->opcoes.setValue(QStringLiteral("islandDndSilent"), 1);
        ilha->ligacao(1);
        QVERIFY(ilha->sons.isEmpty());
        QVERIFY(ilha->n->bannerShown());
        ilha->n->closeBanner();
        QCOMPARE(ilha->parados, 0);
    }

    // Issue 124. Mod 107710-107712 e 107951-107956: o que se escrevia na resposta volta com o
    // aviso depois da chamada, antes dos outros que esperam.
    void oRascunhoDaRespostaVoltaDepoisDaChamada()
    {
        auto ilha = nova();
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.canReply = true;
        ilha->propria.send(n);
        ilha->n->setProperty("replying", true);
        ilha->n->setProperty("replyDraft", QStringLiteral("chego em\n10 min"));
        ilha->chega(2); // espera atrás da resposta
        ilha->ligacao(3);
        QCOMPARE(ilha->aviso(), 3u);
        QVERIFY(ilha->n->banner().value(QStringLiteral("draft")).toString().isEmpty());
        // A chamada acaba: a resposta volta, antes da que esperava, com o texto.
        ilha->n->setProperty("replying", false);
        ilha->n->closeBanner();
        QCOMPARE(ilha->aviso(), 1u);
        QCOMPARE(ilha->n->banner().value(QStringLiteral("draft")).toString(), QStringLiteral("chego em\n10 min"));
        QCOMPARE(ilha->n->takeBannerDraft(), QStringLiteral("chego em\n10 min"));
        QVERIFY(ilha->n->banner().value(QStringLiteral("draft")).toString().isEmpty());
        QVERIFY(ilha->n->takeBannerDraft().isEmpty());
        ilha->n->closeBanner();
        QCOMPARE(ilha->aviso(), 2u);
    }

    void semEscreverNaoHaRascunho()
    {
        auto ilha = nova();
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        n.canReply = true;
        ilha->propria.send(n);
        ilha->n->setProperty("replyDraft", QStringLiteral("sobra de antes")); // sem `replying`
        ilha->ligacao(2);
        ilha->n->closeBanner();
        QCOMPARE(ilha->aviso(), 1u);
        QVERIFY(ilha->n->banner().value(QStringLiteral("draft")).toString().isEmpty());
    }

    void semARespostaOAvisoNaoTemOCampoNemMandaNada()
    {
        auto ilha = nova();
        ilha->chega(1);
        QVERIFY(!ilha->n->banner().value(QStringLiteral("reply")).toBool());
        ilha->n->replyToBanner(QStringLiteral("oi"));
        QVERIFY(ilha->propria.replies.isEmpty());
        // Uma resposta vazia também não sai.
        Notification n = FakeNotificationSource::notification(2, QStringLiteral("Mensagens"));
        n.canReply = true;
        ilha->propria.send(n);
        ilha->n->replyToBanner(QStringLiteral("  \n "));
        QVERIFY(ilha->propria.replies.isEmpty());
        QVERIFY(ilha->n->bannerShown());
    }

    void limparNaIlhaFechaNoAplicativo()
    {
        auto ilha = nova();
        ilha->chega(1);
        ilha->chega(2);
        ilha->chega(3);
        ilha->n->clear(2);
        QCOMPARE(ilha->propria.dismissed, QList<uint>{2});
        ilha->n->clearAll();
        QCOMPARE(ilha->propria.dismissed, (QList<uint>{2, 1, 3}));
        // A que o aplicativo retirou não volta a ele.
        ilha->chega(4);
        ilha->propria.revoke(4);
        QCOMPARE(ilha->propria.dismissed.size(), 3);
    }

    void cadaNotificacaoNovaTocaOSeuSom()
    {
        auto ilha = nova();
        ilha->chega(1);
        ilha->chega(2, false, QStringLiteral("message-new-email"));
        ilha->chega(3, false, QStringLiteral("silent"));
        // A que substitui outra não toca de novo.
        ilha->chega(2, false, QStringLiteral("message-new-email"));
        QCOMPARE(ilha->sons, (QStringList{QString(), QStringLiteral("message-new-email")}));
    }

    void comNaoIncomodarSoChamadasAlarmesELembretesTocam()
    {
        auto ilha = nova();
        ilha->naoIncomodarLigado(true);
        ilha->chega(1);
        ilha->chega(2, true, QStringLiteral("phone-incoming-call"));
        QCOMPARE(ilha->sons, QStringList{QStringLiteral("phone-incoming-call")});
        // islandDndSilent: elas também ficam quietas, mas aparecem.
        ilha->opcoes.setValue(QStringLiteral("islandDndSilent"), 1);
        ilha->chega(3, true, QStringLiteral("phone-incoming-call"));
        QCOMPARE(ilha->sons.size(), 1);
        ilha->n->closeBanner(); // a chamada anterior segurava a fila
        QCOMPARE(ilha->n->banner().value(QStringLiteral("id")).toUInt(), 3u);
        // Sem "Não incomodar", a opção não cala nada.
        ilha->naoIncomodarLigado(false);
        ilha->chega(4, true);
        ilha->chega(5);
        QCOMPARE(ilha->sons.size(), 3);
    }

    void oLembreteTocaComoUmAlarme()
    {
        auto ilha = nova();
        ilha->n->setReminder(QStringLiteral("Reunião"), QStringLiteral("9:00"), false);
        QCOMPARE(ilha->sons, QStringList{QStringLiteral("alarm-clock-elapsed")});
        ilha->n->setReminder(QString(), QString(), false);
        // O perdido chega quieto; com "Não incomodar" e islandDndSilent, também.
        ilha->n->setReminder(QStringLiteral("Antiga"), QString(), true);
        ilha->n->setReminder(QString(), QString(), false);
        ilha->naoIncomodarLigado(true);
        ilha->opcoes.setValue(QStringLiteral("islandDndSilent"), 1);
        ilha->n->setReminder(QStringLiteral("Outra"), QString(), false);
        QCOMPARE(ilha->sons.size(), 1);
    }

    void emTelaCheiaSoAsQueSeguramTocam()
    {
        auto ilha = nova();
        ilha->n->setBannerRoom([] { return NotificationsModel::Room::Away; });
        ilha->chega(1);
        ilha->chega(2, true);
        QCOMPARE(ilha->sons, QStringList{QString()});
    }

    void observandoOPlasmaANotificacaoNaoTocaNemSeResponde()
    {
        auto ilha = nova();
        ilha->propria.setAvailable(false);
        ilha->plasma.setAvailable(true);
        Notification n = FakeNotificationSource::notification(1, QStringLiteral("Mensagens"));
        ilha->plasma.send(n);
        QVERIFY(ilha->n->bannerShown());
        QVERIFY(ilha->sons.isEmpty());
        ilha->n->clear(1);
        QVERIFY(ilha->propria.dismissed.isEmpty());
    }

    void aTrocaEntreObservarESerOServicoRecomecaALista()
    {
        auto ilha = nova();
        ilha->propria.setAvailable(false);
        ilha->plasma.setAvailable(true);
        ilha->plasma.send(FakeNotificationSource::notification(1, QStringLiteral("Mensagens")));
        QCOMPARE(ilha->n->list().size(), 1);
        // O Plasma saiu e a ilha ficou com o serviço: os números dele não valem mais.
        ilha->propria.setAvailable(true);
        ilha->plasma.setAvailable(false);
        QVERIFY(ilha->n->available());
        QVERIFY(ilha->n->list().isEmpty());
        ilha->chega(1);
        QCOMPARE(ilha->n->list().size(), 1);
        // O Plasma voltou: a ilha observa de novo, do zero.
        ilha->plasma.setAvailable(true);
        ilha->propria.setAvailable(false);
        QVERIFY(ilha->n->available());
        QVERIFY(ilha->n->list().isEmpty());
        // O clique vai a quem está cuidando.
        ilha->plasma.send(FakeNotificationSource::notification(5, QStringLiteral("Mensagens")));
        ilha->n->clickBanner();
        QCOMPARE(ilha->plasma.invoked, QList<uint>{5});
        QVERIFY(ilha->propria.invoked.isEmpty());
    }
};

ILHA_TEST_MAIN(TesteAIlhaCuidaNaCena)
#include "teste_a_ilha_cuida_na_cena.moc"
