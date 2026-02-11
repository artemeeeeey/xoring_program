#pragma once

#include <QMainWindow>
#include <QThread>
#include <QTimer>
#include "fileprocessor.h"

class QLineEdit;
class QCheckBox;
class QSpinBox;
class QPushButton;
class QProgressBar;
class QLabel;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    void onStartStop();
    void onTick();
    void onFileStarted(const QString& path);
    void onFileProgress(const QString& path, qint64 processed, qint64 total);
    void onFileFinished(const QString& path, const QString& outPath, int ok, const QString& error);

private:
    void setRunning(bool running);
    FileProcessor::Settings readSettings() const;

    QThread workerThread_;
    FileProcessor* processor_ = nullptr;
    QTimer timer_;

    QLineEdit* editMask_;
    QLineEdit* editInputDir_;
    QLineEdit* editOutputDir_;
    QLineEdit* editKey_;
    QCheckBox* chkRemove_;
    QCheckBox* chkOverwrite_;
    QCheckBox* chkTimer_;
    QSpinBox* spinPeriod_;
    QPushButton* btnStartStop_;
    QProgressBar* progress_;
    QLabel* lblStatus_;
};
