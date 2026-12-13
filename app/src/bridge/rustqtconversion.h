// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_BRIDGE_RUSTQTCONVERSION_H
#define KIRIVIEW_BRIDGE_RUSTQTCONVERSION_H

#include <QByteArray>
#include <QString>
#include <QtGlobal>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <rust/cxx.h>

namespace kiriview::Bridge {
inline rust::Str rustStr(const QByteArray& bytes)
{
    return rust::Str(bytes.constData(), static_cast<std::size_t>(bytes.size()));
}

inline rust::Slice<const std::uint8_t> rustBytes(const QByteArray& bytes)
{
    return rust::Slice<const std::uint8_t>(
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast) -- CXX bridge byte view.
        reinterpret_cast<const std::uint8_t*>(bytes.constData()),
        static_cast<std::size_t>(bytes.size()));
}

inline QByteArray qtByteArray(const rust::Vec<std::uint8_t>& bytes)
{
    if (bytes.size() > static_cast<std::size_t>((std::numeric_limits<qsizetype>::max)())) {
        return {};
    }

    return QByteArray(
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast) -- Qt byte view.
        reinterpret_cast<const char*>(bytes.data()), static_cast<qsizetype>(bytes.size()));
}

inline QString qtString(const rust::String& value)
{
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

}

#endif
