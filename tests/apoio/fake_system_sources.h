// Substitutos das fontes do sistema da Central (luz noturna, "Não incomodar", brilho,
// energia) e do lançador dos atalhos: guardam o estado, anotam cada pedido e só mudam o
// estado quando o teste manda. Nenhum teste muda o sistema de verdade por eles.
#pragma once

#include "fontes/process_launcher.h"
#include "fontes/system_sources.h"

#include <QStringList>

class FakeSwitchSource : public SwitchSource {
public:
    explicit FakeSwitchSource(bool on = false) { m_state = {true, true, on}; }
    SwitchState state() const override { return m_state; }
    // "ligar" e "desligar", na ordem.
    QStringList writes;
    void set(const SwitchState &state)
    {
        m_state = state;
        emit changed();
    }
    void setOn(bool on) override { writes << (on ? QStringLiteral("ligar") : QStringLiteral("desligar")); }

private:
    SwitchState m_state;
};

class FakeBrightnessSource : public BrightnessSource {
public:
    FakeBrightnessSource()
    {
        m_state.available = true;
        m_state.displays = {{QStringLiteral("display0"), QStringLiteral("Tela do notebook"), 600, 1000},
                            {QStringLiteral("display1"), QStringLiteral("Monitor"), 50, 100}};
    }
    BrightnessState state() const override { return m_state; }
    // "display0 650"...
    QStringList writes;
    void set(const BrightnessState &state)
    {
        m_state = state;
        emit changed();
    }
    void setBrightness(const QString &display, int value) override
    {
        writes << display + QLatin1Char(' ') + QString::number(value);
    }

private:
    BrightnessState m_state;
};

class FakePowerSource : public PowerSource {
public:
    FakePowerSource()
    {
        m_state = {true, 76, false,
                   {QStringLiteral("power-saver"), QStringLiteral("balanced"), QStringLiteral("performance")},
                   QStringLiteral("balanced")};
    }
    PowerState state() const override { return m_state; }
    QStringList writes;
    void set(const PowerState &state)
    {
        m_state = state;
        emit changed();
    }
    void setProfile(const QString &profile) override { writes << profile; }

private:
    PowerState m_state;
};

// O lançador de apps e comandos (issue 108) que só anota: nenhum processo nem escopo do systemd.
class FakeProcessLauncher : public ProcessLauncher {
public:
    QStringList apps;     // os .desktop pedidos
    QStringList commands; // "programa arg arg", um por pedido
    QStringList workDirs;
    QStringList lines;    // as linhas dadas ao shell, como vieram
    QList<QUrl> urls;
    bool openApp(const QString &desktopPath) override
    {
        apps << desktopPath;
        return !desktopPath.isEmpty();
    }
    bool openAppAction(const QString &desktopPath, const QString &action) override
    {
        apps << desktopPath + QLatin1Char('#') + action;
        return true;
    }
    bool run(const QString &program, const QStringList &args, const QString &workDir = {}) override
    {
        commands << (QStringList{program} + args).join(u' ');
        workDirs << workDir;
        return true;
    }
    bool runCommandLine(const QString &line) override
    {
        lines << line;
        return !line.trimmed().isEmpty();
    }
    bool openUrl(const QUrl &url) override
    {
        urls << url;
        return url.isValid();
    }
};

// Só anota o pedido: nenhum aplicativo abre, nada é bloqueado.
class FakeLauncher : public ActionLauncher {
public:
    QStringList missing; // os atalhos que o "sistema" não tem
    QStringList launched;
    bool canLaunch(const QString &action) const override { return !missing.contains(action); }
    void launch(const QString &action) override { launched << action; }
};
