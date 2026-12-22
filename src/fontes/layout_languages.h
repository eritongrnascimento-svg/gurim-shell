// A língua de cada layout do teclado, lida do xkeyboard-config (`evdev.xml`, o `<iso639Id>` de cada
// layout e variante), sem rede: o que o mod pergunta ao Windows com GetLocaleInfo
// (LOCALE_SISO639LANGNAME, 110591-110598). O caminho do arquivo entra de quem constrói (o
// aplicativo passa o do sistema; os testes, um pequeno).
#pragma once

#include <QHash>
#include <QString>

struct LayoutLanguage {
    QString language; // o código ISO 639 de duas letras ("pt"; as três se a língua não tem duas)
    QString locale;   // a língua e o país, se o layout tem um só ("pt_BR"), ou só a língua
};

class LayoutLanguages {
public:
    explicit LayoutLanguages(const QString &evdevPath);

    // `layout` é o nome do xkb ("br"), ou "br(nodeadkeys)" com a variante; sem língua, vazio.
    LayoutLanguage of(const QString &layout) const;

private:
    QHash<QString, LayoutLanguage> m_table;
};
