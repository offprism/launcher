// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "FusionTheme.h"

class PresetTheme final : public FusionTheme {
   public:
    struct Colors {
        QColor window, base, alternate, button, text, muted, accent, onAccent, link, border;
    };

    PresetTheme(QString key, QString label, Colors colors) : m_key(key), m_label(label), m_colors(colors) {}

    QString id() override { return m_key; }
    QString name() override { return m_label; }
    QString tooltip() override { return {}; }
    bool hasStyleSheet() override { return true; }
    double fadeAmount() override { return 0.45; }
    QColor fadeColor() override { return m_colors.window; }

    QPalette colorScheme() override
    {
        const auto& c = m_colors;
        QPalette palette(c.button, c.window);
        palette.setColor(QPalette::Window, c.window);
        palette.setColor(QPalette::Base, c.base);
        palette.setColor(QPalette::AlternateBase, c.alternate);
        palette.setColor(QPalette::Button, c.button);
        palette.setColor(QPalette::ToolTipBase, c.button);
        for (auto role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText, QPalette::ToolTipText })
            palette.setColor(role, c.text);
        palette.setColor(QPalette::PlaceholderText, c.muted);
        palette.setColor(QPalette::Link, c.link);
        palette.setColor(QPalette::LinkVisited, c.link);
        palette.setColor(QPalette::Highlight, c.accent);
        palette.setColor(QPalette::Accent, c.accent);
        palette.setColor(QPalette::HighlightedText, c.onAccent);
        palette.setColor(QPalette::BrightText, c.base.lightness() < 128 ? QColor("#ff8989") : QColor("#ad2424"));
        return fadeInactive(palette, fadeAmount(), fadeColor());
    }

    QString appStyleSheet() override
    {
        auto style = QStringLiteral(R"(
            QToolTip { color: %1; background: %2; border: 1px solid %3; padding: 4px; }
            QToolBar { background: %4; border: none; spacing: 2px; padding: 2px; }
            QToolBar::separator { background: %3; width: 1px; height: 1px; margin: 4px; }
            QToolBar QToolButton:enabled:hover { background: %2; border-radius: 4px; }
            QMenu { background: %4; border: 1px solid %3; padding: 3px; }
            QMenu::item:selected:enabled { background: %5; color: %6; border-radius: 3px; }
            QMenu::separator { height: 1px; background: %3; margin: 4px; }
            QStatusBar { background: %4; border-top: 1px solid %3; }
            QStatusBar::item { border: none; }
        )").arg(m_colors.text.name(), m_colors.button.name(), m_colors.border.name(), m_colors.window.name(),
                 m_colors.accent.name(), m_colors.onAccent.name());

        if (m_key == "offprism-onyx") {
            style += QStringLiteral(R"(
                QPushButton:!flat {
                    background: palette(button);
                    border: 1px solid #343437;
                    border-radius: 4px;
                    padding: 5px 12px;
                }
                QPushButton:!flat:enabled:hover { background: #28282b; }
                QPushButton:!flat:enabled:pressed, QPushButton:!flat:checked { background: #38383c; }
                QPushButton:!flat:disabled { border-color: #202022; }
                QPushButton:!flat:default { border-color: #858589; }
                QPushButton:!flat:focus { border-color: palette(highlight); }
                QLineEdit, QPlainTextEdit, QTextEdit {
                    background: palette(base);
                    border: 1px solid #303033;
                    border-radius: 3px;
                    padding: 3px;
                }
                QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus { border-color: #949498; }
                QComboBox QLineEdit, QAbstractSpinBox QLineEdit, QAbstractItemView QLineEdit {
                    border: none;
                    padding: 0;
                }
                QToolBar::separator { background: transparent; }
                QStatusBar { border: none; }
            )");
        }
        return style;
    }

   private:
    const QString m_key;
    const QString m_label;
    const Colors m_colors;
};
