#pragma once

#include <QVariantList>
#include <QString>

#include <atomic>
#include <memory>

namespace HomeFileSearch {
// Gurim OS: o que a busca inclui (aba Apps e ferramentas, seção Busca).
struct Options {
    // Arquivos e pastas ocultos, configurações, bancos de dados, caches, registros e partes internas de
    // programas (node_modules, prefixos do Wine...). Desligado, nem entra nessas pastas.
    bool systemFiles = false;
    // Um arquivo cuja pasta tem as palavras também conta, depois dos que as têm no nome.
    bool folderNames = true;
};

// Busca pelos nomes de arquivo sob a home. Não segue ligações para fora da home. `cancel` permite parar
// trabalho redundante quando o texto muda.
QVariantList find(const QString &query, const QString &home, const std::shared_ptr<std::atomic_bool> &cancel,
                  const Options &options = {});

// Para os testes: se o caminho (relativo à home) é de sistema.
bool isSystemPath(const QString &relativePath);
}
