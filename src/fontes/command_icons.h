// O ícone de um comando do usuário (mod: CommandIconPath, 52675, e o ícone que o shell dá ao
// arquivo): o do que ele abre. Um programa (um arquivo executável ou um nome do PATH): o ícone
// de mesmo nome no tema, ou o dos executáveis; um .desktop: o Icon dele; um arquivo ou pasta: o
// do tipo (o tipo MIME); um link da web: o do navegador. Vazio para uma linha de comando e quando
// nada serve (o glifo do tipo aparece). O que vem é um nome do tema ou um caminho
// ("image://app/").
#pragma once

#include <QString>

#include <functional>

namespace CommandIcons {

// `target` já com ~ e $VAR expandidos. `hasIcon` diz se o tema tem um nome (nos testes, uma
// resposta fixa, já que a sessão não tem tema).
QString of(const QString &target, bool terminal, const std::function<bool(const QString &)> &hasIcon);
// Com o tema da sessão (QIcon::hasThemeIcon).
QString of(const QString &target, bool terminal);

} // namespace CommandIcons
