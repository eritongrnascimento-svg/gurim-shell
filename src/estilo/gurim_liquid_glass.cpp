#include <KWindowEffects>

#include <QApplication>
#include <QColor>
#include <QEvent>
#include <QFile>
#include <QDir>
#include <QLinearGradient>
#include <QPainter>
#include <QProxyStyle>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QStyleOption>
#include <QStylePlugin>
#include <QTimer>
#include <QWidget>

namespace {

class GurimLiquidGlassStyle final : public QProxyStyle {
public:
    GurimLiquidGlassStyle()
        : QProxyStyle(QStyleFactory::create(QStringLiteral("Fusion")))
    {
    }

    void polish(QPalette &palette) override
    {
        QProxyStyle::polish(palette);
        // Não altere as cores de Window/Base da aplicação inteira: itens de views como o Dolphin
        // usam essas roles para texto, seleção e fundo ao mesmo tempo. O vidro é pintado nos
        // controles de superfície em drawPrimitive, sem tornar o conteúdo da janela translúcido.
    }

    void polish(QWidget *widget) override
    {
        QProxyStyle::polish(widget);
        if (isGlassPopup(widget)) {
            widget->installEventFilter(this);
            widget->setAttribute(Qt::WA_TranslucentBackground, true);
            widget->setAutoFillBackground(true);
        }
    }

    void unpolish(QWidget *widget) override
    {
        if (isGlassPopup(widget)) {
            widget->removeEventFilter(this);
        }
        if (isGlassPopup(widget) && widget->windowHandle())
            KWindowEffects::enableBlurBehind(widget->windowHandle(), false);
        QProxyStyle::unpolish(widget);
    }

    bool eventFilter(QObject *object, QEvent *event) override
    {
        auto *widget = qobject_cast<QWidget *>(object);
        if (widget && isGlassPopup(widget) && event->type() == QEvent::Show) {
            QTimer::singleShot(0, widget, [widget] {
                if (widget->windowHandle())
                    KWindowEffects::enableBlurBehind(widget->windowHandle(), blurEnabled());
            });
        }
        return QProxyStyle::eventFilter(object, event);
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter,
                       const QWidget *widget = nullptr) const override
    {
        QColor fill;
        qreal radius = 6;
        bool glassPanel = true;
        if (element == PE_PanelButtonCommand) {
            fill = option->palette.color(QPalette::Button);
            radius = 8;
            if (option->state & State_Sunken)
                fill = blend(fill, option->palette.color(QPalette::Highlight), 0.25);
            else if (option->state & State_MouseOver)
                fill = blend(fill, option->palette.color(QPalette::Highlight), 0.13);
        } else if (element == PE_PanelLineEdit) {
            fill = option->palette.color(QPalette::Base);
            radius = 6;
        } else if (element == PE_PanelMenu) {
            fill = option->palette.color(QPalette::Window);
            radius = 7;
        } else if (element == PE_PanelTipLabel) {
            fill = option->palette.color(QPalette::ToolTipBase);
            radius = 7;
        } else {
            glassPanel = false;
        }
        if (!glassPanel) {
            QProxyStyle::drawPrimitive(element, option, painter, widget);
            return;
        }

        const QRectF rect = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);
        if (rect.isEmpty())
            return;
        const qreal alpha = surfaceAlpha(element);
        fill.setAlphaF(fill.alphaF() * alpha);
        QColor top = fill.lighter(104);
        QColor bottom = fill.darker(103);
        QLinearGradient gradient(rect.topLeft(), rect.bottomLeft());
        gradient.setColorAt(0, top);
        gradient.setColorAt(1, bottom);
        QColor edge = option->palette.color(QPalette::Light);
        edge.setAlphaF(qMin(0.28, edge.alphaF()));
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setBrush(gradient);
        painter->setPen(QPen(edge, 1));
        painter->drawRoundedRect(rect, radius, radius);
        painter->restore();
    }

private:
    static bool isGlassPopup(const QWidget *widget)
    {
        if (!widget || !widget->isWindow())
            return false;
        const Qt::WindowType type = widget->windowType();
        return type == Qt::Popup || type == Qt::ToolTip;
    }

    static qreal surfaceAlpha(PrimitiveElement element)
    {
        if (finish() == QLatin1String("opaco") || QFile::exists(configPath(QStringLiteral("blur-leve"))))
            return 1.0;
        const qreal acabamento = finish() == QLatin1String("fosco") ? 0.92 : 0.80;
        if (element == PE_PanelLineEdit)
            return qMin(1.0, acabamento + 0.10);
        return acabamento;
    }

    static QString configPath(const QString &name)
    {
        return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
            + QStringLiteral("/gurim/") + name;
    }

    static QString finish()
    {
        QFile file(configPath(QStringLiteral("acabamento")));
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString value = QString::fromUtf8(file.readLine()).trimmed();
            if (value == QLatin1String("vidro") || value == QLatin1String("fosco") || value == QLatin1String("opaco"))
                return value;
        }
        return QStringLiteral("vidro");
    }

    static bool blurEnabled()
    {
        return finish() != QLatin1String("opaco") && !QFile::exists(configPath(QStringLiteral("blur-leve")));
    }

    static QColor blend(const QColor &from, const QColor &to, qreal amount)
    {
        QColor result;
        result.setRedF(from.redF() * (1 - amount) + to.redF() * amount);
        result.setGreenF(from.greenF() * (1 - amount) + to.greenF() * amount);
        result.setBlueF(from.blueF() * (1 - amount) + to.blueF() * amount);
        result.setAlphaF(from.alphaF());
        return result;
    }
};

class GurimLiquidGlassPlugin final : public QStylePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE "gurim-liquid-glass.json")
public:
    QStyle *create(const QString &key) override
    {
        const QString normalized = key.toLower().remove(QLatin1Char(' ')).remove(QLatin1Char('-'));
        if (normalized == QLatin1String("gurimliquidglass"))
            return new GurimLiquidGlassStyle;
        return nullptr;
    }
};

} // namespace

#include "gurim_liquid_glass.moc"
