// Substituto da fonte da bandeja: guarda o estado e anota cada gesto pedido. É contra ele
// que os testes exercitam todo gesto; nenhum teste chama um aplicativo de verdade.
#pragma once

#include "fontes/tray_source.h"

#include <QHash>
#include <QStringList>

class FakeTraySource : public TraySource {
public:
    // Um aplicativo com um ícone de uma cor só.
    static TrayItem item(const QString &id, TrayItem::Status status = TrayItem::Active,
                         QRgb color = qRgb(255, 0, 0))
    {
        TrayItem item;
        item.id = id;
        item.key = id;
        item.title = QStringLiteral("Aplicativo ") + id;
        item.status = status;
        item.icon = QImage(16, 16, QImage::Format_ARGB32);
        item.icon.fill(color);
        return item;
    }

    TrayState state() const override { return m_state; }
    // Cada gesto, na ordem: "ativar um 10 20", "meio um 10 20", "rolar um -120 vertical".
    QStringList writes;

    void set(const QList<TrayItem> &items)
    {
        m_state.items = items;
        emit changed();
    }
    // O menu que o aplicativo `id` dá quando pedido; mudado com o menu aberto, chega na hora.
    QHash<QString, QList<TrayMenuEntry>> menus;
    void setMenu(const QString &id, const QList<TrayMenuEntry> &menu)
    {
        menus.insert(id, menu);
        if (m_state.menuItem == id) {
            m_state.menu = menu;
            emit changed();
        }
    }
    static TrayMenuEntry entry(int id, const QString &label, bool enabled = true)
    {
        TrayMenuEntry e;
        e.id = id;
        e.label = label;
        e.enabled = enabled;
        return e;
    }

    void activate(const QString &id, int x, int y) override
    {
        writes << QStringLiteral("ativar %1 %2 %3").arg(id).arg(x).arg(y);
    }
    void secondaryActivate(const QString &id, int x, int y) override
    {
        writes << QStringLiteral("meio %1 %2 %3").arg(id).arg(x).arg(y);
    }
    void scroll(const QString &id, int delta, Qt::Orientation orientation) override
    {
        writes << QStringLiteral("rolar %1 %2 %3").arg(id).arg(delta)
                      .arg(orientation == Qt::Horizontal ? QStringLiteral("horizontal") : QStringLiteral("vertical"));
    }

    void contextMenu(const QString &id, int x, int y) override
    {
        writes << QStringLiteral("contexto %1 %2 %3").arg(id).arg(x).arg(y);
    }
    void openMenu(const QString &id, int parent) override
    {
        writes << QStringLiteral("menu %1 %2").arg(id).arg(parent);
        m_state.menuItem = id;
        m_state.menu = menus.value(id);
        emit changed();
    }
    void clickMenuEntry(const QString &id, int entry) override
    {
        writes << QStringLiteral("escolher %1 %2").arg(id).arg(entry);
    }
    void closeMenu() override
    {
        if (m_state.menuItem.isEmpty())
            return;
        writes << QStringLiteral("fechar menu");
        m_state.menuItem.clear();
        m_state.menu.clear();
        emit changed();
    }

private:
    TrayState m_state;
};
