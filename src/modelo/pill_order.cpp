#include "pill_order.h"

#include <iterator>

namespace PillOrder {

namespace {

// Mod: GroupBefore (42500). As partes da mídia depois da nota, o uso de IA depois do uso,
// a prateleira depois das pastas.
int groupBefore(int group)
{
    switch (group) {
    case 52: return 7;  // MediaTitle depois de Media
    case 53: return 52; // MediaButtons depois de MediaTitle
    case 54: return 53; // Lyrics depois de MediaButtons
    case 55: return 9;  // AiUsage depois de Usage
    case 57: return 24; // Shelf depois de Folders
    default: break;
    }
    // Um botão da Central que falta vai depois do botão anterior.
    for (int i = 1; i < int(std::size(kActions)); ++i)
        if (kActions[i] == group)
            return kActions[i - 1];
    return group - 1;
}

} // namespace

QString encode(const QList<int> &order)
{
    QString text;
    for (int entry : order)
        text += isLine(entry) ? QLatin1Char('-') : QChar(u'0' + entry);
    return text;
}

QList<int> decode(const QString &text)
{
    QList<int> order;
    int lines = 0;
    for (QChar c : text) {
        if (c == QLatin1Char('-')) {
            if (lines < kMaxLines)
                order.append(kGroups + lines++);
            continue;
        }
        const int group = c.unicode() - u'0';
        if (group >= 0 && group < kGroups && !order.contains(group))
            order.append(group);
    }
    for (int group = 0; group < kGroups; ++group) {
        if (order.contains(group))
            continue;
        qsizetype at = 0;
        const int before = groupBefore(group);
        if (const qsizetype i = order.indexOf(before); i >= 0 && before != group - 1) {
            at = i + 1;
        } else {
            for (int j = before; j >= 0; --j)
                if (const qsizetype k = order.indexOf(j); k >= 0) {
                    at = k + 1;
                    break;
                }
        }
        order.insert(at, group);
    }
    return order;
}

int defaultSide(int group)
{
    switch (group) {
    case 5: case 6: case 7: // relógio, sino, mídia
        return 1;
    case 0: case 9: case 12: case 13: case 14: case 15: case 16: case 17:
    case 22: case 24: case 25: case 42: case 43: case 46: case 47:
        return 0;
    default:
        return 2;
    }
}

int side(const QString &sides, int group)
{
    const QChar c = sides.size() > group ? sides.at(group) : QChar();
    return c >= QLatin1Char('0') && c <= QLatin1Char('2') ? c.digitValue() : defaultSide(group);
}

QString withSide(const QString &sides, int group, int place)
{
    QString text;
    for (int g = 0; g < kGroups; ++g)
        text += QChar(u'0' + (g == group ? place : side(sides, g)));
    return text;
}

} // namespace PillOrder
