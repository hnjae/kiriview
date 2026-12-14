/*
 * SPDX-FileCopyrightText: 2026 KIM Hyunjae
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#pragma once

#include "imageviewport_test_support.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QEvent>
#include <QtCore/QPointer>
#include <QtCore/QThread>
#include <QtTest/QTest>

#include <atomic>
#include <memory>

namespace {

class AffinityProviderSession final : public ImageSequenceProviderSession
{
public:
    explicit AffinityProviderSession(
        const std::shared_ptr<std::atomic<QThread*>>& metadataRequestThread,
        const std::shared_ptr<std::atomic<QThread*>>& frameRequestThread,
        const std::shared_ptr<std::atomic<QThread*>>& playbackRequestThread,
        const std::shared_ptr<std::atomic<QThread*>>& cancelRequestThread,
        const std::shared_ptr<std::atomic<QThread*>>& closeThread, QObject* parent = nullptr)
        : ImageSequenceProviderSession(parent)
        , m_metadataRequestThread(metadataRequestThread)
        , m_frameRequestThread(frameRequestThread)
        , m_playbackRequestThread(playbackRequestThread)
        , m_cancelRequestThread(cancelRequestThread)
        , m_closeThread(closeThread)
    {
    }

    void request(const ImageSequenceProviderRequest& request) override
    {
        switch (request.kind()) {
        case ImageSequenceProviderRequestKind::Metadata:
            m_metadataRequestThread->store(QThread::currentThread());
            m_lastMetadataToken = request.token();
            break;
        case ImageSequenceProviderRequestKind::Frame:
        case ImageSequenceProviderRequestKind::Position:
            m_frameRequestThread->store(QThread::currentThread());
            m_lastFrameToken = request.token();
            break;
        case ImageSequenceProviderRequestKind::Playback:
            m_playbackRequestThread->store(QThread::currentThread());
            m_lastPlaybackToken = request.token();
            break;
        case ImageSequenceProviderRequestKind::Cancel:
            m_cancelRequestThread->store(QThread::currentThread());
            break;
        case ImageSequenceProviderRequestKind::Close:
            m_closeThread->store(QThread::currentThread());
            break;
        }
    }

    [[nodiscard]] ImageSequenceProviderRequestToken lastMetadataToken() const
    {
        return m_lastMetadataToken;
    }

    [[nodiscard]] ImageSequenceProviderRequestToken lastFrameToken() const
    {
        return m_lastFrameToken;
    }

    [[nodiscard]] ImageSequenceProviderRequestToken lastPlaybackToken() const
    {
        return m_lastPlaybackToken;
    }

private:
    std::shared_ptr<std::atomic<QThread*>> m_metadataRequestThread;
    std::shared_ptr<std::atomic<QThread*>> m_frameRequestThread;
    std::shared_ptr<std::atomic<QThread*>> m_playbackRequestThread;
    std::shared_ptr<std::atomic<QThread*>> m_cancelRequestThread;
    std::shared_ptr<std::atomic<QThread*>> m_closeThread;
    ImageSequenceProviderRequestToken m_lastMetadataToken;
    ImageSequenceProviderRequestToken m_lastFrameToken;
    ImageSequenceProviderRequestToken m_lastPlaybackToken;
};

class AffinityProviderSessionFactory final
{
public:
    explicit AffinityProviderSessionFactory(QThread* thread,
        const std::shared_ptr<std::atomic<QThread*>>& metadataRequestThread,
        const std::shared_ptr<std::atomic<QThread*>>& frameRequestThread,
        const std::shared_ptr<std::atomic<QThread*>>& playbackRequestThread,
        const std::shared_ptr<std::atomic<QThread*>>& cancelRequestThread,
        const std::shared_ptr<std::atomic<QThread*>>& closeThread)
        : m_thread(thread)
        , m_metadataRequestThread(metadataRequestThread)
        , m_frameRequestThread(frameRequestThread)
        , m_playbackRequestThread(playbackRequestThread)
        , m_cancelRequestThread(cancelRequestThread)
        , m_closeThread(closeThread)
    {
    }

    ImageSequenceProviderSession* createSession(QObject*)
    {
        auto* session = new AffinityProviderSession(m_metadataRequestThread, m_frameRequestThread,
            m_playbackRequestThread, m_cancelRequestThread, m_closeThread);
        session->moveToThread(m_thread);
        m_lastSession = session;
        return session;
    }

    [[nodiscard]] AffinityProviderSession* lastSession() const { return m_lastSession; }

private:
    QThread* m_thread = nullptr;
    std::shared_ptr<std::atomic<QThread*>> m_metadataRequestThread;
    std::shared_ptr<std::atomic<QThread*>> m_frameRequestThread;
    std::shared_ptr<std::atomic<QThread*>> m_playbackRequestThread;
    std::shared_ptr<std::atomic<QThread*>> m_cancelRequestThread;
    std::shared_ptr<std::atomic<QThread*>> m_closeThread;
    QPointer<AffinityProviderSession> m_lastSession;
};

}
