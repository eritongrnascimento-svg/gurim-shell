// O botão de energia (islandPower e as sete opções dele; mod: PowerPanel, PowerAction, PowerAsks e
// OnlyPowerAction, 49089-49686, o item, 105694, e o clique, 118091 e 118490): o menu com suspender,
// hibernar, reiniciar, desligar, bloquear e sair, cada um com a sua opção; reiniciar, desligar e sair
// perguntam antes (islandPowerConfirm), com a pergunta aberta sob a linha. Com só uma ação ligada,
// um clique no botão a executa, sem o menu, a menos que ela pergunte. Quem pede ao sistema é o
// aplicativo (power_binding.h, com SessionPower): o modelo só decide e pede (runRequested), depois
// que o menu fechou (mod: Run, 49481: o menu fecha e a ação roda 380 ms depois).
//
// O que o sistema não faz (SessionPower::allowed) não vale como ligado: a linha fica esmaecida e sem
// clique, e não conta para o botão (o mod só esconde o Hibernar, quando o Windows não deixa).
#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <functional>

class PowerModel : public QObject {
    Q_OBJECT
    // As linhas das ações ligadas, na ordem do mod: {action, name, icon, allowed, separator}. O
    // separador vem antes da primeira de bloquear e sair quando há outra acima (mod: Layout, 49524).
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    // A linha que pergunta (-1: nenhuma), e a pergunta, o aviso e o botão dela.
    Q_PROPERTY(int confirm READ confirm NOTIFY changed)
    Q_PROPERTY(QString question READ question NOTIFY changed)
    Q_PROPERTY(QString confirmName READ confirmName NOTIFY changed)
    Q_PROPERTY(QString hint READ hint CONSTANT)
    // O nome do botão na dica (mod: kPillGroupInfo, 42101).
    Q_PROPERTY(QString tip READ tip CONSTANT)

public:
    // A ordem de PowerAction (mod, 49096); a mesma de SessionPower::Action.
    enum Action { Sleep, Hibernate, Restart, ShutDown, Lock, SignOut, Count };
    Q_ENUM(Action)
    // O tempo entre fechar o menu e rodar (mod: SetTimer, 49483).
    static constexpr int kRunDelayMs = 380;

    explicit PowerModel(QObject *parent = nullptr);

    // As opções: islandPowerSleep... (cada ação), islandPowerConfirm.
    void setActionOn(int action, bool on);
    void setConfirmWanted(bool wanted);
    // O que o sistema permite (vem de SessionPower).
    void setAllowed(int action, bool allowed);
    // O mesmo tempo, mais curto nos testes.
    void setRunDelay(int ms) { m_runTimer.setInterval(ms); }

    QVariantList rows() const;
    int confirm() const { return m_confirm; }
    QString question() const;
    QString confirmName() const;
    static QString hint();
    static QString tip();
    static QString name(int action);
    static QString iconName(int action);

    // Ligada nas opções e permitida pelo sistema (mod: PowerActionOn e IsHibernateAllowed).
    bool usable(int action) const;
    // Pergunta antes (mod: PowerAsks, 49131).
    bool asks(int action) const;
    // A única ação que vale, ou -1 (mod: OnlyPowerAction, 49200).
    int only() const;
    // O item na pílula: a opção ligada e alguma ação que valha (mod 101361).
    bool itemShown() const { return m_wanted && anyUsable(); }
    bool anyUsable() const;
    void setWanted(bool wanted);
    bool wanted() const { return m_wanted; }
    // O clique no botão roda a ação sozinha, sem o menu (mod: 118091 e 118490).
    bool runsOnClick() const;
    // O clique no botão que roda a única ação (mod 118492): pede e não abre nada.
    void runOnly();

    // O menu abrindo e fechando (mod: OnOpen, 49313): a pergunta some, e o sistema é perguntado de novo.
    Q_INVOKABLE void panelOpened();
    void panelClosed();
    // O clique numa linha (mod: OnMouseUp, 49355): a que pergunta abre (ou fecha) a pergunta; as
    // outras fecham o menu e rodam. A que o sistema não faz não é nada.
    Q_INVOKABLE void activate(int action);
    // "Cancelar" (mod 49344) e o botão da pergunta (mod 49348); Esc fecha a pergunta e Enter a
    // confirma (mod: OnKey, 49364); `escape` diz se havia pergunta a fechar.
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void confirmed();
    Q_INVOKABLE bool escape();

signals:
    void changed();
    // O item entrou ou saiu da pílula, ou o clique passou a abrir (ou a não abrir) o menu.
    void shownChanged();
    void closeRequested();
    // O sistema deve ser perguntado de novo (o menu abriu).
    void refreshRequested();
    // O menu fechou e a ação deve rodar agora (SessionPower::run).
    void runRequested(int action);

private:
    void run(int action);
    void apply(const std::function<void()> &change);

    bool m_on[Count] = {true, true, true, true, true, true};
    bool m_allowed[Count] = {true, true, true, true, true, true};
    bool m_confirmWanted = true;
    bool m_wanted = false;
    int m_confirm = -1;
    int m_pending = -1;
    QTimer m_runTimer;
};
