// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "decoding/qimagereaderdisplaysource.h"

#include "decoding/imagedecoderequest.h"
#include "decoding/imagedecodeworkspace.h"
#include "decoding/staticimagedecode.h"

#include <QBuffer>
#include <QByteArrayList>
#include <QColor>
#include <QImage>
#include <QImageReader>
#include <QImageWriter>
#include <QObject>
#include <QTest>
#include <Qt>
#include <memory>
#include <optional>

namespace {
QByteArray encodedImageData(const QImage& image, const QByteArray& format, QString* errorString)
{
    QByteArray data;
    QBuffer buffer(&data);
    if (!buffer.open(QIODevice::WriteOnly)) {
        qFatal("cannot open in-memory image buffer");
    }
    QImageWriter writer(&buffer, format);
    if (!writer.write(image)) {
        if (errorString != nullptr) {
            *errorString = writer.errorString();
        }
        return {};
    }
    return data;
}

QByteArray pngData()
{
    QImage image(4, 4, QImage::Format_RGBA8888);
    image.fill(Qt::transparent);
    image.setPixelColor(0, 0, Qt::red);
    image.setPixelColor(3, 3, Qt::blue);

    return encodedImageData(image, QByteArrayLiteral("png"), nullptr);
}

bool imageWriterSupports(const QByteArray& format)
{
    const QByteArrayList formats = QImageWriter::supportedImageFormats();
    return formats.contains(format) || formats.contains(format.toUpper());
}

QByteArray jpegWriterFormat()
{
    return imageWriterSupports(QByteArrayLiteral("jpg")) ? QByteArrayLiteral("jpg")
                                                         : QByteArrayLiteral("jpeg");
}

void verifyDisplayFailure(const kiriview::StaticImageDisplayDecodeResult& result)
{
    QVERIFY(result.image.isNull());
    QVERIFY(!result.diagnostics.diagnosticDetail.isEmpty());
}
}

class TestQImageReaderDisplaySource : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void sourceDecodesBlockingAndRasterDisplayImages();
    void refinementPreflightAccountsForCompoundTransforms();
    void pngRefinementPreflightIncludesFullSourceFallback();
    void grayscalePngRefinementPreflightIncludesSmoothScaleConversion();
    void initialPreflightAccountsOnlyForSelectedDisplayPath();
    void tallPageFitsDefaultOperationLimit_data();
    void tallPageFitsDefaultOperationLimit();
    void refinementPreflightCoversDecodedRaster_data();
    void refinementPreflightCoversDecodedRaster();
    void failedOpenPreservesBackendDiagnostic();
    void failedDisplayDecodePreservesDiagnostics();
    void jpegSourceDecodesFirstDisplayToViewport();
    void jpegSourceSkipsFirstDisplayWhenImageFitsViewport();
    void pngSourceLeavesFirstDisplayNotImplemented();
};

void TestQImageReaderDisplaySource::refinementPreflightAccountsForCompoundTransforms()
{
    constexpr qsizetype outputByteCost = 20 * 10 * 4;
    kiriview::QImageReaderDisplaySource untransformed(
        {}, {}, QSize(40, 20), {}, QSize(40, 20), true, QImage::Format_Grayscale8);
    kiriview::QImageReaderDisplaySource compound({}, {}, QSize(40, 20),
        kiriview::StaticImageReaderTransform { QImageIOHandler::TransformationMirrorAndRotate90 },
        QSize(20, 40), true, QImage::Format_Grayscale8);

    QCOMPARE(untransformed.rasterDisplayRefinementPeakByteCost(QSize(20, 10)),
        std::optional<qsizetype>(2 * outputByteCost));
    QCOMPARE(compound.rasterDisplayRefinementPeakByteCost(QSize(20, 10)),
        std::optional<qsizetype>(3 * outputByteCost));
    QVERIFY(compound.rasterDisplayRefinementPeakByteCost(QSize(40, 20))
        > compound.rasterDisplayRefinementPeakByteCost(QSize(20, 10)));
    QVERIFY(!compound.rasterDisplayRefinementPeakByteCost({}).has_value());
}

void TestQImageReaderDisplaySource::pngRefinementPreflightIncludesFullSourceFallback()
{
    const QSize sourceSize(64, 32);
    QImage image(sourceSize, QImage::Format_RGBA64);
    image.fill(Qt::transparent);
    QString errorString;
    const QByteArray data = encodedImageData(image, QByteArrayLiteral("png"), &errorString);
    QVERIFY2(!data.isEmpty(), qPrintable(errorString));

    kiriview::StaticImageDisplayDecodeDiagnostics diagnostics;
    const std::shared_ptr<kiriview::QImageReaderDisplaySource> source
        = kiriview::QImageReaderDisplaySource::open(data, QByteArrayLiteral("png"), &diagnostics);
    QVERIFY2(source != nullptr, qPrintable(diagnostics.diagnosticDetail));

    const QSize rasterSize(8, 4);
    const std::optional<qsizetype> peak = source->rasterDisplayRefinementPeakByteCost(rasterSize);
    QVERIFY(peak.has_value());
    const qsizetype fullSourceByteCost = sourceSize.width() * sourceSize.height() * 8;
    const qsizetype scaledRasterByteCost = rasterSize.width() * rasterSize.height() * 8;
    QVERIFY(*peak >= fullSourceByteCost + scaledRasterByteCost);
}

void TestQImageReaderDisplaySource::grayscalePngRefinementPreflightIncludesSmoothScaleConversion()
{
    const QSize sourceSize(64, 32);
    QImage image(sourceSize, QImage::Format_Grayscale8);
    image.fill(Qt::black);
    QString errorString;
    const QByteArray data = encodedImageData(image, QByteArrayLiteral("png"), &errorString);
    QVERIFY2(!data.isEmpty(), qPrintable(errorString));

    kiriview::StaticImageDisplayDecodeDiagnostics diagnostics;
    const std::shared_ptr<kiriview::QImageReaderDisplaySource> source
        = kiriview::QImageReaderDisplaySource::open(data, QByteArrayLiteral("png"), &diagnostics);
    QVERIFY2(source != nullptr, qPrintable(diagnostics.diagnosticDetail));

    const QSize rasterSize(8, 4);
    const std::optional<qsizetype> peak = source->rasterDisplayRefinementPeakByteCost(rasterSize);
    QVERIFY(peak.has_value());
    const qsizetype decodedSourceByteCost = sourceSize.width() * sourceSize.height();
    const qsizetype workingSourceByteCost = sourceSize.width() * sourceSize.height() * 4;
    const qsizetype workingRasterByteCost = rasterSize.width() * rasterSize.height() * 4;
    QVERIFY(*peak >= decodedSourceByteCost + workingSourceByteCost + workingRasterByteCost);
}

void TestQImageReaderDisplaySource::initialPreflightAccountsOnlyForSelectedDisplayPath()
{
    kiriview::QImageReaderDisplaySource source({}, QByteArrayLiteral("jpeg"), QSize(4000, 3000), {},
        QSize(4000, 3000), true, QImage::Format_RGB32);
    const auto firstDisplayPeak = source.rasterDisplayRefinementPeakByteCost(QSize(400, 300));
    const auto blockingPeak = source.rasterDisplayRefinementPeakByteCost(QSize(2048, 1536));
    QVERIFY(firstDisplayPeak.has_value());
    QVERIFY(blockingPeak.has_value());
    QVERIFY(*firstDisplayPeak < *blockingPeak);

    const auto selectedPeak = source.initialDisplayDecodePeakByteCost(
        kiriview::ImageFirstDisplayDecodeContext { QSize(400, 300) }, 2048);
    const auto fallbackPeak = source.initialDisplayDecodePeakByteCost({}, 2048);
    QVERIFY(selectedPeak.has_value());
    QVERIFY(fallbackPeak.has_value());
    QVERIFY(*selectedPeak >= *firstDisplayPeak);
    QVERIFY(*selectedPeak < *blockingPeak);
    QVERIFY(*fallbackPeak >= *blockingPeak);
}

void TestQImageReaderDisplaySource::tallPageFitsDefaultOperationLimit_data()
{
    QTest::addColumn<QByteArray>("format");

    QTest::newRow("jxl") << QByteArrayLiteral("jxl");
    QTest::newRow("webp") << QByteArrayLiteral("webp");
}

void TestQImageReaderDisplaySource::tallPageFitsDefaultOperationLimit()
{
    QFETCH(const QByteArray, format);
    if (!imageWriterSupports(format)) {
        QSKIP("Qt image writer for this format is unavailable");
    }

    constexpr qsizetype operationByteLimit = qsizetype { 1024 } * 1024 * 1024;
    const QSize sourceSize(2160, 15751);
    QImage image(sourceSize, QImage::Format_RGB32);
    image.fill(Qt::white);
    QString errorString;
    const QByteArray data = encodedImageData(image, format, &errorString);
    QVERIFY2(!data.isEmpty(), qPrintable(errorString));
    image = {};

    kiriview::StaticImageDisplayDecodeDiagnostics diagnostics;
    const std::shared_ptr<kiriview::QImageReaderDisplaySource> source
        = kiriview::QImageReaderDisplaySource::open(data, format, &diagnostics);
    QVERIFY2(source != nullptr, qPrintable(diagnostics.diagnosticDetail));

    const std::optional<qsizetype> fullDetailPeak
        = source->rasterDisplayRefinementPeakByteCost(sourceSize);
    QVERIFY(fullDetailPeak.has_value());
    QVERIFY2(*fullDetailPeak <= operationByteLimit, qPrintable(QString::number(*fullDetailPeak)));

    const kiriview::DecodedImageResult result
        = kiriview::staticDecodedImageResult(source, kiriview::ImageDecodeRequest {}, &errorString,
            std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(
                2 * operationByteLimit, operationByteLimit));
    QVERIFY2(kiriview::decodedImageResultImage(result) != nullptr, qPrintable(errorString));
}

void TestQImageReaderDisplaySource::refinementPreflightCoversDecodedRaster_data()
{
    QTest::addColumn<QByteArray>("format");
    QTest::addColumn<QImage::Format>("writtenFormat");
    QTest::addColumn<int>("decodedBytesPerPixel");

    QTest::newRow("jxl-8-bit") << QByteArrayLiteral("jxl") << QImage::Format_RGB32 << 4;
    QTest::newRow("jxl-8-bit-alpha") << QByteArrayLiteral("jxl") << QImage::Format_ARGB32 << 4;
    QTest::newRow("jxl-16-bit") << QByteArrayLiteral("jxl") << QImage::Format_RGBA64 << 8;
    QTest::newRow("jxl-16-bit-float") << QByteArrayLiteral("jxl") << QImage::Format_RGBA16FPx4 << 8;
    QTest::newRow("jxl-32-bit-float")
        << QByteArrayLiteral("jxl") << QImage::Format_RGBA32FPx4 << 16;
    QTest::newRow("webp") << QByteArrayLiteral("webp") << QImage::Format_ARGB32 << 4;
}

void TestQImageReaderDisplaySource::refinementPreflightCoversDecodedRaster()
{
    QFETCH(const QByteArray, format);
    QFETCH(const QImage::Format, writtenFormat);
    QFETCH(const int, decodedBytesPerPixel);
    if (!imageWriterSupports(format)) {
        QSKIP("Qt image writer for this format is unavailable");
    }

    const QSize sourceSize(64, 32);
    QImage image(sourceSize, writtenFormat);
    image.fill(QColor(10, 20, 30, 40));
    QString errorString;
    QByteArray data = encodedImageData(image, format, &errorString);
    QVERIFY2(!data.isEmpty(), qPrintable(errorString));

    kiriview::StaticImageDisplayDecodeDiagnostics diagnostics;
    const std::shared_ptr<kiriview::QImageReaderDisplaySource> source
        = kiriview::QImageReaderDisplaySource::open(data, format, &diagnostics);
    QVERIFY2(source != nullptr, qPrintable(diagnostics.diagnosticDetail));

    QBuffer buffer(&data);
    QVERIFY(buffer.open(QIODevice::ReadOnly));
    const QImage decoded = QImageReader(&buffer, format).read();
    QCOMPARE(decoded.sizeInBytes(),
        qsizetype { sourceSize.width() } * sourceSize.height() * decodedBytesPerPixel);

    // The full decoded source, the smooth-scale working copy, and both scaled rasters overlap.
    const QSize rasterSize(8, 4);
    const std::optional<qsizetype> peak = source->rasterDisplayRefinementPeakByteCost(rasterSize);
    QVERIFY(peak.has_value());
    const qsizetype scaledByteCost
        = qsizetype { rasterSize.width() } * rasterSize.height() * decodedBytesPerPixel;
    QVERIFY(*peak >= 2 * (decoded.sizeInBytes() + scaledByteCost));
}

void TestQImageReaderDisplaySource::sourceDecodesBlockingAndRasterDisplayImages()
{
    kiriview::StaticImageDisplayDecodeDiagnostics diagnostics;
    std::shared_ptr<kiriview::QImageReaderDisplaySource> source
        = kiriview::QImageReaderDisplaySource::open(
            pngData(), QByteArrayLiteral("png"), &diagnostics);
    QVERIFY2(source != nullptr, qPrintable(diagnostics.diagnosticDetail));
    QCOMPARE(source->imageSize(), QSize(4, 4));

    const kiriview::StaticImageDisplayDecodeResult preview = source->decodeBlockingDisplayImage(2);
    QVERIFY2(!preview.image.isNull(), qPrintable(preview.diagnostics.diagnosticDetail));
    QCOMPARE(preview.image.size(), QSize(2, 2));

    const kiriview::StaticImageDisplayDecodeResult raster
        = source->decodeRasterDisplayImage(QSize(4, 4));
    QVERIFY2(!raster.image.isNull(), qPrintable(raster.diagnostics.diagnosticDetail));
    QCOMPARE(raster.image.size(), QSize(4, 4));
    QCOMPARE(raster.image.pixelColor(0, 0), QColor(Qt::red));
    QCOMPARE(raster.image.pixelColor(3, 3), QColor(Qt::blue));
}

void TestQImageReaderDisplaySource::failedOpenPreservesBackendDiagnostic()
{
    kiriview::StaticImageDisplayDecodeDiagnostics diagnostics;
    const std::shared_ptr<kiriview::QImageReaderDisplaySource> source
        = kiriview::QImageReaderDisplaySource::open(
            QByteArrayLiteral("not image data"), QByteArrayLiteral("png"), &diagnostics);

    QVERIFY(source == nullptr);
    QVERIFY(!diagnostics.diagnosticDetail.isEmpty());
}

void TestQImageReaderDisplaySource::failedDisplayDecodePreservesDiagnostics()
{
    kiriview::QImageReaderDisplaySource source(QByteArrayLiteral("not image data"),
        QByteArrayLiteral("png"), QSize(4, 4), kiriview::StaticImageReaderTransform {});

    const kiriview::StaticImageDisplayDecodeResult rasterResult
        = source.decodeRasterDisplayImage(QSize(2, 2));
    verifyDisplayFailure(rasterResult);

    const kiriview::StaticImageDisplayDecodeResult blockingResult
        = source.decodeBlockingDisplayImage(2);
    verifyDisplayFailure(blockingResult);
}

void TestQImageReaderDisplaySource::jpegSourceDecodesFirstDisplayToViewport()
{
    if (!imageWriterSupports(QByteArrayLiteral("jpg"))
        && !imageWriterSupports(QByteArrayLiteral("jpeg"))) {
        QSKIP("Qt JPEG image writer is unavailable");
    }

    QImage image(1600, 1200, QImage::Format_RGB32);
    image.fill(Qt::red);
    QString errorString;
    const QByteArray data = encodedImageData(image, jpegWriterFormat(), &errorString);
    QVERIFY2(!data.isEmpty(), qPrintable(errorString));

    kiriview::StaticImageDisplayDecodeDiagnostics diagnostics;
    std::shared_ptr<kiriview::QImageReaderDisplaySource> source
        = kiriview::QImageReaderDisplaySource::open(data, QByteArrayLiteral("jpeg"), &diagnostics);
    QVERIFY2(source != nullptr, qPrintable(diagnostics.diagnosticDetail));

    const kiriview::StaticImageFirstDisplayDecodeResult decoded = source->decodeFirstDisplayImage(
        kiriview::ImageFirstDisplayDecodeContext { QSize(400, 300) });
    const kiriview::FirstDisplayImageDecodeResult& result = decoded.firstDisplay;

    QCOMPARE(result.status, kiriview::FirstDisplayImageDecodeStatus::Ready);
    QVERIFY2(!result.image.isNull(), qPrintable(decoded.diagnostics.diagnosticDetail));
    QCOMPARE(result.image.size(), QSize(400, 300));
    QVERIFY(result.image.size() != source->imageSize());
}

void TestQImageReaderDisplaySource::jpegSourceSkipsFirstDisplayWhenImageFitsViewport()
{
    if (!imageWriterSupports(QByteArrayLiteral("jpg"))
        && !imageWriterSupports(QByteArrayLiteral("jpeg"))) {
        QSKIP("Qt JPEG image writer is unavailable");
    }

    QImage image(200, 100, QImage::Format_RGB32);
    image.fill(Qt::blue);
    QString errorString;
    const QByteArray data = encodedImageData(image, jpegWriterFormat(), &errorString);
    QVERIFY2(!data.isEmpty(), qPrintable(errorString));

    kiriview::StaticImageDisplayDecodeDiagnostics diagnostics;
    std::shared_ptr<kiriview::QImageReaderDisplaySource> source
        = kiriview::QImageReaderDisplaySource::open(data, QByteArrayLiteral("jpeg"), &diagnostics);
    QVERIFY2(source != nullptr, qPrintable(diagnostics.diagnosticDetail));

    const kiriview::FirstDisplayImageDecodeResult result
        = source
              ->decodeFirstDisplayImage(
                  kiriview::ImageFirstDisplayDecodeContext { QSize(400, 300) })
              .firstDisplay;

    QCOMPARE(result.status, kiriview::FirstDisplayImageDecodeStatus::NotImplemented);
    QVERIFY(result.image.isNull());
}

void TestQImageReaderDisplaySource::pngSourceLeavesFirstDisplayNotImplemented()
{
    kiriview::StaticImageDisplayDecodeDiagnostics diagnostics;
    std::shared_ptr<kiriview::QImageReaderDisplaySource> source
        = kiriview::QImageReaderDisplaySource::open(
            pngData(), QByteArrayLiteral("png"), &diagnostics);
    QVERIFY2(source != nullptr, qPrintable(diagnostics.diagnosticDetail));

    const kiriview::FirstDisplayImageDecodeResult result
        = source->decodeFirstDisplayImage(kiriview::ImageFirstDisplayDecodeContext { QSize(2, 2) })
              .firstDisplay;
    QCOMPARE(result.status, kiriview::FirstDisplayImageDecodeStatus::NotImplemented);

    const kiriview::StaticImageDisplayDecodeResult blockingDisplay
        = source->decodeBlockingDisplayImage(2);
    QVERIFY2(
        !blockingDisplay.image.isNull(), qPrintable(blockingDisplay.diagnostics.diagnosticDetail));
    QCOMPARE(blockingDisplay.image.size(), QSize(2, 2));
}

QTEST_GUILESS_MAIN(TestQImageReaderDisplaySource)

#include "tst_qimagereaderdisplaysource.moc"
