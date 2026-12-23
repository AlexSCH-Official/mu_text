#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QString>
#include <QVector>
#include <QMap>
#include <QStringList>

class SectionBlock;
class QPlainTextEdit;
class QLineEdit;
class QComboBox;
class QLabel;
class QScrollArea;
class QVBoxLayout;
class QStatusBar;

// Main window of mu-text. Mirrors the Python MuTextApp functionality using Qt.
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private:
    // ---------- Settings (settings.json) ----------
    void loadSettings();
    void saveSettings();

    // ---------- UI construction ----------
    void buildMenu();
    void buildToolbar();
    void buildInfoBar();
    void buildSectionsArea();
    void buildStatusBar();

    // ---------- Sections ----------
    void addSection(const QString &sectionType, const QString &label);
    void onStyleChanged();
    void setModified();
    void applyTheme();
    void repackBlocks();

    // ---------- File operations ----------
    void newFile();
    void openFile();
    void saveFile();
    void exportTxt();
    void showAbout();
    void quitApp();
    void openSettingsDialog();

    // ---------- Autosave ----------
    void startAutosave();
    void autoSave();

    // ---------- Auto-cache recovery (защита от отключения питания) ----------
    void checkCacheOnStartup();
    QString findLatestCacheFile();
    bool loadFromPath(const QString &path);

    // ---------- Auto-cache (защита от отключения питания) ----------
    void startCacheTimer();
    void autoCache();
    void clearCache();
    bool writeMtxToPath(const QString &path);

    // ---------- .mtx format (compatible with Python mu-text) ----------
    QMap<QString, QVariant> parseMtx(const QByteArray &content);
    static QString themeCss(const QMap<QString, QString> &colors);
    void applyGlobalStylesheet();

private:
    QVector<SectionBlock *> m_sectionBlocks;

    QMap<QString, QVariant> m_settings;
    QMap<QString, QMap<QString, QString>> m_themes; // "light"/"dark" -> color map
    QString m_currentFile;
    bool m_modified;
    QTimer *m_autosaveTimer;
    QTimer *m_cacheTimer;

    QStringList m_styles;

    // UI widgets
    QWidget *m_infoBarWidget = nullptr;
    QComboBox *m_styleCombo = nullptr;
    QLineEdit *m_titleEntry = nullptr;
    QLineEdit *m_artistEntry = nullptr;
    QWidget *m_sectionsContainer = nullptr;
    QVBoxLayout *m_sectionsLayout = nullptr;
    QLabel *m_statusLabel = nullptr;
    QScrollArea *m_scrollArea = nullptr;

    // Путь к временной папке кэша (в Temp пользователя)
    QString cacheDirPath() const;
};

#endif // MAINWINDOW_H
