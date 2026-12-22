// A Lâmpada Mágica do KWin como efeito de minimizar, enquanto a dock pede (decisão 0008; issue 09 da
// dock): a janela minimizada encolhe em direção à dock. É a única coisa em que a Ilha mexe nos efeitos
// do KWin (o desfoque ela só lê, decisão 0006), e sempre devolvendo: antes de trocar, guarda o que
// estava no kwinrc ([Plugins] magiclampEnabled e squashEnabled) e o que estava carregado; ao desligar,
// devolve só o que ainda está como ela deixou. O KWin nunca é reiniciado: os efeitos são carregados e
// descarregados por org.kde.KWin /Effects, e o kwinrc é escrito para valer na sessão seguinte.
//
// O barramento e os dois arquivos entram de fora: os testes usam um KWin simulado e arquivos
// temporários, e nunca trocam um efeito da sessão de verdade.
#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QString>
#include <QTimer>

#include <functional>
#include <optional>

class KwinMinimizeEffect : public QObject {
    Q_OBJECT
public:
    struct Files {
        QString kwinrc; // ~/.config/kwinrc
        QString backup; // onde fica o que estava antes: ~/.local/share/ilha/efeito-de-minimizar
    };
    static Files systemFiles();

    // `pollMs`: de quanto em quanto tempo pergunta de novo se o efeito existe (o /Effects não avisa).
    KwinMinimizeEffect(const QDBusConnection &bus, Files files, int pollMs = 5000, QObject *parent = nullptr);

    // O KWin respondeu e tem o efeito "magiclamp". Sem isso a opção fica esmaecida, com o motivo.
    bool available() const { return m_available; }
    // Liga (guardando o que estava) ou devolve. Repetido, não faz nada; ligar espera o KWin responder.
    void setMagicLamp(bool on);
    bool applied() const;

    // Devolve o que está guardado em `files`, se houver, mandando cada pedido ao KWin por `send`
    // ("loadEffect" ou "unloadEffect", e o nome do efeito). Para o desinstalador e para a própria classe.
    static bool giveBack(const Files &files, const std::function<void(const QString &method, const QString &effect)> &send);
    // O mesmo, com o KWin de verdade.
    static bool giveBackNow(const QDBusConnection &bus, const Files &files);

signals:
    void changed();

private slots:
    void refresh();

private:
    void apply();
    void isLoaded(const QString &effect, std::function<void(bool)> then);

    QDBusConnection m_bus;
    Files m_files;
    QTimer m_poll;
    bool m_available = false;
    std::optional<bool> m_wanted;
    bool m_busy = false;
};
