// De onde sai cada painel aberto sem clique no item: o botão da Central (mod: OpenFromControlCenter,
// 73778-73806), o atalho (OpenFromShortcut, 104736-104753) e o lembrete (118272). Sai do meio do
// item na pílula, ou do meio da pílula se ele não está lá; na Barra deitada, do relógio. A posição
// dos itens vem de um falso: é o que a pílula diz ao modelo (IslandPart::setItemMiddles).
#include "aplicativo/options_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/settings_store.h"
#include "modelo/calendar_model.h"
#include "modelo/island_model.h"

#include <QFile>
#include <QTemporaryDir>

class TesteDeOndeCadaPainelSai : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;

    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod()) { bindOptions(opcoes, modelo); }
    };
    QString arquivoNovo()
    {
        const QString arquivo = m_pasta.filePath(QStringLiteral("ilharc"));
        QFile::remove(arquivo);
        return arquivo;
    }
    // Onde a pílula diz que cada item está (os nomes são os do clique).
    static QVariantMap posicoes()
    {
        return {{"bell", 111.0},          {"controlCenter", 222.0}, {"clock", 333.0},   {"weather", 44.5},
                {"profiles", 55.0},       {"timer", 66.0},          {"trayList", 77.0}, {"countdown", 88.0},
                {"usage:cpu", 99.0},      {"usage:ram", 100.0},     {"notes", 12.0}};
    }

private slots:
    void oBotaoDaCentralAbreOPainelDeOndeOItemEsta_data()
    {
        QTest::addColumn<QString>("botao");
        QTest::addColumn<QString>("painel");
        QTest::addColumn<double>("meio");
        QTest::newRow("clima") << "weather" << "weather" << 44.5;
        QTest::newRow("perfis") << "profiles" << "profiles" << 55.0;
        // As quatro abas do timer saem do item do timer (OpenTimerTab, 73809).
        QTest::newRow("timer") << "timer" << "timer" << 66.0;
        QTest::newRow("cronômetro") << "stopwatch" << "timer" << 66.0;
        QTest::newRow("pomodoro") << "pomodoro" << "timer" << 66.0;
        QTest::newRow("alarmes") << "alarms" << "timer" << 66.0;
        QTest::newRow("lista da bandeja") << "trayIcons" << "trayList" << 77.0;
        // Sem nada por vir, o calendário, ainda do item do próximo evento (73794-73797).
        QTest::newRow("próximo evento") << "nextEvent" << "calendar" << 88.0;
        QTest::newRow("sino") << "notifications" << "notifications" << 111.0;
        QTest::newRow("calendário") << "calendar" << "calendar" << 333.0;
        // O uso é o da CPU (ControlItem, 41146), não o da memória.
        QTest::newRow("uso") << "usage" << "usage" << 99.0;
        QTest::newRow("anotações") << "notes" << "notes" << 12.0;
    }
    void oBotaoDaCentralAbreOPainelDeOndeOItemEsta()
    {
        QFETCH(QString, botao);
        QFETCH(QString, painel);
        QFETCH(double, meio);
        Ilha ilha(arquivoNovo());
        ilha.modelo.setItemMiddles(posicoes());
        ilha.modelo.clickItem(QStringLiteral("controlCenter"), 222);
        ilha.modelo.controlCenter()->launch(botao);
        QCOMPARE(ilha.modelo.openPanel(), painel);
        QCOMPARE(ilha.modelo.panelAnchor(), meio);
    }

    void foraDaPilulaOPainelDaCentralSaiDoMeioDela_data()
    {
        QTest::addColumn<QString>("botao");
        QTest::newRow("clima") << "weather";
        QTest::newRow("alarmes") << "alarms";
        QTest::newRow("lista da bandeja") << "trayIcons";
        QTest::newRow("sino") << "notifications";
    }
    void foraDaPilulaOPainelDaCentralSaiDoMeioDela()
    {
        QFETCH(QString, botao);
        Ilha ilha(arquivoNovo());
        ilha.modelo.setItemMiddles({{"clock", 333.0}}); // só o relógio está lá
        ilha.modelo.clickItem(QStringLiteral("controlCenter"), 222);
        ilha.modelo.controlCenter()->launch(botao);
        QVERIFY(!ilha.modelo.openPanel().isEmpty());
        QCOMPARE(ilha.modelo.panelAnchor(), IslandModel::kMiddleAnchor);
    }

    // Mod 104748 e 104751: o atalho abre as notificações do sino e a Central do item de rede.
    void oAtalhoAbreOPainelDoSinoEACentralDoIconeDela()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.setItemMiddles(posicoes());
        ilha.modelo.openFromShortcut(false);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("notifications"));
        QCOMPARE(ilha.modelo.panelAnchor(), 111.0);
        ilha.modelo.openFromShortcut(true);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("control"));
        QCOMPARE(ilha.modelo.panelAnchor(), 222.0);
        // O mesmo atalho de novo fecha (TogglePanel).
        ilha.modelo.openFromShortcut(true);
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    void semOItemNaPilulaOAtalhoAbreDoMeioDela()
    {
        Ilha ilha(arquivoNovo());
        ilha.modelo.openFromShortcut(false);
        QCOMPARE(ilha.modelo.panelAnchor(), IslandModel::kMiddleAnchor);
        ilha.modelo.openFromShortcut(true);
        QCOMPARE(ilha.modelo.panelAnchor(), IslandModel::kMiddleAnchor);
    }

    // Mod 118272: o calendário do lembrete abre sob o relógio.
    void oCalendarioDoLembreteAbreSobORelogio()
    {
        IslandModel modelo;
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        modelo.setItemMiddles(posicoes());
        modelo.calendar()->selectDay(7);
        modelo.calendar()->addEvent(QStringLiteral("Feira"), 8 * 60, true);
        modelo.setNow(QDateTime(QDate(2026, 10, 4), QTime(8, 0, 0)));
        modelo.openReminder();
        QCOMPARE(modelo.openPanel(), QStringLiteral("calendar"));
        QCOMPARE(modelo.panelAnchor(), 333.0);
        // Sem o relógio na pílula, do meio dela.
        IslandModel sem;
        sem.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        sem.setNow(QDateTime(QDate(2026, 10, 3), QTime(20, 1, 50)));
        sem.openReminder();
        QCOMPARE(sem.panelAnchor(), IslandModel::kMiddleAnchor);
    }

    // Mod 117951-117970: na Barra, o item que não está leva ao relógio; sem o relógio, nada abre.
    void naBarraOItemForaDaPilulaSaiDoRelogioESemRelogioNaoAbre()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandBar"), 1);
        ilha.modelo.setItemMiddles({{"clock", 333.0}, {"bell", 111.0}});
        ilha.modelo.controlCenter()->launch(QStringLiteral("weather"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("weather"));
        QCOMPARE(ilha.modelo.panelAnchor(), 333.0);
        ilha.modelo.openFromShortcut(false); // o sino está lá
        QCOMPARE(ilha.modelo.panelAnchor(), 111.0);
        ilha.modelo.closePanel();
        ilha.modelo.setItemMiddles({{"bell", 111.0}});
        ilha.modelo.controlCenter()->launch(QStringLiteral("weather"));
        QCOMPARE(ilha.modelo.openPanel(), QString());
    }

    void deLadoOItemForaDaPilulaSaiDoMeioDela()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandBar"), 2); // a Barra na lateral
        ilha.modelo.setItemMiddles({{"clock", 333.0}});
        ilha.modelo.controlCenter()->launch(QStringLiteral("weather"));
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("weather"));
        QCOMPARE(ilha.modelo.panelAnchor(), IslandModel::kMiddleAnchor);
    }

    // Com entalhes, o item está na pílula do entalhe dele, e o painel sai desse entalhe.
    void comEntalhesOPainelSaiDoEntalheDoItem()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandPillNotches"), 3);
        IslandPart *doSino = ilha.modelo.notch(ilha.modelo.notchOf(IslandModel::Bell));
        doSino->setItemMiddles({{"bell", 48.0}});
        ilha.modelo.openFromShortcut(false);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("notifications"));
        QCOMPARE(ilha.modelo.panelAnchor(), 48.0);
        QCOMPARE(ilha.modelo.panelPart(), doSino);
    }
};

ILHA_TEST_MAIN(TesteDeOndeCadaPainelSai)
#include "teste_de_onde_cada_painel_sai.moc"
