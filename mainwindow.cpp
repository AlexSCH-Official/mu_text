#include "mainwindow.h"
#include "sectionblock.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFileDialog>
#include <QMessageBox>
#include <QInputDialog>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QScrollBar>
#include <QLabel>
#include <QIcon>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QFont>
#include <QFontDatabase>
#include <QTextStream>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QDateTime>
#include <QTimer>
#include <QDebug>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStringConverter>

#include <QtCore/qglobal.h>

static const QByteArray XOR_KEY = QByteArray("jaowJOPQ12943JLD");

static QByteArray xorCrypt(const QByteArray &data)
{
    QByteArray out;
    out.reserve(data.size());
    for (int i = 0; i < data.size(); ++i) {
        out.append(data[i] ^ XOR_KEY[i % XOR_KEY.size()]);
    }
    return out;
}

static QString base64Encode(const QByteArray &data)
{
    return QString::fromLatin1(data.toBase64());
}

static QByteArray base64Decode(const QString &text)
{
    return QByteArray::fromBase64(text.toLatin1());
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_modified(false)
{
    setWindowTitle("mu-text");
    resize(1000, 700);

    // Иконка окна из встроенных ресурсов Qt (:/logo.png)
    setWindowIcon(QIcon(":/logo.png"));

    loadSettings();

    QTimer *autosizeTimer = new QTimer(this);
    autosizeTimer->setSingleShot(true);
    Q_UNUSED(autosizeTimer)

    m_autosaveTimer = new QTimer(this);
    connect(m_autosaveTimer, &QTimer::timeout, this, &MainWindow::autoSave);

    m_cacheTimer = new QTimer(this);
    connect(m_cacheTimer, &QTimer::timeout, this, &MainWindow::autoCache);

    buildMenu();
    buildToolbar();
    buildInfoBar();
    buildSectionsArea();
    buildStatusBar();

    applyTheme();

    startAutosave();
    startCacheTimer();
    checkCacheOnStartup();

    // Открыть файл из командной строки (ассоциация файлов .mtx)
    QStringList args = QCoreApplication::arguments();
    if (args.size() > 1) {
        QString filePath = args.at(1);
        QFileInfo fileInfo(filePath);
        if (fileInfo.exists() && fileInfo.suffix().compare("mtx", Qt::CaseInsensitive) == 0) {
            if (loadFromPath(filePath)) {
                m_currentFile = filePath;
                m_modified = false;
                setWindowTitle(QString("mu-text — %1").arg(QFileInfo(filePath).fileName()));
                applyTheme();
                statusBar()->showMessage(QString("Открыт: %1").arg(filePath), 3000);
                clearCache();
            }
        }
    }
}

// ---------- Cache directory (в Temp пользователя) ----------

QString MainWindow::cacheDirPath() const
{
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString cacheDir = tempDir + "/mu-text_cache";
    QDir dir;
    if (!dir.exists(cacheDir))
        dir.mkpath(cacheDir);
    return cacheDir;
}

// ---------- Settings ----------
void MainWindow::loadSettings()
{
    QString path = QCoreApplication::applicationDirPath() + "/settings.json";
    QFile file(path);
    m_settings.clear();
    m_currentFile.clear();
    m_modified = false;

    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QByteArray raw = file.readAll();
        file.close();
        QJsonDocument doc = QJsonDocument::fromJson(raw);
        if (!doc.isNull() && doc.isObject()) {
            QJsonObject obj = doc.object();
            for (auto it = obj.begin(); it != obj.end(); ++it) {
                const QJsonValue &v = it.value();
                QVariant val;
                if (v.isBool())          val = v.toBool();
                else if (v.isDouble())   val = v.toDouble();
                else if (v.isString())   val = v.toString();
                else if (v.isArray()) {
                    QStringList lst;
                    for (const QJsonValue &e : v.toArray())
                        lst << e.toString();
                    val = lst;
                } else {
                    val = v.toVariant();
                }
                m_settings[it.key()] = val;
            }
        }
    }

    m_settings["theme"] = "dark";
    m_settings.value("autosave", true);
    m_settings.value("autosave_interval", 300000);
    m_settings.value("font_size", 12);

    m_themes.clear();

    // Тёмная тема — глубокий сине-чёрный фон, приглушённый индиго
    QMap<QString, QString> dark;
    dark["bg"]          = "#0f172a";
    dark["surface"]     = "#1e293b";
    dark["text"]        = "#f8fafc";
    dark["text_fg"]     = "#f8fafc";
    dark["muted"]       = "#94a3b8";
    dark["border"]      = "#334155";
    dark["accent"]      = "#6366f1";
    dark["accent_hover"]= "#818cf8";
    dark["text_bg"]     = "#0f172a";
    dark["select_bg"]   = "#6366f1";
    dark["select_fg"]   = "#ffffff";
    dark["frame_bg"]    = "#1e293b";
    dark["frame_fg"]    = "#cbd5e1";
    dark["entry_bg"]    = "#1e293b";
    dark["entry_fg"]    = "#f8fafc";
    dark["danger"]      = "#ef4444";
    dark["danger_hover"]= "#f87171";
    m_themes["dark"] = dark;

    m_styles << "Куплет" << "Припев" << "Мостик" << "Вступление" << "Финал"
             << "Припев-припев" << "Припев-мостик" << "Интро" << "Аутор"
             << "Припев-куплет" << "Мостик-припев";
}

void MainWindow::saveSettings()
{
    QString path = QCoreApplication::applicationDirPath() + "/settings.json";
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return;

    QJsonObject obj;
    for (auto it = m_settings.begin(); it != m_settings.end(); ++it) {
        const QVariant &v = it.value();
        if (v.userType() == QMetaType::QStringList) {
            QJsonArray arr;
            for (const QString &s : v.toStringList())
                arr.append(s);
            obj[it.key()] = arr;
        } else if (v.typeId() == QMetaType::Bool) {
            obj[it.key()] = v.toBool();
        } else if (v.typeId() == QMetaType::Double || v.typeId() == QMetaType::Int) {
            obj[it.key()] = v.toDouble();
        } else {
            obj[it.key()] = v.toString();
        }
    }
    QJsonDocument doc(obj);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
}
// ---------- UI ----------
void MainWindow::buildMenu()
{
    QMenuBar *mb = menuBar();

    QMenu *fileMenu = mb->addMenu("&Файл");
    QAction *actNew = fileMenu->addAction("&Новый");
    actNew->setShortcut(QKeySequence::New);
    connect(actNew, &QAction::triggered, this, &MainWindow::newFile);

    QAction *actOpen = fileMenu->addAction("&Открыть...");
    actOpen->setShortcut(QKeySequence::Open);
    connect(actOpen, &QAction::triggered, this, &MainWindow::openFile);

    QAction *actSave = fileMenu->addAction("&Сохранить");
    actSave->setShortcut(QKeySequence::Save);
    connect(actSave, &QAction::triggered, this, &MainWindow::saveFile);

    fileMenu->addSeparator();

    QAction *actExport = fileMenu->addAction("Экспортировать в .txt...");
    connect(actExport, &QAction::triggered, this, &MainWindow::exportTxt);

    fileMenu->addSeparator();

    QAction *actQuit = fileMenu->addAction("&Выход");
    actQuit->setShortcut(QKeySequence::Quit);
    connect(actQuit, &QAction::triggered, this, &MainWindow::quitApp);

    QMenu *editMenu = mb->addMenu("&Правка");
    QAction *actStyle = editMenu->addAction("Добавить стиль...");
    connect(actStyle, &QAction::triggered, this, &MainWindow::onStyleChanged);

    QMenu *helpMenu = mb->addMenu("&Справка");
    QAction *actAbout = helpMenu->addAction("&О программе");
    connect(actAbout, &QAction::triggered, this, &MainWindow::showAbout);
}

void MainWindow::buildToolbar()
{
    QToolBar *tb = addToolBar("Панель инструментов");
    tb->setMovable(false);

    QPushButton *btnNew = new QPushButton("Новый", this);
    connect(btnNew, &QPushButton::clicked, this, &MainWindow::newFile);
    tb->addWidget(btnNew);

    QPushButton *btnOpen = new QPushButton("Открыть", this);
    connect(btnOpen, &QPushButton::clicked, this, &MainWindow::openFile);
    tb->addWidget(btnOpen);

    QPushButton *btnSave = new QPushButton("Сохранить", this);
    connect(btnSave, &QPushButton::clicked, this, &MainWindow::saveFile);
    tb->addWidget(btnSave);

    tb->addSeparator();

    m_styleCombo = new QComboBox(this);
    m_styleCombo->addItems(m_styles);
    m_styleCombo->setEditable(false);
    m_styleCombo->setInsertPolicy(QComboBox::NoInsert);
    connect(m_styleCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onStyleChanged);
    tb->addWidget(m_styleCombo);

    QPushButton *btnAdd = new QPushButton("Добавить блок", this);
    connect(btnAdd, &QPushButton::clicked, this, [this]{
        QString type = m_styleCombo->currentText();
        if (type.isEmpty()) type = "Куплет";
        addSection(type, type);
        setModified();
    });
    tb->addWidget(btnAdd);
}

void MainWindow::buildInfoBar()
{
    m_infoBarWidget = new QWidget(this);
    QHBoxLayout *lay = new QHBoxLayout(m_infoBarWidget);
    lay->setContentsMargins(8, 4, 8, 4);

    QLabel *lblTitle = new QLabel("Название:", m_infoBarWidget);
    m_titleEntry = new QLineEdit(m_infoBarWidget);
    m_titleEntry->setFixedWidth(220);
    connect(m_titleEntry, &QLineEdit::textEdited, this, &MainWindow::setModified);

    QLabel *lblArtist = new QLabel("Исполнитель:", m_infoBarWidget);
    m_artistEntry = new QLineEdit(m_infoBarWidget);
    m_artistEntry->setFixedWidth(220);
    connect(m_artistEntry, &QLineEdit::textEdited, this, &MainWindow::setModified);

    lay->addWidget(lblTitle);
    lay->addWidget(m_titleEntry);
    lay->addSpacing(16);
    lay->addWidget(lblArtist);
    lay->addWidget(m_artistEntry);
    lay->addStretch();
}

void MainWindow::buildSectionsArea()
{
    QWidget *central = new QWidget(this);
    QVBoxLayout *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(6, 6, 6, 6);
    centralLayout->setSpacing(6);

    if (m_infoBarWidget)
        centralLayout->addWidget(m_infoBarWidget);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);

    m_sectionsContainer = new QWidget(this);
    m_sectionsLayout = new QVBoxLayout(m_sectionsContainer);
    m_sectionsLayout->setContentsMargins(0, 0, 0, 0);
    m_sectionsLayout->setSpacing(8);
    m_sectionsLayout->addStretch();

    m_scrollArea->setWidget(m_sectionsContainer);
    centralLayout->addWidget(m_scrollArea);

    setCentralWidget(central);
}

void MainWindow::buildStatusBar()
{
    m_statusLabel = new QLabel("Готово", this);
    statusBar()->addWidget(m_statusLabel);
    statusBar()->showMessage("Готово", 3000);
}
// ---------- Sections ----------
void MainWindow::addSection(const QString &sectionType, const QString &label)
{
    QString id = QString::number(QDateTime::currentMSecsSinceEpoch());
    SectionBlock *block = new SectionBlock(m_sectionsContainer, this, id, sectionType, label);
    connect(block, &SectionBlock::modifiedChanged, this, &MainWindow::setModified);
    connect(block, &SectionBlock::deleteRequested, this, [this](SectionBlock *b){
        int idx = m_sectionBlocks.indexOf(b);
        if (idx < 0) return;
        m_sectionBlocks.removeAt(idx);
        b->deleteLater();
        setModified();
    });
    connect(block, &SectionBlock::moveUpRequested, this, [this](SectionBlock *b){
        int idx = m_sectionBlocks.indexOf(b);
        if (idx <= 0) return;
        {
            SectionBlock *tmp = m_sectionBlocks[idx - 1];
            m_sectionBlocks[idx - 1] = m_sectionBlocks[idx];
            m_sectionBlocks[idx] = tmp;
        }
        repackBlocks();
        setModified();
    });
    connect(block, &SectionBlock::moveDownRequested, this, [this](SectionBlock *b){
        int idx = m_sectionBlocks.indexOf(b);
        if (idx < 0 || idx >= m_sectionBlocks.size() - 1) return;
        {
            SectionBlock *tmp = m_sectionBlocks[idx];
            m_sectionBlocks[idx] = m_sectionBlocks[idx + 1];
            m_sectionBlocks[idx + 1] = tmp;
        }
        repackBlocks();
        setModified();
    });

    int insertPos = m_sectionsLayout->count() - 1;
    m_sectionsLayout->insertWidget(insertPos, block);
    m_sectionBlocks.append(block);

    applyTheme();
    block->setFont(QFont("Segoe UI", m_settings.value("font_size", 12).toInt()));
}

void MainWindow::repackBlocks()
{
    QLayoutItem *stretch = m_sectionsLayout->takeAt(m_sectionsLayout->count() - 1);
    for (SectionBlock *b : m_sectionBlocks) {
        m_sectionsLayout->removeWidget(b);
        m_sectionsLayout->addWidget(b);
    }
    m_sectionsLayout->addItem(stretch);
    m_sectionsContainer->updateGeometry();
}

void MainWindow::onStyleChanged()
{
    setModified();
}

// ---------- Тема ----------

QString MainWindow::themeCss(const QMap<QString, QString> &c)
{
    QString bg   = c.value("bg",   "#f1f5f9");
    QString surf = c.value("surface", "#ffffff");
    QString text = c.value("text_fg", "#0f172a");
    QString muted= c.value("muted", "#64748b");
    QString bord = c.value("border", "#cbd5e1");
    QString acc  = c.value("accent", "#4f46e5");

    return QString(
        "QMainWindow { background-color: %1; color: %2; }"
        "QWidget { font-family: 'Segoe UI', 'Roboto', 'Inter', sans-serif; font-size: 13px; color: %2; }"
        "QMenuBar { background: %3; border-bottom: 1px solid %4; padding: 4px 8px; }"
        "QMenuBar::item { padding: 6px 12px; border-radius: 6px; background: transparent; color: %5; }"
        "QMenuBar::item:selected { background: %6; color: %7; }"
        "QMenu { background: %3; border: 1px solid %4; border-radius: 8px; padding: 4px; }"
        "QMenu::item { padding: 8px 16px; border-radius: 6px; color: %2; }"
        "QMenu::item:selected { background: %6; color: %7; }"
        "QToolBar { background: %3; border: none; border-bottom: 1px solid %4; spacing: 10px; padding: 8px; }"
        "QToolBar QPushButton { border: none; border-radius: 8px; padding: 8px 16px; background: %8; color: %5; font-weight: 700; min-width: 70px; }"
        "QToolBar QPushButton:hover { background: %9; color: %2; }"
        "QToolBar QPushButton:pressed { background: %4; }"
        "QComboBox { border: 1px solid %4; border-radius: 8px; padding: 6px 12px; background: %3; color: %2; min-width: 140px; }"
        "QComboBox:hover { border: 1px solid %7; }"
        "QComboBox::drop-down { border: none; width: 20px; }"
        "QStatusBar { background: %8; color: %5; border-top: 1px solid %4; padding: 4px 8px; }"
        "QScrollArea { border: none; background: transparent; }"
        "QScrollBar:vertical { border: none; background: %8; width: 12px; margin: 0; }"
        "QScrollBar::handle:vertical { background: %4; border-radius: 6px; min-height: 40px; margin: 2px; }"
        "QScrollBar::handle:vertical:hover { background: %5; }"
        "QScrollBar::add-line, QScrollBar::sub-line { height: 0; }"
    ).arg(bg, text, surf, bord, muted, acc, acc, surf, bord);
}

void MainWindow::applyGlobalStylesheet()
{
    QString themeName = m_settings.value("theme", QString("light")).toString();
    QMap<QString, QString> colors = m_themes.value(themeName, m_themes.value("light"));
    qApp->setStyleSheet(themeCss(colors));
}

void MainWindow::applyTheme()
{
    applyGlobalStylesheet();

    QString themeName = m_settings.value("theme", QString("light")).toString();
    QMap<QString, QString> colors = m_themes.value(themeName, m_themes.value("light"));

    // Применяем ко всем блокам секций
    for (SectionBlock *b : m_sectionBlocks) {
        b->applyTheme(colors);
    }
}

void MainWindow::setModified()
{
    m_modified = true;
    QString title = "mu-text";
    if (!m_currentFile.isEmpty())
        title += " — " + QFileInfo(m_currentFile).fileName();
    title += " *";
    setWindowTitle(title);
}

// ---------- File operations ----------
void MainWindow::newFile()
{
    if (m_modified) {
        int ret = QMessageBox::question(this, "mu-text",
            "Есть несохранённые изменения. Создать новый файл?",
            QMessageBox::Yes | QMessageBox::No);
        if (ret != QMessageBox::Yes)
            return;
    }

    m_sectionBlocks.clear();
    while (QLayoutItem *item = m_sectionsLayout->takeAt(0)) {
        if (QWidget *w = item->widget())
            w->deleteLater();
        delete item;
    }
    m_sectionsLayout->addStretch();

    m_titleEntry->clear();
    m_artistEntry->clear();
    m_currentFile.clear();
    m_modified = false;
    setWindowTitle("mu-text");

    statusBar()->showMessage("Новый файл создан", 3000);
}

void MainWindow::openFile()
{
    if (m_modified) {
        int ret = QMessageBox::question(this, "mu-text",
            "Есть несохранённые изменения. Открыть другой файл?",
            QMessageBox::Yes | QMessageBox::No);
        if (ret != QMessageBox::Yes)
            return;
    }

    QString path = QFileDialog::getOpenFileName(this, "Открыть файл песни", "",
        "Файлы mu-text (*.mtx);;Все файлы (*)");
    if (path.isEmpty())
        return;

    if (!loadFromPath(path))
        return;

    m_currentFile = path;
    m_modified = false;
    setWindowTitle(QString("mu-text — %1").arg(QFileInfo(path).fileName()));
    applyTheme();
    statusBar()->showMessage(QString("Открыт: %1").arg(path), 3000);

    // Работаем с настоящим файлом — очищаем кэш
    clearCache();
}

bool MainWindow::loadFromPath(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "mu-text", "Не удалось открыть файл.");
        return false;
    }
    QByteArray raw = file.readAll();
    file.close();

    QMap<QString, QVariant> data = parseMtx(raw);
    if (data.isEmpty()) {
        QMessageBox::warning(this, "mu-text", "Не удалось прочитать файл (неверный формат).");
        return false;
    }

    m_titleEntry->setText(data.value("title", "").toString());
    m_artistEntry->setText(data.value("artist", "").toString());

    m_sectionBlocks.clear();
    while (QLayoutItem *item = m_sectionsLayout->takeAt(0)) {
        if (QWidget *w = item->widget())
            w->deleteLater();
        delete item;
    }
    m_sectionsLayout->addStretch();

    QJsonArray sections = data.value("sections").toJsonArray();
    for (const QJsonValue &v : sections) {
        QJsonObject obj = v.toObject();
        QString type = obj.value("type").toString();
        QString label = obj.value("label").toString();
        QString text = obj.value("text").toString();
        QString id = obj.value("id").toString();
        SectionBlock *block = new SectionBlock(m_sectionsContainer, this, id, type, label, text);
        connect(block, &SectionBlock::modifiedChanged, this, &MainWindow::setModified);
        connect(block, &SectionBlock::deleteRequested, this, [this](SectionBlock *b){
            int idx = m_sectionBlocks.indexOf(b);
            if (idx < 0) return;
            m_sectionBlocks.removeAt(idx);
            b->deleteLater();
            setModified();
        });
        connect(block, &SectionBlock::moveUpRequested, this, [this](SectionBlock *b){
            int idx = m_sectionBlocks.indexOf(b);
            if (idx <= 0) return;
            {
                SectionBlock *tmp = m_sectionBlocks[idx - 1];
                m_sectionBlocks[idx - 1] = m_sectionBlocks[idx];
                m_sectionBlocks[idx] = tmp;
            }
            repackBlocks();
            setModified();
        });
        connect(block, &SectionBlock::moveDownRequested, this, [this](SectionBlock *b){
            int idx = m_sectionBlocks.indexOf(b);
            if (idx < 0 || idx >= m_sectionBlocks.size() - 1) return;
            {
                SectionBlock *tmp = m_sectionBlocks[idx];
                m_sectionBlocks[idx] = m_sectionBlocks[idx + 1];
                m_sectionBlocks[idx + 1] = tmp;
            }
            repackBlocks();
            setModified();
        });
        int insertPos = m_sectionsLayout->count() - 1;
        m_sectionsLayout->insertWidget(insertPos, block);
        m_sectionBlocks.append(block);
    }

    m_modified = true;
    applyTheme();
    return true;
}

void MainWindow::saveFile()
{
    if (m_currentFile.isEmpty()) {
        QString path = QFileDialog::getSaveFileName(this, "Сохранить файл песни", "",
            "Файлы mu-text (*.mtx)");
        if (path.isEmpty())
            return;
        if (!path.endsWith(".mtx", Qt::CaseInsensitive))
            path += ".mtx";
        m_currentFile = path;
    }

    if (!writeMtxToPath(m_currentFile))
        return;

    // Файл успешно сохранён — удаляем все кэши, работаем только с настоящим файлом
    clearCache();

    m_modified = false;
    setWindowTitle(QString("mu-text — %1").arg(QFileInfo(m_currentFile).fileName()));
    saveSettings();
    statusBar()->showMessage(QString("Сохранено: %1").arg(m_currentFile), 3000);
}

bool MainWindow::writeMtxToPath(const QString &path)
{
    QJsonObject root;
    root["title"] = m_titleEntry->text();
    root["artist"] = m_artistEntry->text();

    QJsonArray sections;
    for (SectionBlock *b : m_sectionBlocks) {
        QJsonObject s;
        s["id"] = b->sectionId();
        s["type"] = b->sectionType();
        s["label"] = b->labelEntry()->text();
        s["text"] = b->textArea()->toPlainText();
        sections.append(s);
    }
    root["sections"] = sections;

    QJsonDocument doc(root);
    QByteArray plain = doc.toJson(QJsonDocument::Compact);

    // Python mu-text format:
    //   1. JSON -> compress (zlib) -> base64 -> xor -> write after "MUTX::V4"
    QByteArray compressed = qCompress(plain, 9);
    QString base64 = base64Encode(compressed);
    QByteArray obfuscated = xorCrypt(base64.toLatin1());

    QByteArray header = "MUTX::V4\n";
    QByteArray out = header + obfuscated + "\n";

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, "mu-text", "Не удалось сохранить файл.");
        return false;
    }
    file.write(out);
    file.close();
    return true;
}

void MainWindow::exportTxt()
{
    QString path = QFileDialog::getSaveFileName(this, "Экспорт в текстовый файл", "",
        "Текстовые файлы (*.txt);;Все файлы (*)");
    if (path.isEmpty())
        return;
    if (!path.endsWith(".txt", Qt::CaseInsensitive))
        path += ".txt";

    QStringList lines;
    if (!m_titleEntry->text().isEmpty())
        lines << QString("Название: %1").arg(m_titleEntry->text());
    if (!m_artistEntry->text().isEmpty())
        lines << QString("Исполнитель: %1").arg(m_artistEntry->text());
    lines << "";

    for (SectionBlock *b : m_sectionBlocks) {
        QString label = b->labelEntry()->text();
        QString text = b->textArea()->toPlainText();
        lines << QString("[%1] %2").arg(b->sectionType().toUpper(), label);
        lines << text;
        lines << "";
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        QMessageBox::warning(this, "mu-text", "Не удалось экспортировать.");
        return;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << lines.join("\n");
    file.close();

    statusBar()->showMessage(QString("Экспортировано: %1").arg(path), 3000);
}
void MainWindow::showAbout()
{
    QMessageBox::about(this, "О программе mu-text",
        "mu-text — программа для написания текстов песен.\n\n"
        "Порт на C++ / Qt 6.\n"
        "Формат файлов: .mtx (MUTX::V4)\n"
        "Автор: AlexSCH_Official");
}

void MainWindow::quitApp()
{
    if (m_modified) {
        int ret = QMessageBox::question(this, "mu-text",
            "Есть несохранённые изменения. Выйти?",
            QMessageBox::Yes | QMessageBox::No);
        if (ret != QMessageBox::Yes)
            return;
    }
    qApp->quit();
}

void MainWindow::openSettingsDialog()
{
    bool ok;
    int size = QInputDialog::getInt(this, "Настройки", "Размер шрифта:",
        m_settings.value("font_size", 12).toInt(), 8, 72, 1, &ok);
    if (ok) {
        m_settings["font_size"] = size;
        QFont font("Segoe UI", size);
        for (SectionBlock *b : m_sectionBlocks)
            b->setFont(font);
        saveSettings();
        setModified();
    }
}
// ---------- Autosave ----------
void MainWindow::startAutosave()
{
    if (!m_settings.value("autosave", true).toBool())
        return;
    int interval = m_settings.value("autosave_interval", 300000).toInt();
    m_autosaveTimer->start(interval);
}

void MainWindow::autoSave()
{
    if (m_currentFile.isEmpty() || !m_modified)
        return;
    saveFile();
    statusBar()->showMessage("Автосохранение выполнено", 2000);
}

// ---------- Auto-cache recovery ----------

void MainWindow::checkCacheOnStartup()
{
    QString latestCache = findLatestCacheFile();
    if (latestCache.isEmpty())
        return;

    int ret = QMessageBox::question(this, "Восстановление сессии",
        "Обнаружен авто-кэш последней сессии.\n\n"
        "Восстановить несохранённые изменения?",
        QMessageBox::Yes | QMessageBox::No);

    if (ret == QMessageBox::Yes) {
        if (loadFromPath(latestCache)) {
            setWindowTitle("mu-text — авто-восстановление *");
            statusBar()->showMessage("Восстановлено из авто-кэша: " + latestCache, 5000);
        }
    }
}

QString MainWindow::findLatestCacheFile()
{
    QString cacheDir = cacheDirPath();
    QDir dir(cacheDir);
    if (!dir.exists())
        return QString();

    QStringList filters;
    filters << "mu-text_cache_*.mtx";
    QStringList files = dir.entryList(filters, QDir::Files, QDir::Time | QDir::Reversed);
    if (files.isEmpty())
        return QString();

    return cacheDir + "/" + files.first();
}

// ---------- Auto-cache ----------


void MainWindow::startCacheTimer()
{
    // Кэшируем каждую минуту (60 000 мс)
    m_cacheTimer->start(60000);
}

void MainWindow::autoCache()
{
    if (!m_modified)
        return;

    QString cacheDir = cacheDirPath();
    QDir dir;
    if (!dir.mkpath(cacheDir)) {
        qDebug() << "Не удалось создать папку кэша:" << cacheDir;
        return;
    }

    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString cachePath = cacheDir + "/mu-text_cache_" + timestamp + ".mtx";

    if (writeMtxToPath(cachePath)) {
        qDebug() << "Авто-кэш сохранён:" << cachePath;
    }
}

void MainWindow::clearCache()
{
    QString cacheDir = cacheDirPath();
    QDir dir(cacheDir);
    if (!dir.exists())
        return;

    QStringList filters;
    filters << "mu-text_cache_*.mtx";
    QStringList files = dir.entryList(filters, QDir::Files);
    for (const QString &file : files) {
        dir.remove(file);
    }
    qDebug() << "Кэш очищен, осталось файлов:" << dir.entryList(filters, QDir::Files).count();
}

// ---------- .mtx format (byte-compatible with Python mu-text) ----------
QMap<QString, QVariant> MainWindow::parseMtx(const QByteArray &content)
{
    QMap<QString, QVariant> result;
    if (content.isEmpty())
        return result;

    QByteArray header = "MUTX::V4\n";
    if (!content.startsWith(header))
        return result;

    QByteArray body = content.mid(header.size());
    body = body.trimmed();

    // XOR deobfuscation (symmetric)
    QByteArray deobf = xorCrypt(body);
    // Base64 decode
    QByteArray compressed = QByteArray::fromBase64(deobf);
    // zlib decompress
    QByteArray decompressed = qUncompress(compressed);
    if (decompressed.isEmpty())
        return result;

    QJsonDocument doc = QJsonDocument::fromJson(decompressed);
    if (doc.isNull() || !doc.isObject())
        return result;

    QJsonObject root = doc.object();
    result["title"] = root.value("title").toString();
    result["artist"] = root.value("artist").toString();

    QJsonArray arr = root.value("sections").toArray();
    QJsonArray outArr;
    for (const QJsonValue &v : arr) {
        QJsonObject o = v.toObject();
        QJsonObject s;
        s["id"] = o.value("id").toString();
        s["type"] = o.value("type").toString();
        s["label"] = o.value("label").toString();
        s["text"] = o.value("text").toString();
        outArr.append(s);
    }
    result["sections"] = outArr;
    return result;
}





