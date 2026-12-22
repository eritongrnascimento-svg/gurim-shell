// O timer, o cronômetro, o Pomodoro e os alarmes (issue 63; mod: TimerClock 60567, TimerState
// 60593, Alarm 60737, CheckAlarms 114131, CheckTimer 114214), no modelo com um relógio falso: as
// fases e os avisos do mod, o tempo certo sem painel aberto, os alarmes guardados com a
// repetição por dia da semana, a pílula pequena com o anel e o tempo e o tempo até o próximo.
#include "aplicativo/options_binding.h"
#include "aplicativo/timer_binding.h"
#include "apoio/teste.h"
#include "apoio/padroes_do_mod.h"
#include "armazenamento/profiles.h"
#include "armazenamento/settings_store.h"
#include "modelo/island_model.h"

#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
// Uma terça-feira.
const QDateTime kInicio(QDate(2026, 10, 6), QTime(6, 50));
} // namespace

class TesteTimer : public QObject {
    Q_OBJECT

    QTemporaryDir m_pasta;
    struct Ilha {
        SettingsStore opcoes;
        IslandModel modelo;
        TimerModel *timer = modelo.timer();
        QStringList sons;
        QList<bool> repetem; // de cada som: de novo até parar
        int parados = 0;
        explicit Ilha(const QString &arquivo) : opcoes(arquivo, padroesDoMod())
        {
            bindOptions(opcoes, modelo);
            bindTimer(opcoes, modelo);
            opcoes.setValue(QStringLiteral("islandNetwork"), 0);
            opcoes.setValue(QStringLiteral("islandVolume"), 0);
            QObject::connect(modelo.notifications(), &NotificationsModel::soundRequested, &modelo,
                             [this](const QString &som, bool repete) {
                                 sons << som;
                                 repetem << repete;
                             });
            QObject::connect(modelo.notifications(), &NotificationsModel::soundStopRequested, &modelo,
                             [this] { ++parados; });
            modelo.setNow(kInicio);
        }
        void em(double segundos) { modelo.setNow(kInicio.addMSecs(qint64(segundos * 1000))); }
        QString aviso() { return modelo.notifications()->banner().value(QStringLiteral("summary")).toString(); }
        QStringList botoes()
        {
            QStringList textos;
            for (const QVariant &b : modelo.notifications()->banner().value(QStringLiteral("actions")).toList())
                textos << b.toMap().value(QStringLiteral("text")).toString();
            return textos;
        }
        void fechaAviso() { modelo.notifications()->closeBanner(); }
    };
    QString arquivoNovo()
    {
        static int n = 0;
        return m_pasta.filePath(QStringLiteral("ilharc%1").arg(++n));
    }

private slots:
    // Mod 105915 e 42457: o item entra com islandTimer; o ícone com nenhum correndo.
    void oItemEntraComAOpcao()
    {
        Ilha ilha(arquivoNovo());
        QCOMPARE(ilha.modelo.items(), (QStringList{"clock"}));
        ilha.opcoes.setValue(QStringLiteral("islandTimer"), 1);
        QVERIFY(ilha.modelo.items().contains(QStringLiteral("timer")));
        QCOMPARE(ilha.timer->pillMode(), -1);
        ilha.modelo.clickItem(QStringLiteral("timer"), 0);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("timer"));
    }

    // Mod 60567 e 114265: o timer conta de quando começou, mesmo sem o painel; pausado, para;
    // no fim, o aviso "Acabou o tempo" com o som e volta a ficar pronto.
    void oTimerContaPausaEAcaba()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandTimer"), 1);
        ilha.timer->setPreset(1);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("timerLength")).toInt(), 60);
        ilha.timer->primary(TimerModel::Timer);
        QCOMPARE(ilha.timer->pillMode(), int(TimerModel::Timer));
        QCOMPARE(ilha.timer->pillText(), QStringLiteral("1:00"));
        QCOMPARE(ilha.timer->pillName(), QStringLiteral("Timer"));
        ilha.em(20.4);
        QCOMPARE(ilha.timer->pillText(), QStringLiteral("0:40"));
        ilha.timer->primary(TimerModel::Timer); // pausa
        ilha.em(100);
        QCOMPARE(ilha.timer->pillText(), QStringLiteral("0:40"));
        QVERIFY(ilha.timer->active(TimerModel::Timer));
        ilha.timer->primary(TimerModel::Timer); // continua
        ilha.em(139.5);
        QVERIFY(ilha.aviso().isEmpty());
        ilha.em(140.5);
        QCOMPARE(ilha.aviso(), QStringLiteral("Acabou o tempo"));
        QCOMPARE(ilha.sons, (QStringList{"dialog-information"}));
        QVERIFY(!ilha.timer->active(TimerModel::Timer));
        QCOMPARE(ilha.timer->pillMode(), -1);
    }

    // Mod 114246-114262: o Pomodoro passa de foco para pausa e volta, contando as rodadas, a
    // partir de quando a parte acabou; Cancelar zera tudo.
    void oPomodoroAlternaFocoEPausa()
    {
        Ilha ilha(arquivoNovo());
        ilha.timer->setLength(1, 25 * 60);
        ilha.timer->setLength(2, 5 * 60);
        ilha.timer->primary(TimerModel::Pomodoro);
        QCOMPARE(ilha.timer->modeName(TimerModel::Pomodoro), QStringLiteral("Foco"));
        ilha.em(25 * 60 + 3);
        QCOMPARE(ilha.aviso(), QStringLiteral("Hora da pausa"));
        QVERIFY(ilha.timer->onBreak());
        QCOMPARE(ilha.timer->rounds(), 1);
        QCOMPARE(ilha.timer->text(TimerModel::Pomodoro), QStringLiteral("4:57")); // desde o fim
        ilha.fechaAviso();
        ilha.em(30 * 60);
        QCOMPARE(ilha.aviso(), QStringLiteral("De volta ao foco"));
        QVERIFY(!ilha.timer->onBreak());
        QCOMPARE(ilha.timer->rounds(), 1);
        ilha.timer->secondary(TimerModel::Pomodoro);
        QVERIFY(!ilha.timer->active(TimerModel::Pomodoro));
        QCOMPARE(ilha.timer->rounds(), 0);
    }

    // Mod 60708: a pílula mostra o que acaba primeiro; o cronômetro só quando corre sozinho.
    void aPilulaMostraOQueAcabaPrimeiro()
    {
        Ilha ilha(arquivoNovo());
        ilha.timer->primary(TimerModel::Stopwatch);
        ilha.em(75);
        QCOMPARE(ilha.timer->pillMode(), int(TimerModel::Stopwatch));
        QCOMPARE(ilha.timer->pillText(), QStringLiteral("1:15"));
        ilha.timer->setPreset(5);
        ilha.timer->primary(TimerModel::Timer);
        QCOMPARE(ilha.timer->pillMode(), int(TimerModel::Timer));
        ilha.timer->primary(TimerModel::Pomodoro);
        QCOMPARE(ilha.timer->pillMode(), int(TimerModel::Timer));
        ilha.timer->secondary(TimerModel::Timer);
        QCOMPARE(ilha.timer->pillMode(), int(TimerModel::Pomodoro));
        QCOMPARE(ilha.timer->pillText(), QStringLiteral("25:00"));
    }

    // Mod 60751 e 60794: os alarmes ficam guardados, "minuto,ligado,som,dias,nome", e voltam
    // numa ilha nova (e de um backup restaurado); três números: todos os dias.
    void osAlarmesFicamGuardados()
    {
        const QString arquivo = arquivoNovo();
        {
            Ilha ilha(arquivo);
            ilha.timer->saveAlarm(-1, 7 * 60 + 30, true, TimerModel::kWeekdays, QStringLiteral("Acordar"));
            ilha.timer->saveAlarm(-1, 6 * 60, false, 0, QString());
            QCOMPARE(ilha.opcoes.value(QStringLiteral("alarms")).toString(),
                     QStringLiteral("360,1,0,0,\n450,1,1,62,Acordar\n"));
            QCOMPARE(ilha.timer->alarms().at(1).toMap().value(QStringLiteral("when")).toString(),
                     QStringLiteral("Acordar · Dias úteis"));
            QCOMPARE(ilha.timer->alarms().at(0).toMap().value(QStringLiteral("when")).toString(),
                     QStringLiteral("Uma vez · sem som"));
        }
        Ilha outra(arquivo);
        QCOMPARE(outra.timer->alarmList().size(), 2);
        QCOMPARE(outra.timer->alarmList().at(1).name, QStringLiteral("Acordar"));
        outra.opcoes.setValue(QStringLiteral("alarms"), QStringLiteral("480,1,1\n"));
        QCOMPARE(outra.timer->alarmList().size(), 1);
        QCOMPARE(outra.timer->alarmList().at(0).days, int(TimerModel::kEveryDay));
        // Guardados como os eventos: nem um perfil leva nem Redefinir apaga.
        QVERIFY(keptKeys().contains(QStringLiteral("alarms")));
        QVERIFY(keptKeys().contains(QStringLiteral("timerLength")));
    }

    // Mod 114131: um alarme toca no minuto dele, nos dias dele; o de uma vez desliga; a ilha
    // que começa no minuto não toca de novo.
    void osAlarmesTocamNosDiasDeles()
    {
        Ilha ilha(arquivoNovo());
        // Terça às 7:00, só nos fins de semana às 7:00, e uma vez às 6:55.
        ilha.timer->saveAlarm(-1, 7 * 60, true, 1 << 2, QStringLiteral("Terça"));
        ilha.timer->saveAlarm(-1, 7 * 60, true, TimerModel::kWeekends, QStringLiteral("Fim de semana"));
        ilha.timer->saveAlarm(-1, 6 * 60 + 55, false, 0, QString());
        ilha.em(5 * 60);
        QCOMPARE(ilha.aviso(), QStringLiteral("Alarme"));
        QVERIFY(ilha.sons.isEmpty()); // sem som
        QVERIFY(!ilha.timer->alarmList().at(0).on);
        QVERIFY(ilha.opcoes.value(QStringLiteral("alarms")).toString().startsWith(QStringLiteral("415,0,")));
        ilha.fechaAviso();
        ilha.em(10 * 60);
        QCOMPARE(ilha.aviso(), QStringLiteral("Terça"));
        QCOMPARE(ilha.sons, (QStringList{"alarm-clock-elapsed"}));
        ilha.fechaAviso();
        ilha.em(10 * 60 + 30);
        QVERIFY(ilha.aviso().isEmpty());
        // Mod 114104: começando às 7:00, não toca as 7:00.
        Ilha nova(arquivoNovo());
        nova.timer->saveAlarm(-1, 6 * 60 + 50, true, TimerModel::kEveryDay, QString());
        nova.em(30);
        QVERIFY(nova.aviso().isEmpty());
    }

    // Mod 60881: os minutos até o próximo, pelos dias dele.
    void osMinutosAteOAlarme()
    {
        TimerModel::Alarm sabado{7 * 60, true, true, 1 << 6, QString()};
        QCOMPARE(TimerModel::minutesUntil(sabado, kInicio), 4 * 24 * 60 + 10);
        TimerModel::Alarm todoDia{6 * 60 + 50, true, true, TimerModel::kEveryDay, QString()};
        QCOMPARE(TimerModel::minutesUntil(todoDia, kInicio), 24 * 60);
    }

    // Mod 102138-102193 e 118550: o tempo até o próximo conta também até um alarme ligado e
    // até o fim do timer (sem o item do timer na pílula), e o clique abre o painel na aba.
    void oTempoAteOProximoContaAlarmesETimer()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandCountdown"), 1);
        ilha.timer->saveAlarm(-1, 8 * 60, true, TimerModel::kEveryDay, QStringLiteral("Remédio"));
        QCOMPARE(ilha.modelo.countdownTitle(), QStringLiteral("Remédio"));
        QCOMPARE(ilha.modelo.countdownText(), QStringLiteral("em 1 h 10 min"));
        ilha.modelo.clickItem(QStringLiteral("countdown"), 0);
        QCOMPARE(ilha.modelo.openPanel(), QStringLiteral("timer"));
        QCOMPARE(ilha.timer->tab(), int(TimerModel::AlarmsTab));
        ilha.modelo.closePanel();
        ilha.timer->setPreset(25);
        ilha.timer->primary(TimerModel::Timer);
        QCOMPARE(ilha.modelo.countdownTitle(), QStringLiteral("Timer"));
        QCOMPARE(ilha.modelo.countdownText(), QStringLiteral("em 25 min"));
        ilha.modelo.clickItem(QStringLiteral("countdown"), 0);
        QCOMPARE(ilha.timer->tab(), int(TimerModel::TimerTab));
        ilha.modelo.closePanel();
        // Com o item do timer na pílula, ele já mostra o timer; sem islandCountdownAlarms, nada.
        ilha.opcoes.setValue(QStringLiteral("islandTimer"), 1);
        QCOMPARE(ilha.modelo.countdownTitle(), QStringLiteral("Remédio"));
        ilha.opcoes.setValue(QStringLiteral("islandCountdownAlarms"), 0);
        QVERIFY(ilha.modelo.countdownText().isEmpty());
    }

    // Mod 60623: as durações do timer, do foco e da pausa ficam guardadas, cada uma, juntas.
    void asDuracoesFicamGuardadas()
    {
        const QString arquivo = arquivoNovo();
        {
            Ilha ilha(arquivo);
            ilha.timer->setLength(1, 600);
            ilha.timer->setLength(2, 120);
            ilha.timer->setLength(0, 90);
            QCOMPARE(ilha.timer->focusLength(), 600);
            QCOMPARE(ilha.timer->breakLength(), 120);
            QCOMPARE(ilha.timer->timerLength(), 90);
            ilha.timer->saveLengths();
        }
        Ilha outra(arquivo);
        QCOMPARE(outra.timer->focusLength(), 600);
        QCOMPARE(outra.timer->breakLength(), 120);
        QCOMPARE(outra.timer->timerLength(), 90);
    }

    // Mod 99029-99032 e 60747: os alarmes e as durações vão no backup e voltam com ele.
    void osAlarmesVoltamComOBackup()
    {
        Ilha ilha(arquivoNovo());
        Profiles perfis(&ilha.opcoes, profileKeys(), resetKeys());
        ilha.timer->saveAlarm(-1, 8 * 60, true, TimerModel::kWeekdays, QStringLiteral("Remédio"));
        ilha.timer->setLength(1, 600);
        ilha.timer->saveLengths();
        const QString backup = perfis.backupText();
        ilha.timer->removeAlarm(0);
        ilha.timer->setLength(1, 300);
        ilha.timer->saveLengths();
        QVERIFY(ilha.timer->alarmList().isEmpty());
        QVERIFY(perfis.restoreBackup(backup));
        QCOMPARE(ilha.timer->alarmList().size(), 1);
        QCOMPARE(ilha.timer->alarmList().at(0).name, QStringLiteral("Remédio"));
        QCOMPARE(ilha.timer->focusLength(), 600);
    }

    // Mod 114143-114167: um minuto pulado (a ilha ocupada) ainda toca; depois de uma suspensão
    // longa, o de uma vez só que passou desliga sem tocar.
    void umMinutoPuladoAindaTocaEOPerdidoDesliga()
    {
        Ilha ilha(arquivoNovo());
        ilha.timer->saveAlarm(-1, 6 * 60 + 52, true, TimerModel::kEveryDay, QStringLiteral("Pulado"));
        ilha.timer->saveAlarm(-1, 7 * 60, true, 0, QStringLiteral("Perdido"));
        ilha.em(3 * 60); // 6:53: o 6:52 ficou para trás sem ser olhado
        QCOMPARE(ilha.aviso(), QStringLiteral("Pulado"));
        ilha.fechaAviso();
        ilha.em(4 * 3600); // 10:50: mais de 90 minutos depois das 7:00
        QVERIFY(ilha.aviso().isEmpty());
        QVERIFY(!ilha.timer->alarmList().at(1).on);
    }

    // Mod 102170-102187: o Pomodoro também, cada um com a sua opção.
    void oTempoAteOProximoContaOPomodoroComASuaOpcao()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandCountdown"), 1);
        ilha.timer->primary(TimerModel::Pomodoro);
        QCOMPARE(ilha.modelo.countdownTitle(), QStringLiteral("Foco"));
        QCOMPARE(ilha.modelo.countdownText(), QStringLiteral("em 25 min"));
        ilha.modelo.clickItem(QStringLiteral("countdown"), 0);
        QCOMPARE(ilha.timer->tab(), int(TimerModel::PomodoroTab));
        ilha.modelo.closePanel();
        ilha.opcoes.setValue(QStringLiteral("islandCountdownPomodoro"), 0);
        QVERIFY(ilha.modelo.countdownText().isEmpty());
        ilha.timer->setPreset(10);
        ilha.timer->primary(TimerModel::Timer);
        QCOMPARE(ilha.modelo.countdownTitle(), QStringLiteral("Timer"));
        ilha.opcoes.setValue(QStringLiteral("islandCountdownTimer"), 0);
        QVERIFY(ilha.modelo.countdownText().isEmpty());
    }

    // Mod 60558: um só para todas as ilhas; o fim avisa uma vez, na principal.
    void asOutrasTelasUsamOTimerDaPrincipal()
    {
        Ilha principal(arquivoNovo());
        IslandModel outra;
        outra.shareTimer(principal.timer);
        QSignalSpy tocou(principal.timer, &TimerModel::rang);
        principal.timer->setPreset(1);
        principal.timer->primary(TimerModel::Timer);
        QCOMPARE(outra.timer()->pillText(), QStringLiteral("1:00"));
        outra.setNow(kInicio.addSecs(61));
        principal.em(61);
        QCOMPARE(tocou.count(), 1);
        QCOMPARE(principal.aviso(), QStringLiteral("Acabou o tempo"));
        QVERIFY(outra.notifications()->banner().isEmpty());
    }

    // Mod 103237 e 103274: minimizada com um timer correndo, a linha vira a pílula pequena
    // com o tempo; com islandHideClock escondida sozinha, a hora e o tempo; sem islandTimerLine,
    // a linha.
    void aLinhaMinimizadaMostraOTimer()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandTimer"), 1);
        ilha.timer->setPreset(5);
        ilha.modelo.toggleMinimized();
        QVERIFY(!ilha.modelo.hiddenClock());
        ilha.timer->primary(TimerModel::Timer);
        QVERIFY(ilha.modelo.timerLine());
        QVERIFY(ilha.modelo.hiddenClock());
        QCOMPARE(ilha.modelo.hiddenPillText(), QStringLiteral("5:00"));
        QSignalSpy texto(&ilha.modelo, &IslandModel::hiddenPillTextChanged);
        ilha.em(1);
        QCOMPARE(ilha.modelo.hiddenPillText(), QStringLiteral("4:59"));
        QCOMPARE(texto.count(), 1);
        ilha.opcoes.setValue(QStringLiteral("islandTimerLine"), 0);
        QVERIFY(!ilha.modelo.hiddenClock());
        ilha.opcoes.setValue(QStringLiteral("islandTimerLine"), 1);
        ilha.modelo.toggleMinimized();
        QVERIFY(!ilha.modelo.timerLine());
    }

    // Issue 93. Mod 114181-114190 e 114204: o som do alarme de novo até o Parar, por um minuto no
    // máximo; o Parar fecha o aviso e para o som; fechado de outro jeito, para também (108192).
    void oSomDoAlarmeRepeteAteOParar()
    {
        Ilha ilha(arquivoNovo());
        ilha.timer->saveAlarm(-1, 6 * 60 + 51, true, TimerModel::kEveryDay, QString());
        ilha.em(60);
        QCOMPARE(ilha.aviso(), QStringLiteral("Alarme"));
        QCOMPARE(ilha.botoes(), (QStringList{"Parar"}));
        QCOMPARE(ilha.sons, (QStringList{"alarm-clock-elapsed"}));
        QCOMPARE(ilha.repetem, (QList<bool>{true}));
        ilha.modelo.notifications()->advance(59);
        QCOMPARE(ilha.parados, 0);
        ilha.modelo.notifications()->advance(1.5);
        QCOMPARE(ilha.parados, 1); // um minuto: para sozinho, o aviso fica
        QCOMPARE(ilha.aviso(), QStringLiteral("Alarme"));
        ilha.modelo.notifications()->pressBannerAction(0);
        QVERIFY(ilha.aviso().isEmpty());
        QCOMPARE(ilha.parados, 1); // já parado

        // De novo no dia seguinte, agora parado pelo Parar e, depois, pelo "x".
        ilha.em(24 * 3600 + 60);
        QCOMPARE(ilha.aviso(), QStringLiteral("Alarme"));
        ilha.modelo.notifications()->pressBannerAction(0);
        QVERIFY(ilha.aviso().isEmpty());
        QCOMPARE(ilha.parados, 2);
        ilha.em(2 * 24 * 3600 + 60);
        ilha.fechaAviso();
        QCOMPARE(ilha.parados, 3);
        // O som do fim do timer toca uma vez só.
        ilha.timer->setPreset(1);
        ilha.timer->primary(TimerModel::Timer);
        ilha.em(2 * 24 * 3600 + 121);
        QCOMPARE(ilha.repetem.last(), false);
    }

    // Mod 114243-114270 e 114300-114307: o fim do timer com Repetir e Parar; o do Pomodoro com
    // Parar e OK. Repetir começa o timer de novo; Parar no Pomodoro zera tudo; OK só fecha.
    void osBotoesDoFimDoTimerEDoPomodoro()
    {
        Ilha ilha(arquivoNovo());
        ilha.timer->setPreset(1);
        ilha.timer->primary(TimerModel::Timer);
        ilha.em(61);
        QCOMPARE(ilha.aviso(), QStringLiteral("Acabou o tempo"));
        QCOMPARE(ilha.botoes(), (QStringList{"Repetir", "Parar"}));
        ilha.modelo.notifications()->pressBannerAction(0);
        QVERIFY(ilha.aviso().isEmpty());
        QVERIFY(ilha.timer->running(TimerModel::Timer));
        QCOMPARE(ilha.timer->text(TimerModel::Timer), QStringLiteral("1:00"));
        ilha.em(122);
        ilha.modelo.notifications()->pressBannerAction(1); // Parar: só fecha
        QVERIFY(ilha.aviso().isEmpty());
        QVERIFY(!ilha.timer->active(TimerModel::Timer));

        ilha.timer->setLength(1, 60);
        ilha.timer->primary(TimerModel::Pomodoro);
        ilha.em(183);
        QCOMPARE(ilha.aviso(), QStringLiteral("Hora da pausa"));
        QCOMPARE(ilha.botoes(), (QStringList{"Parar", "OK"}));
        ilha.modelo.notifications()->pressBannerAction(1); // OK: a pausa continua
        QVERIFY(ilha.timer->running(TimerModel::Pomodoro));
        QVERIFY(ilha.timer->onBreak());
        ilha.em(183 + 5 * 60);
        QCOMPARE(ilha.aviso(), QStringLiteral("De volta ao foco"));
        ilha.modelo.notifications()->pressBannerAction(0); // Parar
        QVERIFY(!ilha.timer->active(TimerModel::Pomodoro));
        QVERIFY(!ilha.timer->onBreak());
        QCOMPARE(ilha.timer->rounds(), 0);
    }

    // Mod 60708, 105919-105925 e 114230-114280: dois acabando no mesmo segundo, a pílula mostra os
    // dois, cada um na sua vaga; no fim, um aviso para cada um, na fila, e um som só.
    void doisAcabandoNoMesmoSegundo()
    {
        Ilha ilha(arquivoNovo());
        ilha.timer->setPreset(1);
        ilha.timer->setLength(1, 60);
        ilha.timer->primary(TimerModel::Timer);
        ilha.timer->primary(TimerModel::Pomodoro);
        const QVariantList pilula = ilha.timer->pill();
        QCOMPARE(pilula.size(), 2);
        QCOMPARE(pilula.at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Timer"));
        QCOMPARE(pilula.at(1).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Foco"));
        QCOMPARE(pilula.at(1).toMap().value(QStringLiteral("text")).toString(), QStringLiteral("1:00"));
        ilha.em(60.5);
        QCOMPARE(ilha.sons, (QStringList{"dialog-information"}));
        QCOMPARE(ilha.aviso(), QStringLiteral("Acabou o tempo"));
        ilha.fechaAviso();
        QCOMPARE(ilha.aviso(), QStringLiteral("Hora da pausa"));
    }

    // Mod 3514 (NowSeconds, um contador) e 114136 (os alarmes na hora local): um salto da hora
    // do sistema não leva o timer junto; o alarme segue a hora nova.
    void umSaltoDaHoraNaoLevaOTimer()
    {
        Ilha ilha(arquivoNovo());
        ilha.timer->saveAlarm(-1, 7 * 60 + 50, true, TimerModel::kEveryDay, QStringLiteral("Depois do salto"));
        ilha.modelo.setNow(kInicio, 1000);
        ilha.timer->primary(TimerModel::Timer); // 5 min
        ilha.modelo.setNow(kInicio.addSecs(3600 + 10), 1010); // a hora pulou uma hora
        QCOMPARE(ilha.timer->text(TimerModel::Timer), QStringLiteral("4:50"));
        QVERIFY(ilha.timer->running(TimerModel::Timer));
        QCOMPARE(ilha.aviso(), QStringLiteral("Depois do salto"));
        ilha.fechaAviso();
        ilha.modelo.setNow(kInicio.addSecs(-3600), 1300); // e voltou
        QCOMPARE(ilha.aviso(), QStringLiteral("Acabou o tempo"));
    }

    // Mod 60558-60560 e 114099-114100: o que corre passa pela volta da ilha (o idioma mudou):
    // os três relógios, a pausa do Pomodoro com as rodadas e o último minuto dos alarmes.
    void oQueCorrePassaPelaVoltaDaIlha()
    {
        QString estado;
        {
            Ilha ilha(arquivoNovo());
            ilha.modelo.setNow(kInicio, 500);
            ilha.timer->setLength(1, 60);
            ilha.timer->primary(TimerModel::Pomodoro);
            ilha.modelo.setNow(kInicio.addSecs(61), 561);
            ilha.timer->setPreset(5);
            ilha.timer->primary(TimerModel::Timer);
            ilha.timer->primary(TimerModel::Stopwatch);
            ilha.modelo.setNow(kInicio.addSecs(136), 636);
            ilha.timer->primary(TimerModel::Stopwatch); // pausado em 1:15
            QVERIFY(ilha.timer->onBreak());
            estado = ilha.timer->stateText();
        }
        // A ilha nova: a primeira olhada (6:53) só anota o minuto; o de antes (6:52) volta.
        TimerModel nova;
        QSignalSpy tocou(&nova, &TimerModel::rang);
        nova.setAlarmsText(QStringLiteral("413,1,1,127,Na volta\n"));
        nova.setLengths(5 * 60, 60, 5 * 60);
        nova.setNow(kInicio.addSecs(190), 690);
        QCOMPARE(tocou.count(), 0);
        nova.restoreState(estado);
        nova.setNow(kInicio.addSecs(191), 691);
        QCOMPARE(nova.text(TimerModel::Timer), QStringLiteral("2:50"));
        QCOMPARE(nova.text(TimerModel::Stopwatch), QStringLiteral("1:15"));
        QVERIFY(!nova.running(TimerModel::Stopwatch));
        QVERIFY(nova.onBreak());
        QCOMPARE(nova.rounds(), 1);
        QCOMPARE(nova.text(TimerModel::Pomodoro), QStringLiteral("2:49"));
        QCOMPARE(tocou.count(), 1); // o minuto da volta ainda toca
        // Um texto que não é o de um estado não muda nada.
        nova.restoreState(QStringLiteral("lixo"));
        QVERIFY(nova.running(TimerModel::Timer));
    }

    // Mod 61014-61018, 61138, 61260 e 61525: os passos da roda valem na hora, mas só ficam
    // guardados ao fechar o painel (não um por passo); os atalhos, na hora. Guardar um alarme
    // não desfaz uma duração ainda por guardar.
    void asDuracoesFicamGuardadasAoFecharOPainel()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandTimer"), 1);
        ilha.modelo.clickItem(QStringLiteral("timer"), 0);
        ilha.timer->setLength(0, 4 * 60);
        ilha.timer->setLength(1, 20 * 60);
        QCOMPARE(ilha.timer->timerLength(), 4 * 60);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("timerLength")).toInt(), 5 * 60);
        ilha.timer->saveAlarm(-1, 8 * 60, true, TimerModel::kEveryDay, QString());
        QCOMPARE(ilha.timer->timerLength(), 4 * 60);
        QCOMPARE(ilha.timer->focusLength(), 20 * 60);
        ilha.modelo.closePanel();
        QCOMPARE(ilha.opcoes.value(QStringLiteral("timerLength")).toInt(), 4 * 60);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("pomodoroFocus")).toInt(), 20 * 60);
        ilha.timer->setPreset(10);
        QCOMPARE(ilha.opcoes.value(QStringLiteral("timerLength")).toInt(), 10 * 60);
    }

    // Mod 60942-60955, 61171-61209, 62255-62321 e 118524-118531: o tempo na pílula abre as Live
    // Activities, o que acaba primeiro antes e o cronômetro por último, com o próximo alarme;
    // atrás delas, a aba do clicado; "Mostrar tudo" mostra o painel; o ícone, o painel todo.
    void oTempoNaPilulaAbreAsLiveActivities()
    {
        Ilha ilha(arquivoNovo());
        ilha.opcoes.setValue(QStringLiteral("islandTimer"), 1);
        ilha.timer->saveAlarm(-1, 7 * 60 + 30, true, TimerModel::kEveryDay, QStringLiteral("Café"));
        ilha.modelo.clickItem(QStringLiteral("timer"), 0); // o ícone
        QVERIFY(!ilha.timer->activity());
        ilha.modelo.closePanel();
        ilha.timer->primary(TimerModel::Stopwatch);
        ilha.timer->primary(TimerModel::Pomodoro); // 25 min
        ilha.timer->setPreset(5);
        ilha.timer->primary(TimerModel::Timer);
        ilha.timer->setTab(TimerModel::PomodoroTab); // a pílula escolhe a vaga clicada
        ilha.modelo.clickItem(QStringLiteral("timer"), 0);
        QVERIFY(ilha.timer->activity());
        QCOMPARE(ilha.timer->tab(), int(TimerModel::TimerTab)); // o Pomodoro não está na pílula
        QList<int> ordem;
        for (const QVariant &m : ilha.timer->activityModes())
            ordem << m.toMap().value(QStringLiteral("mode")).toInt();
        QCOMPARE(ordem, (QList<int>{TimerModel::Timer, TimerModel::Pomodoro, TimerModel::Stopwatch}));
        QCOMPARE(ilha.timer->nextAlarm().value(QStringLiteral("title")).toString(), QStringLiteral("Café"));
        QCOMPARE(ilha.timer->nextAlarm().value(QStringLiteral("text")).toString(), QStringLiteral("07:30 · em 40 min"));
        ilha.timer->showAll();
        QVERIFY(!ilha.timer->activity());
        ilha.modelo.closePanel();
        ilha.timer->setTab(TimerModel::TimerTab);
        ilha.modelo.clickItem(QStringLiteral("timer"), 0);
        QVERIFY(ilha.timer->activity());
        // Cancelados todos, o painel todo (o painel fecha pela superfície).
        for (int mode : {TimerModel::Timer, TimerModel::Pomodoro, TimerModel::Stopwatch})
            ilha.timer->secondary(mode);
        QVERIFY(!ilha.timer->activity());
        QVERIFY(ilha.timer->activityModes().isEmpty());
    }
};

ILHA_TEST_MAIN(TesteTimer)
#include "teste_timer.moc"
