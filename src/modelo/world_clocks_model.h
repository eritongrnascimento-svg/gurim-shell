// Os relógios de outras cidades (islandWorldClocks e islandWorldClocksInClock; mod: WorldClock,
// ReadWorldClocks e WorldClocksTipText, 60305-60438, o item na pílula, 105813, e as dicas, 110746).
// No mod são os relógios adicionais do Windows (até dois, lidos do registro, 60384, e relidos quando
// a chave muda, WM_APP_WORLD_CLOCKS, 60341-60376). Aqui são os do relógio digital do Plasma
// (selectedTimeZones, no arquivo dele, só lido e vigiado); o nome é a cidade do fuso, como o mod usa o
// nome do fuso sem DisplayName (60410), porque o Plasma não guarda nome próprio.
// shortcut: sem relógio digital no painel (ou sem fusos escolhidos nele) a ilha usa a lista dela
// (worldClockZones, com nome e fuso pelo QTimeZone, a base do sistema, sem rede); trocar se o Plasma
// ganhar uma lista de relógios adicionais própria. A hora de cada um vem da hora que a ilha recebe
// (setNow): nunca da hora real.
#pragma once

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QLocale>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

class WorldClocksModel : public QObject {
    Q_OBJECT
    // Cada relógio à mostra: {name, time ("20:01"), days (-1, 0 ou 1: o dia dele em relação ao daqui),
    // text (a hora com " +1" ou " −1")}.
    Q_PROPERTY(QVariantList clocks READ clocks NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)
    // O que o item na pílula mostra e o que ele tem de dica (mod 110751): uma linha por relógio.
    Q_PROPERTY(QString itemTip READ itemTip NOTIFY changed)
    // A dica do relógio da pílula, com "Relógios mundiais dentro do relógio" (mod 110746): só com
    // as duas opções ligadas, como HasItemTip (15152).
    Q_PROPERTY(QString clockTip READ clockTip NOTIFY changed)
    Q_PROPERTY(bool wanted READ wanted NOTIFY changed)
    Q_PROPERTY(bool inClock READ inClock NOTIFY changed)
    // A lista guardada (o editor): {id (o fuso), name (o escolhido, "" sem), text (o que a ilha escreve)}.
    Q_PROPERTY(QVariantList zones READ zones NOTIFY changed)
    Q_PROPERTY(bool canAdd READ canAdd NOTIFY changed)
    // Os relógios vêm do relógio digital do Plasma: o editor só os mostra.
    Q_PROPERTY(bool fromPlasma READ fromPlasma NOTIFY changed)
    // O editor aberto no painel do calendário (o clique no item, no lugar do que o mod faz: abrir
    // onde o Windows os adiciona, 118545).
    Q_PROPERTY(bool editing READ editing WRITE setEditing NOTIFY editingChanged)
    Q_PROPERTY(int maxNameLength READ maxNameLength CONSTANT)
    Q_PROPERTY(int maxClocks READ maxClocks CONSTANT)

public:
    using QObject::QObject;

    // O mesmo limite dos relógios adicionais do Windows (mod: as chaves 1 e 2, 60384).
    static constexpr int kMax = 2;
    // O nome do mod cabe em 64 caracteres, com o zero (60393).
    static constexpr int kMaxName = 63;

    void setOptions(bool wanted, bool inClock);
    // A formatação da hora (islandClockFormat) e a língua dos nomes.
    void setClockFormat(int format, const QLocale &locale);
    // A hora daqui: a de cada fuso sai dela.
    void setNow(const QDateTime &now);
    // A lista guardada: uma linha por relógio, "fuso" e, se escolhido, "\tnome".
    void setStored(const QString &text);
    QString stored() const;
    // O arquivo do relógio do Plasma, lido (nunca escrito) agora e a cada vez que muda. Sem chamar, a
    // ilha não o lê.
    void setPlasmaFile(const QString &path);
    static QString defaultPlasmaFile();

    QVariantList clocks() const;
    int count() const { return m_shown.size(); }
    QString itemTip() const;
    QString clockTip() const;
    bool wanted() const { return m_wanted; }
    bool inClock() const { return m_inClock; }
    QVariantList zones() const;
    bool canAdd() const { return m_plasma.isEmpty() && m_zones.size() < kMax; }
    bool fromPlasma() const { return !m_plasma.isEmpty(); }
    bool editing() const { return m_editing; }
    void setEditing(bool on);
    int maxNameLength() const { return kMaxName; }
    int maxClocks() const { return kMax; }

    // O nome de um fuso sem nome escolhido: a cidade ("America/Sao_Paulo" é "Sao Paulo").
    static QString cityOf(const QString &id);
    // Os fusos que combinam com o texto (a cidade, o lugar ou o id), até `limit`: {id, text}.
    Q_INVOKABLE QVariantList search(const QString &text, int limit = 8) const;
    // Acrescenta um relógio no fim; falso com o fuso desconhecido, repetido ou a lista cheia.
    Q_INVOKABLE bool add(const QString &id, const QString &name = QString());
    Q_INVOKABLE void remove(int index);
    // Os fusos escolhidos no relógio digital do Plasma (até kMax), sem o "Local".
    QStringList plasmaZones() const { return m_plasma; }

signals:
    void changed();
    void editingChanged();
    // A lista mudou por um pedido do usuário: o aplicativo a grava.
    void storedChanged(const QString &text);

private:
    struct Zone {
        QString id;
        QString name;
    };
    struct Shown {
        QString name;
        QString time;
        int days = 0;
        bool operator==(const Shown &other) const = default;
    };
    void recompute();
    // Os que valem: os do Plasma, se há; senão a lista da ilha.
    QList<Zone> active() const;
    void reloadPlasma();
    static QString mark(int days);

    QList<Zone> m_zones;
    QList<Shown> m_shown;
    QDateTime m_now;
    QLocale m_locale;
    int m_format = 0;
    bool m_wanted = false;
    bool m_inClock = false;
    bool m_editing = false;
    QString m_plasmaFile;
    QStringList m_plasma;
    QFileSystemWatcher *m_watcher = nullptr;
};
