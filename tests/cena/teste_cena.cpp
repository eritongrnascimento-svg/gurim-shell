#include "apoio/teste.h"
#include "modelo/island_model.h"

#include <QSignalSpy>

class TesteCena : public QObject {
    Q_OBJECT
private slots:
    void aPilulaMostraAHoraEm24Horas()
    {
        IslandModel modelo;
        modelo.setNow(QTime(14, 5, 37));
        QCOMPARE(modelo.clockText(), QStringLiteral("14:05"));
    }

    void aHoraMudaQuandoOMinutoVira()
    {
        IslandModel modelo;
        modelo.setNow(QTime(9, 59, 59));
        QSignalSpy mudou(&modelo, &IslandModel::clockTextChanged);
        modelo.setNow(QTime(10, 0, 0));
        QCOMPARE(modelo.clockText(), QStringLiteral("10:00"));
        QCOMPARE(mudou.count(), 1);
    }

    void aCenaNaoMudaDentroDoMesmoMinuto()
    {
        IslandModel modelo;
        modelo.setNow(QTime(10, 0, 0));
        QSignalSpy mudou(&modelo, &IslandModel::clockTextChanged);
        modelo.setNow(QTime(10, 0, 30));
        QCOMPARE(mudou.count(), 0);
    }
};

ILHA_TEST_MAIN(TesteCena)
#include "teste_cena.moc"
