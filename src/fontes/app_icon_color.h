// A cor do aplicativo em primeiro plano, tirada do ícone dele: do identificador que o
// script do KWin informa ao arquivo .desktop, deste ao ícone, e do ícone à cor dominante.
// O KWin não informa a cor da barra de título a scripts: só existe a metade "ícone" da opção.
#pragma once

#include "window_color_source.h"
#include "window_state_source.h"

#include <QHash>

// O nome e o ícone de um aplicativo pelo identificador que o script do KWin informa, do
// arquivo .desktop dele; sem o arquivo, o identificador sem o domínio invertido ("org.kde.x"
// vira "x") e ele mesmo como nome de ícone.
struct AppInfo {
    QString name;
    QString icon; // nome do tema de ícones ou caminho de arquivo
};
AppInfo appInfo(const QString &appId);

class AppIconColor : public WindowColorSource {
    Q_OBJECT
public:
    explicit AppIconColor(WindowStateSource &windows, QObject *parent = nullptr);

    bool available() const override { return m_windows.available(); }
    QColor color() const override { return m_color; }

private:
    void update();

    WindowStateSource &m_windows;
    bool m_available = false;
    QString m_appId;
    QColor m_color;
    QHash<QString, QColor> m_known;
};
