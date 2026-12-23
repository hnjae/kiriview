// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "qtreaderrasterformat.h"

#include "bufferedimagereader.h"

#include <jxl/decode.h>

#include <cstddef>
#include <cstdint>
#include <memory>

namespace {
struct JxlDecoderDeleter
{
    void operator()(JxlDecoder* decoder) const { JxlDecoderDestroy(decoder); }
};

QImage::Format jxlRasterFormat(const QByteArray& data)
{
    const std::unique_ptr<JxlDecoder, JxlDecoderDeleter> decoder(JxlDecoderCreate(nullptr));
    if (decoder == nullptr
        || JxlDecoderSubscribeEvents(decoder.get(), JXL_DEC_BASIC_INFO) != JXL_DEC_SUCCESS
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast) -- libjxl byte API.
        || JxlDecoderSetInput(decoder.get(), reinterpret_cast<const std::uint8_t*>(data.data()),
               static_cast<std::size_t>(data.size()))
            != JXL_DEC_SUCCESS) {
        return QImage::Format_Invalid;
    }
    JxlDecoderCloseInput(decoder.get());

    JxlBasicInfo info {};
    if (JxlDecoderProcessInput(decoder.get()) != JXL_DEC_BASIC_INFO
        || JxlDecoderGetBasicInfo(decoder.get(), &info) != JXL_DEC_SUCCESS) {
        return QImage::Format_Invalid;
    }

    // KImageFormats assembles CMYK from separate channel buffers that together outweigh the
    // output raster, so sample depth alone does not bound sources with non-alpha extra channels.
    const std::uint32_t alphaChannelCount = info.alpha_bits > 0 ? 1 : 0;
    if (info.num_extra_channels > alphaChannelCount) {
        return QImage::Format_Invalid;
    }
    if (info.bits_per_sample > 16) {
        return QImage::Format_RGBA32FPx4;
    }
    if (info.bits_per_sample > 8) {
        return info.exponent_bits_per_sample > 0 ? QImage::Format_RGBA16FPx4
                                                 : QImage::Format_RGBA64;
    }
    return QImage::Format_ARGB32;
}
}

namespace kiriview {
QImage::Format qtReaderRasterFormat(
    const BufferedImageReader& reader, const QByteArray& data, const QByteArray& format)
{
    const QImage::Format reportedFormat = reader.imageFormat();
    if (reportedFormat != QImage::Format_Invalid) {
        return reportedFormat;
    }

    // These handlers do not support QImageIOHandler::ImageFormat (Qt 6.12, KImageFormats 6.32).
    if (format == QByteArrayLiteral("jxl")) {
        return jxlRasterFormat(data);
    }
    if (format == QByteArrayLiteral("webp") || format == QByteArrayLiteral("gif")) {
        return QImage::Format_ARGB32;
    }
    return QImage::Format_Invalid;
}
}
