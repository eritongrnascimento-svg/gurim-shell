// Fonte do sistema: atalhos globais de teclado. No Plasma, o KGlobalAccel.
#pragma once

#include <QDBusConnection>
#include <QKeySequence>
#include <QObject>
#include <QStringList>
#include <functional>

class QAction;

class GlobalShortcutSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    // As teclas que minimizam e restauram a ilha; vazio: nenhuma.
    virtual void setMinimizeShortcut(const QKeySequence &keys) = 0;
    // As teclas que deixam os cliques passarem pela pílula, e os trazem de volta; vazio: nenhuma.
    virtual void setClickThroughShortcut(const QKeySequence &keys) = 0;
    // As teclas que abrem as notificações da ilha (`control` falso) ou a Central de controle;
    // vazio: nenhuma.
    virtual void setPanelShortcut(bool control, const QKeySequence &keys) = 0;
    // As teclas dos comandos do usuário (mod: g_commandShortcuts, 104381), uma por lugar (no máximo
    // 16, os de depois são ignorados); vazia: o lugar sem teclas. Cada uma que dispara avisa o
    // seu lugar (commandTriggered).
    virtual void setCommandShortcuts(const QList<QKeySequence> &keys) = 0;
    // Que programa aberto mais tem estas teclas, como "Componente: ação"; vazio: ninguém, ou a
    // própria ilha. O KGlobalAccel aceita a tecla de outro: quem não a registra é a Ilha.
    virtual QString takenBy(const QKeySequence &keys) const = 0;
    // Os atalhos globais do Plasma, só para ler: respondem por plasmaShortcutsRead.
    virtual void readPlasmaShortcuts() = 0;

signals:
    void minimizeTriggered();
    void clickThroughTriggered();
    void panelTriggered(bool control);
    // As teclas do comando do lugar `slot` (de setCommandShortcuts).
    void commandTriggered(int slot);
    // Cada um [teclas, "Componente: ação"]; `ok` falso: o KGlobalAccel não respondeu.
    void plasmaShortcutsRead(const QList<QStringList> &found, bool ok);
};

// Os atalhos globais do KGlobalAccel (org.kde.kglobalaccel), só lendo: cada ação com tecla, uma
// entrada por tecla, [teclas, "Componente: ação"], na ordem dos componentes; `ok` falso se o
// serviço não respondeu. Sem bloquear; `done` vem uma vez, no contexto.
void readGlobalShortcuts(const QDBusConnection &bus, QObject *context,
                         const std::function<void(const QList<QStringList> &, bool)> &done);

// As teclas guardadas pela Ilha valem sobre as que o KGlobalAccel lembra de outra vez.
// Só o aplicativo cria este: os testes nunca registram atalho na sessão.
class KGlobalAccelShortcuts : public GlobalShortcutSource {
    Q_OBJECT
public:
    explicit KGlobalAccelShortcuts(QObject *parent = nullptr);

    void setMinimizeShortcut(const QKeySequence &keys) override;
    void setClickThroughShortcut(const QKeySequence &keys) override;
    void setPanelShortcut(bool control, const QKeySequence &keys) override;
    void setCommandShortcuts(const QList<QKeySequence> &keys) override;
    QString takenBy(const QKeySequence &keys) const override;
    void readPlasmaShortcuts() override;

private:
    // Os lugares das teclas dos comandos, criados ao precisar (mod: kMaxCommandShortcuts, 52660).
    QList<QAction *> m_commands;
    QAction *m_minimize;
    QAction *m_clickThrough;
    QAction *m_notifications;
    QAction *m_control;
};
