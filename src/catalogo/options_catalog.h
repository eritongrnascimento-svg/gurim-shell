// O catálogo de opções em uso: lê catalogo/catalogo.json (embutido no executável) e
// responde, sem depender de tela, o que as Configurações oferecem: as abas, as linhas
// de cada aba ou de uma busca, o valor de cada opção, se ela está esmaecida e por quê,
// e o que "Sim, mudar" altera. Também dá ao armazenamento a lista de chaves.
// Formato do catálogo: catalogo/LEIAME.md.
#pragma once

#include "armazenamento/app_places.h"
#include "armazenamento/settings_store.h"

#include <QHash>
#include <QJsonObject>
#include <QStringList>
#include <QVariant>

// As opções da aba Animações, guardadas juntas em animationsIsland:
// 1 + ligado + nível × 2 + quadros × 8 + velocidade × 32; 0 ou menos: ainda não gravado,
// valem os padrões (mod, 2973-2994).
struct PackedAnimations {
    int on = 1, level = 0, frames = 0, speed = 125;

    explicit PackedAnimations(int stored)
    {
        if (stored <= 0)
            return;
        const int x = stored - 1;
        on = x & 1;
        level = (x >> 1) & 3;
        frames = (x >> 3) & 3;
        speed = x >> 5;
    }
    int pack() const { return 1 + on + level * 2 + frames * 8 + speed * 32; }
};

class OptionsCatalog : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList tabs READ tabs NOTIFY tabsChanged)
    // Muda quando qualquer valor, fato ou "Restaurar" muda: os controles se religam a ela.
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)
    // A opção cujo cartão mostra "Restaurar o que mudou"; vazio quando não há o que desfazer.
    Q_PROPERTY(QString restoreOption READ restoreOption NOTIFY revisionChanged)
public:
    // Todas as chaves guardadas, com o padrão do mod, sem repetição.
    static QList<OptionSpec> storageOptions();

    explicit OptionsCatalog(SettingsStore *store, QObject *parent = nullptr);
    // O idioma dos textos do catálogo ("pt", "en"...); sem os textos dele, inglês. Padrão: "pt".
    void setLanguage(const QString &code);

    // [{id, title, glyph}], na ordem do mod; Monitores só com duas telas ou mais.
    QVariantList tabs() const;
    int revision() const { return m_revision; }
    QString restoreOption() const { return m_restoreOption; }

    // Estado do sistema, injetado por quem tem a fonte (nunca sondado aqui).
    void setMonitorCount(int count);
    void setFact(const QString &name, bool holds); // nomes em meta.facts
    // Uma fonte do sistema que não respondeu (decisão 0002): estas opções ficam esmaecidas
    // com o motivo, sem "o que mudar". Motivo vazio: a fonte voltou.
    void setSourceMissing(const QStringList &ids, const QString &reason);
    // O que falta ver numa opção que segue ligável (o aviso aparece sob o nome dela, sem esmaecê-la).
    void setSourceNote(const QStringList &ids, const QString &note);

    // As linhas de uma aba, ou de todas as abas quando há busca. Cada linha:
    // id, kind, tab, control (toggle, segmented, list, swatches, slider, placeholder),
    // name, description, follows, glyph (o ícone, para o módulo Ícones), e conforme o controle options [{value, text, disabled}]
    // ou min, max, step, default, unit. Rótulos de seção vêm como kind "label".
    Q_INVOKABLE QVariantList rows(const QString &tab, const QString &search) const;

    // Chave: bool. Escolha e controle deslizante: inteiro. Sem valor guardado: inválido.
    Q_INVOKABLE QVariant value(const QString &id) const;
    Q_INVOKABLE void setValue(const QString &id, const QVariant &value);
    // As teclas de um atalho (as linhas "Teclas"): como se escrevem ("Meta + J"; vazio sem teclas) e o
    // valor a guardar para uma tecla apertada, na codificação do mod (modelo/command_keys.h); 0 se a
    // tecla não serve (um modificador sozinho, ou sem Meta, Ctrl ou Alt).
    Q_INVOKABLE QString keysText(int stored) const;
    Q_INVOKABLE int keysOf(int qtKey, int modifiers) const;

    // {available, dimmed, reason}: o motivo é o texto sob o nome da opção esmaecida.
    Q_INVOKABLE QVariantMap state(const QString &id) const;
    // {title, changes [textos], complete, canChange, page}, sem gravar nada. `page`: o que o motivo abre
    // em vez de mudar algo ("kcm_kwin_effects" no vidro fosco sem o efeito Desfoque; mod: 89914).
    Q_INVOKABLE QVariantMap needs(const QString &id) const;
    // Abre uma página das Configurações do Sistema (só abre: a Ilha não muda os efeitos do KWin).
    Q_INVOKABLE void openSettingsPage(const QString &page) { emit settingsPageRequested(page); }
    // "Sim, mudar" e "Restaurar o que mudou" (algoritmo em meta.applyNeeds).
    Q_INVOKABLE void applyNeeds(const QString &id);
    Q_INVOKABLE void restoreNeeds();
    // Gurim OS: "Restaurar padrões". As abas que têm opções guardadas ([{id, title, glyph}]) e a
    // volta ao padrão de todas as opções das abas escolhidas (os apps fixados na dock, os perfis e
    // as listas não são opções e ficam como estão).
    Q_INVOKABLE QVariantList resettableTabs() const;
    Q_INVOKABLE void resetTabs(const QStringList &tabs);

    // O Assistente de configuração (mod: SetupStep, SetupShows e SetupLines, 41225 e
    // 86218-86405): seis passos, cada um com o seu texto (a linha setup:0, com o título do passo
    // e uma linha por assunto) e as suas opções, que mudam a ilha na hora.
    static constexpr int kSetupSteps = 6;
    Q_INVOKABLE QVariantList setupRows(int step) const;
    // Ao abrir o assistente: guarda os valores de agora, para o Cancelar e o "Manter como está".
    Q_INVOKABLE void startSetup();
    // Concluir mantém tudo; Pular e Cancelar voltam ao que havia. Terminado de um jeito ou de
    // outro, o assistente conta como feito (mod: EndSetup, 86454).
    Q_INVOKABLE void finishSetup(bool cancel);
    // Nesta conta, o assistente nunca terminou. A Ilha não o abre mais sozinha (diferença do mod).
    bool setupPending() const;
    // O aviso das novidades, uma vez por versão com islandWhatsNewNotice ligado (mod:
    // WhatsNewPending e ShowWhatsNewNotice, 73693 e 114317): verdadeiro quando é para mostrar
    // agora, e esta versão fica guardada como avisada (whatsNewTold, no ilharc). Na primeira
    // partida ela fica guardada sem aviso.
    bool takeWhatsNewNotice();
    // O idioma das notas da aba Novidades ("pt", "en"...): o escolhido enquanto a Ilha roda, ou o
    // da ilha (mod: g_notesLanguage, 26030).
    Q_INVOKABLE QString notesLanguage() const;

    // Os botões da linha "Cores próprias" (0 fundo, 1 texto, 2 ícones), sem dar ao QML outras
    // chaves: a cor em "#rrggbb"; escolhida, ela é gravada e o tema passa a "Minhas cores".
    Q_INVOKABLE QString customColor(int which) const;
    Q_INVOKABLE void setCustomColor(int which, const QString &color);
    // A cor própria da letra ("Personalizar…" de choice:LyricsColor): escolhida, passa a valer.
    Q_INVOKABLE QString lyricsColor() const;
    Q_INVOKABLE void setLyricsColor(const QString &color);
    // A cor própria do visualizador ("Personalizar…" de choice:VisualizerColor): escolhida, vale.
    Q_INVOKABLE QString visualizerColor() const;
    Q_INVOKABLE void setVisualizerColor(const QString &color);
    // A cor própria de cada tipo de preenchimento da pílula ("Personalizar…" de choice:FillColor,
    // FillCopyColor e FillChargeColor; `kind` 0 downloads, 1 cópias, 2 carga): escolhida, vale.
    Q_INVOKABLE QString fillColor(int kind) const;
    Q_INVOKABLE void setFillColor(int kind, const QString &color);
    // Os apps que trazem o visualizador (a chave vizApps): {app, on}. O app entra sozinho
    // quando é ouvido; ligado, só os ligados trazem o visualizador.
    Q_INVOKABLE QVariantList vizApps() const;
    Q_INVOKABLE void setVizAppOn(int index, bool on);

    // Posição e ícones por app (as chaves appPlaces, appPlacesFixed e appPlacesBar, no formato do mod,
    // uma por estilo: a do estilo atual). Cada app: {app, place (de 0 a 1), chips (os ícones à mostra),
    // seconds, weekday, date, year (as partes do relógio, as dele ou as de todos), center (o relógio no
    // meio), mediaButtons, mediaTitle, spot (o estilo guarda lugar, borda e tamanho), gap, size,
    // gapOwn, sizeOwn, order (os itens à mostra na ordem dele), ownOrder}.
    Q_INVOKABLE QVariantList appPlaces() const;
    // O título da lista: o do estilo, com quantos apps têm lugar (mod: AppPlacesTitle, 44097).
    Q_INVOKABLE QString appPlacesTitle() const;
    Q_INVOKABLE bool appPlacesKeepSpot() const { return appPlacesStyle() == AppPlacesIsland; }
    QString nameOfKey(const QString &key) const; // o nome de uma opção pela chave dela
    QVariantList appGroupChips(const AppPlace &place) const;
    QVariantList appOrder(const AppPlace &place, const QVariantList &chips) const;
    // Os apps que estiveram em primeiro plano há pouco, sem os que já têm lugar próprio.
    Q_INVOKABLE QStringList recentApps() const;
    void noteForegroundApp(const QString &appId);
    // Entra no lugar de todos, com os ícones de todos (mod: AppPlaceAdd, 90473).
    Q_INVOKABLE void addAppPlace(const QString &appId);
    Q_INVOKABLE void removeAppPlace(int index);
    Q_INVOKABLE void setAppPlace(int index, int dot); // um dos nove pontos da grade
    Q_INVOKABLE void toggleAppGroup(int index, int group); // os grupos do mod (PillGroup)
    Q_INVOKABLE void toggleAppClock(int index, int part);  // 0 segundos, 1 dia da semana, 2 dia e mês, 3 ano
    Q_INVOKABLE void toggleAppClockCenter(int index);
    Q_INVOKABLE void toggleAppMedia(int index, int part); // 0 botões, 1 capa e título
    // A distância das bordas e o tamanho do app; -1 volta ao de todos (mod: 90370-90376).
    Q_INVOKABLE void setAppGap(int index, int pixels);
    Q_INVOKABLE void setAppSize(int index, int percent);
    // Um item uma casa para trás ou para a frente na ordem do app; a ordem de todos o deixa a de todos.
    Q_INVOKABLE void moveAppItem(int index, int group, int step);
    Q_INVOKABLE void resetAppOrder(int index);

    // Os apps que buscam letras (a chave lyricsApps, "1|app" desligado e "0|app" ligado, um por
    // linha; mod: ReadAppSwitches, 56207): {app, on}. O app entra sozinho quando toca algo.
    Q_INVOKABLE QVariantList lyricsApps() const;
    Q_INVOKABLE void setLyricsAppOn(int index, bool on);

    // Nomes citados nas regras que o catálogo não define; vazio em um catálogo são.
    QStringList unresolvedReferences() const;

signals:
    void tabsChanged();
    void revisionChanged();
    // Um botão de uma escolha que não guarda valor (exportar, escolher fonte...).
    void actionRequested(const QString &id, int value);
    void settingsPageRequested(const QString &page);

private:
    static int fillKind(const QString &id);
    struct Change {
        QString key;
        QVariant before, after;
        QString text;
    };
    struct Plan {
        QList<Change> changes;
        bool complete = false;
    };
    using Overlay = QHash<QString, QVariant>;

    QJsonObject option(const QString &id) const;
    QString text(const QJsonValue &texts) const; // no idioma do catálogo
    QVariant stored(const QString &key, const Overlay &overlay) const;
    int prefValue(const QString &pref, const Overlay &overlay) const;
    QVariant optionValue(const QJsonObject &option, const Overlay &overlay) const;
    // A chave e o valor a gravar para dar `value` à opção; chave vazia se nada é guardado.
    std::pair<QString, QVariant> writeFor(const QJsonObject &option, const QVariant &value,
                                          const Overlay &overlay) const;
    bool holds(const QJsonObject &when, const Overlay &overlay) const;
    int dimmingCase(const QJsonObject &option, const Overlay &overlay) const;
    Plan plan(const QJsonObject &option) const;
    QVariantMap row(const QJsonObject &option) const;
    void bump();

    SettingsStore *m_store;
    QJsonObject m_root;
    QHash<QString, QJsonObject> m_byId;
    QHash<QString, QJsonObject> m_byPref; // opções e otherKeys
    QHash<QString, bool> m_facts;
    QHash<QString, QString> m_sourceMissing; // id -> motivo
    QHash<QString, QString> m_sourceNote;    // id -> o que falta ver
    QStringList m_recentApps;
    // A lista do estilo atual (mod: AppPlacesStyleOf, 42805), a chave dela e os apps lidos com o
    // que mudou em todos desde que cada um escolheu os ícones.
    int appPlacesStyle() const;
    QString appPlacesKey() const;
    QList<AppPlace> loadedAppPlaces() const;
    // Lê a lista de appPlaces, muda e grava.
    template <typename Edit> void editAppPlaces(Edit edit);
    int globalClockParts() const;
    // O motivo de a opção não funcionar aqui (catálogo ou fonte do sistema); vazio se funciona.
    QString unavailableReason(const QJsonObject &option) const;
    QString m_language = QStringLiteral("pt");
    QHash<QString, QVariant> m_unsaved;       // escolhas que não são guardadas (storage "none")
    QHash<QString, QVariant> m_setupFrom;     // os valores ao abrir o assistente
    QVariantHash setupItems(int set) const;   // o que um conjunto de itens grava
    QString setupText(int step) const;
    QVariantList whatsNew() const;           // um cartão por versão da Ilha (catalogo/novidades.json)
    int m_monitorCount = 1;
    int m_revision = 0;
    QString m_restoreOption;
    QList<Change> m_restore;
};
