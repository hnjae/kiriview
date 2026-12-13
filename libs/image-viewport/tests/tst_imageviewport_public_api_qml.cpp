// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "imageviewport_provider_test_support.h"
#include "imageviewport_qml_test_support.h"

#include <QtCore/QCoreApplication>

class BindingRefreshRecorder : public QObject
{
    Q_OBJECT

public:
    explicit BindingRefreshRecorder(QObject* parent = nullptr)
        : QObject(parent)
    {
    }

    Q_INVOKABLE double rememberMaximum(double value)
    {
        ++m_count;
        return value;
    }

    [[nodiscard]] int count() const { return m_count; }

private:
    int m_count = 0;
};

class ImageViewportPublicApiQmlTest : public QObject
{
    Q_OBJECT

public:
    explicit ImageViewportPublicApiQmlTest(QObject* parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:
    void qmlFinalApiScaffoldDefaultsAndCommands();
    void manualZoomLimitQmlBindingRefreshesWithPresentationState();
    void qmlImportsDocumentedSurface();
    void qmlReadyValuesExposeDocumentedFields();
    void qmlCommandsReturnDocumentedOutcomes();
    void qmlFactoryFailuresReturnDocumentedDiagnostics();
    void imageSequenceIsNotQmlCreatable();
    void imageFrameIsNotQmlCreatable();
    void imageSequenceProviderFrameHandleIsNotQmlCreatable();
    void imageSequenceProviderAdapterIsNotQmlCreatable();
    void imageSequenceFactoryResultIsNotQmlCreatable();
    void imageSequenceFactoryIsQmlSingletonOnly();
    void imageSequenceLimitsIsQmlSingletonOnly();
};

void ImageViewportPublicApiQmlTest::qmlFinalApiScaffoldDefaultsAndCommands()
{
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import QtQuick
import ImageViewportTest

ImageViewport {
    id: viewport

    property bool defaultsValid: false
    property bool roleCommandsReachViewport: false
    property bool presentationTargetValidationPreservedState: false
    property bool presentationCommandsReachViewport: false
    property imageViewportPresentationTarget presentationTarget
    property presentationTargetTransitionPolicy policy
    property imageViewportPresentationCommand spreadDirectionCommand
    property imageViewportPresentationCommand pageGapCommand
    property imageViewportPresentationCommand fitModeCommand
    property imageViewportPresentationCommand manualZoomCommand
    property imageViewportPresentationCommand zoomStepCommand
    property imageViewportPresentationCommand anchoredZoomCommand
    property imageViewportPresentationCommand panCommand
    property imageViewportPresentationCommand scanStartCommand
    property imageViewportPresentationCommand scanEndCommand
    property imageViewportPresentationCommand rotationCommand
    property imageViewportPresentationCommand relativeRotationCommand
    property imageViewportPresentationCommand horizontalMirrorCommand
    property imageViewportPresentationCommand verticalMirrorCommand
    property imageViewportPresentationCommand horizontalMirrorToggleCommand
    property imageViewportPresentationCommand verticalMirrorToggleCommand

    function nearlyEqual(left, right) {
        return Math.abs(left - right) < 0.000001
    }

    Component.onCompleted: {
        defaultsValid = state.primary.sequence === null
            && state.secondary.sequence === null
            && state.presentation.spreadDirection === ImageViewport.SpreadDirection.LeftToRight
            && state.presentation.pageGap === 0
            && state.primary.display.frame === -1
            && state.secondary.display.frame === -1
            && state.primary.request.position === -1
            && state.secondary.request.position === -1
            && state.primary.metadata.frameCount === -1
            && state.secondary.metadata.frameCount === -1
            && state.primary.metadata.frameSeekBounds.minimum === -1
            && state.secondary.metadata.frameSeekBounds.maximum === -1
            && state.primary.metadata.timedPlaybackSupport === ImageViewport.CapabilitySupport.Unavailable
            && state.secondary.metadata.timedPlaybackSupport === ImageViewport.CapabilitySupport.Unavailable
            && state.display.spreadSize.width === 0
            && state.primary.display.sourceLogicalSize.height <= 0
            && state.secondary.display.sourceLogicalSize.width <= 0
            && state.display.visibleSpreadRect.width === 0
            && state.primary.geometry.acceptedPageRect.height === 0
            && state.secondary.geometry.acceptedItemRect.width === 0
            && state.primary.geometry.acceptedVisiblePageRect.height === 0
            && state.display.contentSize.width === 0
            && state.display.contentPosition.x === 0
            && state.display.maximumContentPosition.y === 0
            && state.display.horizontalPannable === false
            && state.display.verticalPannable === false
            && state.presentation.fitMode === ImageViewport.FitMode.Contain
            && state.presentation.zoomPercent === 0
            && state.presentation.preferredManualZoomPercent === 100
            && state.presentation.minimumManualZoomPercent === 10
            && state.presentation.maximumManualZoomPercent === 0
            && state.presentation.manualZoomStepFactor === 1.0905077326652577
            && typeof ImageViewportDisplayLimits.maximumManualZoomPercent === "undefined"
            && state.presentation.rotationDegrees === 0

        const requestRevisionBefore = state.revisions.request
        const displayRevisionBefore = state.revisions.display
        policy.pageGap = -1
        policy.pageGapTransition = 1
        const invalidPresentationTargetOutcome = setPresentationTarget(presentationTarget, policy)
        presentationTargetValidationPreservedState = invalidPresentationTargetOutcome.outcome === ImageViewport.CommandOutcome.Invalid
            && state.primary.sequence === null
            && state.secondary.sequence === null
            && state.request.status === ImageViewport.RequestStatus.NoRequest
            && state.display.status === ImageViewport.DisplayStatus.Empty
            && state.revisions.request === requestRevisionBefore
            && state.revisions.display === displayRevisionBefore

        roleCommandsReachViewport = play(ImageViewport.PageRole.Secondary).outcome === ImageViewport.CommandOutcome.IgnoredNoRequest
            && pause(ImageViewport.PageRole.Secondary).outcome === ImageViewport.CommandOutcome.IgnoredNoRequest
            && stop(ImageViewport.PageRole.Secondary).outcome === ImageViewport.CommandOutcome.IgnoredNoRequest
            && seek(ImageViewport.PageRole.Secondary, 0).outcome === ImageViewport.CommandOutcome.IgnoredNoRequest
            && seekToPosition(ImageViewport.PageRole.Secondary, 0).outcome === ImageViewport.CommandOutcome.IgnoredNoRequest

        spreadDirectionCommand.spreadDirection = ImageViewport.SpreadDirection.LeftToRight
        pageGapCommand.pageGap = 0
        fitModeCommand.fitMode = ImageViewport.FitMode.Contain
        manualZoomCommand.preferredManualZoomPercent = 100
        zoomStepCommand.zoomStepDelta = 0.5
        anchoredZoomCommand.zoomStepDelta = 0.5
        anchoredZoomCommand.zoomAnchor = Qt.point(0, 0)
        scanStartCommand.contentAnchor = ImageViewport.ContentAnchor.Start
        scanEndCommand.contentAnchor = ImageViewport.ContentAnchor.End
        rotationCommand.rotationDegrees = 0
        relativeRotationCommand.rotationQuarterTurnDelta = 1
        horizontalMirrorCommand.mirrorHorizontally = false
        verticalMirrorCommand.mirrorVertically = false
        horizontalMirrorToggleCommand.toggleMirrorHorizontally = true
        verticalMirrorToggleCommand.toggleMirrorVertically = true
        panCommand.panDelta = Qt.point(0, 0)
        presentationCommandsReachViewport = setPresentation(spreadDirectionCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && setPresentation(pageGapCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && setPresentation(fitModeCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && setPresentation(manualZoomCommand).outcome === ImageViewport.CommandOutcome.Unsupported
            && setPresentation(zoomStepCommand).outcome === ImageViewport.CommandOutcome.Unsupported
            && anchoredZoomCommand.zoomStepDelta === 0.5
            && anchoredZoomCommand.zoomAnchorSet
            && anchoredZoomCommand.zoomAnchor.x === 0
            && setPresentation(anchoredZoomCommand).outcome === ImageViewport.CommandOutcome.Unsupported
            && setPresentation(panCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && setPresentation(scanStartCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && setPresentation(scanEndCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && relativeRotationCommand.rotationQuarterTurnDeltaSet
            && relativeRotationCommand.rotationQuarterTurnDelta === 1
            && setPresentation(relativeRotationCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && state.presentation.rotationDegrees === 90
            && setPresentation(rotationCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && setPresentation(horizontalMirrorCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && setPresentation(verticalMirrorCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && horizontalMirrorToggleCommand.toggleMirrorHorizontally
            && verticalMirrorToggleCommand.toggleMirrorVertically
            && setPresentation(horizontalMirrorToggleCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && state.presentation.mirrorHorizontally
            && setPresentation(horizontalMirrorToggleCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && !state.presentation.mirrorHorizontally
            && setPresentation(verticalMirrorToggleCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && state.presentation.mirrorVertically
            && setPresentation(verticalMirrorToggleCommand).outcome === ImageViewport.CommandOutcome.Accepted
            && !state.presentation.mirrorVertically
            && resetView().outcome === ImageViewport.CommandOutcome.Accepted

    }
}
)",
        QUrl());

    QVERIFY2(component.isReady(), qPrintable(componentErrors(component)));
    std::unique_ptr<QObject> object(component.create());
    QVERIFY2(object, qPrintable(componentErrors(component)));

    QCOMPARE(object->property("defaultsValid").toBool(), true);
    QCOMPARE(object->property("presentationTargetValidationPreservedState").toBool(), true);
    QCOMPARE(object->property("roleCommandsReachViewport").toBool(), true);
    QCOMPARE(object->property("presentationCommandsReachViewport").toBool(), true);
}

void ImageViewportPublicApiQmlTest::manualZoomLimitQmlBindingRefreshesWithPresentationState()
{
    ImageSequenceFactory factory;
    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromFrame(&frame));
    QVERIFY(result);
    QVERIFY(result->sequence());

    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));
    BindingRefreshRecorder recorder;
    engine.rootContext()->setContextProperty(QStringLiteral("recorder"), &recorder);

    QQmlComponent component(&engine);
    component.setData(R"(
import QtQuick
import ImageViewportTest

ImageViewport {
    id: viewport
    width: 100
    height: 100

    property ImageSequence suppliedSequence
    property imageViewportPresentationTarget presentationTarget
    property presentationTargetTransitionPolicy policy
    property real observedMaximum: recorder.rememberMaximum(state.presentation.maximumManualZoomPercent)

    Component.onCompleted: {
        presentationTarget.primary = suppliedSequence
        setPresentationTarget(presentationTarget, policy)
    }
}
)",
        QUrl());

    QVERIFY2(component.isReady(), qPrintable(componentErrors(component)));
    QVariantMap initialProperties;
    initialProperties.insert(
        QStringLiteral("suppliedSequence"), QVariant::fromValue<QObject*>(result->sequence()));
    std::unique_ptr<QObject> object(component.createWithInitialProperties(initialProperties));
    QVERIFY2(object, qPrintable(componentErrors(component)));
    auto* viewport = qobject_cast<ImageViewport*>(object.get());
    QVERIFY(viewport);
    acknowledgePendingRenderCommitForTest(*viewport);
    QCoreApplication::processEvents();
    const int refreshCountBefore = recorder.count();

    ImageViewportPresentationCommand zoomCommand;
    zoomCommand.setPreferredManualZoomPercent(200.0);
    QCOMPARE(
        viewport->setPresentation(zoomCommand).outcome(), ImageViewportCommandOutcome::Accepted);
    QCoreApplication::processEvents();

    QVERIFY(recorder.count() > refreshCountBefore);
    QCOMPARE(object->property("observedMaximum").toDouble(),
        viewport->state().presentation().maximumManualZoomPercent());
}

void ImageViewportPublicApiQmlTest::qmlImportsDocumentedSurface()
{
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import QtQuick
import ImageViewportTest

ImageViewport {
    property int noRequest: ImageViewport.RequestStatus.NoRequest
    property int loading: ImageViewport.RequestStatus.Loading
    property int retained: ImageViewport.DisplayStatus.Retained
    property int waiting: ImageViewport.PlaybackPhase.Waiting
    property int accepted: ImageViewport.CommandOutcome.Accepted
    property int unsupported: ImageViewport.CommandOutcome.Unsupported
    property int invalid: ImageViewport.CommandOutcome.Invalid
    property int ignoredNoRequest: ImageViewport.CommandOutcome.IgnoredNoRequest
    property int factoryCreated: ImageSequenceFactoryResult.FactoryOutcome.Created
    property int factoryRejected: ImageSequenceFactoryResult.FactoryOutcome.Rejected
    property bool factoryReturnsNull: ImageSequenceFactory.fromFrame(null).sequence === null
    property imageViewportCoordinateInput mappingInput
    property imageViewportRevisionToken invalidRevision
    property imageViewportPresentationTargetGenerationToken invalidPresentationGeneration
    property imageViewportDemandRevisionToken invalidDemandRevision
    property imageViewportAllocationGenerationToken invalidAllocationGeneration
    property bool mappingInvalid: mapPoint(mappingInput).valid === false
    property bool mappingHasPointField: mapPoint(mappingInput).point.x === 0
        && mapPoint(mappingInput).point.y === 0
    property bool opaqueTokenEqualityAvailable:
        invalidRevision.equals(invalidRevision)
        && !state.revisions.request.equals(invalidRevision)
        && invalidPresentationGeneration.equals(invalidPresentationGeneration)
        && invalidDemandRevision.equals(invalidDemandRevision)
        && invalidAllocationGeneration.equals(invalidAllocationGeneration)
    property bool unavailableValuesHaveDocumentedFields: state.primary.metadata.frameSeekBounds.minimum === -1
        && state.primary.metadata.frameSeekBounds.maximum === -1
        && state.primary.metadata.positionSeekBounds.minimum === -1
        && state.primary.metadata.positionSeekBounds.maximum === -1
        && state.display.contentRect.width === 0
        && state.primary.geometry.displayedVisiblePageRect.height === 0
    property bool limitsAvailable: ImageSequenceLimits.maximumSourceLogicalWidth === 2147483647
        && ImageSequenceLimits.maximumSourceLogicalHeight === 2147483647
        && ImageSequenceLimits.maximumSourceLogicalPixels === 4611686014132420609
        && ImageSequenceLimits.maximumPayloadRasterWidth === 16384
        && ImageSequenceLimits.maximumPayloadRasterHeight === 16384
        && ImageSequenceLimits.maximumPayloadBytes === 536870912
        && ImageSequenceLimits.maximumTimedListPayloadBytes === 536870912
        && ImageSequenceLimits.maximumFrameCount >= 10000
        && ImageSequenceLimits.maximumFrameDurationMilliseconds >= 86400000
        && ImageSequenceLimits.maximumTotalDurationMilliseconds >= 86400000
        && ImageSequenceLimits.maximumDiagnosticCharacters >= 4096
        && ImageSequenceLimits.maximumFormatIdentifierCharacters > 0
        && ImageViewportDisplayLimits.minimumManualZoomPercent === 10
        && ImageViewportDisplayLimits.manualZoomStepFactor === 1.0905077326652577
        && typeof ImageViewportDisplayLimits.maximumManualZoomPercent === "undefined"
}
)",
        QUrl());

    QVERIFY2(component.isReady(), qPrintable(componentErrors(component)));
    std::unique_ptr<QObject> object(component.create());
    QVERIFY2(object, qPrintable(componentErrors(component)));
    ImageViewport item;
    const QMetaObject* metaObject = item.metaObject();
    QCOMPARE(
        object->property("noRequest").toInt(), enumValue(metaObject, "RequestStatus", "NoRequest"));
    QCOMPARE(
        object->property("loading").toInt(), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(
        object->property("retained").toInt(), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(
        object->property("waiting").toInt(), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(
        object->property("accepted").toInt(), enumValue(metaObject, "CommandOutcome", "Accepted"));
    QCOMPARE(object->property("unsupported").toInt(),
        enumValue(metaObject, "CommandOutcome", "Unsupported"));
    QCOMPARE(
        object->property("invalid").toInt(), enumValue(metaObject, "CommandOutcome", "Invalid"));
    QCOMPARE(object->property("ignoredNoRequest").toInt(),
        enumValue(metaObject, "CommandOutcome", "IgnoredNoRequest"));
    QCOMPARE(object->property("factoryCreated").toInt(),
        enumValue(&ImageSequenceFactoryEnums::staticMetaObject, "FactoryOutcome", "Created"));
    QCOMPARE(object->property("factoryRejected").toInt(),
        enumValue(&ImageSequenceFactoryEnums::staticMetaObject, "FactoryOutcome", "Rejected"));
    QCOMPARE(object->property("factoryReturnsNull").toBool(), true);
    QCOMPARE(object->property("mappingInvalid").toBool(), true);
    QCOMPARE(object->property("mappingHasPointField").toBool(), true);
    QCOMPARE(object->property("opaqueTokenEqualityAvailable").toBool(), true);
    QCOMPARE(object->property("unavailableValuesHaveDocumentedFields").toBool(), true);
    QCOMPARE(object->property("limitsAvailable").toBool(), true);
}

void ImageViewportPublicApiQmlTest::qmlReadyValuesExposeDocumentedFields()
{
    ImageSequenceFactory factory;
    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromFrame(&frame));
    QVERIFY(result);
    QCOMPARE(result->outcome(), ImageSequenceFactoryOutcome::Created);
    QVERIFY(result->sequence());

    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import QtQuick
import ImageViewportTest

ImageViewport {
    id: viewport
    width: 100
    height: 100

    property ImageSequence suppliedSequence
    property imageViewportPresentationTarget presentationTarget
    property presentationTargetTransitionPolicy policy
    property bool readyValuesHaveDocumentedFields: state.primary.display.sourceLogicalSize.width === 16
        && state.primary.display.sourceLogicalSize.height === 8
        && state.display.contentRect.x === 0
        && state.display.contentRect.y === 25
        && state.display.contentRect.width === 100
        && state.display.contentRect.height === 50
        && state.primary.geometry.displayedVisiblePageRect.x === 0
        && state.primary.geometry.displayedVisiblePageRect.y === 0
        && state.primary.geometry.displayedVisiblePageRect.width === 16
        && state.primary.geometry.displayedVisiblePageRect.height === 8
        && state.primary.metadata.frameSeekBounds.minimum === 0
        && state.primary.metadata.frameSeekBounds.maximum === 0
        && state.primary.metadata.positionSeekBounds.minimum === -1
        && state.primary.metadata.positionSeekBounds.maximum === -1

    Component.onCompleted: {
        presentationTarget.primary = suppliedSequence
        setPresentationTarget(presentationTarget, policy)
    }
}
)",
        QUrl());

    QVERIFY2(component.isReady(), qPrintable(componentErrors(component)));
    QVariantMap initialProperties;
    initialProperties.insert(
        QStringLiteral("suppliedSequence"), QVariant::fromValue<QObject*>(result->sequence()));
    std::unique_ptr<QObject> object(component.createWithInitialProperties(initialProperties));
    QVERIFY2(object, qPrintable(componentErrors(component)));
    auto* viewport = qobject_cast<ImageViewport*>(object.get());
    QVERIFY(viewport);
    acknowledgePendingRenderCommitForTest(*viewport);
    QCOMPARE(object->property("readyValuesHaveDocumentedFields").toBool(), true);
}

void ImageViewportPublicApiQmlTest::qmlCommandsReturnDocumentedOutcomes()
{
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import QtQuick
import ImageViewportTest

ImageViewport {
    property int playOutcome: -1
    property int playReason: -1
    property bool playCommandRevisionValid: false
    property bool playSnapshotRevisionCurrent: false
    property int pauseOutcome: -1
    property int stopOutcome: -1
    property int seekOutcome: -1
    property int positionSeekOutcome: -1
    property int clearOutcome: -1
    property int resetViewOutcome: -1

    Component.onCompleted: {
        const playResult = play(ImageViewport.PageRole.Primary)
        playOutcome = playResult.outcome
        playReason = playResult.reason
        playCommandRevisionValid = playResult.commandRevision.valid
        playSnapshotRevisionCurrent = playResult.snapshotRevision === state.revisions.snapshot
        pauseOutcome = pause(ImageViewport.PageRole.Primary).outcome
        stopOutcome = stop(ImageViewport.PageRole.Primary).outcome
        seekOutcome = seek(ImageViewport.PageRole.Primary, 0).outcome
        positionSeekOutcome = seekToPosition(ImageViewport.PageRole.Primary, 0).outcome
        clearOutcome = clear().outcome
        resetViewOutcome = resetView().outcome
    }
}
)",
        QUrl());

    QVERIFY2(component.isReady(), qPrintable(componentErrors(component)));
    std::unique_ptr<QObject> object(component.create());
    QVERIFY2(object, qPrintable(componentErrors(component)));

    ImageViewport item;
    const QMetaObject* metaObject = item.metaObject();
    QCOMPARE(object->property("playOutcome").toInt(),
        enumValue(metaObject, "CommandOutcome", "IgnoredNoRequest"));
    QCOMPARE(object->property("playReason").toInt(),
        enumValue(metaObject, "CommandReason", "IgnoredNoRequest"));
    QCOMPARE(object->property("playCommandRevisionValid").toBool(), true);
    QCOMPARE(object->property("playSnapshotRevisionCurrent").toBool(), true);
    QCOMPARE(object->property("pauseOutcome").toInt(),
        enumValue(metaObject, "CommandOutcome", "IgnoredNoRequest"));
    QCOMPARE(object->property("stopOutcome").toInt(),
        enumValue(metaObject, "CommandOutcome", "IgnoredNoRequest"));
    QCOMPARE(object->property("seekOutcome").toInt(),
        enumValue(metaObject, "CommandOutcome", "IgnoredNoRequest"));
    QCOMPARE(object->property("positionSeekOutcome").toInt(),
        enumValue(metaObject, "CommandOutcome", "IgnoredNoRequest"));
    QCOMPARE(object->property("clearOutcome").toInt(),
        enumValue(metaObject, "CommandOutcome", "Accepted"));
    QCOMPARE(object->property("resetViewOutcome").toInt(),
        enumValue(metaObject, "CommandOutcome", "Accepted"));
}

void ImageViewportPublicApiQmlTest::qmlFactoryFailuresReturnDocumentedDiagnostics()
{
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import QtQml
import ImageViewportTest

QtObject {
    readonly property var frameResult: ImageSequenceFactory.fromFrame(null)
    readonly property var listResult: ImageSequenceFactory.fromTimedFrameList(null)
    readonly property var providerResult: ImageSequenceFactory.fromProvider(null)
    property bool frameRejected: frameResult.sequence === null
        && frameResult.outcome === ImageSequenceFactoryResult.FactoryOutcome.Rejected
        && frameResult.reason === ImageSequenceFactoryResult.FactoryReason.InvalidFrame
        && frameResult.errorString.length > 0
    property bool listRejected: listResult.sequence === null
        && listResult.outcome === ImageSequenceFactoryResult.FactoryOutcome.Rejected
        && listResult.reason === ImageSequenceFactoryResult.FactoryReason.InvalidTiming
        && listResult.errorString.length > 0
    property bool providerRejected: providerResult.sequence === null
        && providerResult.outcome === ImageSequenceFactoryResult.FactoryOutcome.Rejected
        && providerResult.reason === ImageSequenceFactoryResult.FactoryReason.InvalidProviderDescriptor
        && providerResult.errorString.length > 0
}
)",
        QUrl());

    QVERIFY2(component.isReady(), qPrintable(componentErrors(component)));
    std::unique_ptr<QObject> object(component.create());
    QVERIFY2(object, qPrintable(componentErrors(component)));

    QCOMPARE(object->property("frameRejected").toBool(), true);
    QCOMPARE(object->property("listRejected").toBool(), true);
    QCOMPARE(object->property("providerRejected").toBool(), true);
}

void ImageViewportPublicApiQmlTest::imageSequenceIsNotQmlCreatable()
{
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import ImageViewportTest

ImageSequence {}
)",
        QUrl());

    QVERIFY(component.isError());
}

void ImageViewportPublicApiQmlTest::imageFrameIsNotQmlCreatable()
{
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import ImageViewportTest

ImageFrame {}
)",
        QUrl());

    QVERIFY(component.isError());
}

void ImageViewportPublicApiQmlTest::imageSequenceProviderFrameHandleIsNotQmlCreatable()
{
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import ImageViewportTest

ImageSequenceProviderFrameHandle {}
)",
        QUrl());

    QVERIFY(component.isError());
}

void ImageViewportPublicApiQmlTest::imageSequenceProviderAdapterIsNotQmlCreatable()
{
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import ImageViewportTest

ImageSequenceProviderAdapter {}
)",
        QUrl());

    QVERIFY(component.isError());
}

void ImageViewportPublicApiQmlTest::imageSequenceFactoryResultIsNotQmlCreatable()
{
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import ImageViewportTest

ImageSequenceFactoryResult {}
)",
        QUrl());

    QVERIFY(component.isError());
}

void ImageViewportPublicApiQmlTest::imageSequenceFactoryIsQmlSingletonOnly()
{
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import ImageViewportTest

ImageSequenceFactory {}
)",
        QUrl());

    QVERIFY(component.isError());
}

void ImageViewportPublicApiQmlTest::imageSequenceLimitsIsQmlSingletonOnly()
{
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(IMAGEVIEWPORT_QML_IMPORT_PATH));

    QQmlComponent component(&engine);
    component.setData(R"(
import ImageViewportTest

ImageSequenceLimits {}
)",
        QUrl());

    QVERIFY(component.isError());
}
QTEST_MAIN(ImageViewportPublicApiQmlTest)

#include "tst_imageviewport_public_api_qml.moc"
