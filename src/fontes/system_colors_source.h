// Fonte do sistema: cor de destaque e esquema claro/escuro.
// O adaptador real lê o portal de configurações do freedesktop
// (org.freedesktop.portal.Settings, espaço org.freedesktop.appearance), que o Plasma
// atende. Só lê e escuta; nunca muda nada.
#pragma once

#include <QColor>
#include <QDBusConnection>
#include <QDBusVariant>
#include <QObject>

class SystemColorsSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    // Falso enquanto o sistema não respondeu, ou quando não há portal.
    virtual bool available() const = 0;
    // Inválida quando o sistema não tem cor de destaque.
    virtual QColor accentColor() const = 0;
    virtual bool darkMode() const = 0;

signals:
    void changed();
};

class PortalSystemColors : public SystemColorsSource {
    Q_OBJECT
public:
    explicit PortalSystemColors(const QDBusConnection &bus, QObject *parent = nullptr);

    bool available() const override { return m_available; }
    QColor accentColor() const override { return m_accent; }
    bool darkMode() const override { return m_dark; }

private slots:
    void settingChanged(const QString &group, const QString &key, const QDBusVariant &value);

private:
    void read();
    bool apply(const QString &key, const QVariant &value);

    QDBusConnection m_bus;
    bool m_available = false;
    QColor m_accent;
    // Sem preferência declarada vale o escuro: o automático fica preto, como o padrão.
    bool m_dark = true;
};
