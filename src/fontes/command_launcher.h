// O lançador de verdade dos atalhos da Central: um programa por atalho, procurado no PATH
// (sem ele, o atalho fica de fora), e os atalhos do próprio Plasma por D-Bus (mostrar a área
// de trabalho pelo KWin, o menu da área de transferência pelo Klipper, bloquear pela proteção
// de tela da sessão). Testado com
// programas substitutos e serviços simulados (tests/adaptadores/teste_lancador).
#pragma once

#include "process_launcher.h"
#include "system_sources.h"

#include <QDBusConnection>

class CommandLauncher : public ActionLauncher {
    Q_OBJECT
public:
    // Os programas abrem pelo `runner` (issue 108: o do KIO, fora do serviço da ilha).
    CommandLauncher(const QDBusConnection &bus, ProcessLauncher &runner, QObject *parent = nullptr);
    bool canLaunch(const QString &action) const override;
    void launch(const QString &action) override;

private:
    QDBusConnection m_bus;
    ProcessLauncher &m_runner;
};
