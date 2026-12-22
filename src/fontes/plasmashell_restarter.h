// A porta do reinício do plasmashell (decisão 0007): a única saída para o serviço de notificações
// mudar de mãos, já que o plasmashell não o solta nem o retoma sozinho. Os testes trocam esta
// classe por uma falsa; o plasmashell de verdade só é tocado pelo SystemPlasmashellRestarter.
#pragma once

#include <QObject>
#include <QProcess>
#include <functional>

class PlasmashellRestarter : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    // Pede o reinício. `finished` diz, uma vez por pedido, se o comando terminou bem.
    virtual void restart() = 0;
    // Devolver as notificações: confere (e, se falta, recoloca) Notificações na bandeja e só então
    // reinicia. `trayChecked` diz o que o script viu ("ja", "posto", "sem-bandeja", ou "falhou").
    virtual void giveBack() = 0;
signals:
    void finished(bool ok);
    void trayChecked(const QString &result);
};

class SystemPlasmashellRestarter : public PlasmashellRestarter {
    Q_OBJECT
public:
    using PlasmashellRestarter::PlasmashellRestarter;
    // `systemctl --user restart plasma-plasmashell.service` quando a unidade está ativa; senão
    // `kquitapp6 plasmashell` e depois `kstart plasmashell`.
    void restart() override;
    // O script vai por org.kde.PlasmaShell.evaluateScript; se falha, o reinício segue assim mesmo.
    void giveBack() override;

private:
    void run(const QString &program, const QStringList &arguments, std::function<void(bool)> then);
};
