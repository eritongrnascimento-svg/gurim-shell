// Os pendrives da ilha (islandUsbDrives e islandUsbNotify; mod: RemovableDrive, DriveJob e
// DrivesPanel, 59600-60238, e Island::ListDrives, 111643): a lista do painel aberto pelo ícone da
// pílula, cada pendrive com "Abrir" e "Ejetar" e como o ejetar foi; o que sai da lista depois de
// ejetado fica por alguns segundos dizendo que pode ser removido; e o aviso de um que chega. Quem
// fala com o sistema é o aplicativo (sinais openRequested e ejectRequested, e ejectDone quando
// acaba): a lista vem de quem a lê (drives_binding.h).
#pragma once

#include "drives_state.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QVariantList>

class DrivesModel : public QObject {
    Q_OBJECT
    // As linhas do painel: os pendrives e, depois, os ejetados que já saíram; cada uma {key, name,
    // size, state, stateText, gone}. `state`: "", "ejecting", "removable" ou "inuse".
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    // Quantos há agora (o ícone da pílula só existe com algum, mod 105798).
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    using QObject::QObject;

    // Quanto tempo um ejetado que já saiu fica na lista (mod: kGoneMs, 60004).
    static constexpr double kGoneSeconds = 4;
    enum class State { None, Ejecting, Removable, InUse };

    // O nome como o gerenciador de arquivos o mostra: o rótulo, ou "Unidade USB", e o dispositivo
    // (mod: DriveName, 59649, com a letra).
    static QString name(const DriveInfo &drive);
    static QString sizeText(qulonglong size);

    // Os pendrives agora: um ejetado que sumiu fica na lista por kGoneSeconds (a lista fecha
    // depois dele, se era o último); os demais esquecem como o ejetar foi (mod: SetDrives, 59876).
    void setDrives(const QList<DriveInfo> &drives);
    // O painel abrindo ou fechando: a lista começa sem os ejetados antigos (mod: OnOpen, 59931).
    void setOpen(bool open);
    bool isOpen() const { return m_open; }
    // Um chegou (mod: o IslandToast do DrivesThreadProc, 59677): com islandUsbNotify, o aviso.
    void setNotify(bool on) { m_notify = on; }
    void arrived(const DriveInfo &drive);

    QVariantList rows() const;
    int count() const { return int(m_drives.size()); }
    // Algo na lista além do "Nenhum pendrive".
    bool hasRows() const { return !m_drives.isEmpty() || !m_gone.isEmpty(); }

    // Abrir fecha o painel e pede o pendrive aberto (mod: OnMouseUp, 59983).
    Q_INVOKABLE void open(const QString &key);
    // Um ejetar de cada vez (mod: StartEject, 60012).
    Q_INVOKABLE void eject(const QString &key);
    // O ejetar acabou (mod: OnAppMessage, 60122): pode remover, ou está em uso.
    void ejectDone(const QString &key, bool removable);
    // O tempo da lista dos ejetados (mod: OnTimer, 59940).
    void advance(double seconds);

signals:
    void changed();
    void openRequested(const QString &key);
    void ejectRequested(const QString &key);
    void closeRequested();
    // Para o aviso na pílula: o título, o texto e o pendrive que o clique abre.
    void noticeRequested(const QString &title, const QString &text, const QString &key);

private:
    State state(const QString &key) const { return m_states.value(key, State::None); }
    bool present(const QString &key) const;
    void addGone(const DriveInfo &drive);

    QList<DriveInfo> m_drives;
    // Ejetados que já saíram, ainda mostrados (mod: m_gone).
    QList<DriveInfo> m_gone;
    QHash<QString, State> m_states;
    // O ejetar em curso, e o pendrive dele (que pode sair antes de a resposta chegar).
    QString m_ejecting;
    DriveInfo m_ejectingDrive;
    double m_goneLeft = 0;
    bool m_open = false;
    bool m_notify = true;
};
