// A ordem dos grupos da pílula como o mod a guarda (islandOrder e islandNotchSides).
// Todos os 62 grupos do mod (PillGroup, 41992-42068) entram, inclusive os que a Ilha
// ainda não desenha, para que o texto guardado mantenha o lugar dos itens que vierem.
// As linhas separadoras são os valores depois dos grupos: kGroups + o número delas.
#pragma once

#include <QList>
#include <QString>

namespace PillOrder {

constexpr int kGroups = 62;
constexpr int kMaxLines = 8;
// Os grupos dos botões da Central de controle que vão para a pílula, na ordem de
// kPillActions (42185-42208); ControlCenterModel::pillActionKeys segue a mesma ordem.
inline constexpr int kActions[] = {23, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35,
                                   36, 37, 38, 39, 40, 41, 44, 49, 58, 59, 60};

inline bool isLine(int entry) { return entry >= kGroups && entry < kGroups + kMaxLines; }

// Um caractere por grupo, a partir de '0', e um '-' por linha (mod: EncodePillOrder).
QString encode(const QList<int> &order);
// Cada grupo uma vez, e os que faltam depois do que vem antes deles na ordem usual
// (mod: DecodePillOrder e GroupBefore).
QList<int> decode(const QString &text);

// O entalhe de um grupo quando nada foi guardado: 0 esquerda, 1 meio, 2 direita
// (mod: DefaultNotchSide, 42742).
int defaultSide(int group);
// O entalhe guardado de um grupo, ou o padrão (mod: LoadNotchSides).
int side(const QString &sides, int group);
// O texto de islandNotchSides com o grupo em outro entalhe: um algarismo por grupo.
QString withSide(const QString &sides, int group, int side);

} // namespace PillOrder
