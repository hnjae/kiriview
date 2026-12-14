// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "svgdisplaysource.h"

#include "cache/imagebyteaccounting.h"
#include "cache/imagebytecost.h"
#include "decoding/imagedecodeworkspace.h"
#include "imagerendering.h"
#include "staticimagedisplaysourcehelpers_p.h"
#include "svgworkerlimits.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QProcess>
#include <QRectF>
#include <QSize>
#include <QStringList>
#include <QtEndian>
#include <QtMath>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <memory>
#include <sys/resource.h>
#include <unistd.h>
#include <utility>

namespace {
constexpr std::chrono::milliseconds svgWorkerStartTimeout { 5'000 };
constexpr std::chrono::milliseconds svgWorkerFinishTimeout { 30'000 };
constexpr int svgWorkerLimitSetupFailureExitCode = 125;

int msecForQProcess(std::chrono::milliseconds duration)
{
    // std::chrono::milliseconds::count() is the only tick accessor; the qualified spelling
    // keeps container-style .count() lints from flagging it.
    return static_cast<int>(duration.std::chrono::milliseconds::count());
}

enum class SvgWorkerStatus {
    Success,
    DecodeError,
    ResourceExhausted,
    InternalError,
};

struct SvgWorkerResult
{
    SvgWorkerStatus status = SvgWorkerStatus::InternalError;
    QByteArray output;
};

class QProcessSvgWorkerProcessExecutor final : public kiriview::SvgWorkerProcessExecutor
{
public:
    [[nodiscard]] kiriview::SvgWorkerProcessResult execute(
        const kiriview::SvgWorkerProcessRequest& request) const override
    {
        QProcess process;
        process.setProgram(request.program);
        process.setArguments(request.arguments);
        process.setProcessChannelMode(QProcess::SeparateChannels);
        process.setChildProcessModifier([addressSpaceByteLimit = request.addressSpaceByteLimit] {
            const auto limit = static_cast<rlim_t>(addressSpaceByteLimit);
            const rlimit limits { limit, limit };
            if (::setrlimit(RLIMIT_AS, &limits) != 0) {
                ::_exit(svgWorkerLimitSetupFailureExitCode);
            }
        });
        process.start(QIODevice::ReadWrite);
        if (!process.waitForStarted(msecForQProcess(request.startTimeout))) {
            return { kiriview::SvgWorkerProcessOutcome::StartFailed, -1, {} };
        }
        if (process.write(request.input) != static_cast<qint64>(request.input.size())) {
            process.kill();
            process.waitForFinished();
            return { kiriview::SvgWorkerProcessOutcome::WriteFailed, -1, {} };
        }
        process.closeWriteChannel();
        if (!process.waitForFinished(msecForQProcess(request.finishTimeout))) {
            process.kill();
            process.waitForFinished();
            return { kiriview::SvgWorkerProcessOutcome::TimedOut, -1, {} };
        }
        if (process.exitStatus() != QProcess::NormalExit) {
            return { kiriview::SvgWorkerProcessOutcome::Crashed, -1, {} };
        }
        const int exitCode = process.exitCode();
        QByteArray output;
        if (exitCode == EXIT_SUCCESS) {
            output = process.readAllStandardOutput();
        }
        return { kiriview::SvgWorkerProcessOutcome::Exited, exitCode, std::move(output) };
    }
};

QString svgWorkerExecutablePath()
{
    QString installedPath = QDir(QCoreApplication::applicationDirPath())
                                .filePath(QStringLiteral("kiriview-svg-worker"));
    if (QFileInfo::exists(installedPath)) {
        return installedPath;
    }
#ifdef KIRIVIEW_SVG_WORKER_BUILD_PATH
    return QStringLiteral(KIRIVIEW_SVG_WORKER_BUILD_PATH);
#else
    return installedPath;
#endif
}

std::shared_ptr<const kiriview::SvgWorkerProcessExecutor> svgWorkerProcessExecutorOrDefault(
    std::shared_ptr<const kiriview::SvgWorkerProcessExecutor> processExecutor)
{
    if (processExecutor != nullptr) {
        return processExecutor;
    }
    return std::make_shared<QProcessSvgWorkerProcessExecutor>();
}

SvgWorkerResult runSvgWorker(const kiriview::SvgWorkerProcessExecutor& processExecutor,
    const QStringList& arguments, const QByteArray& data)
{
    kiriview::SvgWorkerProcessRequest request;
    request.program = svgWorkerExecutablePath();
    request.arguments = arguments;
    request.input = data;
    request.startTimeout = svgWorkerStartTimeout;
    request.finishTimeout = svgWorkerFinishTimeout;
    request.addressSpaceByteLimit = kiriview::svgWorkerAddressSpaceByteLimit;

    kiriview::SvgWorkerProcessResult processResult = processExecutor.execute(request);
    switch (processResult.outcome) {
    case kiriview::SvgWorkerProcessOutcome::StartFailed:
    case kiriview::SvgWorkerProcessOutcome::WriteFailed:
        return {};
    case kiriview::SvgWorkerProcessOutcome::TimedOut:
    case kiriview::SvgWorkerProcessOutcome::Crashed:
        return { SvgWorkerStatus::ResourceExhausted, {} };
    case kiriview::SvgWorkerProcessOutcome::Exited:
        break;
    }

    if (processResult.exitCode == kiriview::svgWorkerDecodeErrorExitCode) {
        return { SvgWorkerStatus::DecodeError, {} };
    }
    if (processResult.exitCode == kiriview::svgWorkerResourceExhaustedExitCode) {
        return { SvgWorkerStatus::ResourceExhausted, {} };
    }
    if (processResult.exitCode != EXIT_SUCCESS) {
        return {};
    }
    return { SvgWorkerStatus::Success, std::move(processResult.output) };
}

std::optional<QSize> svgIntrinsicSize(const QByteArray& data,
    const kiriview::SvgWorkerProcessExecutor& processExecutor, bool* resourceExhausted)
{
    const SvgWorkerResult result
        = runSvgWorker(processExecutor, { QStringLiteral("intrinsic") }, data);
    if (result.status == SvgWorkerStatus::ResourceExhausted) {
        if (resourceExhausted != nullptr) {
            *resourceExhausted = true;
        }
        return std::nullopt;
    }
    if (result.status != SvgWorkerStatus::Success || result.output.size() != 8) {
        return std::nullopt;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast) -- fixed worker protocol.
    const auto* encoded = reinterpret_cast<const uchar*>(result.output.constData());
    const int width = qFromBigEndian<qint32>(encoded);
    const int height = qFromBigEndian<qint32>(encoded + 4);
    const QSize size(width, height);
    if (size.isEmpty()) {
        return std::nullopt;
    }
    return size;
}

QImage imageFromPremultipliedRgbaBytes(const QByteArray& bytes, QSize size, bool* resourceExhausted)
{
    if (bytes.isEmpty() || size.isEmpty()) {
        return {};
    }

    const std::uint64_t expectedSize
        = static_cast<std::uint64_t>(size.width()) * static_cast<std::uint64_t>(size.height()) * 4;
    if (expectedSize > static_cast<std::uint64_t>((std::numeric_limits<qsizetype>::max)())
        || bytes.size() != static_cast<qsizetype>(expectedSize)) {
        return {};
    }

    QImage image = kiriview::copiedImageFromBytes(bytes, size,
        static_cast<qsizetype>(size.width()) * 4, QImage::Format_RGBA8888_Premultiplied);
    if (image.isNull() && resourceExhausted != nullptr) {
        *resourceExhausted = true;
    }
    return image;
}

QByteArray renderSvgImageBytes(const QByteArray& data, QSize size,
    const kiriview::SvgWorkerProcessExecutor& processExecutor, bool* resourceExhausted = nullptr)
{
    if (size.isEmpty()) {
        return {};
    }

    const SvgWorkerResult result = runSvgWorker(processExecutor,
        { QStringLiteral("render"), QString::number(size.width()), QString::number(size.height()) },
        data);
    if (result.status == SvgWorkerStatus::ResourceExhausted && resourceExhausted != nullptr) {
        *resourceExhausted = true;
    }
    return result.status == SvgWorkerStatus::Success ? result.output : QByteArray {};
}

QImage renderSvgImage(const QByteArray& data, QSize size,
    const kiriview::SvgWorkerProcessExecutor& processExecutor, bool* resourceExhausted = nullptr)
{
    if (resourceExhausted != nullptr) {
        *resourceExhausted = false;
    }
    return imageFromPremultipliedRgbaBytes(
        renderSvgImageBytes(data, size, processExecutor, resourceExhausted), size,
        resourceExhausted);
}

QSize svgFirstDisplayPreviewSize(QSize imageSize, QSize logicalViewportSize)
{
    if (imageSize.isEmpty() || logicalViewportSize.isEmpty()) {
        return {};
    }

    const QRectF targetRect = kiriview::imageTargetRect(imageSize, QSizeF(logicalViewportSize));
    if (targetRect.isEmpty()) {
        return {};
    }

    return QSize {
        std::clamp(qCeil(targetRect.width()), 1, logicalViewportSize.width()),
        std::clamp(qCeil(targetRect.height()), 1, logicalViewportSize.height()),
    };
}
}

namespace kiriview {
std::optional<qsizetype> svgParserWorkspaceByteCost(qsizetype sourceByteCount)
{
    if (sourceByteCount < 0) {
        return std::nullopt;
    }
    const qsizetype peakByteCost
        = saturatedQtByteSum(svgWorkerAddressSpaceByteLimit, sourceByteCount);
    return peakByteCost == (std::numeric_limits<qsizetype>::max)()
        ? std::nullopt
        : std::optional<qsizetype>(peakByteCost);
}

std::shared_ptr<SvgDisplaySource> SvgDisplaySource::open(const QByteArray& data,
    QString* errorString, std::shared_ptr<ImageDecodeWorkspaceBudget> workspaceBudget,
    bool* resourceExhausted, std::shared_ptr<const SvgWorkerProcessExecutor> processExecutor)
{
    if (resourceExhausted != nullptr) {
        *resourceExhausted = false;
    }
    if (workspaceBudget == nullptr) {
        workspaceBudget = defaultImageDecodeWorkspaceBudget();
    }
    const std::optional<qsizetype> parserByteCost = svgParserWorkspaceByteCost(data.size());
    ImageDecodeWorkspaceLease parserWorkspace
        = ImageDecodeWorkspaceDetail::startLease(*workspaceBudget);
    if (!parserByteCost.has_value()
        || !ImageDecodeWorkspaceDetail::tryReserve(parserWorkspace, *parserByteCost)) {
        if (resourceExhausted != nullptr) {
            *resourceExhausted = true;
        }
        setStaticImageDisplaySourceError(
            errorString, imageDecodeWorkspaceResourceLimitDiagnostic());
        return {};
    }

    processExecutor = svgWorkerProcessExecutorOrDefault(std::move(processExecutor));
    const std::optional<QSize> intrinsicSize
        = svgIntrinsicSize(data, *processExecutor, resourceExhausted);
    if (!intrinsicSize.has_value()) {
        if (resourceExhausted != nullptr && *resourceExhausted) {
            setStaticImageDisplaySourceError(
                errorString, imageDecodeWorkspaceResourceLimitDiagnostic());
        } else {
            setStaticImageDisplaySourceError(
                errorString, QStringLiteral("SVG worker could not determine intrinsic size"));
        }
        return {};
    }

    return std::make_shared<SvgDisplaySource>(data, *intrinsicSize, std::move(processExecutor));
}

SvgDisplaySource::SvgDisplaySource(QByteArray data, QSize imageSize,
    std::shared_ptr<const SvgWorkerProcessExecutor> processExecutor)
    : m_data(std::move(data))
    , m_imageSize(imageSize)
    , m_processExecutor(svgWorkerProcessExecutorOrDefault(std::move(processExecutor)))
{
}

QSize SvgDisplaySource::imageSize() const { return m_imageSize; }

StaticImageSourceDetailModel SvgDisplaySource::detailModel() const
{
    return StaticImageSourceDetailModel::ScalableRasterization;
}

std::optional<qsizetype> SvgDisplaySource::initialDisplayDecodePeakByteCost(
    const ImageFirstDisplayDecodeContext& context, int blockingMaximumLongEdge) const
{
    if (!context.isValid()) {
        return rasterDisplayRefinementPeakByteCost(
            boundedPreviewSize(m_imageSize, blockingMaximumLongEdge));
    }

    const QSize firstDisplaySize
        = svgFirstDisplayPreviewSize(m_imageSize, context.logicalViewportSize);
    if (firstDisplaySize.isEmpty()) {
        return rasterDisplayRefinementPeakByteCost(
            boundedPreviewSize(m_imageSize, blockingMaximumLongEdge));
    }
    return rasterDisplayRefinementPeakByteCost(firstDisplaySize);
}

StaticImageFirstDisplayDecodeResult SvgDisplaySource::decodeFirstDisplayImage(
    const ImageFirstDisplayDecodeContext& context) const
{
    if (!context.isValid()) {
        return {};
    }

    const QSize previewSize = svgFirstDisplayPreviewSize(m_imageSize, context.logicalViewportSize);
    if (previewSize.isEmpty()) {
        return {};
    }

    bool resourceExhausted = false;
    QImage preview = renderSvgImage(m_data, previewSize, *m_processExecutor, &resourceExhausted);
    if (preview.isNull()) {
        return { { FirstDisplayImageDecodeStatus::Error, {} },
            { QStringLiteral("SVG worker could not render the first display raster") },
            resourceExhausted ? StaticImageDisplayDecodeFailureCause::ResourceExhausted
                              : StaticImageDisplayDecodeFailureCause::Decode };
    }

    return { { FirstDisplayImageDecodeStatus::Ready, std::move(preview) }, {} };
}

bool SvgDisplaySource::supportsRasterDisplayRefinement() const { return true; }

std::optional<qsizetype> SvgDisplaySource::rasterDisplayRefinementPeakByteCost(
    const QSize& rasterSize) const
{
    const qsizetype outputByteCost = estimatedRgbaByteCost(rasterSize);
    const std::optional<qsizetype> parserByteCost = svgParserWorkspaceByteCost(m_data.size());
    if (outputByteCost <= 0 || !parserByteCost.has_value()) {
        return std::nullopt;
    }
    const qsizetype peakByteCost
        = saturatedQtByteSum(*parserByteCost, saturatedQtByteProduct(outputByteCost, 2));
    return peakByteCost == (std::numeric_limits<qsizetype>::max)()
        ? std::nullopt
        : std::optional<qsizetype>(peakByteCost);
}

StaticImageDisplayDecodeResult SvgDisplaySource::decodeRasterDisplayImage(
    const QSize& rasterSize) const
{
    bool resourceExhausted = false;
    const QImage image = renderSvgImage(m_data, rasterSize, *m_processExecutor, &resourceExhausted);
    if (image.isNull()) {
        return { {}, { QStringLiteral("SVG worker could not render the requested raster") },
            resourceExhausted ? StaticImageDisplayDecodeFailureCause::ResourceExhausted
                              : StaticImageDisplayDecodeFailureCause::Decode };
    }
    return { image, {} };
}

StaticImageDisplayDecodeResult SvgDisplaySource::decodeBlockingDisplayImage(
    int maximumLongEdge) const
{
    const QSize previewSize = boundedPreviewSize(m_imageSize, maximumLongEdge);
    bool resourceExhausted = false;
    const QImage preview
        = renderSvgImage(m_data, previewSize, *m_processExecutor, &resourceExhausted);
    if (preview.isNull()) {
        return { {}, { QStringLiteral("SVG worker could not render the blocking raster") },
            resourceExhausted ? StaticImageDisplayDecodeFailureCause::ResourceExhausted
                              : StaticImageDisplayDecodeFailureCause::Decode };
    }
    return { preview, {} };
}

qsizetype SvgDisplaySource::byteCost() const { return m_data.size(); }
}
