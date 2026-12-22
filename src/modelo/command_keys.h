// As teclas de um comando (mod: UserCommand::shortcut, 52652; CleanCommandShortcut, 52762;
// ShortcutText, 104607), na codificação do mod que a ilha inteira usa para atalhos: a tecla no
// byte de baixo (o código de tecla virtual do Windows) e os modificadores no seguinte (1 Win/Meta,
// 2 Ctrl, 4 Alt, 8 Shift). Aqui só a conta: quem registra as teclas no sistema é a fonte de atalhos.
#pragma once

#include <QCoreApplication>
#include <QString>
#include <Qt>

namespace CommandKeys {

constexpr int kMeta = 1;
constexpr int kCtrl = 2;
constexpr int kAlt = 4;
constexpr int kShift = 8;

// Uma tecla do mod (o código de tecla virtual do Windows) e a do Qt que a pessoa aperta; `shifted`
// são as do Qt que só vêm com o Shift (num teclado americano) e valem a mesma tecla. O mod grava
// qualquer tecla que não seja modificador (mod: ShortcutKeyProc, 104489; KeyName, 54293).
struct KeyRow {
    int vk;
    int qt;
    const char *name; // como o teclado a chama (mod: GetKeyNameText); nulo: letra, dígito ou F1 a F24
    int shifted = 0;
};

inline const KeyRow *keyRows(int *count)
{
    static const KeyRow rows[] = {
        {0x08, Qt::Key_Backspace, "Backspace"}, {0x09, Qt::Key_Tab, "Tab"}, {0x0D, Qt::Key_Return, "Enter"},
        {0x0D, Qt::Key_Enter, "Enter"}, {0x13, Qt::Key_Pause, "Pause"}, {0x14, Qt::Key_CapsLock, "Caps Lock"},
        {0x1B, Qt::Key_Escape, "Esc"}, {0x20, Qt::Key_Space, "Space"}, {0x21, Qt::Key_PageUp, "Page Up"},
        {0x22, Qt::Key_PageDown, "Page Down"}, {0x23, Qt::Key_End, "End"}, {0x24, Qt::Key_Home, "Home"},
        {0x25, Qt::Key_Left, "\u2190"}, {0x26, Qt::Key_Up, "\u2191"}, {0x27, Qt::Key_Right, "\u2192"},
        {0x28, Qt::Key_Down, "\u2193"}, {0x2C, Qt::Key_Print, "Print Screen"}, {0x2D, Qt::Key_Insert, "Insert"},
        {0x2E, Qt::Key_Delete, "Delete"}, {0x90, Qt::Key_NumLock, "Num Lock"}, {0x91, Qt::Key_ScrollLock, "Scroll Lock"},
        // A pontuação (as teclas OEM do Windows): a do Qt, e a que ele diz com o Shift.
        {0xBA, Qt::Key_Semicolon, ";", Qt::Key_Colon}, {0xBB, Qt::Key_Equal, "=", Qt::Key_Plus},
        {0xBC, Qt::Key_Comma, ",", Qt::Key_Less}, {0xBD, Qt::Key_Minus, "-", Qt::Key_Underscore},
        {0xBE, Qt::Key_Period, ".", Qt::Key_Greater}, {0xBF, Qt::Key_Slash, "/", Qt::Key_Question},
        {0xC0, Qt::Key_QuoteLeft, "`", Qt::Key_AsciiTilde}, {0xDB, Qt::Key_BracketLeft, "[", Qt::Key_BraceLeft},
        {0xDC, Qt::Key_Backslash, "\\", Qt::Key_Bar}, {0xDD, Qt::Key_BracketRight, "]", Qt::Key_BraceRight},
        {0xDE, Qt::Key_Apostrophe, "'", Qt::Key_QuoteDbl},
    };
    *count = int(sizeof(rows) / sizeof(rows[0]));
    return rows;
}

// Os dígitos com o Shift, num teclado americano ("1" vira "!").
inline int shiftedDigit(int qtKey)
{
    static const int keys[] = {Qt::Key_ParenRight, Qt::Key_Exclam, Qt::Key_At, Qt::Key_NumberSign, Qt::Key_Dollar,
                               Qt::Key_Percent, Qt::Key_AsciiCircum, Qt::Key_Ampersand, Qt::Key_Asterisk, Qt::Key_ParenLeft};
    for (int digit = 0; digit < 10; ++digit)
        if (keys[digit] == qtKey)
            return '0' + digit;
    return 0;
}

// O código do mod de uma tecla do Qt (e se é a do teclado numérico); 0 se não tem.
inline int vkOf(int qtKey, bool keypad = false)
{
    if (keypad) { // o teclado numérico tem os seus (VK_NUMPAD0 a VK_DIVIDE)
        if (qtKey >= Qt::Key_0 && qtKey <= Qt::Key_9)
            return 0x60 + (qtKey - Qt::Key_0);
        switch (qtKey) {
        case Qt::Key_Asterisk: return 0x6A;
        case Qt::Key_Plus: return 0x6B;
        case Qt::Key_Minus: return 0x6D;
        case Qt::Key_Period: case Qt::Key_Comma: return 0x6E;
        case Qt::Key_Slash: return 0x6F;
        default: break;
        }
    }
    if ((qtKey >= Qt::Key_A && qtKey <= Qt::Key_Z) || (qtKey >= Qt::Key_0 && qtKey <= Qt::Key_9))
        return qtKey;
    if (qtKey >= Qt::Key_F1 && qtKey <= Qt::Key_F24)
        return 0x70 + (qtKey - Qt::Key_F1);
    int count = 0;
    const KeyRow *rows = keyRows(&count);
    for (int i = 0; i < count; ++i)
        if (rows[i].qt == qtKey || (rows[i].shifted && rows[i].shifted == qtKey))
            return rows[i].vk;
    return shiftedDigit(qtKey);
}

// A tecla do Qt de um código do mod (0 se não tem); `keypad` diz se vem do teclado numérico.
inline int qtKeyOf(int vk, bool *keypad = nullptr)
{
    if (keypad)
        *keypad = false;
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))
        return vk;
    if (vk >= 0x70 && vk <= 0x87)
        return Qt::Key_F1 + (vk - 0x70);
    if (vk >= 0x60 && vk <= 0x6F && vk != 0x6C) {
        if (keypad)
            *keypad = true;
        static const int ops[] = {Qt::Key_Asterisk, Qt::Key_Plus, 0, Qt::Key_Minus, Qt::Key_Period, Qt::Key_Slash};
        return vk <= 0x69 ? Qt::Key_0 + (vk - 0x60) : ops[vk - 0x6A];
    }
    int count = 0;
    const KeyRow *rows = keyRows(&count);
    for (int i = 0; i < count; ++i)
        if (rows[i].vk == vk)
            return rows[i].qt;
    return 0;
}

// Se o mod grava a tecla (qualquer uma que não seja modificador e que o Plasma conheça).
inline bool supportedKey(int vk) { return qtKeyOf(vk) != 0; }

// A tecla do Qt (e seus modificadores) como o mod a guarda; 0 se a tecla não vale.
inline int comboOf(int qtKey, Qt::KeyboardModifiers modifiers)
{
    const int vk = vkOf(qtKey, modifiers.testFlag(Qt::KeypadModifier));
    if (!vk)
        return 0;
    const int held = (modifiers.testFlag(Qt::MetaModifier) ? kMeta : 0) | (modifiers.testFlag(Qt::ControlModifier) ? kCtrl : 0)
        | (modifiers.testFlag(Qt::AltModifier) ? kAlt : 0) | (modifiers.testFlag(Qt::ShiftModifier) ? kShift : 0);
    return vk | held << 8;
}

// Teclas que valem para rodar um comando (mod: CleanCommandShortcut, 52762): uma tecla com Meta,
// Ctrl ou Alt (só com Shift tomaria aquela tecla de todos os apps), e nada mais; 0 para as outras.
inline int clean(int combo)
{
    const int vk = combo & 0xFF;
    const int modifiers = combo >> 8;
    // (Os códigos das teclas de modificador do Windows: mod IsModifierKey.)
    const bool modifier = (vk >= 0x10 && vk <= 0x12) || vk == 0x5B || vk == 0x5C || (vk >= 0xA0 && vk <= 0xA5);
    const bool key = combo > 0 && combo <= 0xFFFF && vk && vk != 0xFF && !modifier;
    return key && modifiers <= 15 && (modifiers & (kMeta | kCtrl | kAlt)) ? combo : 0;
}

// "Meta+Ctrl+K", ou com espaços ("Meta + Ctrl + K"), como o mod escreve as teclas (ShortcutText).
inline QString text(int combo, bool spaced = true)
{
    static const struct {
        int bit;
        const char *name;
    } kModifiers[] = {{kMeta, "Meta"}, {kCtrl, "Ctrl"}, {kAlt, "Alt"}, {kShift, "Shift"}};
    const QString joiner = spaced ? QStringLiteral(" + ") : QStringLiteral("+");
    QString out;
    for (const auto &m : kModifiers)
        if ((combo >> 8) & m.bit)
            out += QLatin1String(m.name) + joiner;
    const int vk = combo & 0xFF;
    if (vk >= 0x70 && vk <= 0x87)
        return out + QStringLiteral("F%1").arg(vk - 0x6F);
    if (vk >= 0x60 && vk <= 0x6F) // o teclado numérico: "Num 7"
        return out + QStringLiteral("Num ") + (vk <= 0x69 ? QString::number(vk - 0x60) : QString(QChar(u"*+ -./"[vk - 0x6A])));
    int count = 0;
    const KeyRow *rows = keyRows(&count);
    for (int i = 0; i < count; ++i)
        if (rows[i].vk == vk)
            return out + (vk == 0x20 ? QCoreApplication::translate("CommandKeys", "Espaço") : QString::fromUtf8(rows[i].name));
    return out + (vk ? QString(QChar(vk)) : QString());
}

} // namespace CommandKeys
