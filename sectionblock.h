#ifndef SECTIONBLOCK_H
#define SECTIONBLOCK_H

#include <QWidget>
#include <QString>
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QGroupBox>
#include <QPushButton>
#include <QMap>

class MainWindow;

// One song section widget with its own text input, label, and move/delete controls.
class SectionBlock : public QWidget
{
    Q_OBJECT
public:
    SectionBlock(QWidget *parent, MainWindow *app, const QString &sectionId,
                 const QString &sectionType, const QString &label, const QString &text = "");
    ~SectionBlock() override = default;

    QString sectionId() const { return m_sectionId; }
    QString sectionType() const { return m_sectionType; }
    QPlainTextEdit *textArea() const { return m_textArea; }
    QLineEdit *labelEntry() const { return m_labelEntry; }

    QMap<QString, QVariant> getData() const;

    void applyTheme(const QMap<QString, QString> &colors);
    void setFont(const QFont &font);

signals:
    void modifiedChanged();
    void deleteRequested(SectionBlock *block);
    void moveUpRequested(SectionBlock *block);
    void moveDownRequested(SectionBlock *block);

private slots:
    void onTextModified();
    void onLabelChanged();
    void onMoveUp();
    void onMoveDown();
    void onDelete();

private:
    MainWindow *m_app;
    QString m_sectionId;
    QString m_sectionType;
    QGroupBox *m_groupBox;
    QLineEdit *m_labelEntry;
    QPlainTextEdit *m_textArea;
    QPushButton *m_btnUp;
    QPushButton *m_btnDown;
    QPushButton *m_btnDel;
};

#endif // SECTIONBLOCK_H
