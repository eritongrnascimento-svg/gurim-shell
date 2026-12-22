// O idioma do teclado da ilha (islandInputMethod; mod: o item, 105752 e 109810, o texto, OnInputMethod,
// 110576, e KeyboardPanel, 64362): o texto curto na pílula ("PT") enquanto há mais de um layout, e o
// painel aberto pelo clique (ou pelo mouse parado, HoverPanel 118075) com cada layout (o atual
// marcado; um clique troca para ele e fecha) e "Configurações de idioma". Quem fala com o sistema é
// o aplicativo (os sinais layoutRequested e settingsRequested): a lista vem de quem a lê
// (keyboard_binding.h).
#pragma once

#include "keyboard_state.h"

#include <QObject>
#include <QString>
#include <QVariantList>

class KeyboardModel : public QObject {
    Q_OBJECT
    // O texto do item ("" sem ele: um layout só e sem método de entrada, ou nenhum, mod 110591).
    Q_PROPERTY(QString text READ text NOTIFY changed)
    // As linhas do painel: {index, language (o nome longo), name (o curto), current}.
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    using QObject::QObject;

    // O texto de um layout: o código ISO da língua em maiúsculas (mod: 110591-110598); sem língua
    // no evdev.xml, o nome de exibição (ou o curto), também em maiúsculas.
    static QString labelOf(const KeyboardLayoutInfo &layout);
    // O texto do método de entrada de chinês, japonês ou coreano: 中/英, あ/A, 가/A (mod: 110581-110590).
    static QString modeLabel(const InputMode &mode);
    // O que a bolha da linha diz de uma troca: o texto e o nome nativo da língua ("português (Brasil)"),
    // ou só o nome se já começa pelo texto; em "letras em inglês" do método de entrada, o texto e isso
    // (mod: 110621-110633).
    QString bubbleText() const;

    void setState(const KeyboardState &state);
    // O modo do método de entrada (vazio sem fcitx5): com ele o texto é o dele, mesmo com um layout só.
    void setInputMode(const InputMode &mode);
    const KeyboardState &state() const { return m_state; }

    QString text() const;
    QVariantList rows() const;
    int count() const { return int(m_state.layouts.size()); }

    // O clique numa linha (mod: OnMouseUp, 64543-64565): pede o layout e fecha o painel.
    Q_INVOKABLE void activate(int index);
    // A última linha (mod: 64550): as Configurações do Sistema no idioma e teclado; fecha o painel.
    Q_INVOKABLE void openSettings();

signals:
    void changed();
    void layoutRequested(int index);
    void settingsRequested();
    void closeRequested();
    // O layout mudou com a mesma lista (mod: `told`, 110614): a bolha que a ilha minimizada diz.
    void announced(const QString &text);

private:
    void update(const KeyboardState &state, const InputMode &mode);

    KeyboardState m_state;
    InputMode m_mode;
};
