// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_ZIPENTRYNAME_H
#define KIRIVIEW_ZIPENTRYNAME_H

#include <QByteArrayView>
#include <QLocale>
#include <QString>
#include <QStringDecoder>

namespace kiriview {
// Decodes ZIP entry names that do not state their encoding.
//
// The order is UTF-8, then the legacy Windows code page of the locale, then code page 437. It must
// match KZip, because the `zip:` URLs handed to KDE applications select entries by the name that
// KZip decodes.
class ZipEntryNameDecoder final
{
public:
    explicit ZipEntryNameDecoder(const QLocale& locale = QLocale());

    [[nodiscard]] QString decode(QByteArrayView name);

private:
    QStringDecoder m_legacyDecoder;
};
}

#endif
