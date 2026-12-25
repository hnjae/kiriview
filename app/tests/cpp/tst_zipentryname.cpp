// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "archive/zipentryname.h"

#include <KArchiveDirectory>
#include <KZip>
#include <QFile>
#include <QLocale>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QTest>

namespace {
bool writeArchiveWithStoredName(const QString& path, const QByteArray& storedName)
{
    // KZip writes only UTF-8 names, so the stored bytes replace a placeholder of the same length.
    const QByteArray placeholder(storedName.size(), 'Q');
    {
        KZip writer(path);
        if (!writer.open(QIODevice::WriteOnly)
            || !writer.writeFile(QString::fromLatin1(placeholder), QByteArrayLiteral("x"))
            || !writer.close()) {
            return false;
        }
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadWrite)) {
        return false;
    }
    QByteArray bytes = file.readAll();
    bytes.replace(placeholder, storedName);
    return file.seek(0) && file.write(bytes) == bytes.size();
}

QString nameReadByKZip(const QString& path)
{
    KZip reader(path);
    return reader.open(QIODevice::ReadOnly) ? reader.directory()->entries().value(0) : QString();
}
}

class TestZipEntryName : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void namesDecodeByLocale_data();
    void namesDecodeByLocale();
    void everyLanguageMatchesKZip();
};

void TestZipEntryName::namesDecodeByLocale_data()
{
    QTest::addColumn<QLocale>("locale");
    QTest::addColumn<QByteArray>("storedName");
    QTest::addColumn<QString>("expected");

    const QLocale korean(QLocale::Korean, QLocale::SouthKorea);
    QTest::newRow("utf-8") << korean << QByteArray("한글.png") << QStringLiteral("한글.png");
    QTest::newRow("korean") << korean << QByteArray::fromHex("c7d1b1db") << QStringLiteral("한글");
    QTest::newRow("japanese") << QLocale(QLocale::Japanese, QLocale::Japan)
                              << QByteArray::fromHex("93fa967b8cea") << QStringLiteral("日本語");
    QTest::newRow("simplified chinese")
        << QLocale(QLocale::Chinese, QLocale::China) << QByteArray::fromHex("d6d0cec4")
        << QStringLiteral("中文");
    QTest::newRow("traditional chinese")
        << QLocale(QLocale::Chinese, QLocale::Taiwan) << QByteArray::fromHex("a4a4a4e5")
        << QStringLiteral("中文");
    QTest::newRow("invalid in the locale code page")
        << korean << QByteArray::fromHex("93fa967b8cea") << QStringLiteral("ô·û{îΩ");
    QTest::newRow("no legacy code page")
        << QLocale::c() << QByteArray::fromHex("81") << QStringLiteral("ü");
}

void TestZipEntryName::namesDecodeByLocale()
{
    QFETCH(QLocale, locale);
    QFETCH(QByteArray, storedName);
    QFETCH(QString, expected);

    kiriview::ZipEntryNameDecoder decoder(locale);
    QCOMPARE(decoder.decode(storedName), expected);
    QCOMPARE(decoder.decode(storedName), expected);
}

// The `zip:` URLs that KiriView hands to KDE applications name entries as KZip decodes them.
void TestZipEntryName::everyLanguageMatchesKZip()
{
    const QLocale previousLocale;
    const auto restoreLocale
        = qScopeGuard([&previousLocale]() { QLocale::setDefault(previousLocale); });

    QByteArray upperHalf;
    for (int byte = 0x80; byte <= 0xff; ++byte) {
        upperHalf.append(static_cast<char>(byte));
    }
    const QList<QByteArray> storedNames { upperHalf, QByteArray::fromHex("c7d1b1db"),
        QByteArray::fromHex("8fa0e1") };
    const QTemporaryDir dir;
    QVERIFY(dir.isValid());
    for (qsizetype index = 0; index < storedNames.size(); ++index) {
        QVERIFY(writeArchiveWithStoredName(
            dir.filePath(QString::number(index)), storedNames.at(index)));
    }
    for (int language = QLocale::C; language <= QLocale::LastLanguage; ++language) {
        for (const QLocale::Script script : { QLocale::AnyScript, QLocale::ArabicScript,
                 QLocale::CyrillicScript, QLocale::TraditionalChineseScript }) {
            const QLocale locale(
                static_cast<QLocale::Language>(language), script, QLocale::AnyTerritory);
            QLocale::setDefault(locale);
            for (qsizetype index = 0; index < storedNames.size(); ++index) {
                const QByteArray& storedName = storedNames.at(index);
                kiriview::ZipEntryNameDecoder decoder;
                QVERIFY2(decoder.decode(storedName)
                        == nameReadByKZip(dir.filePath(QString::number(index))),
                    qPrintable(locale.name() + u' ' + QString::fromLatin1(storedName.toHex())));
            }
        }
    }
}

QTEST_GUILESS_MAIN(TestZipEntryName)

#include "tst_zipentryname.moc"
