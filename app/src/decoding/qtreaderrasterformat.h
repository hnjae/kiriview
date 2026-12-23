// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_QTREADERRASTERFORMAT_H
#define KIRIVIEW_QTREADERRASTERFORMAT_H

#include <QByteArray>
#include <QImage>

namespace kiriview {
class BufferedImageReader;

// Raster format to charge for a Qt handler's decoded output before decoding. The result is at
// least as wide as the handler's actual output, not necessarily identical to it. Format_Invalid
// means the source metadata does not bound the output.
[[nodiscard]] QImage::Format qtReaderRasterFormat(
    const BufferedImageReader& reader, const QByteArray& data, const QByteArray& format);
}

#endif
