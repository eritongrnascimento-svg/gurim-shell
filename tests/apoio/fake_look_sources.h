// Substitutos das fontes do sistema que a aparência usa.
#pragma once

#include "fontes/system_colors_source.h"
#include "fontes/window_color_source.h"

class FakeSystemColors : public SystemColorsSource {
public:
    FakeSystemColors(const QColor &accent, bool dark) : m_accent(accent), m_dark(dark) {}

    bool available() const override { return true; }
    QColor accentColor() const override { return m_accent; }
    bool darkMode() const override { return m_dark; }

    void set(const QColor &accent, bool dark)
    {
        m_accent = accent;
        m_dark = dark;
        emit changed();
    }

private:
    QColor m_accent;
    bool m_dark;
};

class FakeWindowColor : public WindowColorSource {
public:
    bool available() const override { return true; }
    QColor color() const override { return m_color; }

    // Cor inválida: o aplicativo em primeiro plano não tem cor a seguir.
    void set(const QColor &color)
    {
        m_color = color;
        emit changed();
    }

private:
    QColor m_color;
};
