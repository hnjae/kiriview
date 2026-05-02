// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "imagedecodejob.h"

#include "imageasyncdependencies.h"

namespace KiriView {
// clang-format off
ImageDecodeJob::ImageDecodeJob(QObject *parent)
    : ImageDecodeJob(parent, defaultImageAsyncDependencies().imageDataLoader,
        defaultImageAsyncDependencies().imageDataDecoder)
{
}
// clang-format on
}
