// Fonte do sistema: a cor do aplicativo em primeiro plano (a barra de título ou o ícone),
// para a opção "Cores seguindo o app da frente" (islandWindowColor).
#pragma once

#include <QColor>
#include <QObject>

class WindowColorSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    // Falso: a opção fica esmaecida com o motivo "Ainda não disponível".
    virtual bool available() const = 0;
    // Inválida quando não há janela em primeiro plano ou ela não tem cor a seguir.
    virtual QColor color() const = 0;

signals:
    void changed();
};

// O estado das janelas chega com o script do KWin da tarefa 11 (decisão 0002).
// Até lá não há de onde ler a cor: a fonte se declara indisponível.
class NoWindowColor : public WindowColorSource {
    Q_OBJECT
public:
    using WindowColorSource::WindowColorSource;

    bool available() const override { return false; }
    QColor color() const override { return {}; }
};
