#include "mainwindow.h"
#include "welcomepage.h"
#include <QTextBlock>
#include <QTextDocument>
#include <QTextStream>
#include <QFile>
#include <QFileInfo>
#include <QScrollBar>
#include <QRegularExpression>
#include <QDateTime>
#include <QClipboard>
#include <QApplication>
#include <QShortcut>
#include <QKeySequence>
#include <QStackedWidget>
#include <QDir>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , isModified(false)
    , zoomFactor(1.0)
    , showLineNumbers(true)
    , wordWrap(true)
    , showStatusBar(true)
    , totalWords(0)
    , totalChars(0)
{
    currentFont = QFont("Consolas", 10);
    textColor = Qt::white;
    backgroundColor = QColor(30, 30, 30);

    setupUI();
    createActions();
    createMenus();
    createToolBars();
    createStatusBar();
    createFindReplaceBar();

    loadSettings();

    // Setup text editor connections
    connect(textEdit->document(), &QTextDocument::contentsChanged,
            this, &MainWindow::documentWasModified);
    connect(textEdit, &QTextEdit::cursorPositionChanged,
            this, &MainWindow::updateCursorPosition);
    connect(textEdit->verticalScrollBar(), &QScrollBar::valueChanged,
            this, &MainWindow::updateLineNumbers);
    connect(textEdit, &QTextEdit::textChanged,
            this, &MainWindow::updateWordCount);

    // Show welcome page initially
    showWelcomePage();
    
    resize(1200, 800);
}

MainWindow::~MainWindow()
{
    saveSettings();
}

void MainWindow::setupUI()
{
    // Create stacked widget to switch between welcome page and editor
    stackedWidget = new QStackedWidget(this);
    
    // Create welcome page
    welcomePage = new WelcomePage(this);
    connect(welcomePage, &WelcomePage::newProjectRequested, this, &MainWindow::showEditor);
    connect(welcomePage, &WelcomePage::openProjectRequested, this, &MainWindow::openFile);
    connect(welcomePage, &WelcomePage::openFileRequested, this, &MainWindow::openFile);
    connect(welcomePage, &WelcomePage::projectSelected, this, &MainWindow::onProjectSelected);
    
    stackedWidget->addWidget(welcomePage);
    
    // Create editor widget
    editorWidget = new QWidget(this);
    mainSplitter = new QSplitter(Qt::Horizontal, editorWidget);

    fileTreeWidget = new QTreeWidget(editorWidget);
    fileTreeWidget->setHeaderLabel("Файлы");
    fileTreeWidget->setFixedWidth(200);
    fileTreeWidget->setStyleSheet(
        "QTreeWidget {"
        "  background-color: #252525;"
        "  color: #ffffff;"
        "  border: none;"
        "}"
        );

    lineNumberWidget = new QListWidget(editorWidget);
    lineNumberWidget->setFixedWidth(50);
    lineNumberWidget->setFont(currentFont);
    lineNumberWidget->setStyleSheet(
        "QListWidget {"
        "  background-color: #2d2d2d;"
        "  color: #888888;"
        "  border: none;"
        "}"
        );

    textEdit = new QTextEdit(editorWidget);
    textEdit->setFont(currentFont);
    textEdit->setStyleSheet(QString(
                                "QTextEdit {"
                                "  background-color: %1;"
                                "  color: %2;"
                                "  border: none;"
                                "  padding: 10px;"
                                "}"
                                ).arg(backgroundColor.name(), textColor.name()));

    textEdit->setLineWrapMode(wordWrap ? QTextEdit::WidgetWidth : QTextEdit::NoWrap);

    QWidget *editorContainer = new QWidget(editorWidget);
    QHBoxLayout *editorLayout = new QHBoxLayout(editorContainer);
    editorLayout->setSpacing(0);
    editorLayout->setContentsMargins(0, 0, 0, 0);
    editorLayout->addWidget(lineNumberWidget);
    editorLayout->addWidget(textEdit);

    mainSplitter->addWidget(fileTreeWidget);
    mainSplitter->addWidget(editorContainer);
    mainSplitter->setStretchFactor(1, 1);
    
    QVBoxLayout *editorLayoutMain = new QVBoxLayout(editorWidget);
    editorLayoutMain->setContentsMargins(0, 0, 0, 0);
    editorLayoutMain->addWidget(mainSplitter);

    stackedWidget->addWidget(editorWidget);
    
    setCentralWidget(stackedWidget);
}

void MainWindow::createActions()
{
    newAct = new QAction("&Новый", this);
    newAct->setShortcuts(QKeySequence::New);
    newAct->setStatusTip("Создать новый файл");
    connect(newAct, &QAction::triggered, this, &MainWindow::newFile);

    openAct = new QAction("&Открыть...", this);
    openAct->setShortcuts(QKeySequence::Open);
    openAct->setStatusTip("Открыть существующий файл");
    connect(openAct, &QAction::triggered, this, &MainWindow::openFile);

    saveAct = new QAction("&Сохранить", this);
    saveAct->setShortcuts(QKeySequence::Save);
    saveAct->setStatusTip("Сохранить текущий файл");
    connect(saveAct, &QAction::triggered, this, &MainWindow::saveFile);

    saveAsAct = new QAction("Сохранить &как...", this);
    saveAsAct->setShortcuts(QKeySequence::SaveAs);
    saveAsAct->setStatusTip("Сохранить файл под новым именем");
    connect(saveAsAct, &QAction::triggered, this, &MainWindow::saveAsFile);

    exitAct = new QAction("&Выход", this);
    exitAct->setShortcuts(QKeySequence::Quit);
    exitAct->setStatusTip("Выйти из приложения");
    connect(exitAct, &QAction::triggered, this, &QMainWindow::close);

    cutAct = new QAction("Выре&зать", this);
    cutAct->setShortcuts(QKeySequence::Cut);
    cutAct->setStatusTip("Вырезать выделенный текст");
    connect(cutAct, &QAction::triggered, this, &MainWindow::cut);

    copyAct = new QAction("&Копировать", this);
    copyAct->setShortcuts(QKeySequence::Copy);
    copyAct->setStatusTip("Копировать выделенный текст");
    connect(copyAct, &QAction::triggered, this, &MainWindow::copy);

    pasteAct = new QAction("&Вставить", this);
    pasteAct->setShortcuts(QKeySequence::Paste);
    pasteAct->setStatusTip("Вставить текст из буфера обмена");
    connect(pasteAct, &QAction::triggered, this, &MainWindow::paste);

    undoAct = new QAction("&Отменить", this);
    undoAct->setShortcuts(QKeySequence::Undo);
    undoAct->setStatusTip("Отменить последнее действие");
    connect(undoAct, &QAction::triggered, this, &MainWindow::undo);

    redoAct = new QAction("&Повторить", this);
    redoAct->setShortcuts(QKeySequence::Redo);
    redoAct->setStatusTip("Повторить отмененное действие");
    connect(redoAct, &QAction::triggered, this, &MainWindow::redo);

    selectAllAct = new QAction("Выделить &все", this);
    selectAllAct->setShortcuts(QKeySequence::SelectAll);
    selectAllAct->setStatusTip("Выделить весь текст");
    connect(selectAllAct, &QAction::triggered, this, &MainWindow::selectAll);

    findAct = new QAction("&Найти...", this);
    findAct->setShortcuts(QKeySequence::Find);
    findAct->setStatusTip("Найти текст в документе");
    connect(findAct, &QAction::triggered, this, &MainWindow::showFindReplace);

    findNextAct = new QAction("Найти &далее", this);
    findNextAct->setShortcut(QKeySequence::FindNext);
    connect(findNextAct, &QAction::triggered, this, &MainWindow::findNext);

    findPreviousAct = new QAction("Найти &ранее", this);
    findPreviousAct->setShortcut(QKeySequence::FindPrevious);
    connect(findPreviousAct, &QAction::triggered, this, &MainWindow::findPrevious);

    replaceAct = new QAction("&Заменить...", this);
    replaceAct->setShortcuts(QKeySequence::Replace);
    connect(replaceAct, &QAction::triggered, this, &MainWindow::replace);

    fontAct = new QAction("&Шрифт...", this);
    connect(fontAct, &QAction::triggered, this, &MainWindow::changeFont);

    textColorAct = new QAction("Цвет &текста...", this);
    connect(textColorAct, &QAction::triggered, this, &MainWindow::changeTextColor);

    bgColorAct = new QAction("Цвет &фона...", this);
    connect(bgColorAct, &QAction::triggered, this, &MainWindow::changeBackgroundColor);

    lineNumbersAct = new QAction("&Номера строк", this);
    lineNumbersAct->setCheckable(true);
    lineNumbersAct->setChecked(showLineNumbers);
    connect(lineNumbersAct, &QAction::toggled, this, &MainWindow::toggleLineNumbers);

    wordWrapAct = new QAction("&Перенос слов", this);
    wordWrapAct->setCheckable(true);
    wordWrapAct->setChecked(wordWrap);
    connect(wordWrapAct, &QAction::toggled, this, &MainWindow::toggleWordWrap);

    zoomInAct = new QAction("Увеличить", this);
    zoomInAct->setShortcut(QKeySequence::ZoomIn);
    connect(zoomInAct, &QAction::triggered, this, &MainWindow::zoomIn);

    zoomOutAct = new QAction("Уменьшить", this);
    zoomOutAct->setShortcut(QKeySequence::ZoomOut);
    connect(zoomOutAct, &QAction::triggered, this, &MainWindow::zoomOut);

    resetZoomAct = new QAction("Сбросить масштаб", this);
    resetZoomAct->setShortcut(QKeySequence("Ctrl+0"));
    connect(resetZoomAct, &QAction::triggered, this, &MainWindow::resetZoom);

    statusBarAct = new QAction("&Строка состояния", this);
    statusBarAct->setCheckable(true);
    statusBarAct->setChecked(showStatusBar);
    connect(statusBarAct, &QAction::toggled, this, &MainWindow::toggleStatusBar);

    aboutAct = new QAction("&О программе", this);
    connect(aboutAct, &QAction::triggered, this, &MainWindow::about);
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu("&Файл");
    fileMenu->addAction(newAct);
    fileMenu->addAction(openAct);
    fileMenu->addAction(saveAct);
    fileMenu->addAction(saveAsAct);
    fileMenu->addSeparator();
    fileMenu->addAction(exitAct);

    QMenu *editMenu = menuBar()->addMenu("&Правка");
    editMenu->addAction(undoAct);
    editMenu->addAction(redoAct);
    editMenu->addSeparator();
    editMenu->addAction(cutAct);
    editMenu->addAction(copyAct);
    editMenu->addAction(pasteAct);
    editMenu->addAction(selectAllAct);
    editMenu->addSeparator();
    editMenu->addAction(findAct);
    editMenu->addAction(findNextAct);
    editMenu->addAction(findPreviousAct);
    editMenu->addAction(replaceAct);

    QMenu *formatMenu = menuBar()->addMenu("Фо&рмат");
    formatMenu->addAction(fontAct);
    formatMenu->addAction(textColorAct);
    formatMenu->addAction(bgColorAct);
    formatMenu->addSeparator();
    formatMenu->addAction(lineNumbersAct);
    formatMenu->addAction(wordWrapAct);

    QMenu *viewMenu = menuBar()->addMenu("&Вид");
    viewMenu->addAction(zoomInAct);
    viewMenu->addAction(zoomOutAct);
    viewMenu->addAction(resetZoomAct);
    viewMenu->addSeparator();
    viewMenu->addAction(statusBarAct);

    QMenu *helpMenu = menuBar()->addMenu("&Справка");
    helpMenu->addAction(aboutAct);
}

void MainWindow::createToolBars()
{
    QToolBar *fileToolBar = addToolBar("Файл");
    fileToolBar->addAction(newAct);
    fileToolBar->addAction(openAct);
    fileToolBar->addAction(saveAct);

    QToolBar *editToolBar = addToolBar("Правка");
    editToolBar->addAction(undoAct);
    editToolBar->addAction(redoAct);
    editToolBar->addSeparator();
    editToolBar->addAction(cutAct);
    editToolBar->addAction(copyAct);
    editToolBar->addAction(pasteAct);
    editToolBar->addSeparator();
    editToolBar->addAction(findAct);
}

void MainWindow::createStatusBar()
{
    cursorPositionLabel = new QLabel("Строка: 1, Колонка: 1", this);
    wordCountLabel = new QLabel("Слов: 0", this);
    charCountLabel = new QLabel("Символов: 0", this);

    statusBar()->addPermanentWidget(cursorPositionLabel, 1);
    statusBar()->addPermanentWidget(wordCountLabel);
    statusBar()->addPermanentWidget(charCountLabel);

    statusBar()->showMessage("Готово");
}

void MainWindow::createFindReplaceBar()
{
    findReplaceBar = new QToolBar(this);
    findReplaceBar->setVisible(false);

    QHBoxLayout *layout = new QHBoxLayout(findReplaceBar);
    layout->setContentsMargins(5, 2, 5, 2);

    findEdit = new QLineEdit(findReplaceBar);
    findEdit->setPlaceholderText("Найти...");
    findEdit->setFixedWidth(200);

    replaceEdit = new QLineEdit(findReplaceBar);
    replaceEdit->setPlaceholderText("Заменить на...");
    replaceEdit->setFixedWidth(200);

    findNextButton = new QPushButton("Найти далее", findReplaceBar);
    replaceButton = new QPushButton("Заменить", findReplaceBar);
    replaceAllButton = new QPushButton("Заменить все", findReplaceBar);
    QPushButton *closeButton = new QPushButton("✕", findReplaceBar);
    closeButton->setFixedWidth(30);

    layout->addWidget(new QLabel("Найти:", findReplaceBar));
    layout->addWidget(findEdit);
    layout->addWidget(new QLabel("Заменить:", findReplaceBar));
    layout->addWidget(replaceEdit);
    layout->addWidget(findNextButton);
    layout->addWidget(replaceButton);
    layout->addWidget(replaceAllButton);
    layout->addWidget(closeButton);
    layout->addStretch();

    connect(findNextButton, &QPushButton::clicked, this, &MainWindow::findNext);
    connect(replaceButton, &QPushButton::clicked, this, &MainWindow::replace);
    connect(replaceAllButton, &QPushButton::clicked, [this]() {
        QString searchText = findEdit->text();
        QString replaceText = replaceEdit->text();

        if (searchText.isEmpty()) return;

        QString text = textEdit->toPlainText();
        text.replace(searchText, replaceText);
        textEdit->setPlainText(text);
    });

    connect(closeButton, &QPushButton::clicked, this, &MainWindow::hideFindReplace);

    addToolBarBreak();
    addToolBar(Qt::TopToolBarArea, findReplaceBar);
}

// Файловые операции
void MainWindow::newFile()
{
    if (maybeSave()) {
        showEditor();
        textEdit->clear();
        setCurrentFile(QString());
        isModified = false;
        setWindowModified(false);
        statusBar()->showMessage("Создан новый файл", 2000);
    }
}

void MainWindow::openFile()
{
    if (maybeSave()) {
        QString fileName = QFileDialog::getOpenFileName(this,
                                                        "Открыть файл", QDir::homePath(),
                                                        "Текстовые файлы (*.txt);;Все файлы (*.*)");

        if (!fileName.isEmpty()) {
            showEditor();
            loadFile(fileName);
        }
    }
}

void MainWindow::saveFile()
{
    if (currentFile.isEmpty()) {
        saveAsFile();
    } else {
        loadFile(currentFile);
    }
}

void MainWindow::saveAsFile()
{
    QString fileName = QFileDialog::getSaveFileName(this,
                                                    "Сохранить как", currentFile.isEmpty() ? QDir::homePath() + "/новый.txt" : currentFile,
                                                    "Текстовые файлы (*.txt);;Все файлы (*.*)");

    if (fileName.isEmpty()) {
        return;
    }

    loadFile(fileName);
}

void MainWindow::cut() { textEdit->cut(); }
void MainWindow::copy() { textEdit->copy(); }
void MainWindow::paste() { textEdit->paste(); }
void MainWindow::undo() { textEdit->undo(); }
void MainWindow::redo() { textEdit->redo(); }
void MainWindow::selectAll() { textEdit->selectAll(); }

// Поиск
void MainWindow::find() { showFindReplace(); }
void MainWindow::findNext()
{
    QString searchText = findEdit->text();
    if (searchText.isEmpty()) {
        showFindReplace();
        return;
    }

    bool found = textEdit->find(searchText);
    if (!found) {
        QTextCursor cursor = textEdit->textCursor();
        cursor.movePosition(QTextCursor::Start);
        textEdit->setTextCursor(cursor);
        textEdit->find(searchText);
    }
}

void MainWindow::findPrevious()
{
    QString searchText = findEdit->text();
    if (searchText.isEmpty()) {
        showFindReplace();
        return;
    }

    QTextDocument::FindFlags flags;
    flags |= QTextDocument::FindBackward;

    bool found = textEdit->find(searchText, flags);
    if (!found) {
        QTextCursor cursor = textEdit->textCursor();
        cursor.movePosition(QTextCursor::End);
        textEdit->setTextCursor(cursor);
        textEdit->find(searchText, flags);
    }
}

void MainWindow::replace()
{
    QString searchText = findEdit->text();
    QString replaceText = replaceEdit->text();

    if (searchText.isEmpty()) {
        showFindReplace();
        return;
    }

    QTextCursor cursor = textEdit->textCursor();
    if (cursor.hasSelection() && cursor.selectedText() == searchText) {
        cursor.insertText(replaceText);
    }
    findNext();
}

void MainWindow::showFindReplace()
{
    findReplaceBar->setVisible(true);
    findEdit->setFocus();
    findEdit->selectAll();
}

void MainWindow::hideFindReplace()
{
    findReplaceBar->setVisible(false);
    textEdit->setFocus();
}

// Форматирование
void MainWindow::changeFont()
{
    bool ok;
    QFont font = QFontDialog::getFont(&ok, currentFont, this);

    if (ok) {
        currentFont = font;
        textEdit->setFont(currentFont);
        lineNumberWidget->setFont(currentFont);
        saveSettings();
    }
}

void MainWindow::changeTextColor()
{
    QColor color = QColorDialog::getColor(textColor, this, "Выберите цвет текста");

    if (color.isValid()) {
        textColor = color;
        textEdit->setStyleSheet(QString(
                                    "QTextEdit {"
                                    "  background-color: %1;"
                                    "  color: %2;"
                                    "  border: none;"
                                    "  padding: 10px;"
                                    "}"
                                    ).arg(backgroundColor.name(), textColor.name()));
        saveSettings();
    }
}

void MainWindow::changeBackgroundColor()
{
    QColor color = QColorDialog::getColor(backgroundColor, this, "Выберите цвет фона");

    if (color.isValid()) {
        backgroundColor = color;
        textEdit->setStyleSheet(QString(
                                    "QTextEdit {"
                                    "  background-color: %1;"
                                    "  color: %2;"
                                    "  border: none;"
                                    "  padding: 10px;"
                                    "}"
                                    ).arg(backgroundColor.name(), textColor.name()));
        saveSettings();
    }
}

void MainWindow::toggleLineNumbers(bool checked)
{
    showLineNumbers = checked;
    lineNumberWidget->setVisible(checked);
    saveSettings();
}

void MainWindow::toggleWordWrap(bool checked)
{
    wordWrap = checked;
    textEdit->setLineWrapMode(checked ? QTextEdit::WidgetWidth : QTextEdit::NoWrap);
    saveSettings();
}

void MainWindow::toggleStatusBar(bool checked)
{
    showStatusBar = checked;
    statusBar()->setVisible(checked);
    saveSettings();
}

void MainWindow::zoomIn() { textEdit->zoomIn(1); }
void MainWindow::zoomOut() { textEdit->zoomOut(1); }
void MainWindow::resetZoom() { textEdit->setFont(QFont("Consolas", 10)); }

void MainWindow::about()
{
    QMessageBox::about(this, "О программе VZEditor",
                       "<h2>VZEditor 1.0</h2>"
                       "<p>Простой и удобный текстовый редактор</p>"
                       "<p>© 2024 VZEditor Team</p>");
}

// Вспомогательные методы
void MainWindow::loadSettings()
{
    QSettings settings("VZEditor", "VZEditorQt");

    restoreGeometry(settings.value("geometry").toByteArray());

    currentFont = settings.value("font", QFont("Consolas", 10)).value<QFont>();
    textColor = settings.value("textColor", QColor(Qt::white)).value<QColor>();
    backgroundColor = settings.value("backgroundColor", QColor(30, 30, 30)).value<QColor>();
    showLineNumbers = settings.value("showLineNumbers", true).toBool();
    wordWrap = settings.value("wordWrap", true).toBool();
    showStatusBar = settings.value("showStatusBar", true).toBool();

    textEdit->setFont(currentFont);
    textEdit->setStyleSheet(QString(
                                "QTextEdit {"
                                "  background-color: %1;"
                                "  color: %2;"
                                "  border: none;"
                                "  padding: 10px;"
                                "}"
                                ).arg(backgroundColor.name(), textColor.name()));

    textEdit->setLineWrapMode(wordWrap ? QTextEdit::WidgetWidth : QTextEdit::NoWrap);
    lineNumberWidget->setFont(currentFont);
    lineNumberWidget->setVisible(showLineNumbers);
    lineNumbersAct->setChecked(showLineNumbers);
    wordWrapAct->setChecked(wordWrap);
    statusBarAct->setChecked(showStatusBar);
    statusBar()->setVisible(showStatusBar);
}

void MainWindow::saveSettings()
{
    QSettings settings("VZEditor", "VZEditorQt");

    settings.setValue("geometry", saveGeometry());
    settings.setValue("font", currentFont);
    settings.setValue("textColor", textColor);
    settings.setValue("backgroundColor", backgroundColor);
    settings.setValue("showLineNumbers", showLineNumbers);
    settings.setValue("wordWrap", wordWrap);
    settings.setValue("showStatusBar", showStatusBar);
}

bool MainWindow::maybeSave()
{
    if (!textEdit->document()->isModified()) {
        return true;
    }

    QMessageBox::StandardButton ret = QMessageBox::warning(this, "VZEditor",
                                                           "Документ был изменен.\nСохранить изменения?",
                                                           QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

    if (ret == QMessageBox::Save) {
        saveFile();
        return true;
    } else if (ret == QMessageBox::Cancel) {
        return false;
    }

    return true;
}

void MainWindow::loadFile(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QFile::ReadOnly | QFile::Text)) {
        QMessageBox::warning(this, "VZEditor",
                             QString("Не удалось открыть файл %1:\n%2.")
                                 .arg(fileName, file.errorString()));
        return;
    }

    QTextStream in(&file);
    QApplication::setOverrideCursor(Qt::WaitCursor);
    textEdit->setPlainText(in.readAll());
    QApplication::restoreOverrideCursor();

    setCurrentFile(fileName);
    statusBar()->showMessage("Файл загружен", 2000);
    textEdit->document()->setModified(false);
    setWindowModified(false);
}

void MainWindow::setCurrentFile(const QString &fileName)
{
    currentFile = fileName;
    textEdit->document()->setModified(false);
    setWindowModified(false);

    QString shownName = currentFile.isEmpty() ? "Новый документ.txt" : currentFile;
    setWindowTitle(QString("%1[*] - VZEditor").arg(shownName));
}

void MainWindow::updateCursorPosition()
{
    QTextCursor cursor = textEdit->textCursor();
    int line = cursor.blockNumber() + 1;
    int column = cursor.columnNumber() + 1;

    cursorPositionLabel->setText(QString("Строка: %1, Колонка: %2").arg(line).arg(column));
}

void MainWindow::updateLineNumbers()
{
    if (!showLineNumbers) return;

    lineNumberWidget->clear();

    QTextDocument *document = textEdit->document();
    int totalLines = document->blockCount();

    for (int i = 1; i <= totalLines; ++i) {
        lineNumberWidget->addItem(QString::number(i));
    }

    lineNumberWidget->verticalScrollBar()->setValue(
        textEdit->verticalScrollBar()->value()
        );
}

void MainWindow::updateWordCount()
{
    QString text = textEdit->toPlainText();
    QStringList words = text.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    totalWords = words.count();
    totalChars = text.length();

    wordCountLabel->setText(QString("Слов: %1").arg(totalWords));
    charCountLabel->setText(QString("Символов: %1").arg(totalChars));
}

void MainWindow::documentWasModified()
{
    setWindowModified(textEdit->document()->isModified());
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave()) {
        saveSettings();
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::showWelcomePage()
{
    stackedWidget->setCurrentWidget(welcomePage);
    setWindowTitle("VZEditor - Welcome");
}

void MainWindow::showEditor()
{
    stackedWidget->setCurrentWidget(editorWidget);
    if (currentFile.isEmpty()) {
        newFile();
    }
    setWindowTitle("VZEditor [*]");
}

void MainWindow::onProjectSelected(const QString &projectPath)
{
    // Switch to editor view
    showEditor();
    
    // Optionally load a file from the project
    // For now, just switch to editor and set project context
    QDir projectDir(projectPath);
    if (projectDir.exists()) {
        statusBar()->showMessage(QString("Project opened: %1").arg(projectPath), 3000);
    }
}
