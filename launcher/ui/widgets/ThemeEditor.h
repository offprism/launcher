// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QDialog>
#include <QJsonObject>
#include <QLineEdit>
#include <QPushButton>
#include <array>

class ThemeEditor : public QDialog {
   public:
    explicit ThemeEditor(QWidget* parent);
    QString savedId() const { return m_id; }

   private:
    struct Field {
        QPalette::ColorRole role;
        const char* key;
        QString label;
        QPushButton* button = nullptr;
    };
    std::array<Field, 8> fields{{
        { QPalette::Base, "Base", tr("Background") },
        { QPalette::Window, "Window", tr("Panels") },
        { QPalette::AlternateBase, "AlternateBase", tr("Alternate rows") },
        { QPalette::Button, "Button", tr("Buttons") },
        { QPalette::Text, "Text", tr("Text") },
        { QPalette::Highlight, "Highlight", tr("Selection") },
        { QPalette::HighlightedText, "HighlightedText", tr("Selected text") },
        { QPalette::Link, "Link", tr("Links") }
    }};
    QPalette colors;
    QLineEdit* name;
    QWidget* preview;
    QString m_id;
    void refresh();
    QJsonObject manifest() const;
    bool validName();
    void importTheme();
    bool writeTheme(const QString& path);
    void saveCopy();
    void share();
};
