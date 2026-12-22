// As áreas de trabalho virtuais da ilha (islandDesktops e islandNoticeDesktop; mod: VirtualDesktops,
// DesktopsJob, DesktopRenameRequest e DesktopsPanel, 65561-66231, e o item dos pontos, 105776):
// os pontos na pílula (a atual mais comprida), a roda que troca de uma em uma, e o painel aberto
// pelo clique, com cada área (um clique vai a ela, o lápis a renomeia, o "x" a fecha), "Nova área
// de trabalho" e "Visão de tarefas". Quem fala com o sistema é o aplicativo (os sinais
// switchRequested, createRequested, removeRequested, renameRequested e overviewRequested): a lista
// vem de quem a lê (desktops_binding.h).
#pragma once

#include "desktops_state.h"

#include <QObject>
#include <QString>
#include <QVariantList>

class DesktopsModel : public QObject {
    Q_OBJECT
    // As linhas das áreas no painel: {index, id, name (o próprio, "" sem), text (o próprio ou
    // "Área de trabalho N"), current}.
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)
    // A posição da atual (-1 se não se sabe).
    Q_PROPERTY(int current READ current NOTIFY changed)
    // O nome da atual, a dica do item na pílula (mod: 110704).
    Q_PROPERTY(QString currentName READ currentName NOTIFY changed)
    // Não a última, e não enquanto a atual não é conhecida (mod: CanRemove, 66224).
    Q_PROPERTY(bool canRemove READ canRemove NOTIFY changed)
    // O lápis aparece onde o sistema deixa renomear (mod: RenameShown, 66084): com o KWin.
    Q_PROPERTY(bool canRename READ canRename NOTIFY changed)
    Q_PROPERTY(int maxNameLength READ maxNameLength CONSTANT)

public:
    using QObject::QObject;

    // Quantos caracteres tem o nome (mod: kMaxDesktopName, 65774).
    static constexpr int kMaxName = 64;
    // Quanto tempo o aviso de uma área trocada fica (mod: kDesktopNoticeMs, 65629).
    static constexpr double kNoticeSeconds = 1.5;

    // "Área de trabalho 2": o nome de uma sem nome própria (mod: DesktopName, 65617).
    Q_INVOKABLE static QString defaultName(int index);
    // O nome como se digitou: sem espaços nas pontas, até kMaxName (mod: CleanDesktopName, 65806).
    static QString cleanName(const QString &typed);
    // O aviso da área `index`: "Área de trabalho 2" sobre o nome dela ou, sem nome, o lugar entre
    // as outras ("2 / 4") (mod: DesktopNoticeText, 65633).
    static QString noticeTitle(int index);
    static QString noticeText(const DesktopsState &state, int index);

    void setState(const DesktopsState &state);
    const DesktopsState &state() const { return m_state; }

    QVariantList rows() const;
    int count() const { return int(m_state.desktops.size()); }
    int current() const { return m_state.current(); }
    QString currentName() const;
    bool canRemove() const { return count() > 1 && current() >= 0; }
    bool canRename() const { return m_state.available; }
    int maxNameLength() const { return kMaxName; }

    // A roda sobre o item: a próxima (+1) ou a anterior (-1), uma por dente, sem passar das pontas
    // (mod: StepVirtualDesktop, 65698, e o 119975). Giros rápidos contam a partir da última pedida,
    // não da que o KWin ainda não confirmou.
    Q_INVOKABLE void step(int steps);
    // Vai à área (mod: SwitchVirtualDesktop, 65734: nada se já é a atual ou não existe).
    Q_INVOKABLE void switchTo(int index);
    // O clique na linha: vai à área e fecha o painel (mod: OnMouseUp, 65980-66031).
    Q_INVOKABLE void activate(int index);
    // O "x": fecha a área e o painel (mod: 66014-66025).
    Q_INVOKABLE void remove(int index);
    // "Nova área de trabalho" (mod: 66028) e "Visão de tarefas" (mod: 66030): fecham o painel.
    Q_INVOKABLE void create();
    Q_INVOKABLE void showOverview();
    // Enter no nome digitado (mod: SaveName, 66121): sem mudança, nada se pede.
    Q_INVOKABLE void rename(int index, const QString &typed);

signals:
    void changed();
    void switchRequested(const QString &id);
    void createRequested();
    void removeRequested(const QString &id);
    void renameRequested(const QString &id, const QString &name);
    void overviewRequested();
    void closeRequested();

private:
    DesktopsState m_state;
    // A área já pedida e que o KWin ainda não confirmou (ou -1).
    int m_target = -1;
};
