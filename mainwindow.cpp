#include "MainWindow.h"
#include <QLineEdit>
#include <QCheckBox>
#include <QSpinBox>
#include <QPushButton>
#include <QProgressBar>
#include <QLabel>
#include <QGridLayout>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QIntValidator>
#include <QMessageBox>

bool was_clicked = false;

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{

    processor_ = new FileProcessor;
    processor_->moveToThread(&workerThread_);
    workerThread_.start();

    QWidget* central = new QWidget();
    QGridLayout* grid = new QGridLayout();

    int row = 0;
    grid->addWidget(new QLabel("Маска"), row, 0);
    editMask_ = new QLineEdit("*.txt");
    grid->addWidget(editMask_, row++, 1);

    grid->addWidget(new QLabel("Каталог входа:"), row, 0);
    editInputDir_ = new QLineEdit(QDir::currentPath());
    grid->addWidget(editInputDir_, row++, 1);

    grid->addWidget(new QLabel("Каталог выхода:"), row, 0);
    editOutputDir_ = new QLineEdit(QDir::currentPath());
    grid->addWidget(editOutputDir_, row++, 1);

    grid->addWidget(new QLabel("Ключ"), row, 0);
    editKey_ = new QLineEdit("0x12345678");
    grid->addWidget(editKey_, row++, 1);

    chkRemove_ = new QCheckBox("Очистить входной файл");
    grid->addWidget(chkRemove_, row++, 0, 1, 2);

    chkOverwrite_ = new QCheckBox("Перезаписывать, если файл существует");
    chkOverwrite_->setChecked(true);
    grid->addWidget(chkOverwrite_, row++, 0, 1, 2);

    chkTimer_ = new QCheckBox("Периодический опрос");
    grid->addWidget(chkTimer_, row, 0);
    spinPeriod_ = new QSpinBox;
    spinPeriod_->setRange(1, 86400);
    spinPeriod_->setValue(300);
    grid->addWidget(spinPeriod_, row++, 1);

    btnStartStop_ = new QPushButton("Старт");
    grid->addWidget(btnStartStop_, row++, 0, 1, 2);

    progress_ = new QProgressBar;
    progress_->setRange(0, 100);
    progress_->setValue(0);
    grid->addWidget(progress_, row++, 0, 1, 2);

    lblStatus_ = new QLabel("Готово");
    grid->addWidget(lblStatus_, row++, 0, 1, 2);

    auto v = new QVBoxLayout;
    v->addLayout(grid);
    central->setLayout(v);
    setCentralWidget(central);
    setWindowTitle("test");

    connect(btnStartStop_, &QPushButton::clicked, this, &MainWindow::onStartStop);
    connect(&timer_, &QTimer::timeout, this, &MainWindow::onTick);

    connect(this, &MainWindow::destroyed, [&]{
        processor_->cancel();
        workerThread_.quit();
        workerThread_.wait();
    });

    connect(processor_, &FileProcessor::fileStarted, this, &MainWindow::onFileStarted);
    connect(processor_, &FileProcessor::fileProgress, this, &MainWindow::onFileProgress);
    connect(processor_, &FileProcessor::fileFinished, this, &MainWindow::onFileFinished);
}

MainWindow::~MainWindow()
{
    processor_->cancel();
    workerThread_.quit();
    workerThread_.wait();
}

FileProcessor::Settings MainWindow::readSettings() const
{
    FileProcessor::Settings s;
    s.inputMask = editMask_->text();
    QFileInfo inDir(editInputDir_->text());
    s.inputDir = inDir.absoluteFilePath();
    QFileInfo outDir(editOutputDir_->text());
    s.outputDir = outDir.absoluteFilePath();
    s.removeSource = chkRemove_->isChecked();
    s.overwrite = chkOverwrite_->isChecked();

    bool ok = false;
    QString k = editKey_->text().trimmed();
    if (k.startsWith("0x", Qt::CaseInsensitive))
        s.key = k.toULongLong(&ok, 16);
    else
        s.key = k.toULongLong(&ok, 10);
    if (!ok) s.key = 0;

    return s;
}

void MainWindow::setRunning(bool running)
{
    btnStartStop_->setText(running ? "Стоп" : "Старт");
    btnStartStop_->setEnabled(true);
}

void MainWindow::onStartStop()
{
    if (!was_clicked) was_clicked = true;
    else {
        timer_.stop();
        processor_->cancel();
        setRunning(false);
        lblStatus_->setText("Остановлено");
        was_clicked = false;
        return;
    }

    btnStartStop_->setEnabled(false);
    auto settings = readSettings();

    if (chkTimer_->isChecked()) {
        timer_.start(spinPeriod_->value() * 1000);
    }

    QMetaObject::invokeMethod(processor_, "processOnce", Qt::QueuedConnection, Q_ARG(FileProcessor::Settings, settings));
    setRunning(true);
}

void MainWindow::onTick()
{
    auto settings = readSettings();
    QMetaObject::invokeMethod(processor_, "processOnce", Qt::QueuedConnection, Q_ARG(FileProcessor::Settings, settings));
}

void MainWindow::onFileStarted(const QString& path)
{
    lblStatus_->setText(QString("Обработка: %1").arg(path));
    progress_->setValue(0);
}

void MainWindow::onFileProgress(const QString&, qint64 processed, qint64 total)
{
    if (total > 0) {
        int pct = int((processed * 100) / total);

        progress_->setValue(pct);
    }
}

void MainWindow::onFileFinished(const QString& path, const QString& outPath, int ok, const QString& error)
{
    if (ok == 0)
        lblStatus_->setText(QString("Готово: %1 -> %2").arg(path, outPath));
    else
        lblStatus_->setText(QString("Вердикт: %1 (%2)").arg(path, error));
    progress_->setValue(0);
    if (!chkTimer_->isChecked()) {
        btnStartStop_->setText("Старт");
        was_clicked = false;
    }
}
