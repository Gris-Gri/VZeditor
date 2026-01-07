#include "welcomepage.h"
#include <QApplication>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QStandardPaths>
#include <QDateTime>
#include <QFileInfo>
#include <QIcon>
#include <QStyle>
#include <QColor>
#include <QFrame>

WelcomePage::WelcomePage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadRecentProjects();
    refreshProjects();
    
    setStyleSheet(
        "WelcomePage {"
        "  background-color: #1e1e1e;"
        "}"
        "QLabel {"
        "  color: #ffffff;"
        "  background-color: transparent;"
        "}"
        "QPushButton {"
        "  background-color: #2d2d2d;"
        "  color: #ffffff;"
        "  border: 1px solid #3d3d3d;"
        "  border-radius: 5px;"
        "  padding: 10px 20px;"
        "  font-size: 12px;"
        "  min-width: 120px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #3d3d3d;"
        "  border-color: #2a82da;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #252525;"
        "}"
        "QListWidget {"
        "  background-color: #252525;"
        "  color: #ffffff;"
        "  border: 1px solid #3d3d3d;"
        "  border-radius: 5px;"
        "  padding: 5px;"
        "}"
        "QListWidget::item {"
        "  padding: 10px;"
        "  border-bottom: 1px solid #3d3d3d;"
        "}"
        "QListWidget::item:hover {"
        "  background-color: #2d2d2d;"
        "}"
        "QListWidget::item:selected {"
        "  background-color: #2a82da;"
        "  color: #ffffff;"
        "}"
        "QScrollArea {"
        "  background-color: transparent;"
        "  border: none;"
        "}"
        );
}

WelcomePage::~WelcomePage()
{
    saveRecentProjects();
}

void WelcomePage::setupUI()
{
    mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    
    // Gradient Banner at the top
    gradientBanner = new GradientBanner(this);
    gradientBanner->setFixedHeight(200);
    gradientBanner->setStyleSheet("border: none;");
    
    // Content overlay on gradient banner
    bannerContentLayout = new QVBoxLayout(gradientBanner);
    bannerContentLayout->setSpacing(10);
    bannerContentLayout->setContentsMargins(40, 40, 40, 40);
    
    titleLabel = new QLabel("VZEditor Professional", gradientBanner);
    titleLabel->setStyleSheet(
        "font-size: 42px;"
        "font-weight: bold;"
        "color: #ffffff;"
        "background-color: transparent;"
        "text-shadow: 0 2px 4px rgba(0, 0, 0, 0.3);"
        );
    
    subtitleLabel = new QLabel("Welcome to your workspace", gradientBanner);
    subtitleLabel->setStyleSheet(
        "font-size: 16px;"
        "color: #ffffff;"
        "background-color: transparent;"
        "text-shadow: 0 1px 2px rgba(0, 0, 0, 0.3);"
        );
    
    bannerContentLayout->addStretch();
    bannerContentLayout->addWidget(titleLabel);
    bannerContentLayout->addWidget(subtitleLabel);
    bannerContentLayout->addStretch();
    
    mainLayout->addWidget(gradientBanner);
    
    // Main content area with padding
    QWidget *contentWidget = new QWidget(this);
    contentWidget->setStyleSheet("background-color: #1e1e1e;");
    QVBoxLayout *contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setSpacing(20);
    contentLayout->setContentsMargins(40, 40, 40, 40);
    
    // Quick Actions Section
    QLabel *quickActionsTitle = new QLabel("Quick Actions", contentWidget);
    quickActionsTitle->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
        "color: #ffffff;"
        "margin-top: 20px;"
        );
    contentLayout->addWidget(quickActionsTitle);
    
    quickActionsLayout = new QHBoxLayout();
    quickActionsLayout->setSpacing(15);
    
    newProjectButton = new QPushButton("📁 New Project", contentWidget);
    newProjectButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #2a82da;"
        "  border: none;"
        "  font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "  background-color: #1e6bb8;"
        "}"
        );
    connect(newProjectButton, &QPushButton::clicked, this, &WelcomePage::onNewProjectClicked);
    
    openProjectButton = new QPushButton("📂 Open Project", contentWidget);
    connect(openProjectButton, &QPushButton::clicked, this, &WelcomePage::onOpenProjectClicked);
    
    openFileButton = new QPushButton("📄 Open File", contentWidget);
    connect(openFileButton, &QPushButton::clicked, this, &WelcomePage::onOpenFileClicked);
    
    quickActionsLayout->addWidget(newProjectButton);
    quickActionsLayout->addWidget(openProjectButton);
    quickActionsLayout->addWidget(openFileButton);
    quickActionsLayout->addStretch();
    
    contentLayout->addLayout(quickActionsLayout);
    
    // Recent Projects Section
    recentProjectsLabel = new QLabel("Recent Projects", contentWidget);
    recentProjectsLabel->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
        "color: #ffffff;"
        "margin-top: 30px;"
        );
    contentLayout->addWidget(recentProjectsLabel);
    
    projectsList = new QListWidget(contentWidget);
    projectsList->setMinimumHeight(200);
    projectsList->setMaximumHeight(300);
    connect(projectsList, &QListWidget::itemClicked, this, &WelcomePage::onProjectItemClicked);
    connect(projectsList, &QListWidget::itemDoubleClicked, this, &WelcomePage::onProjectItemDoubleClicked);
    
    contentLayout->addWidget(projectsList);
    
    // Designs/Templates Section
    designsLabel = new QLabel("Design Templates", contentWidget);
    designsLabel->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
        "color: #ffffff;"
        "margin-top: 30px;"
        );
    contentLayout->addWidget(designsLabel);
    
    designsScrollArea = new QScrollArea(contentWidget);
    designsScrollArea->setWidgetResizable(true);
    designsScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    designsScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    
    designsContainer = new QWidget();
    designsLayout = new QGridLayout(designsContainer);
    designsLayout->setSpacing(15);
    designsLayout->setContentsMargins(0, 0, 0, 0);
    
    // Add some example design templates
    QStringList designTemplates = {
        "Empty Project",
        "Web Template",
        "Document Template",
        "Code Template",
        "Markdown Template"
    };
    
    int col = 0;
    int row = 0;
    for (const QString &templateName : designTemplates) {
        QFrame *designCard = new QFrame(designsContainer);
        designCard->setFixedSize(180, 120);
        designCard->setStyleSheet(
            "QFrame {"
            "  background-color: #2d2d2d;"
            "  border: 1px solid #3d3d3d;"
            "  border-radius: 8px;"
            "}"
            "QFrame:hover {"
            "  background-color: #353535;"
            "  border-color: #2a82da;"
            "}"
            );
        
        QVBoxLayout *cardLayout = new QVBoxLayout(designCard);
        cardLayout->setContentsMargins(15, 15, 15, 15);
        
        QLabel *iconLabel = new QLabel("📋", designCard);
        iconLabel->setStyleSheet("font-size: 32px;");
        iconLabel->setAlignment(Qt::AlignCenter);
        
        QLabel *nameLabel = new QLabel(templateName, designCard);
        nameLabel->setStyleSheet(
            "color: #ffffff;"
            "font-size: 12px;"
            "font-weight: bold;"
            );
        nameLabel->setAlignment(Qt::AlignCenter);
        
        cardLayout->addWidget(iconLabel);
        cardLayout->addWidget(nameLabel);
        cardLayout->addStretch();
        
        designsLayout->addWidget(designCard, row, col);
        
        col++;
        if (col >= 4) {
            col = 0;
            row++;
        }
    }
    
    designsScrollArea->setWidget(designsContainer);
    designsScrollArea->setMinimumHeight(150);
    designsScrollArea->setMaximumHeight(300);
    
    contentLayout->addWidget(designsScrollArea);
    
    contentLayout->addStretch();
    
    // Add content widget to main layout
    mainLayout->addWidget(contentWidget);
}

void WelcomePage::onNewProjectClicked()
{
    QString projectDir = QFileDialog::getExistingDirectory(
        this,
        "Select Project Directory",
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
    );
    
    if (!projectDir.isEmpty()) {
        QString projectName = QFileInfo(projectDir).baseName();
        if (projectName.isEmpty()) {
            projectName = "New Project";
        }
        
        // Create project structure
        QDir dir(projectDir);
        if (!dir.exists()) {
            dir.mkpath(".");
        }
        
        // Add to recent projects
        if (!recentProjects.contains(projectDir)) {
            recentProjects.prepend(projectDir);
            if (recentProjects.size() > 10) {
                recentProjects.removeLast();
            }
            saveRecentProjects();
        }
        
        emit projectSelected(projectDir);
    }
}

void WelcomePage::onOpenProjectClicked()
{
    QString projectDir = QFileDialog::getExistingDirectory(
        this,
        "Open Project",
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
    );
    
    if (!projectDir.isEmpty()) {
        // Add to recent projects
        if (!recentProjects.contains(projectDir)) {
            recentProjects.prepend(projectDir);
            if (recentProjects.size() > 10) {
                recentProjects.removeLast();
            }
            saveRecentProjects();
        }
        
        emit projectSelected(projectDir);
    }
}

void WelcomePage::onOpenFileClicked()
{
    emit openFileRequested();
}

void WelcomePage::onProjectItemClicked(QListWidgetItem *item)
{
    // Highlight selected project
}

void WelcomePage::onProjectItemDoubleClicked(QListWidgetItem *item)
{
    QString projectPath = item->data(Qt::UserRole).toString();
    if (!projectPath.isEmpty()) {
        emit projectSelected(projectPath);
    }
}

void WelcomePage::refreshProjects()
{
    projectsList->clear();
    
    for (const QString &projectPath : recentProjects) {
        QFileInfo fileInfo(projectPath);
        if (fileInfo.exists() && fileInfo.isDir()) {
            addProjectToList(projectPath);
        }
    }
    
    if (projectsList->count() == 0) {
        QListWidgetItem *emptyItem = new QListWidgetItem("No recent projects");
        emptyItem->setFlags(Qt::NoItemFlags);
        emptyItem->setForeground(QColor(128, 128, 128));
        projectsList->addItem(emptyItem);
    }
}

void WelcomePage::addProjectToList(const QString &projectPath)
{
    QFileInfo fileInfo(projectPath);
    QString projectName = fileInfo.baseName();
    if (projectName.isEmpty()) {
        projectName = fileInfo.fileName();
    }
    
    QString displayText = QString("%1\n%2")
                          .arg(projectName)
                          .arg(projectPath);
    
    QListWidgetItem *item = new QListWidgetItem(displayText, projectsList);
    item->setData(Qt::UserRole, projectPath);
    item->setToolTip(projectPath);
}

void WelcomePage::loadRecentProjects()
{
    QSettings settings("VZEditor", "VZEditorQt");
    recentProjects = settings.value("recentProjects", QStringList()).toStringList();
}

void WelcomePage::saveRecentProjects()
{
    QSettings settings("VZEditor", "VZEditorQt");
    settings.setValue("recentProjects", recentProjects);
}

QString WelcomePage::getProjectsDirectory() const
{
    QString documentsPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString projectsPath = documentsPath + "/VZEditor Projects";
    
    QDir dir;
    if (!dir.exists(projectsPath)) {
        dir.mkpath(projectsPath);
    }
    
    return projectsPath;
}

