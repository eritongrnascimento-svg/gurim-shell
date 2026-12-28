// A aparência da ilha: das opções da aba Aparência e das cores do sistema para as
// cores e medidas que o desenho usa. Parte do modelo: não desenha nem fala com o sistema.
#pragma once

#include <QColor>
#include <QObject>
#include <QString>
#include <array>

// As opções como estão guardadas, com o padrão do mod. Porcentagens em inteiros.
struct LookOptions {
    int theme = 0;                    // islandTheme
    int customBackground = 0x1C1C1E;  // islandColorBackground, 0xRRGGBB
    int customText = 0xFFFFFF;        // islandColorText
    int customIcons = 0x64D2FF;       // islandColorIcons
    bool followWindow = false;        // islandWindowColor
    int opacity = 100;                // islandOpacity, 30 a 100
    int size = 100;                   // islandSize, 70 a 150
    int iconSize = 100;               // islandIconSize, 70 a 150
    int textSize = 100;               // islandTextSize, 70 a 150
    int pillHeight = 100;             // islandPillHeight, 70 a 130
    int pillCorners = 100;            // islandPillCorners, 0 a 100
    int pillEnds = 100;               // islandPillEnds, 50 a 200
    int edge = 100;                   // islandEdge, 0 a 100
    QString textFont;                 // islandTextFont; vazia: a Inter embutida
    QString clockFont;                // islandClockFont; vazia: a da ilha
    bool tips = true;                 // islandTips
    bool hoverHighlight = true;       // islandHoverHighlight
    int panelSize = 100;              // islandPanelSize, 100 a 150
    bool panelsFollow = false;        // islandPanelsFollow
    // O vidro (decisão 0006). A força do desfoque (islandGlassBlur, 0 a 100) é guardada, mas o
    // KWin a define para todas as janelas: a ilha não a usa.
    // shortcut: sem força por janela no protocolo do KWin (ext_background_effect_v1 só pede a região), a opção
    // fica esmaecida com o motivo (decisão 0006); usar o valor se o KWin passar a aceitar uma força por janela.
    // shortcut: a saturação e o ganho do vidro translúcido e da luz (mod: 29970-29989) agem no que está atrás,
    // que a Ilha não vê e o protocolo não pede; entrar aqui se o KWin passar a aceitar contraste e saturação.
    bool liquidGlass = false;         // islandLiquidGlass
    bool glassTranslucent = false;    // islandGlassTranslucent
    bool glassLight = false;          // islandGlassLight
    bool accentText = false;          // gurimAccentText: textos na cor de destaque, ajustada para ler
    int glassStyle = 1;               // islandGlassStyle: 0 reto atual, 1 cantos suaves sem aro luminoso
    bool frosted = false;             // islandFrosted
    int glassBlur = 0;                // islandGlassBlur
    // Gurim OS: o visual "vidro fino" do Gurim (gurimLook). Troca as cores do tema pelas do Gurim,
    // claras ou escuras como o sistema, e afina os cantos, a borda e os rótulos.
    bool gurim = false;               // gurimLook
    // Gurim OS: o texto sobre o vidro acompanha o papel de parede quando a cor do tema ficaria ilegível
    // (gurimAdaptiveText), em vez de escurecer a tinta à força.
    bool adaptiveText = true;
};

class LookModel : public QObject {
    Q_OBJECT
    // Cores à mostra: no meio de uma troca, a mistura entre a anterior e a escolhida.
    Q_PROPERTY(QColor background READ background NOTIFY changed)           // com a opacidade
    Q_PROPERTY(QColor solidBackground READ solidBackground NOTIFY changed) // bolhas: sem ela
    Q_PROPERTY(QColor text READ text NOTIFY changed)
    // Gurim OS: o texto da dock e da barra do Gurim 11, que ficam na faixa de baixo do papel de parede.
    Q_PROPERTY(QColor bottomText READ bottomText NOTIFY changed)
    // Gurim OS: a cor do tema, sem seguir o papel de parede: menus, bolhas e painéis opacos ou que se
    // abrem sobre janelas (o papel de parede atrás deles não é o que se vê).
    Q_PROPERTY(QColor solidText READ solidText NOTIFY changed)
    Q_PROPERTY(QColor solidGlassText READ solidGlassText NOTIFY changed)
    // Gurim OS: o fundo dos painéis (com e sem vidro), o texto que se lê sobre o destaque e o destaque
    // e os avisos coloridos na versão que se lê sobre os painéis.
    Q_PROPERTY(QColor panelFill READ panelFill NOTIFY changed)
    Q_PROPERTY(QColor accentInk READ accentInk NOTIFY changed)
    Q_PROPERTY(QColor accentReadable READ accentReadable NOTIFY changed)
    Q_PROPERTY(QColor glassText READ glassText NOTIFY changed)
    Q_PROPERTY(QColor icon READ icon NOTIFY changed)
    Q_PROPERTY(QColor edge READ edge NOTIFY changed)
    Q_PROPERTY(QColor highlight READ highlight NOTIFY changed)
    // O realce dos controles dos painéis (o ligado, o escolhido): a cor de destaque do Plasma,
    // que muda junto com ela; sem ela, o azul do mod (Accent, 2890).
    Q_PROPERTY(QColor accentColor READ accentColor NOTIFY changed)
    // As cores das amostras dos temas (mod: ThemeSwatchColor, 83932-83960; Custom, 87046-87053).
    Q_PROPERTY(QColor swatchAccent READ swatchAccent NOTIFY changed)
    Q_PROPERTY(QColor customBackgroundColor READ customBackgroundColor NOTIFY changed)
    Q_PROPERTY(QColor customIconsColor READ customIconsColor NOTIFY changed)
    Q_PROPERTY(bool changing READ changing NOTIFY changed)
    // Medidas em pixels, já com o tamanho da ilha.
    Q_PROPERTY(double scale READ scale NOTIFY changed)
    Q_PROPERTY(int pillHeight READ pillHeight NOTIFY changed)
    Q_PROPERTY(int pillPadding READ pillPadding NOTIFY changed)
    Q_PROPERTY(double cornerShare READ cornerShare NOTIFY changed)
    Q_PROPERTY(int topGap READ topGap NOTIFY changed)
    Q_PROPERTY(int itemSpacing READ itemSpacing NOTIFY changed)
    Q_PROPERTY(int iconSlot READ iconSlot NOTIFY changed)
    Q_PROPERTY(double iconSize READ iconSize NOTIFY changed)
    Q_PROPERTY(double textSize READ textSize NOTIFY changed)
    Q_PROPERTY(QString textFont READ textFont NOTIFY changed)
    Q_PROPERTY(QString clockFont READ clockFont NOTIFY changed)
    Q_PROPERTY(bool tips READ tips NOTIFY changed)
    Q_PROPERTY(bool hoverHighlight READ hoverHighlight NOTIFY changed)
    // Os painéis: o tamanho deles, sem o da ilha (mod: PanelScale, 73952), e se abrem pelo
    // menos da largura da pílula (mod: Panel::Open, 31197).
    Q_PROPERTY(double panelScale READ panelScale NOTIFY changed)
    Q_PROPERTY(bool panelsFollow READ panelsFollow NOTIFY changed)
    // Para as Configurações: o aviso de cores próprias difíceis de ler, e a opção
    // "seguir o app da frente" esmaecida enquanto não há de onde ler a cor.
    Q_PROPERTY(bool customTextHardToRead READ customTextHardToRead NOTIFY changed)
    Q_PROPERTY(bool customIconsHardToRead READ customIconsHardToRead NOTIFY changed)
    Q_PROPERTY(bool windowColorAvailable READ windowColorAvailable NOTIFY changed)
    // O vidro: o do mod só aparece com o efeito Desfoque do KWin carregado e fora da economia de
    // energia (LiquidGlassOn, 29251); o vidro fosco, só com o efeito e sem o vidro (UpdateGlass, 110390).
    Q_PROPERTY(bool glassOn READ glassOn NOTIFY changed)
    Q_PROPERTY(bool glassLightOn READ glassLightOn NOTIFY changed)
    Q_PROPERTY(bool glassTranslucent READ glassTranslucent NOTIFY changed)
    Q_PROPERTY(int glassStyle READ glassStyle NOTIFY changed)
    Q_PROPERTY(bool glassRimOn READ glassRimOn NOTIFY changed)
    Q_PROPERTY(bool frostedOn READ frostedOn NOTIFY changed)
    // A tinta sobre o desfoque: da ilha, dos painéis e do vidro fosco (com e sem a barra transparente).
    Q_PROPERTY(QColor islandTint READ islandTint NOTIFY changed)
    Q_PROPERTY(QColor panelTint READ panelTint NOTIFY changed)
    Q_PROPERTY(bool brightWallpaper READ brightWallpaper NOTIFY changed)
    Q_PROPERTY(QColor frostedFill READ frostedFill NOTIFY changed)
    Q_PROPERTY(QColor frostedClearFill READ frostedClearFill NOTIFY changed)
    // Quanto da borda a opção "borda" deixa (0 a 1), e se o fundo é claro (0 a 1, no meio de uma troca).
    Q_PROPERTY(double edgeAmount READ edgeAmount NOTIFY changed)
    // Gurim OS: o visual do Gurim e as medidas que ele muda no desenho.
    Q_PROPERTY(bool gurim READ gurim NOTIFY changed)
    Q_PROPERTY(int panelRadius READ panelRadius NOTIFY changed)
    Q_PROPERTY(int cardRadius READ cardRadius NOTIFY changed)
    Q_PROPERTY(QString labelFont READ labelFont NOTIFY changed)
    Q_PROPERTY(bool labelsUppercase READ labelsUppercase NOTIFY changed)
    Q_PROPERTY(double lightness READ lightness NOTIFY changed)
public:
    // A troca de cores (mod: kThemeChangeSeconds).
    static constexpr double kChangeSeconds = 0.18; // Gurim OS: 0,45 no mod; a troca de tema é imediata

    explicit LookModel(QObject *parent = nullptr);

    // Entradas. A primeira vez de cada uma vale na hora; depois, as cores se misturam.
    void setOptions(const LookOptions &options);
    void setSystemColors(const QColor &accent, bool dark);
    QColor accent() const { return m_accent; }
    QColor accentColor() const { return m_accent.isValid() ? m_accent : QColor(0x0A, 0x85, 0xFF); }
    // O destaque × 0,55, como a amostra do tema Destaque; sem destaque, o azul escuro do mod.
    QColor swatchAccent() const
    {
        return m_accent.isValid() ? QColor::fromRgbF(m_accent.redF() * 0.55, m_accent.greenF() * 0.55, m_accent.blueF() * 0.55)
                                  : QColor::fromRgbF(0.1, 0.25, 0.45);
    }
    QColor customBackgroundColor() const { return QColor::fromRgb(m_options.customBackground); }
    QColor customIconsColor() const { return QColor::fromRgb(m_options.customIcons); }
    // Cor do aplicativo em primeiro plano; inválida quando não há.
    void setWindowColor(const QColor &color);
    void setWindowColorAvailable(bool available);
    // Animações parciais ou nenhuma: as cores trocam na hora, sem se misturar.
    void setDecorationsInstant(bool instant) { m_decorationsInstant = instant; }
    // O tempo que passou, para a troca de cores. Quem chama é o relógio de quadros.
    Q_INVOKABLE void advance(double seconds);

    QColor background() const;
    QColor solidBackground() const { return shown(0); }
    QColor text() const { return readable(m_wallTop); }
    QColor bottomText() const { return readable(m_wallBottom); }
    // O brilho (0 a 1) das faixas de cima e de baixo do papel de parede; -1: não se sabe.
    void setWallpaperBands(double top, double bottom);
    // Qual fundo a superfície da ilha pinta: o vidro fosco só vale na Barra (e no Painel), a 45% ou,
    // com a Barra transparente, a 20% disso; a pílula da Ilha e do Fixo pinta o fundo comum
    // (Superficie.qml, `fundo`). O texto adaptativo faz a conta sobre esse fundo.
    void setBarSurface(bool bar, bool clear);
    // A cor do texto que se lê sobre o fundo desta superfície posto sobre um papel de parede com este
    // brilho: a do tema, se ela já se lê (contraste de 4,5); senão, clara ou escura, a que se ler melhor.
    QColor readable(double wallLuma) const;
    // O mesmo, sobre um fundo dado (a prateleira da dock tem fundo próprio, não o da ilha). `bottom`:
    // a faixa de baixo do papel de parede; senão, a de cima. Ler `bottomText` junto na ligação do QML
    // faz a cor ser refeita quando o papel de parede ou o tema mudam.
    Q_INVOKABLE QColor readableOn(const QColor &fill, bool bottom) const;
    QColor solidText() const { return shown(3); }
    // Gurim OS: eram sempre brancos no vidro suave, que desde a gurim12 também é claro.
    QColor solidGlassText() const { return solidText(); }
    QColor panelFill() const;
    QColor accentInk() const { return inkOn(accentColor()); }
    QColor accentReadable() const { return legible(accentColor()); }
    // Preto ou branco: o que se lê melhor sobre a cor.
    Q_INVOKABLE QColor inkOn(const QColor &fill) const;
    // A cor, puxada para a do texto até se ler (4,5) sobre o fundo dos painéis no pior caso.
    Q_INVOKABLE QColor legible(const QColor &color) const;
    QColor glassText() const { return text(); }
    QColor icon() const { return shown(6); }
    QColor edge() const;
    QColor highlight() const;
    bool changing() const { return m_changing; }

    double scale() const { return m_options.size / 100.0; }
    int pillHeight() const;
    int pillPadding() const;
    double cornerShare() const { return m_options.pillCorners / 100.0; }
    int topGap() const;
    int itemSpacing() const;
    int iconSlot() const;
    double iconSize() const { return 15 * scale() * m_options.iconSize / 100.0; }
    double textSize() const { return 13 * scale() * m_options.textSize / 100.0; }
    QString textFont() const { return m_options.textFont; }
    QString clockFont() const
    {
        return m_options.clockFont.isEmpty() ? m_options.textFont : m_options.clockFont;
    }
    bool tips() const { return m_options.tips; }
    bool hoverHighlight() const { return m_options.hoverHighlight; }
    double panelScale() const { return m_options.panelSize / 100.0; }
    bool panelsFollow() const { return m_options.panelsFollow; }

    // O vidro. `blurLoaded`: o efeito Desfoque do KWin; `energySaver`: o perfil de economia.
    void setGlassEnvironment(bool blurLoaded, bool energySaver);
    bool blurLoaded() const { return m_blurLoaded; }
    bool energySaver() const { return m_energySaver; }
    bool glassOn() const { return m_options.liquidGlass && !m_energySaver && m_blurLoaded; }
    bool glassLightOn() const { return m_options.glassLight && glassOn(); }
    bool glassTranslucent() const { return m_options.glassTranslucent; }
    int glassStyle() const { return m_options.glassStyle; }
    bool glassRimOn() const { return m_options.glassStyle == 0; }
    bool frostedOn() const { return m_options.frosted && !m_options.liquidGlass && m_blurLoaded; }
    QColor islandTint() const;
    QColor panelTint() const;
    bool brightWallpaper() const { return m_brightWallpaper; }
    void setBrightWallpaper(bool bright);
    QColor frostedFill() const;
    QColor frostedClearFill() const;
    double edgeAmount() const { return m_options.edge / 100.0; }
    // Gurim OS. Painéis e cartões com o canto de 4 px do vidro fino; fora dele, os do mod.
    bool gurim() const { return m_options.gurim; }
    int panelRadius() const { return m_options.glassStyle == 1 && glassOn() ? 20 : m_options.gurim ? kGurimRadius : 26; }
    int cardRadius() const { return m_options.gurim ? kGurimRadius : 6; }
    // Rótulos (títulos de seção, selos): mono maiúsculo e espaçado no Gurim; vazia, a fonte da ilha.
    QString labelFont() const { return m_options.gurim ? QStringLiteral("JetBrains Mono") : QString(); }
    bool labelsUppercase() const { return m_options.gurim; }
    static constexpr int kGurimRadius = 4;
    double lightness() const { return m_shown[10]; }

    bool customTextHardToRead() const;
    bool customIconsHardToRead() const;
    bool windowColorAvailable() const { return m_windowColorAvailable; }

signals:
    void changed();

private:
    // Fundo, texto e ícones: três componentes de 0 a 1 cada; depois a opacidade do fundo do
    // tema (o Vidro deixa passar o que está atrás) e se ele é claro (mod: IslandTheme, 2723).
    using Colors = std::array<double, 11>;

    Colors chosen() const;
    void retarget(bool blend);
    QColor shown(int at, double alpha = 1) const;
    QColor gurimGlassTint(double alpha) const;
    // O fundo com uma opacidade, vezes a do tema e a escolhida (mod: Bg, 2765).
    QColor background(double alpha) const;

    LookOptions m_options;
    QColor m_accent;
    // A opacidade que o fundo precisa para o texto se ler sobre qualquer janela ou papel de parede.
    double readableAlpha(double alpha, bool glass, double contrast) const;
    QColor worstPanel() const;
    bool m_dark = true;
    QColor m_windowColor;
    bool m_windowColorAvailable = false;
    bool m_optionsSet = false;
    bool m_systemSet = false;
    bool m_blurLoaded = false;
    bool m_energySaver = false;
    bool m_brightWallpaper = false;
    QColor readableOver(const QColor &fill, double wallLuma) const;
    double m_wallTop = -1;
    bool m_barSurface = false;
    bool m_barClearSurface = false;
    double m_wallBottom = -1;

    Colors m_shown, m_from, m_target;
    bool m_changing = false;
    bool m_decorationsInstant = false;
    double m_elapsed = 0;
};
