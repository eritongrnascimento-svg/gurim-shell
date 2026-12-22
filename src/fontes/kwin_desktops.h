// As áreas de trabalho virtuais pelo KWin (org.kde.KWin, /VirtualDesktopManager, interface
// org.kde.KWin.VirtualDesktopManager): a lista (`desktops`, a(iss)), a atual (`current`, o ID) e os
// sinais de quando algo muda, no lugar do relógio do registro que o mod vigia (DesktopsJob,
// 65646). Trocar é escrever `current` (mod: StepVirtualDesktop, 65698, e SwitchVirtualDesktop, 65734, que apertam Ctrl+Win+setas),
// renomear é setDesktopName (mod: DesktopRenameRequest, 65852, o serviço do Windows que só existe
// no 24H2), criar e fechar são createDesktop e removeDesktop (mod: Ctrl+Win+D e Ctrl+Win+F4,
// 66012-66030, que no Windows só fecham a atual; o KWin fecha a que se pede, sem ir até ela e
// voltar), e a visão de tarefas é a Visão geral do KWin (mod: Win+Tab, 66030). Quem pede o
// barramento é quem constrói: o aplicativo passa o da sessão; os testes, um barramento privado com
// um KWin simulado, e nenhuma área de verdade é trocada, renomeada nem fechada. Sem o KWin no
// barramento, não está disponível (decisão 0002).
#pragma once

#include "modelo/desktops_state.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QObject>
#include <QSet>

// Uma área como o KWin a manda (a(iss), o XML do KWin): a posição (a contar de 0, a ordem das
// áreas), o ID e o nome.
struct KwinDesktopData {
    int position = 0;
    QString id;
    QString name;
};
Q_DECLARE_METATYPE(KwinDesktopData)
Q_DECLARE_METATYPE(QList<KwinDesktopData>)

inline QDBusArgument &operator<<(QDBusArgument &argument, const KwinDesktopData &data)
{
    argument.beginStructure();
    argument << data.position << data.id << data.name;
    argument.endStructure();
    return argument;
}
inline const QDBusArgument &operator>>(const QDBusArgument &argument, KwinDesktopData &data)
{
    argument.beginStructure();
    argument >> data.position >> data.id >> data.name;
    argument.endStructure();
    return argument;
}

class KwinDesktops : public QObject {
    Q_OBJECT
public:
    explicit KwinDesktops(const QDBusConnection &bus, QObject *parent = nullptr);

    // O KWin está no barramento (e, lendo, respondeu à última leitura).
    bool available() const { return m_state.available; }
    DesktopsState state() const { return m_state; }

    // Lê só enquanto alguém quer (mod: UpdateDesktopsWatch, 110948: o vigia roda com islandDesktops
    // ou com os avisos de estado e islandNoticeDesktop em alguma ilha, e sem ninguém a lista esvazia
    // e o aviso recomeça só anotando): `state()` fica sem áreas.
    void setWanted(QObject *client, bool wanted);
    bool watching() const { return !m_clients.isEmpty(); }

    // Vai à área (mod: SwitchVirtualDesktop, 65734).
    void switchTo(const QString &id);
    // Uma área nova no fim, sem nome (mod: Ctrl+Win+D, 66028).
    void create();
    // Fecha a área; as janelas dela vão para a ao lado (mod: Ctrl+Win+F4, 66023).
    void remove(const QString &id);
    // Dá o nome; "" volta ao padrão (mod: AskDesktopService, 65862-65892).
    void rename(const QString &id, const QString &name);
    // A visão de tarefas (mod: Win+Tab, 66030): a Visão geral do KWin.
    void showOverview();

signals:
    void changed();
    void availableChanged();

private slots:
    void refresh();

private:
    void setAvailable(bool available);

    QDBusConnection m_bus;
    DesktopsState m_state;
    QSet<QObject *> m_clients;
    bool m_loading = false;
    bool m_again = false;
};
