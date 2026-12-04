#pragma once
#include <QPalette>
#include <QString>
#include <QWidget>
#include <QApplication>

// The page stylesheets are written for a dark surface (white ink at low alpha). On a light surface the
// same rules would be invisible, so the ink flips to black: one place, same alphas, both themes.
// The app palette, not the widget's: inside the dialog a widget's own Window colour can be a
// transparent black that says nothing about the surface behind it.
inline bool uiIsDark(const QWidget* = nullptr)
{
    return QApplication::palette().color(QPalette::Active, QPalette::Window).lightness() < 128;
}

inline void setInkStyle(QWidget* w, QString qss)
{
    if (!uiIsDark(w))
        qss.replace(QStringLiteral("rgba(255,255,255,"), QStringLiteral("rgba(0,0,0,"));
    w->setStyleSheet(qss);
}
