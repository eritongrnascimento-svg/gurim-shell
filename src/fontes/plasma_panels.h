// Os painéis do Plasma, em qualquer borda e tela (decisão 0009): enquanto a dock está ligada eles saem, e voltam iguais quando ela desliga. O Plasma não sabe desligar um painel,
// só removê-lo; então a parte dele nos dois arquivos de configuração do Plasma é guardada numa
// pasta da Ilha e tirada dos arquivos, e depois devolvida. Os arquivos só valem com o plasmashell
// parado (ele os regrava ao sair), por isso cada troca o para, mexe e o inicia de novo: a área de
// trabalho pisca por alguns segundos.
//
// Aqui: as contas sobre o texto dos arquivos, as duas trocas (com os caminhos e o jeito de parar o
// plasmashell dados de fora: os testes usam arquivos temporários e um que só anota), e a porta que
// o aplicativo usa, que faz a troca fora do fio da interface.
#pragma once

#include <QList>
#include <QObject>
#include <QString>

#include <functional>
#include <optional>

class QThread;

namespace plasmapanels {
// Um pedaço de um arquivo de configuração: os grupos tirados e o resto, cada um como estava.
struct Cut {
    QString rest, taken;
};
// Os grupos dos painéis `ids` em plasma-org.kde.plasma.desktop-appletsrc ("[Containments][id]" e o
// que há dentro: os widgets, a bandeja) e em plasmashellrc ("[PlasmaViews][Panel id]").
Cut cutPanels(const QString &applets, const QList<int> &ids);
Cut cutViews(const QString &views, const QList<int> &ids);
// Os números em uso num appletsrc: os dos painéis e áreas de trabalho e os dos widgets (o Plasma
// tira todos da mesma contagem).
QList<int> idsIn(const QString &applets);
// Os painéis guardados num pedaço tirado por cutPanels.
QList<int> panelIds(const QString &taken);

struct Backup {
    QString applets, views;
};
// O guardado com números que não batem em nenhum de `used`: sem o painel, o Plasma dá os números
// dele ao próximo painel ou widget criado. Sem batida, devolve igual.
Backup renumbered(const Backup &backup, const QList<int> &used);

// Os painéis que o plasmashell relata (kQuery: um id por linha).
extern const QString kQuery;
QList<int> reportedPanels(const QString &reply);

struct Files {
    QString applets, views; // os dois arquivos do Plasma
    QString backup;         // a pasta da Ilha onde o guardado fica
};
// Os arquivos de verdade: ~/.config e ~/.local/share/ilha/painel-do-plasma.
Files systemFiles();

struct Shell {
    std::function<bool()> stop;  // para o plasmashell e espera sair; falso se não saiu
    std::function<void()> start; // inicia de novo (se estava rodando)
};
// O plasmashell de verdade: pelo systemd quando a unidade está ativa, senão kquitapp6 e kstart.
Shell systemShell();

bool hidden(const Files &files);
// Guarda e tira os painéis `ids`. Não faz nada se já há um guardado (nunca o regrava). Falso se não
// deu: nesse caso nada foi tirado.
bool hide(const Files &files, const QList<int> &ids, const Shell &shell);
// Devolve o guardado e o apaga. Não faz nada (nem para o plasmashell) sem guardado.
bool restore(const Files &files, const Shell &shell);
}

// A porta do aplicativo. Os pedidos repetidos não fazem nada; um pedido durante uma troca espera.
class PlasmaPanels : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    // Tira todos os painéis.
    virtual void hide() = 0;
    virtual void restore() = 0;
};

class SystemPlasmaPanels : public PlasmaPanels {
    Q_OBJECT
public:
    explicit SystemPlasmaPanels(QObject *parent = nullptr);
    ~SystemPlasmaPanels() override; // espera a troca em curso: o plasmashell não fica parado
    void hide() override;
    void restore() override;

private:
    void apply();
    std::optional<bool> m_wanted; // tirar (true) ou devolver; vazio: nada pedido ainda
    std::optional<bool> m_tried;  // o último pedido já tentado, para não repetir o que falhou
    QThread *m_job = nullptr;
    int m_asked = 0; // perguntas ao plasmashell sem painel na resposta
};
