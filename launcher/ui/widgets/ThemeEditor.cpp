// SPDX-License-Identifier: GPL-3.0-only
#include "ThemeEditor.h"
#include <QColorDialog>
#include <QDesktopServices>
#include <QFileDialog>
#include <QGridLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QMessageBox>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTreeWidget>
#include <QUrl>
#include <QUuid>
#include "Application.h"
#include "ui/themes/ThemeManager.h"

ThemeEditor::ThemeEditor(QWidget* parent) : QDialog(parent), colors(QApplication::palette())
{
    setWindowTitle(tr("Theme Editor"));
    auto layout = new QVBoxLayout(this);
    name = new QLineEdit(tr("My theme"), this);
    name->setMaxLength(40);
    auto top = new QHBoxLayout;
    auto label = new QLabel(tr("&Name"));
    label->setBuddy(name);
    top->addWidget(label);
    top->addWidget(name);
    auto load = new QPushButton(tr("Import JSON…"));
    top->addWidget(load);
    connect(load, &QPushButton::clicked, this, &ThemeEditor::importTheme);
    layout->addLayout(top);

    auto grid = new QGridLayout;
    for (int i = 0; i < int(fields.size()); ++i) {
        auto& field = fields[i];
        auto button = field.button = new QPushButton;
        button->setAccessibleName(field.label);
        button->setMinimumHeight(30);
        grid->addWidget(new QLabel(field.label), i / 2, i % 2 * 2);
        grid->addWidget(button, i / 2, i % 2 * 2 + 1);
        connect(button, &QPushButton::clicked, this, [this, i] {
            auto role = fields[i].role;
            auto color = QColorDialog::getColor(colors.color(role), this, fields[i].label);
            if (color.isValid()) {
                colors.setColor(role, color);
                refresh();
            }
        });
    }
    layout->addLayout(grid);
    preview = new QWidget;
    preview->setAutoFillBackground(true);
    auto sample = new QVBoxLayout(preview);
    auto toolbar = new QHBoxLayout;
    toolbar->addWidget(new QLabel(tr("Preview")));
    toolbar->addStretch();
    auto link = new QLabel("<a href='#'>OffPrism</a>");
    toolbar->addWidget(link);
    sample->addLayout(toolbar);
    auto list = new QTreeWidget;
    list->setHeaderHidden(true);
    list->setAlternatingRowColors(true);
    list->setRootIsDecorated(false);
    for (const auto& text : { "Vanilla", "Fabric", "Skyblock" })
        list->addTopLevelItem(new QTreeWidgetItem(QStringList{ QString::fromLatin1(text) }));
    list->setCurrentItem(list->topLevelItem(2));
    list->setFixedHeight(list->sizeHintForRow(0) * 3 + 10);
    sample->addWidget(list);
    auto launch = new QPushButton(tr("Launch"));
    launch->setFocusPolicy(Qt::NoFocus);
    sample->addWidget(launch, 0, Qt::AlignRight);
    layout->addWidget(preview);
    auto actions = new QHBoxLayout;
    layout->addLayout(actions);
    auto exportButton = new QPushButton(tr("Export JSON…"));
    auto publish = new QPushButton(tr("Share online…"));
    auto cancel = new QPushButton(tr("Cancel"));
    auto save = new QPushButton(tr("Save copy && apply"));
    actions->addWidget(exportButton);
    actions->addWidget(publish);
    actions->addStretch();
    actions->addWidget(cancel);
    actions->addWidget(save);
    connect(exportButton, &QPushButton::clicked, this, [this] {
        if (validName()) {
            auto path = QFileDialog::getSaveFileName(this, tr("Export theme"), "theme.json", "JSON (*.json)");
            if (!path.isEmpty())
                writeTheme(path);
        }
    });
    connect(publish, &QPushButton::clicked, this, &ThemeEditor::share);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, &ThemeEditor::saveCopy);
    refresh();
    name->selectAll();
}

void ThemeEditor::refresh()
{
    for (auto role : { QPalette::WindowText, QPalette::ButtonText, QPalette::ToolTipText })
        colors.setColor(role, colors.color(QPalette::Text));
    colors.setColor(QPalette::ToolTipBase, colors.color(QPalette::Button));
    colors.setColor(QPalette::Accent, colors.color(QPalette::Highlight));
    for (const auto& field : fields) {
        auto color = colors.color(field.role);
        field.button->setText(color.name());
        field.button->setStyleSheet(QStringLiteral("QPushButton { background: %1; color: %2; border: 1px solid #808080; border-radius: 3px; }"
                                                  "QPushButton:focus { border: 2px solid %2; }")
                                       .arg(color.name(), qGray(color.rgb()) > 135 ? "#000000" : "#ffffff"));
    }
    preview->setPalette(colors);
    for (auto child : preview->findChildren<QWidget*>())
        child->setPalette(colors);
}

QJsonObject ThemeEditor::manifest() const
{
    QJsonObject palette;
    for (const auto& field : fields)
        palette.insert(field.key, colors.color(field.role).name());
    for (auto key : { "WindowText", "ToolTipText", "ButtonText" })
        palette.insert(key, palette.value("Text"));
    palette.insert("ToolTipBase", palette.value("Button"));
    palette.insert("fadeColor", palette.value("Window"));
    palette.insert("fadeAmount", 0.45);
    palette.insert("BrightText", colors.color(QPalette::Base).lightness() < 128 ? "#ff8989" : "#ad2424");
    return { { "name", name->text().trimmed() }, { "widgets", "Fusion" }, { "colors", palette } };
}

bool ThemeEditor::validName()
{
    static const QRegularExpression allowed(QStringLiteral(R"(^[\p{L}\p{N} _.-]{1,40}$)"));
    if (allowed.match(name->text().trimmed()).hasMatch())
        return true;
    QMessageBox::warning(this, windowTitle(), tr("Use letters, numbers, spaces, dots, underscores or hyphens."));
    return false;
}

void ThemeEditor::importTheme()
{
    auto path = QFileDialog::getOpenFileName(this, tr("Import theme"), {}, "JSON (*.json)");
    if (path.isEmpty())
        return;
    QFile file(path);
    QJsonObject themeData;
    if (file.open(QIODevice::ReadOnly) && file.size() <= 65536)
        themeData = QJsonDocument::fromJson(file.read(65536)).object();
    auto palette = themeData.value("colors").toObject();
    auto next = colors;
    static const QRegularExpression hex("^#[a-fA-F0-9]{6}$");
    for (const auto& field : fields) {
        auto value = palette.value(field.key).toString();
        if (!hex.match(value).hasMatch()) {
            QMessageBox::warning(this, windowTitle(), tr("Choose a theme.json exported by the OffPrism editor."));
            return;
        }
        next.setColor(field.role, QColor(value));
    }
    // Only copy palette values. Never load a third-party stylesheet or path.
    colors = next;
    name->setText(themeData.value("name").toString());
    refresh();
}

bool ThemeEditor::writeTheme(const QString& path)
{
    QSaveFile file(path);
    auto bytes = QJsonDocument(manifest()).toJson();
    if (file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit())
        return true;
    QMessageBox::warning(this, windowTitle(), file.errorString());
    return false;
}

void ThemeEditor::saveCopy()
{
    if (!validName())
        return;
    auto folder = APPLICATION->themeManager()->getApplicationThemesFolder();
    auto id = "palette-" + QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!folder.mkdir(id)) {
        QMessageBox::warning(this, windowTitle(), tr("Could not create the theme folder."));
        return;
    }
    if (!writeTheme(folder.filePath(id + "/theme.json"))) {
        folder.rmdir(id);
        return;
    }
    m_id = id;
    accept();
}

void ThemeEditor::share()
{
    if (!validName())
        return;
    QJsonArray themeData{ name->text().trimmed() };
    for (const auto& field : fields)
        themeData.append(colors.color(field.role).name());
    QUrl url("https://offprism.github.io/themes/editor/");
    url.setFragment(QString::fromUtf8(QJsonDocument(themeData).toJson(QJsonDocument::Compact)));
    if (!QDesktopServices::openUrl(url))
        QMessageBox::warning(this, windowTitle(), tr("Could not open the editor in your browser."));
}
