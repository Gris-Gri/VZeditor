#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QFileDialog>
#include <QMessageBox>
#include <QFontDialog>
#include <QColorDialog>
#include <QTextCursor>
#include <QTextDocument>
#include <QSettings>
#include <QCloseEvent>
#include <QSplitter>
#include <QListWidget>
#include <QTreeWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QTextStream>
#include <QFile>
#include <QStackedWidget>
#include "welcomepage.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    // Файловые операции
    void newFile();
    void openFile();
    void saveFile();
    void saveAsFile();

    // Текстовые операции
    void cut();
    void copy();
    void paste();
    void undo();
    void redo();
    void selectAll();

    // Поиск
    void find();
    void findNext();
    void findPrevious();
    void replace();
    void showFindReplace();
    void hideFindReplace();

    // Форматирование
    void changeFont();
    void changeTextColor();
    void changeBackgroundColor();
    void toggleLineNumbers(bool checked);
    void toggleWordWrap(bool checked);
    void toggleStatusBar(bool checked);

    // Вид
    void zoomIn();
    void zoomOut();
    void resetZoom();

    // О программе
    void about();

    // Обновления
    void updateCursorPosition();
    void updateLineNumbers();
    void documentWasModified();
    void updateWordCount();

    // Welcome page
    void showWelcomePage();
    void showEditor();
    void onProjectSelected(const QString &projectPath);

private:
    void setupUI();
    void createActions();
    void createMenus();
    void createToolBars();
    void createStatusBar();
    void createFindReplaceBar();

    void loadSettings();
    void saveSettings();
    bool maybeSave();
    void loadFile(const QString &fileName);
    void setCurrentFile(const QString &fileName);

    // Основные виджеты
    QStackedWidget *stackedWidget;
    WelcomePage *welcomePage;
    QWidget *editorWidget;
    QTextEdit *textEdit;
    QListWidget *lineNumberWidget;
    QTreeWidget *fileTreeWidget;
    QSplitter *mainSplitter;

    // Панель поиска
    QToolBar *findReplaceBar;
    QLineEdit *findEdit;
    QLineEdit *replaceEdit;
    QPushButton *findNextButton;
    QPushButton *replaceButton;
    QPushButton *replaceAllButton;

    // Элементы статус-бара
    QLabel *cursorPositionLabel;
    QLabel *wordCountLabel;
    QLabel *charCountLabel;

    // Действия (Actions)
    QAction *newAct;
    QAction *openAct;
    QAction *saveAct;
    QAction *saveAsAct;
    QAction *exitAct;

    QAction *cutAct;
    QAction *copyAct;
    QAction *pasteAct;
    QAction *undoAct;
    QAction *redoAct;
    QAction *selectAllAct;

    QAction *findAct;
    QAction *findNextAct;
    QAction *findPreviousAct;
    QAction *replaceAct;

    QAction *fontAct;
    QAction *textColorAct;
    QAction *bgColorAct;
    QAction *lineNumbersAct;
    QAction *wordWrapAct;

    QAction *zoomInAct;
    QAction *zoomOutAct;
    QAction *resetZoomAct;

    QAction *statusBarAct;
    QAction *aboutAct;

    // Переменные
    QString currentFile;
    bool isModified;
    QFont currentFont;
    QColor textColor;
    QColor backgroundColor;
    qreal zoomFactor;

    bool showLineNumbers;
    bool wordWrap;
    bool showStatusBar;

    int totalWords;
    int totalChars;
};
#endif // MAINWINDOW_H
