// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "zipentryname.h"

#include <QByteArray>
#include <QStringView>
#include <algorithm>
#include <array>

namespace {
constexpr int codePage437 = 437;
constexpr int codePageWesternEurope = 850;

struct LanguageCodePage
{
    QLocale::Language language;
    int codePage;
};

struct ScriptCodePage
{
    QLocale::Language language;
    QLocale::Script script;
    int codePage;
};

int englishCodePage(QLocale::Territory territory)
{
    switch (territory) {
    case QLocale::India:
    case QLocale::Malaysia:
    case QLocale::Philippines:
    case QLocale::Singapore:
    case QLocale::SouthAfrica:
    case QLocale::UnitedStates:
    case QLocale::Zimbabwe:
        return codePage437;
    default:
        return codePageWesternEurope;
    }
}

int legacyCodePage(const QLocale& locale)
{
    if (locale.language() == QLocale::C) {
        return codePage437;
    }
    if (locale.language() == QLocale::English) {
        return englishCodePage(locale.territory());
    }

    static constexpr auto scriptCodePages = std::to_array<ScriptCodePage>({
        { QLocale::Azerbaijani, QLocale::CyrillicScript, 866 },
        { QLocale::Bosnian, QLocale::CyrillicScript, 855 },
        { QLocale::Punjabi, QLocale::ArabicScript, 720 },
        { QLocale::Serbian, QLocale::CyrillicScript, 855 },
        { QLocale::CentralAtlasTamazight, QLocale::ArabicScript, 720 },
        { QLocale::Uzbek, QLocale::CyrillicScript, 866 },
        { QLocale::Chinese, QLocale::TraditionalChineseScript, 950 },
    });
    const auto byScript
        = std::ranges::find_if(scriptCodePages, [&locale](const ScriptCodePage& entry) {
              return entry.language == locale.language() && entry.script == locale.script();
          });
    if (byScript != scriptCodePages.end()) {
        return byScript->codePage;
    }

    static constexpr auto languageCodePages = std::to_array<LanguageCodePage>({
        { QLocale::Arabic, 720 },
        { QLocale::Azerbaijani, 857 },
        { QLocale::Bashkir, 866 },
        { QLocale::Belarusian, 866 },
        { QLocale::Bulgarian, 866 },
        { QLocale::Bosnian, 852 },
        { QLocale::CentralKurdish, 720 },
        { QLocale::Czech, 852 },
        { QLocale::Greek, 737 },
        { QLocale::Estonian, 775 },
        { QLocale::Persian, 720 },
        { QLocale::Filipino, codePage437 },
        { QLocale::Hausa, codePage437 },
        { QLocale::Hawaiian, codePage437 },
        { QLocale::Hebrew, 862 },
        { QLocale::Croatian, 852 },
        { QLocale::Hungarian, 852 },
        { QLocale::Igbo, codePage437 },
        { QLocale::Inuktitut, codePage437 },
        { QLocale::Japanese, 932 },
        { QLocale::Korean, 949 },
        { QLocale::Kyrgyz, 866 },
        { QLocale::Latin, codePage437 },
        { QLocale::Lithuanian, 775 },
        { QLocale::Latvian, 775 },
        { QLocale::Macedonian, 866 },
        { QLocale::Mongolian, 866 },
        { QLocale::Polish, 852 },
        { QLocale::Romanian, 852 },
        { QLocale::Russian, 866 },
        { QLocale::Kinyarwanda, codePage437 },
        { QLocale::Sakha, 866 },
        { QLocale::Sindhi, 720 },
        { QLocale::Slovak, 852 },
        { QLocale::Slovenian, 852 },
        { QLocale::Albanian, 852 },
        { QLocale::Serbian, 852 },
        { QLocale::Swahili, codePage437 },
        { QLocale::Tajik, 866 },
        { QLocale::Thai, 874 },
        { QLocale::Turkmen, 852 },
        { QLocale::Turkish, 857 },
        { QLocale::Tatar, 866 },
        { QLocale::Uyghur, 720 },
        { QLocale::Ukrainian, 866 },
        { QLocale::Urdu, 720 },
        { QLocale::Uzbek, 857 },
        { QLocale::Vietnamese, 1258 },
        { QLocale::Yoruba, codePage437 },
        { QLocale::Chinese, 936 },
    });
    const auto byLanguage
        = std::ranges::find(languageCodePages, locale.language(), &LanguageCodePage::language);
    return byLanguage == languageCodePages.end() ? codePageWesternEurope : byLanguage->codePage;
}

QStringDecoder legacyDecoder(const QLocale& locale)
{
    const int codePage = legacyCodePage(locale);
    if (codePage == codePage437) {
        return {};
    }
    const QByteArray name = "windows-" + QByteArray::number(codePage);
    return QStringDecoder(name.constData(), QStringDecoder::Flag::Stateless);
}

QString decodeCodePage437(QByteArrayView name)
{
    // Unicode characters for the bytes 0x80 to 0xFF.
    static constexpr QStringView upperHalf
        = u"ÇüéâäàåçêëèïîìÄÅÉæÆôöòûùÿÖÜ¢£¥₧ƒáíóúñÑªº¿⌐¬½¼¡«»░▒▓│┤╡╢╖╕╣║╗╝╜╛┐"
          u"└┴┬├─┼╞╟╚╔╩╦╠═╬╧╨╤╥╙╘╒╓╫╪┘┌█▄▌▐▀αßΓπΣσµτΦΘΩδ∞φε∩≡±≥≤⌠⌡÷≈°∙·√ⁿ²■\u00a0";
    static_assert(upperHalf.size() == 128);

    QString decoded;
    decoded.reserve(name.size());
    for (const char character : name) {
        const auto byte = static_cast<uchar>(character);
        decoded.append(byte < 0x80 ? QChar(ushort { byte }) : upperHalf.at(byte - 0x80));
    }
    return decoded;
}
}

namespace kiriview {
ZipEntryNameDecoder::ZipEntryNameDecoder(const QLocale& locale)
    : m_legacyDecoder(legacyDecoder(locale))
{
}

QString ZipEntryNameDecoder::decode(QByteArrayView name)
{
    if (name.isValidUtf8()) {
        return QString::fromUtf8(name);
    }
    if (m_legacyDecoder.isValid()) {
        QString decoded = m_legacyDecoder(name);
        if (!m_legacyDecoder.hasError()) {
            return decoded;
        }
        m_legacyDecoder.resetState();
    }
    return decodeCodePage437(name);
}
}
