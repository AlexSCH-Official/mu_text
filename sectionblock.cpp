#include "sectionblock.h"
#include "mainwindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFont>
#include <QPalette>

SectionBlock::SectionBlock(QWidget *parent, MainWindow *app, const QString &sectionId,
                           const QString &sectionType, const QString &label, const QString &text)
    : QWidget(parent), m_app(app), m_sectionId(sectionId), m_sectionType(sectionType)
{
    m_groupBox = new QGroupBox(this);
    m_groupBox->setTitle(QString("%1: %2").arg(sectionType.toUpper(), label));

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(m_groupBox);

    QVBoxLayout *groupLayout = new QVBoxLayout(m_groupBox);

    // --- Top control row: type, label field, move up/down, delete ---
    QHBoxLayout *top = new QHBoxLayout();

    QLabel *typeLabel = new QLabel(QString("Тип: %1").arg(sectionType), m_groupBox);
    top->addWidget(typeLabel);

    QLabel *labelPrefix = new QLabel(QString(" | Метка:"), m_groupBox);
    top->addWidget(labelPrefix);

    m_labelEntry = new QLineEdit(label, m_groupBox);
    m_labelEntry->setFixedWidth(150);
    top->addWidget(m_labelEntry);

    top->addStretch();

    QPushButton *btnUp = new QPushButton("↑", m_groupBox);
    btnUp->setFixedSize(28, 28);
    m_btnUp = btnUp;
    QPushButton *btnDown = new QPushButton("↓", m_groupBox);
    btnDown->setFixedSize(28, 28);
    m_btnDown = btnDown;
    QPushButton *btnDel = new QPushButton("Удалить", m_groupBox);
    m_btnDel = btnDel;

    top->addWidget(btnUp);
    top->addWidget(btnDown);
    top->addWidget(btnDel);

    groupLayout->addLayout(top);

    // --- Text area ---
    m_textArea = new QPlainTextEdit(text, m_groupBox);
    m_textArea->setPlainText(text);
    groupLayout->addWidget(m_textArea);

    // Connections
    connect(m_labelEntry, &QLineEdit::textEdited, this, &SectionBlock::onLabelChanged);
    connect(m_textArea, &QPlainTextEdit::textChanged, this, &SectionBlock::onTextModified);
    connect(btnUp, &QPushButton::clicked, this, &SectionBlock::onMoveUp);
    connect(btnDown, &QPushButton::clicked, this, &SectionBlock::onMoveDown);
    connect(btnDel, &QPushButton::clicked, this, &SectionBlock::onDelete);
}

QMap<QString, QVariant> SectionBlock::getData() const
{
    QMap<QString, QVariant> data;
    data["id"] = m_sectionId;
    data["type"] = m_sectionType;
    data["label"] = m_labelEntry->text();
    data["text"] = m_textArea->toPlainText();
    return data;
}

void SectionBlock::applyTheme(const QMap<QString, QString> &colors)
{
    if (colors.isEmpty())
        return;

    QString surface   = colors.value("surface",   "#ffffff");
    QString text      = colors.value("text_fg",   "#0f172a");
    QString muted     = colors.value("muted",     "#64748b");
    QString border    = colors.value("border",    "#cbd5e1");
    QString accent    = colors.value("accent",    "#4f46e5");
    QString textBg    = colors.value("text_bg",   "#f8fafc");
    QString entryBg   = colors.value("entry_bg",  "#ffffff");
    QString entryFg   = colors.value("entry_fg",  "#0f172a");
    QString selectBg  = colors.value("select_bg", "#4f46e5");
    QString selectFg  = colors.value("select_fg", "#ffffff");
    QString danger    = colors.value("danger",    "#ef4444");
    QString dangerHov = colors.value("danger_hover", "#dc2626");

    // --- Групп-бокс секции ---
    m_groupBox->setStyleSheet(QString(
        "QGroupBox {"
        "  border: 1px solid %1;"
        "  border-radius: 12px;"
        "  margin-top: 18px;"
        "  padding-top: 16px;"
        "  background: %2;"
        "}"
        "QGroupBox::title {"
        "  subcontrol-origin: margin;"
        "  left: 14px;"
        "  padding: 0 10px;"
        "  color: %3;"
        "  font-weight: 700;"
        "  font-size: 13px;"
        "  letter-spacing: 0.2px;"
        "}"
    ).arg(border, surface, muted));

    // --- Текстовое поле ---
    m_textArea->setStyleSheet(QString(
        "QPlainTextEdit {"
        "  border: 1px solid %1;"
        "  border-radius: 10px;"
        "  padding: 14px;"
        "  background: %2;"
        "  color: %3;"
        "  selection-background-color: %4;"
        "  selection-color: %5;"
        "}"
        "QPlainTextEdit:focus {"
        "  border: 1px solid %6;"
        "}"
    ).arg(border, textBg, text, selectBg, selectFg, accent));

    // --- Поле метки ---
    m_labelEntry->setStyleSheet(QString(
        "QLineEdit {"
        "  border: 1px solid %1;"
        "  border-radius: 8px;"
        "  padding: 7px 12px;"
        "  background: %2;"
        "  color: %3;"
        "}"
        "QLineEdit:focus {"
        "  border: 1px solid %4;"
        "}"
    ).arg(border, entryBg, entryFg, accent));

    // --- Кнопки ↑ ↓ (навигация) ---
    QString navBtn = QString(
        "QPushButton {"
        "  border: none;"
        "  border-radius: 8px;"
        "  background: %1;"
        "  color: %2;"
        "  font-weight: 700;"
        "  font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "  background: %3;"
        "}"
        "QPushButton:pressed {"
        "  background: %4;"
        "}"
    ).arg(surface, muted, "#e2e8f0", "#cbd5e1");
    m_btnUp->setStyleSheet(navBtn);
    m_btnDown->setStyleSheet(navBtn);

    // --- Кнопка "Удалить" ---
    QString delBtn = QString(
        "QPushButton {"
        "  border: none;"
        "  border-radius: 8px;"
        "  padding: 6px 16px;"
        "  background: %1;"
        "  color: #ffffff;"
        "  font-weight: 700;"
        "  font-size: 12px;"
        "}"
        "QPushButton:hover {"
        "  background: %2;"
        "}"
        "QPushButton:pressed {"
        "  background: %3;"
        "}"
    ).arg(danger, dangerHov, "#b91c1c");
    m_btnDel->setStyleSheet(delBtn);

    // Подсказка (цвет вставки caret) через палитру
    QPalette pal = m_textArea->palette();
    pal.setColor(QPalette::PlaceholderText, QColor(text));
    m_textArea->setPalette(pal);
}

void SectionBlock::setFont(const QFont &font)
{
    m_textArea->setFont(font);
    m_labelEntry->setFont(font);
}

void SectionBlock::onTextModified()
{
    emit modifiedChanged();
}

void SectionBlock::onLabelChanged()
{
    m_groupBox->setTitle(QString("%1: %2").arg(m_sectionType.toUpper(), m_labelEntry->text()));
    emit modifiedChanged();
}

void SectionBlock::onMoveUp()
{
    emit moveUpRequested(this);
}

void SectionBlock::onMoveDown()
{
    emit moveDownRequested(this);
}

void SectionBlock::onDelete()
{
    emit deleteRequested(this);
}
