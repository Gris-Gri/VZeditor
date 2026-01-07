#ifndef WELCOMEPAGE_H
#define WELCOMEPAGE_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QScrollArea>
#include <QFrame>
#include <QFileInfo>
#include <QDir>
#include <QSettings>
#include <QPaintEvent>
#include <QPainter>

// Gradient Banner Widget
class GradientBanner : public QWidget
{
    Q_OBJECT
public:
    explicit GradientBanner(QWidget *parent = nullptr) : QWidget(parent) {}
    
protected:
    void paintEvent(QPaintEvent *event) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        
        // Create horizontal gradient matching the vibrant spectrum:
        // Orange → Yellow → Lime Green → Green → Teal → Light Blue → Purple
        QLinearGradient gradient(0, 0, width(), 0);
        gradient.setColorAt(0.0, QColor(255, 140, 0));      // Soft Orange
        gradient.setColorAt(0.15, QColor(255, 215, 0));     // Bright Yellow
        gradient.setColorAt(0.3, QColor(173, 255, 47));     // Lime Green
        gradient.setColorAt(0.45, QColor(50, 205, 50));     // Saturated Green
        gradient.setColorAt(0.6, QColor(64, 224, 208));    // Teal
        gradient.setColorAt(0.75, QColor(135, 206, 250));   // Light Blue
        gradient.setColorAt(1.0, QColor(186, 85, 211));     // Soft Purple
        
        painter.fillRect(rect(), gradient);
        
        QWidget::paintEvent(event);
    }
};

class WelcomePage : public QWidget
{
    Q_OBJECT

public:
    explicit WelcomePage(QWidget *parent = nullptr);
    ~WelcomePage();

signals:
    void newProjectRequested();
    void openProjectRequested();
    void openFileRequested();
    void projectSelected(const QString &projectPath);

private slots:
    void onNewProjectClicked();
    void onOpenProjectClicked();
    void onOpenFileClicked();
    void onProjectItemClicked(QListWidgetItem *item);
    void onProjectItemDoubleClicked(QListWidgetItem *item);
    void refreshProjects();

private:
    void setupUI();
    void loadRecentProjects();
    void saveRecentProjects();
    void addProjectToList(const QString &projectPath);
    QString getProjectsDirectory() const;

    // UI Components
    QVBoxLayout *mainLayout;
    GradientBanner *gradientBanner;
    QVBoxLayout *bannerContentLayout;
    QLabel *titleLabel;
    QLabel *subtitleLabel;
    
    // Quick Actions
    QHBoxLayout *quickActionsLayout;
    QPushButton *newProjectButton;
    QPushButton *openProjectButton;
    QPushButton *openFileButton;
    
    // Recent Projects Section
    QLabel *recentProjectsLabel;
    QListWidget *projectsList;
    
    // Designs/Templates Section
    QLabel *designsLabel;
    QScrollArea *designsScrollArea;
    QWidget *designsContainer;
    QGridLayout *designsLayout;
    
    // Recent projects data
    QStringList recentProjects;
};

#endif // WELCOMEPAGE_H

