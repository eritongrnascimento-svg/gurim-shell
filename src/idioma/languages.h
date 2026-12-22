// O idioma dos textos da Ilha (islandLanguage: 0 o do sistema; 1 a 8 os oito do mod).
// O português é o idioma do código. Cada outro idioma é uma tradução embutida,
// traducoes/ilha_<código>.ts, e entra sem mudar o código: basta o arquivo existir.
// Mod: IslandTextLanguage e DateLocale (26032-26083).
#pragma once

#include <QLocale>
#include <QStringList>

namespace Languages {

// O código ("en", "pt", "zh"...) de uma escolha de 1 a 8; vazio nas demais.
QString code(int choice);
// Os idiomas que têm textos: o português e os das traduções embutidas.
QStringList available();
// O idioma dos textos: o escolhido, se tem textos; senão, como no Automático, o primeiro do
// sistema que tem (`systemLanguages`, como QLocale::uiLanguages); senão, inglês.
QString resolve(int choice, const QStringList &systemLanguages);
// O formato das datas: o do idioma escolhido; no Automático, ou num escolhido sem textos, o do
// sistema.
QLocale dateLocale(int choice, const QLocale &system);
// Põe no aplicativo as traduções do idioma (o português tira as que houver). Falso se o idioma
// não tem textos.
bool install(const QString &code);

} // namespace Languages
