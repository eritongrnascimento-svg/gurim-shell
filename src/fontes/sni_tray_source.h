// A bandeja pelo StatusNotifierItem: a ilha se registra como hospedeira junto ao watcher
// da sessão (org.kde.StatusNotifierWatcher, do kded6) e lê os itens que ele anuncia
// (decisão 0002: o D-Bus público, sem o plugin privado do Plasma). Nunca toma o nome do
// watcher: sem ele, não há bandeja; com ele, a do painel do Plasma segue igual.
// Toda chamada é assíncrona: um aplicativo travado não trava a ilha.
#pragma once

#include "tray_source.h"

#include <QDBusConnection>
#include <QHash>

class SniItemWatch;

class SniTraySource : public TraySource {
    Q_OBJECT
public:
    explicit SniTraySource(const QDBusConnection &bus, QObject *parent = nullptr);
    ~SniTraySource() override;

    TrayState state() const override;

    void activate(const QString &item, int x, int y) override;
    void secondaryActivate(const QString &item, int x, int y) override;
    void scroll(const QString &item, int delta, Qt::Orientation orientation) override;
    void contextMenu(const QString &item, int x, int y) override;
    void openMenu(const QString &item, int parent) override;
    void clickMenuEntry(const QString &item, int entry) override;
    void closeMenu() override;

    // O nome de hospedeira que a ilha tem no barramento.
    QString hostName() const { return m_hostName; }

private slots:
    void watcherOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner);
    void itemRegistered(const QString &item);
    void itemUnregistered(const QString &item);
    void fetchMenu();

private:
    friend class SniItemWatch;
    void registerHost();
    void clear();
    void call(const QString &item, const QString &method, const QVariantList &arguments);

    QDBusConnection m_bus;
    QString m_hostName;
    QStringList m_order; // os itens, na ordem em que chegaram
    QHash<QString, SniItemWatch *> m_items;
    // O menu aberto: de que item, onde ele está no barramento, e as linhas lidas.
    QString m_menuItem;
    QString m_menuService;
    QString m_menuPath;
    QList<TrayMenuEntry> m_menu;
};
