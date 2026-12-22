// A lixeira (islandRecycleBin e islandRecycleMinSize; mod: RecycleBinPanel, RecycleBinShown e
// RecycleBinText, 62549-62855 e 60495-60556): quantos itens ela tem e quanto pesam, o painel
// com "Abrir" e "Esvaziar" (o primeiro clique pergunta por 4 s, o segundo esvazia) e o item na
// pílula, que só aparece com o tamanho escolhido nela. Quem conta e esvazia de verdade é o
// aplicativo (recycle_binding.h, com a fonte do sistema): o modelo só pede (countRequested,
// emptyRequested, openRequested) e recebe de volta (setContents, emptyFinished).
#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>

class RecycleBinModel : public QObject {
    Q_OBJECT
    // O que tem, como foi contado por último (mod: g_recycleItems e g_recycleKilobytes, 60506;
    // -1 itens: ainda não contada).
    Q_PROPERTY(qlonglong items READ items NOTIFY changed)
    Q_PROPERTY(qlonglong kilobytes READ kilobytes NOTIFY changed)
    // A linha sob o título do painel (mod: Draw, 62631-62639), e a contagem ao lado do ícone na
    // pílula (vazia quando não há nada, 102085).
    Q_PROPERTY(QString text READ text NOTIFY changed)
    Q_PROPERTY(QString count READ count NOTIFY changed)
    Q_PROPERTY(QString tip READ tip NOTIFY changed)
    // Esvaziar: perguntou (4 s), esvaziando, não deu, e o "Esvaziada" dos 3 s depois.
    Q_PROPERTY(bool asking READ asking NOTIFY changed)
    Q_PROPERTY(bool emptying READ emptying NOTIFY changed)
    Q_PROPERTY(bool failed READ failed NOTIFY changed)
    Q_PROPERTY(bool justDone READ justDone NOTIFY changed)
    // O botão pode ser usado: uma lixeira vazia não tem o que esvaziar (mod 62690).
    Q_PROPERTY(bool canEmpty READ canEmpty NOTIFY changed)

public:
    explicit RecycleBinModel(QObject *parent = nullptr);

    // Mod: kRecycleMinMegabytes (35363).
    static constexpr int kMinMegabytes[] = {0, 100, 500, 1024, 5120};
    static constexpr int kAskMs = 4000;  // kAskMs, 62794
    static constexpr int kDoneMs = 3000; // kDoneMs, 62796

    // islandRecycleMinSize (um índice de kMinMegabytes; mod: o limite em SetIslandPref, 98272).
    void setMinSizeChoice(int choice);
    // O item aparece com o tamanho escolhido nela (mod: RecycleBinShown, 60511): "sempre" é 0 MB.
    bool sizeEnough() const;

    qlonglong items() const { return m_items; }
    qlonglong kilobytes() const { return m_kilobytes; }
    QString text() const;
    QString count() const;
    QString tip() const;
    bool asking() const { return m_asking; }
    bool emptying() const { return m_emptying; }
    bool failed() const { return m_failed; }
    bool justDone() const { return m_justDone; }
    bool canEmpty() const { return m_items != 0 && !m_emptying; }

    // "12 itens · 1,2 GB" ou "Vazia" (mod: RecycleBinText, 60543); o tamanho como o do Windows:
    // três algarismos, e "bytes" abaixo de 1 KB.
    static QString describe(qlonglong items, qlonglong kilobytes);
    // Os tempos de 4 s e 3 s, mais curtos nos testes.
    void setDelays(int askMs, int doneMs);

    // A contagem nova (mod: OnRecycleCounted, 102049-102077).
    void setContents(qlonglong items, qlonglong kilobytes);
    // O painel abrindo (mod: OnOpen, 62584, e a contagem de novo ao abrir, 118572) e fechando
    // (OnClose, 62592): a pergunta some.
    void panelOpened();
    void panelClosed();
    // O clique em "Abrir" (mod 62721): o painel fecha e o gerenciador de arquivos abre.
    Q_INVOKABLE void open();
    // O clique em "Esvaziar" (mod 62726-62739): o primeiro pergunta; o segundo esvazia.
    Q_INVOKABLE void emptyClicked();
    // O fim do esvaziamento (mod: WM_APP_RECYCLE_EMPTIED, 62757): `ok` se deu certo.
    void emptyFinished(bool ok);

signals:
    void changed();
    // O item entrou ou saiu da pílula (o tamanho mudou, ou a contagem chegou).
    void shownChanged();
    void countRequested();
    void emptyRequested();
    // O lugar a abrir (mod: shell:RecycleBinFolder, 62723): trash:/, do KDE; quem abre é o aplicativo.
    void openRequested(const QUrl &url);
    void closeRequested();
    // Esvaziou: o painel deixa o ícone pular uma vez (mod 62617-62622).
    void emptiedOk();

private:
    qlonglong m_items = -1;
    qlonglong m_kilobytes = 0;
    int m_minSize = 0;
    bool m_asking = false, m_emptying = false, m_failed = false, m_justDone = false;
    bool m_shown = true;
    QTimer m_askTimer, m_doneTimer;
};
