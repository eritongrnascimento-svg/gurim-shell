// Os comandos do usuário (islandCommands; mod: UserCommand, CommandOpenJob e CommandsPanel,
// 52632-54047, o ícone e os botões na pílula, 105868, e a dica, 110777): atalhos que a pessoa
// cria para programas, arquivos, pastas, links ou uma linha de comando, cada um com nome, ícone
// e, se quiser, um botão próprio na pílula e teclas que o rodam de qualquer lugar (#6165). Nada
// roda sozinho. Aqui a lista, o formulário (nome, o que abre, argumentos, o botão, as teclas) e
// o que cada clique faz; quem guarda a lista e registra as teclas é o aplicativo
// (commands_binding.h), e quem abre as coisas é o ProcessLauncher (issue 108), nunca um QProcess
// daqui.
#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

#include <functional>

class ProcessLauncher;

struct UserCommand {
    qint64 id = 0;
    // Uma linha de comando (no mod, rodada no cmd) em vez de abrir algo.
    bool terminal = false;
    // Um botão próprio na pílula (só se escolhido).
    bool pinned = false;
    QString name;
    QString target;
    QString arguments;
    // De onde vem o ícone: o nome no tema ou um caminho (mod: iconPath, 52651); vazio, o glifo do
    // tipo. Achado ao ler, nunca guardado.
    QString icon;
    // As teclas que o rodam de qualquer lugar (CommandKeys); 0 para nenhuma.
    int shortcut = 0;
    bool operator==(const UserCommand &) const = default;
};

class CommandsModel : public QObject {
    Q_OBJECT
    // Cada comando: id, name, target, arguments, terminal, pinned, shortcut, shortcutText, icon (o
    // endereço da imagem, "" sem), glyph (o ícone do tipo) e what (o que ele faz, em uma linha).
    Q_PROPERTY(QVariantList commands READ commands NOTIFY changed)
    // Os que têm botão na pílula: index (o lugar na lista), name, icon, glyph e tip.
    Q_PROPERTY(QVariantList pinnedButtons READ pinnedButtons NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int maxLength READ maxLength CONSTANT)
    // O formulário (mod: m_typing e os campos, 53770-53800); `editingId` 0 é um novo.
    Q_PROPERTY(bool typing READ typing NOTIFY formChanged)
    Q_PROPERTY(double editingId READ editingId NOTIFY formChanged)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY formChanged)
    Q_PROPERTY(QString target READ target WRITE setTarget NOTIFY formChanged)
    Q_PROPERTY(QString arguments READ arguments WRITE setArguments NOTIFY formChanged)
    Q_PROPERTY(bool terminal READ terminal WRITE setTerminal NOTIFY formChanged)
    Q_PROPERTY(bool pinOnPill READ pinOnPill WRITE setPinOnPill NOTIFY formChanged)
    Q_PROPERTY(QString shortcutText READ shortcutText NOTIFY formChanged)
    Q_PROPERTY(bool hasShortcut READ hasShortcut NOTIFY formChanged)
    Q_PROPERTY(bool recording READ recording NOTIFY formChanged)
    // O que deu errado por último (uma execução que não começou, o formulário).
    Q_PROPERTY(QString status READ status NOTIFY formChanged)
    // O comando rodado agora há pouco: o visto por um instante (mod: m_ranId, 53793).
    Q_PROPERTY(double ranId READ ranId NOTIFY ranChanged)

public:
    explicit CommandsModel(QObject *parent = nullptr);

    static constexpr int kMaxText = 1024;         // mod: kMaxCommandText (52657)
    static constexpr int kMaxShortcuts = 16;      // mod: kMaxCommandShortcuts (52660)
    static constexpr int kMaxDropped = 8;         // mod: kMaxDroppedCommands (117458)
    static constexpr int kRanSeconds = 1500;      // mod: o visto de uma execução, 53236

    // O valor guardado (mod: "commands", RecordOfCommand, 52776): id, linha de comando, na
    // pílula, nome, o que abre, argumentos e, só com teclas, elas; uma entrada por linha.
    void setText(const QString &text);
    QString text() const;

    // Quem abre as coisas (a porta de verdade ou a de teste); sem ela, nada abre.
    void setLauncher(ProcessLauncher *launcher) { m_launcher = launcher; }
    // De onde vem o ícone de um comando (mod: CommandIconPath, 52675): o que abre e se é uma linha de
    // comando; vazio, o glifo do tipo.
    void setIconResolver(std::function<QString(const QString &target, bool terminal)> resolver);
    // As teclas da ilha, para as de um comando não colidirem (mod: CommandShortcutClashOf, 52808):
    // Meta+N e Meta+A ligados, o de minimizar e o de deixar os cliques passarem (0: desligado).
    struct IslandKeys {
        bool metaN = false;
        bool metaA = false;
        int minimize = 0;
        int clickThrough = 0;
    };
    void setIslandKeys(const IslandKeys &keys) { m_islandKeys = keys; }
    // Quem tem as teclas além da ilha ("Componente: ação"), para avisar; vazio: ninguém.
    void setTakenBy(std::function<QString(int combo)> takenBy) { m_takenBy = std::move(takenBy); }
    // Se estas teclas são de uma das da ilha que estão ligadas (as da ilha vêm antes das dos comandos).
    bool islandHolds(int combo) const;
    // Se algum comando tem estas teclas (a checagem inversa: a ilha recusa as que um comando usa).
    bool usesShortcut(int combo) const;
    // As teclas dos comandos que têm (as primeiras kMaxShortcuts), na ordem da lista.
    QList<int> shortcuts() const;

    QVariantList commands() const;
    QVariantList pinnedButtons() const;
    int count() const { return int(m_commands.size()); }
    int maxLength() const { return kMaxText; }
    const QList<UserCommand> &list() const { return m_commands; }

    bool typing() const { return m_typing; }
    double editingId() const { return double(m_editingId); }
    QString name() const { return m_name; }
    QString target() const { return m_target; }
    QString arguments() const { return m_arguments; }
    bool terminal() const { return m_terminalForm; }
    bool pinOnPill() const { return m_pinForm; }
    QString shortcutText() const;
    bool hasShortcut() const { return m_shortcutForm != 0; }
    bool recording() const { return m_recording; }
    QString status() const { return m_status; }
    double ranId() const { return double(m_ranId); }
    void setName(const QString &name);
    void setTarget(const QString &target);
    void setArguments(const QString &arguments);
    void setTerminal(bool terminal);
    void setPinOnPill(bool pin);

    // O painel abrindo (mod: OnOpen, 53078): sem formulário e sem aviso.
    void setOpen(bool open);

    // "Novo comando" (id 0) ou a edição de um (mod: StartTyping, 53424).
    Q_INVOKABLE void startTyping(double id);
    // O formulário fechado (mod: StopTyping, 53451).
    Q_INVOKABLE void stopTyping();
    // Esc (mod: OnKey, 53196): as teclas esperadas desistem, ou o formulário fecha; falso se nada
    // havia a fechar (o Esc segue para fechar o painel).
    Q_INVOKABLE bool escape();
    // Guardado (mod: Commit, 53466): sem o que abre, nada; sem nome, o que abre o nomeia; falso
    // se não guardou.
    Q_INVOKABLE bool commit();
    // O arquivo escolhido no seletor: o que o formulário abre, e o nome dele se ainda não tem
    // (mod: OnAppMessage, 53244).
    Q_INVOKABLE void choose(const QUrl &file);
    // Rodado (mod: Part::Run, 53158): verdadeiro se começou.
    Q_INVOKABLE bool run(double id);
    // O botão da pílula (mod: Island::OnClick, 118585).
    Q_INVOKABLE bool runPinned(int index);
    // As teclas de um comando, de onde a pessoa estiver (mod: WM_APP_SHORTCUT 5, 118698).
    bool runShortcut(int combo);
    Q_INVOKABLE void togglePin(double id);
    Q_INVOKABLE void remove(double id);
    // O botão das teclas do formulário (mod: SetRecording, 53356): a próxima tecla vai para cá.
    Q_INVOKABLE void toggleRecording();
    Q_INVOKABLE void clearShortcut();
    // Uma tecla apertada enquanto espera as teclas (mod: OnShortcutRecorded, 53375): Esc desiste,
    // sem Meta, Ctrl ou Alt espera por outras, e as que colidem avisam.
    Q_INVOKABLE void recordKey(int qtKey, int qtModifiers);
    // Arquivos, pastas, atalhos ou links soltos na pílula (mod: AddDroppedCommands, 117465): cada
    // um vira um comando com botão na pílula, com o nome dele; um que já existe só ganha o botão.
    // Quantos entraram ou ganharam o botão (no máximo kMaxDropped).
    Q_INVOKABLE int addDropped(const QList<QUrl> &urls);
    // O nome de um solto (mod: DroppedCommandName, 67941).
    static QString droppedName(const QString &target);
    // Só para os testes e o aplicativo: o texto do que ele abre como a pessoa escreveu (~ e $VAR
    // expandidos, aspas tiradas; mod: ExpandedAsNative, 52692).
    static QString expanded(const QString &target, bool unquote = true);
    // O que o shell recebe para uma linha de comando (mod: KomorebiThreadProc, 40870): roda a linha
    // e, se ela sai com erro, mostra o que imprimiu num terminal; e o texto entre aspas simples.
    static QString lineScript(const QString &line);
    static QString shellQuoted(const QString &text);

signals:
    void changed();
    void formChanged();
    void ranChanged();
    // A lista mudou aqui: o aplicativo a guarda.
    void edited();
    // As teclas dos comandos mudaram (o aplicativo as registra).
    void shortcutsChanged();

private:
    enum Clash { None, MetaL, MetaNA, IslandKey, OtherCommand, Full };
    Clash clashOf(int combo, qint64 id) const;
    static QString clashText(Clash clash, int combo);
    UserCommand *find(qint64 id);
    const UserCommand *find(qint64 id) const;
    bool start(const UserCommand &command);
    void changedList(bool shortcutsToo = true);
    void stopRecording();
    void setStatus(const QString &status);
    QString iconOf(const UserCommand &command) const;
    qint64 newId();

    QList<UserCommand> m_commands;
    ProcessLauncher *m_launcher = nullptr;
    std::function<QString(const QString &, bool)> m_icons;
    std::function<QString(int)> m_takenBy;
    IslandKeys m_islandKeys;
    bool m_typing = false;
    qint64 m_editingId = 0;
    QString m_name;
    QString m_target;
    QString m_arguments;
    bool m_terminalForm = false;
    bool m_pinForm = false;
    int m_shortcutForm = 0;
    bool m_recording = false;
    QString m_status;
    qint64 m_ranId = 0;
    QTimer m_ranTimer;
    qint64 m_lastId = 0;
};
