// As agendas .ics do usuário, só para leitura, cada uma em sua cor (mod: AgendaEvent e
// LoadAgendas, linhas 35213 a 35817). Um link https (ou webcal) é baixado no máximo a cada
// 15 minutos, 10 depois de uma falha; um arquivo é lido de novo a cada atualização.
// As repetições valem do começo do ano passado ao fim do ano que vem.
#pragma once

#include "modelo/calendar_entry.h"

#include <QHash>
#include <QObject>
#include <QTimeZone>

class QNetworkAccessManager;

class Agendas : public QObject {
    Q_OBJECT
public:
    struct Agenda {
        QString source; // link ou caminho de arquivo
        QColor color;
        bool operator==(const Agenda &) const = default;
    };
    enum Status { Reading, NotIcs, Unreadable, Read };
    struct Row {
        QString source;
        QColor color;
        QString name;
        Status status = Reading;
        int count = 0;
    };
    enum AddError { NoError, NotHttps, AlreadyAdded, TooMany };

    explicit Agendas(const QTimeZone &zone = QTimeZone::systemTimeZone(), QObject *parent = nullptr);

    void setAgendas(const QList<Agenda> &agendas);
    QList<Agenda> agendas() const { return m_agendas; }
    // Lê o que já passou do tempo; `now` decide a espera dos links.
    void refresh(const QDateTime &now);

    // Há um link sendo baixado.
    bool busy() const { return m_pending > 0; }
    QList<Row> rows() const;
    CalendarEntries entries() const;

    // O valor "agendas" do mod: uma por linha, "u", a cor em RRGGBB e o endereço.
    static QString format(const QList<Agenda> &agendas);
    static QList<Agenda> parse(const QString &text);
    static AddError addError(const QString &source, const QList<Agenda> &agendas);
    // A cor seguinte da paleta do mod, na ordem em que as agendas entram.
    static QColor nextColor(const QList<Agenda> &agendas);

signals:
    void changed();

private:
    struct Fetched {
        Status status = Reading;
        QString name;
        CalendarEntries entries;
        QDateTime readAt; // a hora da última consulta, do relógio da ilha
    };
    // O texto lido, ou nada se a leitura falhou.
    void store(const QString &source, const QByteArray *ics, const QDateTime &now);

    QTimeZone m_zone;
    QList<Agenda> m_agendas;
    QHash<QString, Fetched> m_fetched;
    QNetworkAccessManager *m_network;
    int m_pending = 0;
};
