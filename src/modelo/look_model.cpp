#include "look_model.h"

#include <algorithm>
#include <cmath>

// Os números de linha são de docs/referencia/mac-island-dock-3.1.1.wh.cpp.md.

namespace {
// islandTheme (mod: ThemeId, 2788-2798).
enum Theme { Black, Graphite, Light, Accent, Glass, Auto, AutoInverted, Custom };

void put(std::array<double, 11> &colors, int at, double r, double g, double b)
{
    colors[at] = r;
    colors[at + 1] = g;
    colors[at + 2] = b;
}

void put(std::array<double, 11> &colors, int at, int rgb)
{
    put(colors, at, ((rgb >> 16) & 0xFF) / 255.0, ((rgb >> 8) & 0xFF) / 255.0, (rgb & 0xFF) / 255.0);
}

// Mod: Luminance, 2845.
double luminance(double r, double g, double b)
{
    return 0.299 * r + 0.587 * g + 0.114 * b;
}

QColor wallpaperAdaptiveTint(QColor tint, bool brightWallpaper, double addedAlpha)
{
    if (!brightWallpaper)
        return tint;
    // Mantém a cor Gurim reconhecível, mas puxa o vidro para carvão para o wallpaper claro
    // não lavar o texto. O acréscimo de opacidade é pequeno e respeita a opacidade escolhida.
    constexpr double darkMix = 0.68;
    constexpr double charcoal[3] = {0.075, 0.085, 0.075};
    tint.setRedF(tint.redF() * (1 - darkMix) + charcoal[0] * darkMix);
    tint.setGreenF(tint.greenF() * (1 - darkMix) + charcoal[1] * darkMix);
    tint.setBlueF(tint.blueF() * (1 - darkMix) + charcoal[2] * darkMix);
    tint.setAlphaF(std::min(0.9, tint.alphaF() + addedAlpha));
    return tint;
}

// Quão fácil é ler uma cor sobre a outra: a razão de contraste do WCAG, de 1 a 21
// (mod: ContrastRatio, 2851-2868).
double contrastRatio(int a, int b)
{
    auto relative = [](int rgb) {
        double parts[3] = {((rgb >> 16) & 0xFF) / 255.0, ((rgb >> 8) & 0xFF) / 255.0,
                           (rgb & 0xFF) / 255.0};
        for (double &value : parts)
            value = value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
        return 0.2126 * parts[0] + 0.7152 * parts[1] + 0.0722 * parts[2];
    };
    const double la = relative(a), lb = relative(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

int packed(double r, double g, double b)
{
    return (qRound(std::clamp(r, 0.0, 1.0) * 255) << 16) | (qRound(std::clamp(g, 0.0, 1.0) * 255) << 8)
        | qRound(std::clamp(b, 0.0, 1.0) * 255);
}

int packed(const QColor &color)
{
    return int(color.rgb() & 0xFFFFFF);
}

QColor mixed(const QColor &a, const QColor &b, double k)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * k, a.greenF() + (b.greenF() - a.greenF()) * k,
                            a.blueF() + (b.blueF() - a.blueF()) * k);
}

// Gurim OS: o contraste do texto sobre os painéis (7, o nível mais alto do WCAG) e sobre a pílula e a
// barra (4,5), contando com o pior fundo possível atrás do vidro: branco sob tinta escura, preto sob clara.
constexpr double kPanelContrast = 7, kIslandContrast = 4.5;
}

LookModel::LookModel(QObject *parent)
    : QObject(parent)
{
    retarget(false);
}

void LookModel::setOptions(const LookOptions &options)
{
    m_options = options;
    // As faixas dos controles deslizantes (mod: kIslandSliders, 84083-84122) e das cores.
    m_options.theme = std::clamp(options.theme, 0, int(Custom)); // mod: 3182
    m_options.customBackground &= 0xFFFFFF; // mod: 2833
    m_options.customText &= 0xFFFFFF;
    m_options.customIcons &= 0xFFFFFF;
    m_options.opacity = std::clamp(options.opacity, 30, 100);
    m_options.size = std::clamp(options.size, 70, 150);
    m_options.iconSize = std::clamp(options.iconSize, 70, 150);
    m_options.textSize = std::clamp(options.textSize, 70, 150);
    m_options.pillHeight = std::clamp(options.pillHeight, 70, 130);
    m_options.pillCorners = std::clamp(options.pillCorners, 0, 100);
    m_options.pillEnds = std::clamp(options.pillEnds, 50, 200);
    m_options.edge = std::clamp(options.edge, 0, 100);
    m_options.glassStyle = std::clamp(options.glassStyle, 0, 1);
    m_options.panelSize = std::clamp(options.panelSize, 100, 150); // mod: 121057
    retarget(m_optionsSet);
    m_optionsSet = true;
}

void LookModel::setSystemColors(const QColor &accent, bool dark)
{
    m_accent = accent;
    m_dark = dark;
    retarget(m_systemSet);
    m_systemSet = true;
}

void LookModel::setWindowColor(const QColor &color)
{
    m_windowColor = color;
    retarget(true); // mod: 101190
}

void LookModel::setWindowColorAvailable(bool available)
{
    m_windowColorAvailable = available;
    emit changed();
}

// Mod: ApplyThemeIndex, 3188-3251.
LookModel::Colors LookModel::chosen() const
{
    Colors colors;
    put(colors, 0, 0, 0, 0);
    put(colors, 3, 1, 1, 1);
    colors[9] = 1;
    colors[10] = 0;
    int theme = m_options.theme;
    if (theme == Auto)
        theme = m_dark ? Black : Light;
    else if (theme == AutoInverted)
        theme = m_dark ? Light : Black;

    if (theme == Custom) {
        put(colors, 0, m_options.customBackground);
        put(colors, 3, m_options.customText);
        // Um fundo claro leva os textos escuros do tema claro (mod: 3200-3202).
        colors[10] = luminance(colors[0], colors[1], colors[2]) > 0.6 ? 1 : 0;
    } else if (theme == Graphite) {
        put(colors, 0, 0.17, 0.17, 0.19);
    } else if (theme == Light) {
        put(colors, 0, 0.96, 0.96, 0.97);
        put(colors, 3, 0.02, 0.02, 0.03);
        colors[10] = 1;
    } else if (theme == Accent && m_accent.isValid()) {
        // Escurecida, para o branco ler bem sobre ela.
        put(colors, 0, m_accent.redF() * 0.55, m_accent.greenF() * 0.55, m_accent.blueF() * 0.55);
    } else if (theme == Glass) {
        // A névoa cinza sobre o que está atrás, grossa para ler sobre qualquer janela; sem desfoque
        // (mod: 3224-3231). Não é o vidro das opções.
        put(colors, 0, 0.19, 0.19, 0.21);
        colors[9] = 0.94;
    }
    // Gurim OS: o vidro fino escuro ou claro, como o tema do sistema; vale sobre o tema escolhido.
    // O fundo puxa de leve para o verde da mata (o Gurim-Mata), sem sair do neutro.
    if (m_options.gurim) {
        theme = m_dark ? Black : Light;
        if (m_dark) {
            put(colors, 0, 0.071, 0.082, 0.078);
            put(colors, 3, 0.975, 0.98, 0.97);
            colors[10] = 0;
        } else {
            put(colors, 0, 0.965, 0.969, 0.957);
            put(colors, 3, 0.03, 0.04, 0.035);
            colors[10] = 1;
        }
        colors[9] = 0.9;
    }
    // Os ícones têm a cor dos textos, menos nas cores próprias.
    if (theme == Custom)
        put(colors, 6, m_options.customIcons);
    else
        put(colors, 6, colors[3], colors[4], colors[5]);

    // A cor do app da frente: o fundo escurecido como no destaque, texto branco e os
    // ícones em um tom claro dela (brancos sobre uma cor escura).
    if (m_options.followWindow && m_windowColor.isValid()) {
        const double c[3] = {m_windowColor.redF(), m_windowColor.greenF(), m_windowColor.blueF()};
        const bool dark = luminance(c[0], c[1], c[2]) < 0.25;
        for (int i = 0; i < 3; ++i) {
            colors[i] = c[i] * 0.55;
            colors[3 + i] = 1;
            colors[6 + i] = dark ? 1 : c[i] + (1 - c[i]) * 0.45;
        }
        colors[9] = 1; // mod: 3250
        colors[10] = 0;
        // Gurim OS: no tema claro a cor do app clareia em vez de escurecer, com texto escuro.
        if (m_options.gurim && !m_dark) {
            constexpr double text[3] = {0.03, 0.04, 0.035};
            for (int i = 0; i < 3; ++i) {
                colors[i] = c[i] * 0.18 + 0.82;
                colors[3 + i] = text[i];
                colors[6 + i] = c[i] * 0.35 + text[i] * 0.65;
            }
            colors[10] = 1;
        }
    }
    // Gurim OS: o texto sempre se lê sobre o fundo. Nas cores próprias quem escolhe é a pessoa.
    if (theme != Custom || (m_options.followWindow && m_windowColor.isValid())) {
        const double ink = colors[10] > 0.5 ? 1 : 0; // para onde o fundo se afasta do texto
        for (int step = 0; step < 40 && contrastRatio(packed(colors[0], colors[1], colors[2]),
                                                      packed(colors[3], colors[4], colors[5])) < 8; ++step)
            for (int i = 0; i < 3; ++i)
                colors[i] += (ink - colors[i]) * 0.08;
        // Os textos na cor de destaque, puxada para o texto até ler tão bem quanto ele.
        if (m_options.accentText && accentColor().isValid()) {
            const QColor text = QColor::fromRgbF(colors[3], colors[4], colors[5]);
            // No vidro suave o fundo é a tinta dele, não a cor do app da frente.
            const bool glass = glassOn() && m_options.glassStyle == 1;
            const double k = colors[10];
            const int fill = glass ? packed(0.035 + 0.910 * k, 0.045 + 0.910 * k, 0.065 + 0.905 * k)
                                   : packed(colors[0], colors[1], colors[2]);
            for (int step = 0; step <= 20; ++step) {
                const QColor tone = mixed(accentColor(), text, step / 20.0);
                put(colors, 3, tone.redF(), tone.greenF(), tone.blueF());
                if (contrastRatio(packed(tone), fill) >= 10.5)
                    break;
            }
            put(colors, 6, colors[3], colors[4], colors[5]);
        } else if (contrastRatio(packed(colors[6], colors[7], colors[8]), packed(colors[0], colors[1], colors[2])) < 4.5) {
            put(colors, 6, colors[3], colors[4], colors[5]);
        }
    }
    return colors;
}

void LookModel::retarget(bool blend)
{
    const Colors target = chosen();
    if (!blend || m_decorationsInstant) {
        m_shown = m_target = target;
        m_changing = false;
    } else if (target != m_target) {
        // Parte do que está à mostra, mesmo no meio de outra troca (mod: 3253).
        m_from = m_shown;
        m_target = target;
        m_elapsed = 0;
        m_changing = true;
    }
    emit changed();
}

// Mod: StepTheme, 3266-3295. Curva cúbica de entrada e saída.
void LookModel::advance(double seconds)
{
    if (!m_changing)
        return;
    m_elapsed += seconds;
    const double t = std::clamp(m_elapsed / kChangeSeconds, 0.0, 1.0);
    const double k = t < 0.5 ? 4 * t * t * t : 1 - std::pow(-2 * t + 2, 3) / 2;
    for (int i = 0; i < 11; ++i)
        m_shown[i] = m_from[i] + (m_target[i] - m_from[i]) * k;
    if (t >= 1) {
        m_shown = m_target;
        m_changing = false;
    }
    emit changed();
}

QColor LookModel::shown(int at, double alpha) const
{
    return QColor::fromRgbF(m_shown[at], m_shown[at + 1], m_shown[at + 2], alpha);
}

// Só o fundo fica translúcido; textos e ícones não (mod: Bg, 2755-2769).
QColor LookModel::background(double alpha) const
{
    return shown(0, std::clamp(alpha * m_shown[9] * m_options.opacity / 100.0, 0.0, 1.0));
}

QColor LookModel::background() const
{
    QColor fill = background(1);
    fill.setAlphaF(readableAlpha(fill.alphaF(), false, kIslandContrast));
    return fill;
}

// Conta com as cores de chegada, para o fundo não piscar no meio de uma troca de tema.
double LookModel::readableAlpha(double alpha, bool glass, double contrast) const
{
    const Colors &c = m_target;
    const double k = std::clamp(c[10], 0.0, 1.0);
    const double fill[3] = {glass ? 0.035 + 0.910 * k : c[0], glass ? 0.045 + 0.910 * k : c[1],
                            glass ? 0.065 + 0.905 * k : c[2]};
    const int text = packed(c[3], c[4], c[5]);
    const double behind = luminance(c[3], c[4], c[5]) > luminance(fill[0], fill[1], fill[2]) ? 1 : 0;
    double value = std::clamp(alpha, 0.0, 1.0);
    for (; value < 0.96; value += 0.01) {
        const double rest = (1 - value) * behind;
        const double seen[3] = {fill[0] * value + rest, fill[1] * value + rest, fill[2] * value + rest};
        const int under = packed(seen[0], seen[1], seen[2]);
        // Os textos secundários dos painéis são o texto a 75%.
        const int faded = packed(c[3] * 0.75 + seen[0] * 0.25, c[4] * 0.75 + seen[1] * 0.25, c[5] * 0.75 + seen[2] * 0.25);
        if (contrastRatio(under, text) >= contrast
            && (contrast < kPanelContrast || contrastRatio(under, faded) >= 4.5))
            break;
    }
    return std::max(alpha, std::min(value, 0.96));
}

QColor LookModel::panelFill() const
{
    if (glassOn())
        return panelTint();
    QColor fill = background(1);
    fill.setAlphaF(readableAlpha(fill.alphaF(), false, kPanelContrast));
    return fill;
}

// O fundo do painel com o pior caso atrás dele.
QColor LookModel::worstPanel() const
{
    const QColor fill = panelFill();
    const double behind = luminance(m_target[3], m_target[4], m_target[5]) > 0.5 ? 1 : 0;
    return mixed(QColor::fromRgbF(behind, behind, behind), fill, fill.alphaF());
}

QColor LookModel::inkOn(const QColor &fill) const
{
    const int under = packed(fill);
    return contrastRatio(0xFFFFFF, under) >= contrastRatio(0x0B0D0C, under) ? QColor(Qt::white) : QColor(0x0B, 0x0D, 0x0C);
}

QColor LookModel::legible(const QColor &color) const
{
    const int under = packed(worstPanel());
    const QColor text = QColor::fromRgbF(m_target[3], m_target[4], m_target[5]);
    QColor tone = color;
    for (int step = 0; step <= 20; ++step) {
        tone = mixed(color, text, step / 20.0);
        if (contrastRatio(packed(tone), under) >= 4.5)
            break;
    }
    tone.setAlphaF(color.alphaF());
    return tone;
}

void LookModel::setGlassEnvironment(bool blurLoaded, bool energySaver)
{
    if (blurLoaded == m_blurLoaded && energySaver == m_energySaver)
        return;
    m_blurLoaded = blurLoaded;
    m_energySaver = energySaver;
    retarget(false); // o vidro muda o fundo contra o qual os textos se medem
}

// A tinta sobre o desfoque: quanto da cor do fundo fica sobre o vidro, o bastante para ler os
// textos sobre qualquer janela (mod: kLiquidTint e as outras, 29047-29056; GlassTint, 29077).
// O "Vidro da Ilha" do Gurim: tinta escura ou clara, como o tema, e entre as duas durante a troca.
QColor LookModel::gurimGlassTint(double alpha) const
{
    const double k = std::clamp(m_shown[10], 0.0, 1.0);
    return QColor::fromRgbF(0.035 + (0.945 - 0.035) * k, 0.045 + (0.955 - 0.045) * k,
                            0.065 + (0.970 - 0.065) * k, alpha);
}

QColor LookModel::islandTint() const
{
    if (m_options.glassStyle == 1) {
        const double alpha = std::clamp(0.74 * m_shown[9] * m_options.opacity / 100.0
                                            * (m_options.glassTranslucent ? 0.88 : 1.0), 0.15, 0.92);
        return gurimGlassTint(readableAlpha(alpha, true, kIslandContrast));
    }
    constexpr double kTint = 0.5, kTintLight = 0.38, kTranslucent = 0.5;
    const double tint = m_options.glassLight ? kTintLight : kTint;
    QColor fill = background(m_options.glassTranslucent ? tint * kTranslucent : tint);
    fill.setAlphaF(readableAlpha(fill.alphaF(), false, kIslandContrast));
    // Só a tinta escura escurece mais: a clara leva texto escuro.
    return wallpaperAdaptiveTint(fill, m_brightWallpaper && !m_options.adaptiveText && m_target[10] < 0.5, 0.08);
}

QColor LookModel::panelTint() const
{
    if (m_options.glassStyle == 1) {
        const double alpha = std::clamp(0.84 * m_shown[9] * m_options.opacity / 100.0
                                            * (m_options.glassTranslucent ? 0.88 : 1.0), 0.15, 0.94);
        return gurimGlassTint(readableAlpha(alpha, true, kPanelContrast));
    }
    // Em wallpapers claros, escurece a tinta sem remover o blur nem deixar o painel opaco.
    constexpr double kTint = 0.62, kTintLight = 0.46, kTranslucent = 0.5;
    const double tint = m_options.glassLight ? kTintLight : kTint;
    QColor fill = background(m_options.glassTranslucent ? tint * kTranslucent : tint);
    fill.setAlphaF(readableAlpha(fill.alphaF(), false, kPanelContrast));
    // Só a tinta escura escurece mais: a clara leva texto escuro.
    return wallpaperAdaptiveTint(fill, m_brightWallpaper && !m_options.adaptiveText && m_target[10] < 0.5, 0.08);
}

void LookModel::setWallpaperBands(double top, double bottom)
{
    if (qFuzzyCompare(top + 2, m_wallTop + 2) && qFuzzyCompare(bottom + 2, m_wallBottom + 2))
        return;
    m_wallTop = top;
    m_wallBottom = bottom;
    emit changed();
}

QColor LookModel::readable(double wallLuma) const
{
    // O quanto o fundo da superfície cobre o papel de parede: a tinta do vidro, a do fosco ou a opacidade.
    const QColor fill = glassOn() ? islandTint()
        : frostedOn() && m_barSurface ? (m_barClearSurface ? frostedClearFill() : frostedFill())
        : background();
    return readableOver(fill, wallLuma);
}

void LookModel::setBarSurface(bool bar, bool clear)
{
    if (bar == m_barSurface && clear == m_barClearSurface)
        return;
    m_barSurface = bar;
    m_barClearSurface = clear;
    emit changed();
}

QColor LookModel::readableOn(const QColor &fill, bool bottom) const
{
    return readableOver(fill, bottom ? m_wallBottom : m_wallTop);
}

QColor LookModel::readableOver(const QColor &fill, double wallLuma) const
{
    const QColor theme = shown(3);
    // Sem medida, com cor própria ou desligado, vale a do tema.
    if (wallLuma < 0 || !m_options.adaptiveText || m_options.theme == Custom || !fill.isValid())
        return theme;
    const double cover = fill.alphaF();
    if (cover >= 0.85)
        return theme;
    const double seen = cover * luminance(fill.redF(), fill.greenF(), fill.blueF()) + (1 - cover) * wallLuma;
    const int under = qRgb(int(seen * 255), int(seen * 255), int(seen * 255));
    if (contrastRatio(int(theme.rgb() & 0xFFFFFF), int(under & 0xFFFFFF)) >= 4.5)
        return theme;
    const QColor light(Qt::white), dark = QColor::fromRgbF(0.03, 0.035, 0.03);
    return contrastRatio(int(light.rgb() & 0xFFFFFF), int(under & 0xFFFFFF))
                   >= contrastRatio(int(dark.rgb() & 0xFFFFFF), int(under & 0xFFFFFF))
               ? light
               : dark;
}

void LookModel::setBrightWallpaper(bool bright)
{
    if (bright == m_brightWallpaper)
        return;
    m_brightWallpaper = bright;
    emit changed();
}

// O vidro fosco: a cor do fundo a 45% (kFrostedFill, 58704), e com a barra transparente a 20% disso
// (kClearFrostedTint, 58707; UpdateGlass, 110422-110425).
QColor LookModel::frostedFill() const
{
    QColor fill = background(0.45);
    fill.setAlphaF(readableAlpha(fill.alphaF(), false, kIslandContrast));
    return fill;
}

QColor LookModel::frostedClearFill() const
{
    return background(0.45 * 0.2);
}

// Traço de 1 px: a cor do texto a 10%, vezes a opção "borda" (mod: 108764).
QColor LookModel::edge() const
{
    // Gurim OS: a borda de 1 px do vidro fino, um pouco mais à mostra.
    return shown(3, (m_options.gurim ? 0.14 : 0.10) * m_options.edge / 100.0);
}

// Atrás do item sob o mouse: a cor do texto a 16% (mod: 109084).
QColor LookModel::highlight() const
{
    return shown(3, 0.16);
}

// Mod: 105126-105134 e 106700. Arredondadas para a pílula cair em pixels inteiros.
int LookModel::pillHeight() const
{
    return qRound(30 * m_options.pillHeight / 100.0 * scale());
}

int LookModel::pillPadding() const
{
    return qRound(12 * scale() * m_options.pillEnds / 100.0);
}

int LookModel::topGap() const
{
    return qRound(6 * scale());
}

int LookModel::itemSpacing() const
{
    return qRound(6 * scale());
}

int LookModel::iconSlot() const
{
    return qRound(26 * scale() * m_options.iconSize / 100.0);
}

// O mínimo das diretrizes para textos grandes e para ícones: 3 e 2 (mod: 2870-2879).
bool LookModel::customTextHardToRead() const
{
    return contrastRatio(m_options.customText, m_options.customBackground) < 3;
}

bool LookModel::customIconsHardToRead() const
{
    return contrastRatio(m_options.customIcons, m_options.customBackground) < 2;
}
