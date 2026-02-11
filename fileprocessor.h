#pragma once

#include <QObject>
#include <QDir>

using namespace std;

class FileProcessor : public QObject
{
    Q_OBJECT
public:
    struct Settings {
        QString inputMask;
        QString inputDir;
        QString outputDir;
        bool removeSource = false;
        bool overwrite = true;
        quint64 key = 0;
    };

    explicit FileProcessor(QObject* parent = nullptr);

public slots:
    void processOnce(Settings settings);
    void cancel();

signals:
    void fileStarted(const QString& path);
    void fileProgress(const QString& path, qint64 processed, qint64 total);
    void fileFinished(const QString& path, const QString& outPath, bool ok, const QString& error);
    void finished();

private:
    QString makeOutputPath(const QString& inPath, const Settings& s) const;
    int xorFile(const QString& inPath, const QString& outPath, quint64 key);
    atomic<bool> m_cancelled{false};
};
