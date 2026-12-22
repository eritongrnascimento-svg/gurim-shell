// A busca do mod por texto: sem maiúsculas nem acentos, cada palavra da busca no texto (mod:
// MatchesSearch, 43900). Usada pelos atalhos e pelo lançador.
#pragma once

#include <QString>
#include <QStringList>

#include <algorithm>

namespace TextSearch {
// Sem maiúsculas nem acentos ("secao" acha "Seção").
inline QString folded(const QString &text)
{
    QString out;
    for (const QChar c : text.normalized(QString::NormalizationForm_D))
        if (c.category() != QChar::Mark_NonSpacing)
            out += c.toLower();
    return out;
}

inline bool matches(const QString &text, const QString &query)
{
    const QString plain = folded(text);
    const QStringList words = folded(query).split(u' ', Qt::SkipEmptyParts);
    return std::all_of(words.begin(), words.end(), [&](const QString &w) { return plain.contains(w); });
}

// Gurim OS: o quão bem o texto casa com a busca, para ordenar (menor é melhor; -1: não casa). 0 o
// texto igual; 1 começa com a busca; 2 cada palavra começa uma palavra do texto; 3 cada palavra está
// no texto; 4 as iniciais ("gu" acha "Gurim Update").
inline int score(const QString &text, const QString &query)
{
    const QString plain = folded(text).trimmed();
    const QString whole = folded(query).simplified();
    if (whole.isEmpty())
        return 0;
    if (plain == whole)
        return 0;
    if (plain.startsWith(whole))
        return 1;
    const QStringList words = whole.split(u' ', Qt::SkipEmptyParts);
    auto startsAWord = [&](const QString &w) {
        for (qsizetype at = plain.indexOf(w); at >= 0; at = plain.indexOf(w, at + 1))
            if (at == 0 || !plain.at(at - 1).isLetterOrNumber())
                return true;
        return false;
    };
    if (std::all_of(words.begin(), words.end(), startsAWord))
        return 2;
    if (std::all_of(words.begin(), words.end(), [&](const QString &w) { return plain.contains(w); }))
        return 3;
    if (words.size() == 1 && whole.size() >= 2) {
        QString initials;
        bool start = true;
        for (const QChar c : plain) {
            if (c.isLetterOrNumber()) {
                if (start)
                    initials += c;
                start = false;
            } else {
                start = true;
            }
        }
        if (initials.startsWith(whole))
            return 4;
    }
    return -1;
}
} // namespace TextSearch
