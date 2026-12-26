// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "decoding/imagerendering.h"

#include <QObject>
#include <QSize>
#include <QSizeF>
#include <QTest>

class TestImageRendering : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void scaledImageSizeToFitKeepsAspectRatioWithoutUpscaling();
    void scaledImageSizeToFitRejectsInvalidInput();
    void firstDisplayScaledImageSizeOnlyReturnsDownscaleTarget();
    void opaqueRgbaImageHasNoTransparentPixels_data();
    void opaqueRgbaImageHasNoTransparentPixels();
    void transparentPixelInLastRowAndColumnIsDetected_data();
    void transparentPixelInLastRowAndColumnIsDetected();
    void rgbImageHasNoTransparentPixels();
    void paddedRowsIgnorePaddingBytes();
    void nullImageHasNoTransparentPixels();
};

void TestImageRendering::scaledImageSizeToFitKeepsAspectRatioWithoutUpscaling()
{
    QCOMPARE(kiriview::scaledImageSizeToFit(QSizeF(4000.0, 2000.0), QSize(1000, 1000)),
        QSize(1000, 500));
    QCOMPARE(kiriview::scaledImageSizeToFit(QSizeF(333.0, 100.0), QSize(200, 200)), QSize(200, 61));
    QCOMPARE(
        kiriview::scaledImageSizeToFit(QSizeF(200.0, 100.0), QSize(1000, 1000)), QSize(200, 100));
    QCOMPARE(kiriview::scaledImageSizeToFit(QSizeF(0.5, 0.5), QSize(100, 100)), QSize(1, 1));
}

void TestImageRendering::scaledImageSizeToFitRejectsInvalidInput()
{
    const qreal nan = std::numeric_limits<qreal>::quiet_NaN();
    QCOMPARE(kiriview::scaledImageSizeToFit(QSizeF(), QSize(100, 100)), QSize());
    QCOMPARE(kiriview::scaledImageSizeToFit(QSizeF(100.0, 100.0), QSize()), QSize());
    QCOMPARE(kiriview::scaledImageSizeToFit(QSizeF(nan, 100.0), QSize(100, 100)), QSize());
}

void TestImageRendering::firstDisplayScaledImageSizeOnlyReturnsDownscaleTarget()
{
    QCOMPARE(
        kiriview::firstDisplayScaledImageSize(QSize(1600, 1200), QSize(400, 300)), QSize(400, 300));
    QCOMPARE(kiriview::firstDisplayScaledImageSize(QSize(200, 100), QSize(400, 300)), QSize());
    QCOMPARE(kiriview::firstDisplayScaledImageSize(QSize(1600, 1200), QSize()), QSize());
}

void TestImageRendering::opaqueRgbaImageHasNoTransparentPixels_data()
{
    QTest::addColumn<QImage::Format>("format");
    QTest::newRow("RGBA8888") << QImage::Format_RGBA8888;
    QTest::newRow("RGBA8888 premultiplied") << QImage::Format_RGBA8888_Premultiplied;
}

void TestImageRendering::opaqueRgbaImageHasNoTransparentPixels()
{
    QFETCH(QImage::Format, format);
    QImage image(4, 3, format);
    image.fill(QColor(20, 40, 60, 255));
    QVERIFY(!kiriview::imageHasTransparentPixels(image));
}

void TestImageRendering::transparentPixelInLastRowAndColumnIsDetected_data()
{
    QTest::addColumn<QImage::Format>("format");
    QTest::newRow("RGBA8888") << QImage::Format_RGBA8888;
    QTest::newRow("RGBA8888 premultiplied") << QImage::Format_RGBA8888_Premultiplied;
}

void TestImageRendering::transparentPixelInLastRowAndColumnIsDetected()
{
    QFETCH(QImage::Format, format);
    QImage image(5, 4, format);
    image.fill(QColor(20, 40, 60, 255));
    image.setPixelColor(4, 3, QColor(20, 40, 60, 0));
    QVERIFY(kiriview::imageHasTransparentPixels(image));
}

void TestImageRendering::rgbImageHasNoTransparentPixels()
{
    QImage image(4, 3, QImage::Format_RGB888);
    image.fill(QColor(20, 40, 60));
    QVERIFY(!kiriview::imageHasTransparentPixels(image));
}

void TestImageRendering::paddedRowsIgnorePaddingBytes()
{
    constexpr int width = 4;
    constexpr int height = 3;
    constexpr int bytesPerLine = 24;
    QByteArray bytes(bytesPerLine * height, '\0');
    for (int y = 0; y < height; ++y) {
        uchar* row = reinterpret_cast<uchar*>(bytes.data()) + y * bytesPerLine;
        for (int x = 0; x < width; ++x) {
            row[x * 4] = 20;
            row[x * 4 + 1] = 40;
            row[x * 4 + 2] = 60;
            row[x * 4 + 3] = 255;
        }
    }
    const QImage image(reinterpret_cast<const uchar*>(bytes.constData()), width, height,
        bytesPerLine, QImage::Format_RGBA8888);
    QVERIFY(!image.isNull());
    QVERIFY(!kiriview::imageHasTransparentPixels(image));
}

void TestImageRendering::nullImageHasNoTransparentPixels()
{
    QVERIFY(!kiriview::imageHasTransparentPixels(QImage()));
}

QTEST_GUILESS_MAIN(TestImageRendering)

#include "tst_imagerendering.moc"
