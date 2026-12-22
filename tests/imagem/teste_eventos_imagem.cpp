// Os eventos no painel do calendário, desenhados fora da tela: a área sob o mês, o editor e
// o que ele diz do lembrete, o lembrete como aviso, a cor de hoje, as agendas e o cartão.
// 3 de outubro de 2026, um sábado, às 20:01:50.
#include "apoio/teste.h"
#include "desenho/panel_view.h"
#include "desenho/surface_view.h"
#include "idioma/languages.h"
#include "modelo/island_model.h"

#include <QCoreApplication>
#include <QDir>
#include <QImage>
#include <QScopeGuard>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickView>
#include <QStandardPaths>
#include <QSignalSpy>

struct Cena {
    IslandModel modelo;
    QQuickView ilha;
    QQuickView painel;

    static constexpr int kLargura = 800, kAltura = 800;
    const QDateTime sabado{QDate(2026, 10, 3), QTime(20, 1, 50)};

    Cena()
    {
        modelo.setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        modelo.setNow(sabado);
        loadIslandSurface(ilha, &modelo, QSize(kLargura, 60));
        ilha.show();
        (void)QTest::qWaitForWindowExposed(&ilha);
        QTest::mouseMove(&ilha, QPoint(1, ilha.height() - 1));
        painel.resize(kLargura, kAltura);
        loadPanelSurface(painel, &modelo, ilha.rootObject());
    }

    // A pílula assentada, com as fileiras arrumadas.
    void assenta()
    {
        QMetaObject::invokeMethod(ilha.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        (void)ilha.grabWindow();
    }
    QQuickItem *naIlha(const char *nome) const
    {
        return ilha.rootObject()->findChild<QQuickItem *>(QLatin1String(nome));
    }
    // Pela árvore visual: os itens de um Repeater não são filhos dele como QObject.
    static QQuickItem *procura(QQuickItem *item, const QString &nome)
    {
        if (item->objectName() == nome)
            return item;
        for (QQuickItem *filho : item->childItems())
            if (QQuickItem *achado = procura(filho, nome))
                return achado;
        return nullptr;
    }
    // Um botão visível pelo texto (os do seletor não têm nome).
    static QQuickItem *botao(QQuickItem *item, const QString &texto)
    {
        if (item->isVisible() && item->inherits("QQuickAbstractButton") && item->property("text").toString() == texto)
            return item;
        for (QQuickItem *filho : item->childItems())
            if (QQuickItem *achado = botao(filho, texto))
                return achado;
        return nullptr;
    }
    QQuickItem *noPainel(const QString &nome) const { return procura(painel.rootObject(), nome); }
    // Um texto visível pelo que diz (o mês que sai não tem nome).
    static QQuickItem *comTexto(QQuickItem *item, const QString &texto)
    {
        if (!item->isVisible())
            return nullptr;
        if (item->property("text").toString() == texto)
            return item;
        for (QQuickItem *filho : item->childItems())
            if (QQuickItem *achado = comTexto(filho, texto))
                return achado;
        return nullptr;
    }
    QQuickItem *comTexto(const QString &texto) const { return comTexto(painel.contentItem(), texto); }
    static qreal esquerda(QQuickItem *item) { return item->mapToScene(QPointF()).x(); }
    void avanca(double segundos)
    {
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, segundos));
        (void)painel.grabWindow();
    }
    static QPoint meio(QQuickItem *item)
    {
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    }
    void clica(const QString &nome)
    {
        (void)painel.grabWindow(); // as fileiras e colunas se arrumam no próximo quadro
        QQuickItem *item = noPainel(nome);
        QVERIFY2(item && item->isVisible(), qPrintable(nome));
        QTest::mouseClick(&painel, Qt::LeftButton, {}, meio(item));
    }
    void abre()
    {
        QTest::mouseClick(&ilha, Qt::LeftButton, {}, meio(naIlha("hora")));
        (void)QTest::qWaitForWindowExposed(&painel);
        QMetaObject::invokeMethod(painel.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
    }
    // QTest::keyClicks é só para widgets.
    void digita(const char *texto)
    {
        for (const char *letra = texto; *letra; ++letra)
            QTest::keyClick(&painel, *letra);
    }
    QRect pintado()
    {
        const QImage image = painel.grabWindow().convertToFormat(QImage::Format_ARGB32);
        QRect area;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (qAlpha(image.pixel(x, y)) > 128)
                    area |= QRect(x, y, 1, 1);
        return area;
    }
    QString texto(const QString &nome)
    {
        QQuickItem *item = noPainel(nome);
        return item ? item->property("text").toString() : QString();
    }
    bool visivel(const QString &nome)
    {
        (void)painel.grabWindow();
        QQuickItem *item = noPainel(nome);
        return item && item->isVisible();
    }
};

class TesteEventosImagem : public QObject {
    Q_OBJECT
    static CalendarEntry feriado(const QDate &dia)
    {
        CalendarEntry evento;
        evento.title = QStringLiteral("Feriado");
        evento.start = QDateTime(dia, QTime(0, 0));
        evento.end = QDateTime(dia.addDays(1), QTime(0, 0));
        evento.allDay = evento.holiday = true;
        return evento;
    }
private slots:
    void sobOMesOsEventosDoDiaEONovoEvento()
    {
        Cena cena;
        cena.abre();
        QCOMPARE(cena.texto(QStringLiteral("tituloDoDia")), QStringLiteral("Eventos, 3 de outubro"));
        QVERIFY(cena.visivel(QStringLiteral("nenhumEvento")));
        QVERIFY(cena.visivel(QStringLiteral("novoEvento")));
        // O painel cresce sob o mês: mais alto que os 400 da hora e do mês sozinhos.
        const QRect painel = cena.pintado();
        QCOMPARE(painel.width(), 284);
        QVERIFY(painel.height() > 400);
        QQuickItem *botao = cena.noPainel(QStringLiteral("novoEvento"));
        QVERIFY(Cena::meio(botao).y() > painel.top() + 400 - 16);
        QVERIFY(Cena::meio(botao).y() < painel.bottom());
    }

    void semEventosNoCalendarioSoAHoraEOMes()
    {
        Cena cena;
        cena.modelo.calendar()->setShowEvents(false);
        cena.abre();
        QCOMPARE(cena.pintado().size(), QSize(284, 400));
        QVERIFY(!cena.visivel(QStringLiteral("novoEvento")));
    }

    void oEditorDizOQueOLembreteFazECriaOEvento()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("novoEvento"));
        QVERIFY(cena.visivel(QStringLiteral("editorDeEvento")));
        QCOMPARE(cena.texto(QStringLiteral("oQueOLembreteFaz")),
                 QStringLiteral("Um aviso na hora do evento (às 9h no dia todo)"));
        cena.clica(QStringLiteral("sinoDoEvento"));
        QCOMPARE(cena.texto(QStringLiteral("oQueOLembreteFaz")), QStringLiteral("Sem lembrete (o sino liga)"));
        cena.clica(QStringLiteral("sinoDoEvento"));
        cena.digita("Jantar");
        // 9:00 mais uma hora; os minutos digitados.
        cena.clica(QStringLiteral("horaDoEventoMais"));
        cena.clica(QStringLiteral("minutoDoEvento"));
        cena.digita("07");
        QTest::keyClick(&cena.painel, Qt::Key_Up);
        cena.clica(QStringLiteral("salvarEvento"));
        QVERIFY(!cena.visivel(QStringLiteral("editorDeEvento")));
        const QVariantMap evento = cena.modelo.calendar()->dayEvents().value(0).toMap();
        QCOMPARE(evento.value("title").toString(), QStringLiteral("Jantar"));
        QCOMPARE(evento.value("time").toString(), QStringLiteral("10:08"));
        QVERIFY(evento.value("remind").toBool());
        QVERIFY(cena.visivel(QStringLiteral("evento-Jantar")));
    }

    void oCliqueNoEventoOAbreNoEditorEOXApaga()
    {
        Cena cena;
        cena.modelo.calendar()->addEvent(QStringLiteral("Filme"), 22 * 60, false);
        cena.abre();
        cena.clica(QStringLiteral("evento-Filme"));
        QVERIFY(cena.visivel(QStringLiteral("editorDeEvento")));
        QCOMPARE(cena.noPainel(QStringLiteral("tituloDoEvento"))->property("text").toString(), QStringLiteral("Filme"));
        cena.clica(QStringLiteral("diaTodo"));
        cena.clica(QStringLiteral("salvarEvento"));
        QCOMPARE(cena.modelo.calendar()->dayEvents().value(0).toMap().value("time").toString(), QStringLiteral("Dia todo"));
        cena.clica(QStringLiteral("apagar-Filme"));
        QVERIFY(cena.modelo.calendar()->dayEvents().isEmpty());
        QVERIFY(!cena.visivel(QStringLiteral("editorDeEvento")));
    }

    // Fechar o painel com o editor aberto descarta o rascunho: reaberto, o mês e o "+ Novo evento".
    void fecharOPainelDescartaORascunho()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("novoEvento"));
        cena.digita("Jantar");
        cena.modelo.closePanel();
        cena.abre();
        QVERIFY(!cena.visivel(QStringLiteral("editorDeEvento")));
        cena.clica(QStringLiteral("novoEvento"));
        QCOMPARE(cena.texto(QStringLiteral("tituloDoEvento")), QString());
    }

    // Issue 52: o editor que some leva o foco junto; o Esc seguinte ainda fecha o painel.
    void oEscFechaOPainelDepoisDeFecharOEditor()
    {
        const auto fechaDepois = [](const char *como) {
            Cena cena;
            cena.abre();
            cena.clica(QStringLiteral("novoEvento"));
            cena.digita("Jantar");
            if (qstrcmp(como, "Esc") == 0)
                QTest::keyClick(&cena.painel, Qt::Key_Escape);
            else if (qstrcmp(como, "Cancelar") == 0)
                cena.clica(QStringLiteral("cancelarEvento"));
            else
                QTest::keyClick(&cena.painel, Qt::Key_Return);
            QVERIFY2(!cena.visivel(QStringLiteral("editorDeEvento")), como);
            QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
            QTest::keyClick(&cena.painel, Qt::Key_Escape);
            QVERIFY2(cena.modelo.openPanel().isEmpty(), como);
        };
        fechaDepois("Esc");
        fechaDepois("Cancelar");
        fechaDepois("Enter");
    }

    // Roteiros 14 e 21: "Novembro de 20…", "Escolhe…" e "1 jan. 2…" cortados.
    void oTituloDoMesEAsDatasDosFeriadosCabemInteiros()
    {
        Cena cena;
        CalendarModel *calendario = cena.modelo.calendar();
        calendario->setHolidays({feriado(QDate(2026, 12, 25)), feriado(QDate(2027, 1, 1)), feriado(QDate(2027, 2, 8))});
        cena.abre();
        auto devolve = qScopeGuard([] { Languages::install(QStringLiteral("pt")); });
        for (const char *idioma : {"pt", "en"}) {
            QVERIFY(Languages::install(QLatin1String(idioma)));
            cena.modelo.setLocale(QLatin1String(idioma) == QLatin1String("pt") ? QLocale(QLocale::Portuguese, QLocale::Brazil)
                                                                                 : QLocale(QLocale::English, QLocale::UnitedStates));
            cena.modelo.setNow(cena.sabado);
            for (const char *dia : {"dataProxima-2026-12-25", "dataProxima-2027-01-01", "dataProxima-2027-02-08"}) {
                (void)cena.painel.grabWindow();
                QQuickItem *data = cena.noPainel(QLatin1String(dia));
                QVERIFY2(data && !data->property("truncated").toBool(), dia);
            }
            for (int mes = 1; mes <= 12; ++mes) {
                cena.modelo.setNow(QDateTime(QDate(2026, mes, 15), QTime(12, 0)));
                (void)cena.painel.grabWindow();
                QVERIFY2(!cena.noPainel(QStringLiteral("tituloDoMes"))->property("truncated").toBool(),
                         qPrintable(cena.texto(QStringLiteral("tituloDoMes"))));
            }
        }
    }

    // Issue 40: no estilo do KDE cada botão do seletor ia até uma parte igual da caixa, e
    // "Cancel" saía da largura de "OK", cortado. Roda também no estilo do KDE (CMake).
    void osBotoesDoSeletorCabemInteiros()
    {
        if (qEnvironmentVariableIsSet("ILHA_ESTILO_KDE") && QQuickStyle::name() != QLatin1String("org.kde.desktop"))
            QSKIP(qPrintable(QStringLiteral("estilo do KDE não carregou: ") + QQuickStyle::name()));
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("engrenagemDasAgendas"));
        cena.clica(QStringLiteral("hojeEscolhida"));
        (void)cena.painel.grabWindow();
        QQuickItem *ok = Cena::botao(cena.painel.contentItem(), QStringLiteral("OK"));
        QVERIFY(ok);
        int botoes = 0;
        for (QQuickItem *botao : ok->parentItem()->childItems()) {
            if (!botao->inherits("QQuickAbstractButton"))
                continue;
            ++botoes;
            QVERIFY2(botao->width() >= botao->implicitWidth() - 0.5,
                     qPrintable(QStringLiteral("%1: %2 de %3").arg(botao->property("text").toString())
                                    .arg(botao->width()).arg(botao->implicitWidth())));
        }
        QCOMPARE(botoes, 2);
    }

    // Issue 41: no Plasma, o texto dos botões vem do KDE, no idioma do sistema. Roda também com o
    // tema do KDE e o sistema em português e em inglês (teste_eventos_imagem_kde_*).
    void osBotoesDoSeletorSeguemOIdiomaDaIlha()
    {
        // Pedido o tema do KDE (CMake) e o plugin dele (plasma-integration) ausente, o Qt cai no tema
        // genérico e os botões saem no idioma do sistema, não no da ilha.
        if (qgetenv("QT_QPA_PLATFORMTHEME") == "kde") {
            bool achou = false;
            for (const QString &pasta : QCoreApplication::libraryPaths())
                achou = achou || !QDir(pasta + QStringLiteral("/platformthemes")).entryList({QStringLiteral("KDE*PlatformTheme*")}).isEmpty();
            if (!achou)
                QSKIP("o tema do KDE (plugin platformthemes, pacote plasma-integration) não está instalado");
            // E o catálogo do KDE em português, de onde a ilha tira o "Cancelar" (languages.cpp, KdeButtons).
            if (QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                       QStringLiteral("locale/pt_BR/LC_MESSAGES/kwidgetsaddons6_qt.qm")).isEmpty())
                QSKIP("falta o catálogo kwidgetsaddons6_qt.qm do pt_BR (traduções do KDE; a imagem Docker do Arch não extrai /usr/share/locale)");
        }
        auto devolve = qScopeGuard([] { Languages::install(QStringLiteral("pt")); });
        for (const auto &[idioma, cancelar] : {std::pair{"en", "Cancel"}, std::pair{"pt", "Cancelar"}}) {
            QVERIFY(Languages::install(QLatin1String(idioma)));
            Cena cena;
            cena.abre();
            cena.clica(QStringLiteral("engrenagemDasAgendas"));
            cena.clica(QStringLiteral("hojeEscolhida"));
            (void)cena.painel.grabWindow();
            QVERIFY2(Cena::botao(cena.painel.contentItem(), QLatin1String(cancelar)), idioma);
        }
    }

    void aCapsulaEscolherCabeNoPainel()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("engrenagemDasAgendas"));
        (void)cena.painel.grabWindow();
        const auto direita = [&](const char *nome) {
            QQuickItem *item = cena.noPainel(QLatin1String(nome));
            return item->mapToScene(QPointF(item->width(), 0)).x();
        };
        QVERIFY(direita("hojeEscolhida") <= direita("adicionarAgenda") + 0.5);
        QVERIFY(direita("ocultarDepois-3") <= direita("adicionarAgenda") + 0.5);
    }

    void oCliqueEmUmDiaOEscolhe()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("dia-9"));
        QCOMPARE(cena.modelo.calendar()->dayTitle(), QStringLiteral("Eventos, 6 de outubro"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
    }

    void aCorDeHojeEscolhida()
    {
        Cena cena;
        cena.modelo.calendar()->setTodayColor(2, QColor(0x33C759));
        cena.abre();
        const QImage imagem = cena.painel.grabWindow().convertToFormat(QImage::Format_ARGB32);
        // Hoje, o índice 6 da grade: o círculo de raio 14,4 na cor escolhida.
        const QPoint hoje = Cena::meio(cena.noPainel(QStringLiteral("dia-6")));
        const QColor cor = imagem.pixelColor(hoje + QPoint(-11, 0));
        QVERIFY2(qAbs(cor.red() - 0x33) < 8 && qAbs(cor.green() - 0xC7) < 8 && qAbs(cor.blue() - 0x59) < 8,
                 qPrintable(cor.name()));
    }

    // O lembrete é um aviso que sai da pílula, com o sino; fica até o "x" ou o clique, que
    // abre o calendário no dia do evento.
    void oLembreteSaiDaPilulaComoAvisoEFechaNoX()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        QVERIFY(!cena.modelo.notifications()->bannerShown());
        cena.modelo.setNow(QDateTime(cena.sabado.date(), QTime(20, 30)));
        QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        (void)cena.painel.grabWindow();
        QCOMPARE(cena.noPainel(QStringLiteral("tituloDoAviso"))->property("text").toString(), QStringLiteral("Jantar"));
        QCOMPARE(cena.noPainel(QStringLiteral("textoDoAviso"))->property("text").toString(), QStringLiteral("20:30"));
        QVERIFY(cena.noPainel(QStringLiteral("iconeDoAviso"))->isVisible());
        // Não some sozinho.
        cena.modelo.advanceTime(60);
        QVERIFY(cena.modelo.reminderShown());
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("fecharAviso"))));
        QVERIFY(!cena.modelo.reminderShown());
        QVERIFY(cena.modelo.openPanel().isEmpty());
        QVERIFY(cena.modelo.calendar()->reminder().isEmpty());
    }

    void oCliqueNoLembreteAbreOCalendario()
    {
        Cena cena;
        cena.painel.show();
        (void)QTest::qWaitForWindowExposed(&cena.painel);
        cena.modelo.calendar()->addEvent(QStringLiteral("Jantar"), 20 * 60 + 30, true);
        cena.modelo.setNow(QDateTime(cena.sabado.date(), QTime(23, 0)));
        QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, 5));
        (void)cena.painel.grabWindow();
        QCOMPARE(cena.noPainel(QStringLiteral("textoDoAviso"))->property("text").toString(),
                 QStringLiteral("20:30  ·  Perdido"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(cena.noPainel(QStringLiteral("tituloDoAviso"))));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(!cena.modelo.calendar()->reminder().value("title").isValid());
    }

    void aEngrenagemMostraAsAgendasECorDeHoje()
    {
        Cena cena;
        cena.abre();
        QVERIFY(!cena.visivel(QStringLiteral("enderecoDaAgenda")));
        cena.clica(QStringLiteral("engrenagemDasAgendas"));
        QVERIFY(cena.visivel(QStringLiteral("enderecoDaAgenda")));
        QVERIFY(cena.visivel(QStringLiteral("nenhumaAgenda")));
        QVERIFY(!cena.visivel(QStringLiteral("novoEvento")));
        QVERIFY(!cena.visivel(QStringLiteral("dia-6")));
        QSignalSpy adicionada(cena.modelo.calendar(), &CalendarModel::agendaAdded);
        cena.clica(QStringLiteral("enderecoDaAgenda"));
        cena.digita("https://exemplo.org/a.ics");
        cena.clica(QStringLiteral("adicionarAgenda"));
        QCOMPARE(adicionada.value(0).value(0).toString(), QStringLiteral("https://exemplo.org/a.ics"));
        QSignalSpy pedido(cena.modelo.calendar(), &CalendarModel::optionRequested);
        cena.clica(QStringLiteral("ocultarDepois-2"));
        cena.clica(QStringLiteral("hojeDestaque"));
        QCOMPARE(pedido.count(), 2);
        QCOMPARE(pedido.at(0).at(0).toString(), QStringLiteral("calendarHidePastAfter"));
        QCOMPARE(pedido.at(0).at(1).toInt(), 2);
        QCOMPARE(pedido.at(1).at(1).toInt(), 1);
        // A seta volta ao mês; fechado e reaberto, o painel começa no mês.
        cena.clica(QStringLiteral("engrenagemDasAgendas"));
        QVERIFY(cena.visivel(QStringLiteral("dia-6")));
        cena.clica(QStringLiteral("engrenagemDasAgendas"));
        cena.modelo.closePanel();
        cena.abre();
        QVERIFY(cena.visivel(QStringLiteral("dia-6")));
    }

    // A superfície dos painéis fica na camada de cima do layer-shell: uma janela à parte (o
    // seletor nativo ou o do Qt em janela) abriria por baixo dela e sem mouse nem teclado.
    void oSeletorDeCorAbreDentroDaSuperficieDoPainel()
    {
        Cena cena;
        cena.abre();
        const QRect mes = cena.pintado();
        cena.clica(QStringLiteral("engrenagemDasAgendas"));
        const QRect antes = cena.pintado();
        const qsizetype janelas = QGuiApplication::topLevelWindows().size();
        auto seletorAberto = [&] {
            (void)cena.painel.grabWindow();
            return !antes.contains(cena.pintado());
        };
        cena.clica(QStringLiteral("hojeEscolhida"));
        QCOMPARE(QGuiApplication::topLevelWindows().size(), janelas);
        QVERIFY(seletorAberto()); // desenhado na própria superfície
        // O Esc fecha o seletor, não o painel; depois o painel volta a responder.
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(!seletorAberto());
        // O clique fora do seletor só o fecha.
        cena.clica(QStringLiteral("hojeEscolhida"));
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, QPoint(5, Cena::kAltura - 5));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(!seletorAberto());
        // O OK escolhe a cor.
        QSignalSpy pedido(cena.modelo.calendar(), &CalendarModel::optionRequested);
        cena.clica(QStringLiteral("hojeEscolhida"));
        QQuickItem *ok = Cena::botao(cena.painel.contentItem(), QStringLiteral("OK"));
        QVERIFY(ok);
        QTest::mouseClick(&cena.painel, Qt::LeftButton, {}, Cena::meio(ok));
        QCOMPARE(pedido.count(), 2);
        QCOMPARE(pedido.at(0).at(0).toString(), QStringLiteral("calendarTodayColor"));
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(!seletorAberto());
        cena.clica(QStringLiteral("hojeDestaque"));
        QCOMPARE(pedido.count(), 3);
        // Fechado o painel com o seletor aberto, ele não volta na reabertura.
        cena.clica(QStringLiteral("hojeEscolhida"));
        cena.modelo.closePanel();
        QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        cena.abre();
        QCOMPARE(cena.pintado(), mes);
        // Sem o seletor, o Esc volta a fechar o painel.
        QTest::keyClick(&cena.painel, Qt::Key_Escape);
        QCOMPARE(cena.modelo.openPanel(), QString());
    }

    // Aberto pelo mouse parado, o painel só recebe cliques nele; o toque que abre o seletor o
    // deixa aberto, com a tela toda de entrada. Trocado de painel, o seletor some.
    void oSeletorRecebeCliquesNoPainelAbertoPeloMouseESomeComOutroPainel()
    {
        Cena cena;
        cena.modelo.setHoverOpens(true);
        QTest::mouseMove(&cena.ilha, Cena::meio(cena.naIlha("hora")));
        cena.modelo.advanceTime(0.45);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("calendar"));
        QVERIFY(cena.modelo.panelQuiet());
        QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        cena.clica(QStringLiteral("engrenagemDasAgendas"));
        cena.clica(QStringLiteral("hojeEscolhida"));
        QVERIFY(!cena.modelo.panelQuiet());
        QQuickItem *ok = Cena::botao(cena.painel.contentItem(), QStringLiteral("OK"));
        QVERIFY(ok);
        QVERIFY(panelInputRegion(cena.painel).contains(Cena::meio(ok)));
        cena.modelo.clickItem(QStringLiteral("controlCenter"), 40);
        QCOMPARE(cena.modelo.openPanel(), QStringLiteral("control"));
        QMetaObject::invokeMethod(cena.painel.rootObject(), "avancar", Q_ARG(QVariant, 5.0));
        (void)cena.painel.grabWindow();
        QVERIFY(!Cena::botao(cena.painel.contentItem(), QStringLiteral("OK")));
    }

    void oCartaoMostraODiaGrandeAoLadoDoMes()
    {
        Cena cena;
        cena.modelo.calendar()->setBigDay(true);
        cena.modelo.calendar()->addEvent(QStringLiteral("Jantar"), 21 * 60, true);
        cena.abre();
        // 16 + 160 + 16 + 252 + 16 + 1 + 16 + 190 + 16 de largura.
        QCOMPARE(cena.pintado().width(), 683);
        QCOMPARE(cena.texto(QStringLiteral("diaGrande")), QStringLiteral("3"));
        QCOMPARE(cena.texto(QStringLiteral("diaDaSemanaGrande")), QStringLiteral("Sábado"));
        QVERIFY(cena.visivel(QStringLiteral("evento-Jantar")));
        QVERIFY(!cena.visivel(QStringLiteral("novoEvento")));
        QVERIFY(!cena.visivel(QStringLiteral("horaGrande")));
        // O dia escolhido muda o dia grande.
        cena.clica(QStringLiteral("dia-9"));
        QCOMPARE(cena.texto(QStringLiteral("diaGrande")), QStringLiteral("6"));
        QVERIFY(!cena.visivel(QStringLiteral("evento-Jantar")));
    }

    // A troca de mês desliza para o lado da seta: o de antes sai sumindo, o novo entra
    // aparecendo, recortados no mês (mod: ChangeMonth, 37874, e DrawCalendar, 38954-38966).
    void aTrocaDeMesDeslizaParaOLadoDaSeta()
    {
        Cena cena;
        cena.abre();
        QQuickItem *titulo = cena.noPainel(QStringLiteral("tituloDoMes"));
        const qreal parado = Cena::esquerda(titulo);
        const QRect inteiro = cena.pintado();
        cena.clica(QStringLiteral("proximoMes"));
        cena.avanca(0.06);
        QCOMPARE(titulo->property("text").toString(), QStringLiteral("Novembro de 2026"));
        // O novo vem da direita, ainda fraco; outubro vai para a esquerda.
        QVERIFY(Cena::esquerda(titulo) > parado + 20);
        QVERIFY(titulo->opacity() > 0.05 && titulo->opacity() < 0.8);
        QQuickItem *saindo = cena.comTexto(QStringLiteral("Outubro de 2026"));
        QVERIFY(saindo);
        QVERIFY(Cena::esquerda(saindo) < parado - 20);
        // Os dias deslizam com o título, mas o lugar do clique fica parado.
        QQuickItem *dia = cena.noPainel(QStringLiteral("dia-0"));
        QCOMPARE(Cena::esquerda(dia), parado - 36 * 0.2);
        QVERIFY(Cena::esquerda(dia->childItems().constFirst()) > Cena::esquerda(dia) + 20);
        // Nada passa da borda do painel.
        QCOMPARE(cena.pintado(), inteiro);
        // Assentado: só o novo, no lugar.
        cena.avanca(5);
        QVERIFY(!cena.comTexto(QStringLiteral("Outubro de 2026")));
        QCOMPARE(Cena::esquerda(titulo), parado);
        QCOMPARE(cena.pintado(), inteiro);
        // A seta de volta: o mês vem da esquerda, e o que sai vai para a direita.
        cena.clica(QStringLiteral("mesAnterior"));
        cena.avanca(0.06);
        QVERIFY(Cena::esquerda(titulo) < parado - 20);
        QVERIFY(Cena::esquerda(cena.comTexto(QStringLiteral("Novembro de 2026"))) > parado + 20);
        QCOMPARE(cena.pintado(), inteiro);
    }

    // A imagem a meio do deslize não é a do mês parado nem a do de antes, e os meses não
    // passam para o espaço de 16 dos lados (mod: o recorte de 38957).
    void aMeioDoDeslizeOsDoisMesesSeMisturamRecortados()
    {
        Cena cena;
        cena.abre();
        const QImage outubro = cena.painel.grabWindow();
        const QRectF grade = cena.noPainel(QStringLiteral("dia-0"))->mapRectToScene(QRectF(0, 0, 36, 36))
            | cena.noPainel(QStringLiteral("dia-41"))->mapRectToScene(QRectF(0, 0, 36, 36));
        cena.clica(QStringLiteral("proximoMes"));
        cena.avanca(0.06);
        const QImage meio = cena.painel.grabWindow();
        cena.avanca(5);
        const QImage novembro = cena.painel.grabWindow();
        QVERIFY(meio != outubro);
        QVERIFY(meio != novembro);
        const QRect g = grade.toRect();
        for (int y = g.top(); y <= g.bottom(); ++y)
            for (int x = 0; x < 16; ++x) {
                QCOMPARE(meio.pixel(g.left() - 1 - x, y), novembro.pixel(g.left() - 1 - x, y));
                QCOMPARE(meio.pixel(g.right() + 1 + x, y), novembro.pixel(g.right() + 1 + x, y));
            }
    }

    // Dois cliques seguidos na seta: o título que entra, por cima dela, não pega o segundo.
    void doisCliquesNaSetaAvancamDoisMeses()
    {
        Cena cena;
        cena.abre();
        cena.clica(QStringLiteral("proximoMes"));
        cena.clica(QStringLiteral("proximoMes"));
        QCOMPARE(cena.texto(QStringLiteral("tituloDoMes")), QStringLiteral("Dezembro de 2026"));
        // E o dia clicado a meio do deslize é o do lugar dele.
        cena.clica(QStringLiteral("dia-9"));
        QCOMPARE(cena.modelo.calendar()->dayTitle(), QStringLiteral("Eventos, 8 de dezembro"));
    }

    void semAnimacoesOMesTrocaNaHora()
    {
        Cena cena;
        cena.modelo.setAnimations(false, 0, 125, 0);
        cena.abre();
        QQuickItem *titulo = cena.noPainel(QStringLiteral("tituloDoMes"));
        const qreal parado = Cena::esquerda(titulo);
        cena.clica(QStringLiteral("proximoMes"));
        (void)cena.painel.grabWindow();
        QCOMPARE(titulo->property("text").toString(), QStringLiteral("Novembro de 2026"));
        QCOMPARE(Cena::esquerda(titulo), parado);
        QCOMPARE(titulo->opacity(), 0.95);
        QVERIFY(!cena.comTexto(QStringLiteral("Outubro de 2026")));
    }

    void noCartaoOMesTambemDesliza()
    {
        Cena cena;
        cena.modelo.calendar()->setBigDay(true);
        cena.abre();
        QQuickItem *titulo = cena.noPainel(QStringLiteral("tituloDoMes"));
        const qreal parado = Cena::esquerda(titulo);
        cena.clica(QStringLiteral("proximoMes"));
        cena.avanca(0.06);
        QVERIFY(Cena::esquerda(titulo) > parado + 20);
        QVERIFY(cena.comTexto(QStringLiteral("Outubro de 2026")));
    }

    // Fechar no meio do deslize: ao abrir de novo, o mês está parado.
    void fecharNoMeioDoDeslizeOPara()
    {
        Cena cena;
        cena.abre();
        QQuickItem *titulo = cena.noPainel(QStringLiteral("tituloDoMes"));
        const qreal parado = titulo->x();
        cena.clica(QStringLiteral("proximoMes"));
        cena.avanca(0.06);
        cena.modelo.closePanel();
        cena.avanca(5);
        // Abre em hoje (IslandModel::openPanel) já parado, antes de qualquer quadro.
        QTest::mouseClick(&cena.ilha, Qt::LeftButton, {}, Cena::meio(cena.naIlha("hora")));
        (void)cena.painel.grabWindow();
        titulo = cena.noPainel(QStringLiteral("tituloDoMes"));
        QCOMPARE(titulo->property("text").toString(), QStringLiteral("Outubro de 2026"));
        QCOMPARE(titulo->x(), parado);
        QCOMPARE(titulo->opacity(), 0.95);
        QVERIFY(!cena.comTexto(QStringLiteral("Novembro de 2026")));
    }
};

ILHA_TEST_MAIN(TesteEventosImagem)
#include "teste_eventos_imagem.moc"
