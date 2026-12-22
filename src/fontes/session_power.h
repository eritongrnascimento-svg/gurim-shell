// O que o botão de energia pede ao sistema, no lugar do que o mod pede ao Windows (RunPowerAction,
// 49216-49278): suspender e hibernar pelo login1 (org.freedesktop.login1, no barramento do
// sistema: Suspend e Hibernate, com `interactive` verdadeiro para o polkit poder perguntar a senha),
// bloquear pelo org.freedesktop.ScreenSaver (Lock) e sair, reiniciar e desligar pelo org.kde.Shutdown
// (/Shutdown: logout, logoutAndReboot, logoutAndShutdown), que encerra a sessão do Plasma antes e deixa os
// apps segurarem, como o Windows do mod (Run, 49481; ExitWindowsEx, 49258-49274; aviso, 49486). Reiniciar e
// desligar NUNCA vão ao Reboot/PowerOff do login1, que fecha os apps sem perguntar. O que o sistema não faz fica de fora de allowed(): os
// CanSuspend, CanHibernate, CanReboot e CanPowerOff do login1 (Reiniciar e Desligar também pedem o org.kde.Shutdown) (o mod faz o mesmo com o Hibernate,
// IsHibernateAllowed, 49172, e com o sono, HasClassicSleep, 49185), e os serviços de bloquear e de
// sair estarem no barramento da sessão (ou ativáveis por ele).
//
// Os dois barramentos entram injetados: o aplicativo passa o do sistema e o da sessão; os testes, um
// barramento privado com serviços simulados. Só `run` age; nada aqui pergunta nem chama sozinho.
#pragma once

#include <QDBusConnection>
#include <QObject>

class SessionPower : public QObject {
    Q_OBJECT
public:
    // A ordem de PowerAction (mod, 49096) e de PowerModel::Action.
    enum Action { Sleep, Hibernate, Restart, ShutDown, Lock, SignOut, Count };

    SessionPower(const QDBusConnection &system, const QDBusConnection &session, QObject *parent = nullptr);

    // O sistema faz isso (ainda não respondeu: faz, para o botão não piscar quando a ilha abre).
    bool allowed(Action action) const { return m_allowed[action]; }
    // Pergunta de novo o que o sistema permite (o mod olha ao abrir o painel, OnOpen, 49314).
    void refresh();
    // Pede a ação ao serviço, sem esperar (a que o sistema não faz não é pedida).
    void run(Action action);

signals:
    void allowedChanged();

private:
    void setAllowed(Action action, bool allowed);
    bool serviceThere(const QString &name) const;

    QDBusConnection m_system;
    QDBusConnection m_session;
    bool m_allowed[Count] = {true, true, true, true, true, true};
    bool m_loginAllows[Count] = {true, true, true, true, true, true}; // o que o login1 disse (Restart, ShutDown)
};
