// O que a fonte das atualizações entrega ao modelo (mod: AppUpdate e UpdatesData, 57713-57736).
#pragma once

#include <QList>
#include <QString>

// Uma atualização à espera (mod: AppUpdate; o `id` do winget é aqui o nome do pacote).
struct PackageUpdate {
    QString name;      // o nome do pacote (mod: name e id)
    QString version;   // a instalada; vazia se o PackageKit não disse (mod: version)
    QString available; // a nova (mod: available)
    QString id;        // o id completo do PackageKit ("nome;versão;arquitetura;dados"), que UpdatePackages pede
    // O id não conta: é só o que viaja até o clique.
    bool operator==(const PackageUpdate &o) const { return name == o.name && version == o.version && available == o.available; }
};

// Como acabou uma olhada (mod: wingetMissing e wingetFailed, 57730-57732).
enum class UpdatesOutcome {
    Ok,
    Missing, // sem o PackageKit no barramento (mod: o winget não estava instalado)
    Failed,  // o PackageKit respondeu, mas não listou (mod: o winget não conseguiu listar)
};

// As horas entre as olhadas, as que se escolhe (mod: kUpdatesEveryHours, 57751).
inline constexpr int kUpdatesEveryHours[] = {1, 3, 6, 12, 24};

// Como acabou uma atualização pedida (mod: o terminal mostra; aqui a ilha segue a transação).
enum class UpdateResult {
    Ok,
    Failed,       // o PackageKit disse que falhou (ErrorCode) ou a senha foi negada
    Unresponsive, // não deu nem para abrir a transação: a ilha cai no Discover (issue 85)
};

// O estado de uma linha (mod: AppUpdate::state, 57718: 0 esperando, 4 no terminal, 5 atualizado mas
// ainda listado). Aqui: Updating no lugar do 4 (com o andamento); Done e Failed são novos (no mod
// o terminal é quem mostra); Closing é o 5.
enum class UpdateState { Waiting, Updating, Done, Failed, Closing };
