#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMap>
#include <QVector>
#include <QString>
#include <QTimer>

struct Recommendation {
    QString title;
    QString domain;
};

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onSubmit();     // Submit button: start "AI thinking"
    void onReset();      // Reset button: clear everything
    void onTick();       // Timer: animate progress bar
    void onThemeChanged(int index);
    void onSave();       // Save session history to a text file

private:
    Ui::MainWindow *ui;
    QMap<QString, QVector<Recommendation>> pools;  // recommendation pools
    QTimer *timer;
    int progressValue;

    void loadPools();
    void generateResult();
    QString domainColor(const QString &domain);
    QString randomPick(const QString &domain);
};
#endif // MAINWINDOW_H
