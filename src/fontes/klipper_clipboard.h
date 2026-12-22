// O que foi copiado, pelo Klipper (org.kde.klipper, /klipper, interface org.kde.klipper.klipper): o
// sinal `clipboardHistoryUpdated` avisa que o histórico mudou e `getClipboardContents` devolve o texto
// do item de cima, no lugar do ouvinte que o mod põe na área de transferência do Windows
// (AddClipboardFormatListener, 111667, e o WM_CLIPBOARDUPDATE, 119079). No Wayland a ilha não lê a
// área de transferência sem foco, por isso pergunta ao Klipper. Só ouve e lê enquanto alguém quer (mod:
// UpdateClipboardWatch, 111660: sem a opção, o ouvinte sai); o texto vai a quem ouve pelo sinal
// `copied` e não é guardado aqui nem escrito em disco ou em log. Quem pede o barramento é quem
// constrói: o aplicativo passa o da sessão; os testes, um barramento privado com um Klipper simulado.
// Sem o Klipper no barramento, não está disponível (decisão 0002).
#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QSet>

class KlipperClipboard : public QObject {
    Q_OBJECT
public:
    explicit KlipperClipboard(const QDBusConnection &bus, QObject *parent = nullptr);

    // O Klipper está no barramento.
    bool available() const { return m_available; }

    void setWanted(QObject *client, bool wanted);
    bool watching() const { return !m_clients.isEmpty(); }

signals:
    // O texto do item de cima do histórico, logo depois de uma cópia (sem guardá-lo).
    void copied(const QString &text);
    void availableChanged();

private slots:
    void onHistoryUpdated();

private:
    void setAvailable(bool available);

    QDBusConnection m_bus;
    QSet<QObject *> m_clients;
    bool m_available = false;
};
