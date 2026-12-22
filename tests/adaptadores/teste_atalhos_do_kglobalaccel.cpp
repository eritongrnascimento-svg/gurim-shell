// A leitura dos atalhos globais do Plasma (o "Do Plasma" do painel dos atalhos) contra um
// KGlobalAccel falso no barramento privado: allComponents e allShortcutInfos, como o
// org.kde.kglobalaccel do Plasma 6 os responde. Nada é registrado nem mudado.
#include "apoio/teste.h"
#include "fake_dbus_service.h"
#include "fontes/shortcut_source.h"

#include <QKeySequence>

namespace {
// Um KGlobalShortcutInfo no fio: (ssssssaiai).
struct InfoFalsa {
    QString acao, nome, componente, nomeDoComponente;
    QList<int> teclas;
};
} // namespace
Q_DECLARE_METATYPE(InfoFalsa)

QDBusArgument &operator<<(QDBusArgument &arg, const InfoFalsa &i)
{
    arg.beginStructure();
    arg << i.acao << i.nome << i.componente << i.nomeDoComponente << QStringLiteral("default")
        << QStringLiteral("Default Context") << i.teclas << i.teclas;
    arg.endStructure();
    return arg;
}
const QDBusArgument &operator>>(const QDBusArgument &arg, InfoFalsa &)
{
    return arg; // só o serviço falso escreve
}

namespace {
struct FakeKGlobalAccel : FakeDbusService {
    explicit FakeKGlobalAccel(const QList<std::pair<QString, QList<InfoFalsa>>> &componentes)
        : FakeDbusService(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("kglobalaccel")),
                          QStringLiteral("org.kde.kglobalaccel"))
    {
        qDBusRegisterMetaType<InfoFalsa>();
        qDBusRegisterMetaType<QList<InfoFalsa>>();
        methods[QStringLiteral("org.kde.KGlobalAccel.allComponents")] = [componentes](const QDBusMessage &m) {
            QList<QDBusObjectPath> caminhos;
            for (const auto &[nome, acoes] : componentes)
                caminhos << QDBusObjectPath(QStringLiteral("/component/") + nome);
            return m.createReply(QVariant::fromValue(caminhos));
        };
        methods[QStringLiteral("org.kde.kglobalaccel.Component.allShortcutInfos")] = [componentes](const QDBusMessage &m) {
            for (const auto &[nome, acoes] : componentes)
                if (m.path().endsWith(u'/' + nome))
                    return m.createReply(QVariant::fromValue(acoes));
            return m.createErrorReply(QDBusError::UnknownObject, m.path());
        };
    }
};

int tecla(QKeyCombination k)
{
    return k.toCombined();
}
} // namespace

class TesteAtalhosDoKGlobalAccel : public QObject {
    Q_OBJECT

    // Lê e espera a resposta: [teclas = o que faz], ou "sem resposta".
    static QStringList le()
    {
        QStringList saida;
        bool veio = false;
        QObject contexto;
        readGlobalShortcuts(QDBusConnection::sessionBus(), &contexto, [&](const QList<QStringList> &achados, bool ok) {
            veio = true;
            if (!ok)
                saida << QStringLiteral("sem resposta");
            for (const QStringList &a : achados)
                saida << a.value(0) + QStringLiteral(" = ") + a.value(1);
        });
        if (!QTest::qWaitFor([&] { return veio; }, 5000))
            saida << QStringLiteral("não respondeu a tempo");
        return saida;
    }

private slots:
    // Cada tecla de cada ação, com o nome do componente; as sem tecla ficam de fora; a ordem é a
    // dos componentes.
    void osAtalhosDeCadaComponente()
    {
        FakeKGlobalAccel kglobalaccel({
            {QStringLiteral("kwin"),
             {{QStringLiteral("Window Close"), QStringLiteral("Fechar a janela"), QStringLiteral("kwin"), QStringLiteral("KWin"),
               {tecla(Qt::ALT | Qt::Key_F4)}},
              {QStringLiteral("Nada"), QStringLiteral("Sem tecla"), QStringLiteral("kwin"), QStringLiteral("KWin"), {}}}},
            {QStringLiteral("kmix"),
             {{QStringLiteral("mic_mute"), QStringLiteral("Silenciar microfone"), QStringLiteral("kmix"),
               QStringLiteral("Volume do áudio"), {tecla(Qt::META | Qt::Key_M), tecla(Qt::CTRL | Qt::SHIFT | Qt::Key_M)}}}},
            {QStringLiteral("vazio"), {}},
        });
        QCOMPARE(le(), (QStringList{"Alt+F4 = KWin: Fechar a janela", "Meta+M = Volume do áudio: Silenciar microfone",
                                    "Ctrl+Shift+M = Volume do áudio: Silenciar microfone"}));
        QCOMPARE(kglobalaccel.unhandled, QStringList());
    }

    // Uma interface mudada (outra assinatura) também não serve.
    void comAInterfaceMudada()
    {
        FakeKGlobalAccel kglobalaccel({{QStringLiteral("kwin"), {}}});
        kglobalaccel.methods[QStringLiteral("org.kde.kglobalaccel.Component.allShortcutInfos")] = [](const QDBusMessage &m) {
            return m.createReply(QStringList{QStringLiteral("outra coisa")});
        };
        QCOMPARE(le(), QStringList{"sem resposta"});
    }

    // Sem o KGlobalAccel no barramento, a resposta diz que não veio (decisão 0002).
    void semOServico()
    {
        QCOMPARE(le(), QStringList{"sem resposta"});
    }
};

ILHA_DBUS_TEST_MAIN(TesteAtalhosDoKGlobalAccel)
#include "teste_atalhos_do_kglobalaccel.moc"
