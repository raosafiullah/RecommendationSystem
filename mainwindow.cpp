#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QRandomGenerator>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QTime>
#include <QDate>
#include <QColor>
#include <QPalette>
#include <QStyle>
#include <QApplication>
#include <QFile>
#include <QTextStream>
#include <QFileDialog>
#include <QMessageBox>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , progressValue(0)
{
    ui->setupUi(this);
    setWindowTitle("AI Recommendation System");
    loadPools();

    // theme options
    ui->comboTheme->clear();
    ui->comboTheme->addItems({"Light", "Dark"});

    // history table setup
    ui->tableHistory->setColumnCount(4);
    ui->tableHistory->setHorizontalHeaderLabels({"User", "Inputs", "Recommendation", "Time"});
    ui->tableHistory->horizontalHeader()->setStretchLastSection(true);
    ui->tableHistory->setEditTriggers(QAbstractItemView::NoEditTriggers);

    ui->progressBar->setValue(0);
    ui->txtOutput->setPlainText("Hi! Select your interests, rate them 1-5 and press Submit.");

    // timer for the "AI thinking" effect
    timer = new QTimer(this);
    timer->setInterval(40);
    connect(timer, &QTimer::timeout, this, &MainWindow::onTick);

    // signals and slots
    connect(ui->btnSubmit, &QPushButton::clicked, this, &MainWindow::onSubmit);
    connect(ui->btnReset,  &QPushButton::clicked, this, &MainWindow::onReset);
    connect(ui->btnExit,   &QPushButton::clicked, this, &MainWindow::close);
    connect(ui->btnSave,   &QPushButton::clicked, this, &MainWindow::onSave);
    connect(ui->comboTheme, &QComboBox::currentIndexChanged,
            this, &MainWindow::onThemeChanged);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------- recommendation pools (the "knowledge base") ----------
void MainWindow::loadPools()
{
    pools["Gaming"] = {
        {"Play a puzzle game like Portal", "Gaming"},
        {"Try a co-op game with friends", "Gaming"},
        {"Explore an open-world adventure", "Gaming"},
        {"Challenge yourself with a racing game", "Gaming"}
    };
    pools["Movies"] = {
        {"Watch a sci-fi classic", "Movies"},
        {"Enjoy a feel-good comedy", "Movies"},
        {"Try a gripping documentary", "Movies"},
        {"Catch an animated family movie", "Movies"}
    };
    pools["Learning"] = {
        {"Take a free online coding course", "Learning"},
        {"Read a chapter of a non-fiction book", "Learning"},
        {"Learn 10 new words in a new language", "Learning"},
        {"Watch a short science explainer video", "Learning"}
    };
    pools["Fitness"] = {
        {"Go for a 30 minute brisk walk", "Fitness"},
        {"Try a 15 minute home workout", "Fitness"},
        {"Do a stretching and yoga session", "Fitness"},
        {"Practice 3 sets of push-ups and squats", "Fitness"}
    };
    pools["Productivity"] = {
        {"Plan your day with a to-do list", "Productivity"},
        {"Try the Pomodoro technique for 2 hours", "Productivity"},
        {"Clean and organize your study desk", "Productivity"},
        {"Review your weekly goals", "Productivity"}
    };
}

// color coding per domain
QString MainWindow::domainColor(const QString &domain)
{
    if (domain == "Gaming")   return "#2e9e44";  // green
    if (domain == "Movies")   return "#d9534f";  // red
    if (domain == "Learning") return "#1e6fd9";  // blue
    if (domain == "Fitness")  return "#f08a00";  // orange
    return "#7b4fd1";                            // purple (Productivity)
}

// pick a random suggestion from a domain pool (AI-like variability)
QString MainWindow::randomPick(const QString &domain)
{
    const QVector<Recommendation> &list = pools[domain];
    int index = QRandomGenerator::global()->bounded(list.size());
    return list[index].title;
}

// ---------- Submit ----------
void MainWindow::onSubmit()
{
    if (!ui->chkGaming->isChecked() && !ui->chkMovies->isChecked() &&
        !ui->chkLearning->isChecked() && !ui->chkFitness->isChecked() &&
        !ui->chkProductivity->isChecked())
    {
        ui->txtOutput->setPlainText("Please select at least one domain first.");
        return;
    }

    QString name = ui->leName->text().trimmed();
    ui->btnSubmit->setEnabled(false);
    progressValue = 0;
    ui->progressBar->setValue(0);
    ui->txtOutput->clear();
    if (name.isEmpty())
        ui->txtOutput->append("Analyzing your preferences...");
    else
        ui->txtOutput->append("Analyzing your preferences, " + name + "...");
    timer->start();
}

// ---------- progress animation + chat-like messages ----------
void MainWindow::onTick()
{
    progressValue += 2;
    ui->progressBar->setValue(progressValue);

    if (progressValue == 40)
        ui->txtOutput->append("Calculating weighted scores...");
    if (progressValue == 80)
        ui->txtOutput->append("Hmm... I think you might like this!");

    if (progressValue >= 100) {
        timer->stop();
        generateResult();
        QApplication::beep();               // sound notification
        ui->btnSubmit->setEnabled(true);
    }
}

// ---------- weighted scoring logic ----------
void MainWindow::generateResult()
{
    struct Entry { QString domain; int weight; int score; };
    QVector<Entry> chosen;

    auto add = [&](bool checked, const QString &name, int weight) {
        if (checked) {
            // score = weight * 10 + small random number (breaks ties randomly)
            int score = weight * 10 + QRandomGenerator::global()->bounded(10);
            chosen.append({name, weight, score});
        }
    };
    add(ui->chkGaming->isChecked(),       "Gaming",       ui->spinGaming->value());
    add(ui->chkMovies->isChecked(),       "Movies",       ui->spinMovies->value());
    add(ui->chkLearning->isChecked(),     "Learning",     ui->spinLearning->value());
    add(ui->chkFitness->isChecked(),      "Fitness",      ui->spinFitness->value());
    add(ui->chkProductivity->isChecked(), "Productivity", ui->spinProductivity->value());

    // highest score first (ranking)
    std::sort(chosen.begin(), chosen.end(),
              [](const Entry &a, const Entry &b) { return a.score > b.score; });

    QString title;
    QString label;
    const QString topDomain = chosen[0].domain;

    // if the top two weights are close, give a combined suggestion
    if (chosen.size() > 1 && (chosen[0].weight - chosen[1].weight) <= 1) {
        label = chosen[0].domain + " + " + chosen[1].domain;
        title = randomPick(chosen[0].domain) + "  AND  " + randomPick(chosen[1].domain);
    } else {
        label = topDomain;
        title = randomPick(topDomain);
    }

    // main recommendation (color-coded)
    ui->txtOutput->append(QString("<b style='color:%1'>[%2]</b> "
                                  "<span style='color:%1'>%3</span>")
                              .arg(domainColor(topDomain), label, title));

    // ranking of the selected domains (top 3)
    QString ranking = "<br><b>Your ranking:</b> ";
    int shown = std::min<int>(3, chosen.size());
    for (int i = 0; i < shown; ++i) {
        ranking += QString("%1. <span style='color:%2'>%3</span> (rating %4)  ")
                       .arg(i + 1)
                       .arg(domainColor(chosen[i].domain), chosen[i].domain)
                       .arg(chosen[i].weight);
    }
    ui->txtOutput->append(ranking);

    // inputs text for history
    QString inputs;
    for (const Entry &e : chosen)
        inputs += e.domain + ":" + QString::number(e.weight) + "  ";

    QString user = ui->leName->text().trimmed();
    if (user.isEmpty()) user = "Guest";

    // add row to history table
    int row = ui->tableHistory->rowCount();
    ui->tableHistory->insertRow(row);
    ui->tableHistory->setItem(row, 0, new QTableWidgetItem(user));
    ui->tableHistory->setItem(row, 1, new QTableWidgetItem(inputs.trimmed()));
    QTableWidgetItem *resultItem = new QTableWidgetItem(label + ": " + title);
    resultItem->setForeground(QColor(domainColor(topDomain)));
    ui->tableHistory->setItem(row, 2, resultItem);
    ui->tableHistory->setItem(row, 3,
        new QTableWidgetItem(QTime::currentTime().toString("hh:mm:ss")));

    ui->tableHistory->resizeColumnsToContents();
    ui->tableHistory->resizeRowsToContents();
    ui->tableHistory->scrollToBottom();
}

// ---------- Reset ----------
void MainWindow::onReset()
{
    timer->stop();
    progressValue = 0;
    ui->progressBar->setValue(0);
    ui->txtOutput->setPlainText("Hi! Select your interests, rate them 1-5 and press Submit.");
    ui->btnSubmit->setEnabled(true);

    ui->chkGaming->setChecked(false);
    ui->chkMovies->setChecked(false);
    ui->chkLearning->setChecked(false);
    ui->chkFitness->setChecked(false);
    ui->chkProductivity->setChecked(false);

    ui->spinGaming->setValue(3);
    ui->spinMovies->setValue(3);
    ui->spinLearning->setValue(3);
    ui->spinFitness->setValue(3);
    ui->spinProductivity->setValue(3);
}

// ---------- Light / Dark theme ----------
void MainWindow::onThemeChanged(int index)
{
    qApp->setStyle("Fusion");
    if (index == 1) {
        QPalette p;
        p.setColor(QPalette::Window, QColor(45, 45, 48));
        p.setColor(QPalette::WindowText, Qt::white);
        p.setColor(QPalette::Base, QColor(30, 30, 30));
        p.setColor(QPalette::AlternateBase, QColor(45, 45, 48));
        p.setColor(QPalette::Text, Qt::white);
        p.setColor(QPalette::Button, QColor(60, 60, 63));
        p.setColor(QPalette::ButtonText, Qt::white);
        p.setColor(QPalette::Highlight, QColor(42, 130, 218));
        p.setColor(QPalette::HighlightedText, Qt::black);
        qApp->setPalette(p);
    } else {
        qApp->setPalette(qApp->style()->standardPalette());
    }
}

// ---------- Save session history to a text file ----------
void MainWindow::onSave()
{
    if (ui->tableHistory->rowCount() == 0) {
        QMessageBox::information(this, "Save History", "No history to save yet.");
        return;
    }

    QString path = QFileDialog::getSaveFileName(this, "Save Session History",
                                                "session_history.txt",
                                                "Text Files (*.txt)");
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Save History", "Could not save the file.");
        return;
    }

    QTextStream out(&file);
    out << "Session history - " << QDate::currentDate().toString("dd/MM/yyyy") << "\n\n";
    for (int r = 0; r < ui->tableHistory->rowCount(); ++r) {
        out << ui->tableHistory->item(r, 3)->text() << " | "
            << ui->tableHistory->item(r, 0)->text() << " | "
            << ui->tableHistory->item(r, 1)->text() << " | "
            << ui->tableHistory->item(r, 2)->text() << "\n";
    }
    ui->txtOutput->append("History saved successfully.");
}
