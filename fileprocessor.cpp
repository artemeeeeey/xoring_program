#include "fileprocessor.h"
#include <QFile>
#include <QFileInfo>
#include <QDirIterator>
#include <QDebug>
#include <QMessageBox>

static constexpr qint64 CHUNK_SIZE = 1 << 20;

FileProcessor::FileProcessor(QObject* parent) : QObject(parent) {}

void FileProcessor::cancel()
{
    m_cancelled.store(true);
}

QString FileProcessor::makeOutputPath(const QString& inPath, const Settings& s) const
{
    QFileInfo fi(inPath);
    QString baseName = fi.completeBaseName();
    QString suffix = fi.suffix().isEmpty() ? QString() : "." + fi.suffix();
    QString outDir = s.outputDir.isEmpty() ? fi.absolutePath() : s.outputDir;
    QDir dir(outDir);

    QString candidate = dir.filePath(baseName + suffix);

    if (s.overwrite) return candidate;

    int counter = 1;
    while (QFile::exists(candidate)) {
        candidate = dir.filePath(QString("%1_%2%3").arg(baseName).arg(counter++).arg(suffix));
    }
    return candidate;
}

/*
    ОШИБКИ:
    0 - ОК
    1 - не удалось открыть файл
    2 - отмена пользователем
*/

int FileProcessor::xorFile(const QString& inPath, const QString& outPath, quint64 key)
{
    QFile inFile(inPath);
    QFile outFile(outPath);

    if (!inFile.open(QIODevice::ReadOnly))
        return 1;
    if (!outFile.open(QIODevice::WriteOnly))
        return 1;

    QByteArray keyBytes(reinterpret_cast<const char*>(&key), sizeof(key));
    const int keyLen = keyBytes.size();

    qint64 total = inFile.size();
    qint64 processed = 0;

    while (!inFile.atEnd()) {
        if (m_cancelled.load())
            return 2;

        QByteArray chunk = inFile.read(CHUNK_SIZE);
        for (int i = 0; i < chunk.size(); ++i) {
            chunk[i] = chunk[i] ^ keyBytes[i % keyLen];
        }
        outFile.write(chunk);
        processed += chunk.size();
        emit fileProgress(inPath, processed, total);
    }
    outFile.flush();
    return 0;
}

void FileProcessor::processOnce(Settings settings)
{
    m_cancelled.store(false);

    QDir dir(settings.inputDir.isEmpty() ? QDir::currentPath() : settings.inputDir);
    if (!dir.exists()) {
        emit finished();
        return;
    }

    QDirIterator it(dir.absolutePath(),
                    QStringList() << settings.inputMask,
                    QDir::Files,
                    QDirIterator::NoIteratorFlags);

    while (it.hasNext()) {
        QString err;
        int ok;
        if (m_cancelled.load()){
            err = QString("Отмена пользователем");
            break;
        }

        const QString inPath = it.next();
        const QString outPath = makeOutputPath(inPath, settings);

        emit fileStarted(inPath);

        ok = xorFile(inPath, outPath, settings.key);

        if (settings.removeSource) {
            QFile::remove(inPath);
        }

        switch (ok) {
            case 0:
                err = QString("OK");
                break;

            case 1:
                err = QString("Ошибка чтения директории (Она не существует?)");
                break;

            case 2:
                err = QString("Отмена пользователем");
                break;
        }

        emit fileFinished(inPath, outPath, ok, err);
    }
    emit finished();
}
