// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_ACTIVENAVIGATIONTHUMBNAILMODEL_H
#define KIRIVIEW_ACTIVENAVIGATIONTHUMBNAILMODEL_H

#include "session/activenavigationthumbnailprojection.h"

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QString>
#include <QUrl>
#include <QVariant>
#include <vector>

namespace kiriview {
class ActiveNavigationThumbnailModel final : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role : int {
        NumberRole = Qt::UserRole + 1,
        UrlRole,
        LabelRole,
        IconNameRole,
        CurrentRole,
        NavigationGenerationRole,
        ThumbnailStatusRole,
        ThumbnailImageSourceRole,
    };

    explicit ActiveNavigationThumbnailModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(
        const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    void setRows(std::vector<ActiveNavigationThumbnailRow> rows, quint64 navigationGeneration);
    void clear();
    void setThumbnailResultAt(
        int row, ActiveNavigationThumbnailResultStatus status, const QUrl& imageSource = {});

private:
    struct ThumbnailResultProjection
    {
        ActiveNavigationThumbnailResultStatus status
            = ActiveNavigationThumbnailResultStatus::NoResult;
        QUrl imageSource;
    };

    static QString iconName(ActiveNavigationThumbnailKind kind);
    void applyNavigationGeneration(quint64 navigationGeneration);
    static bool sameRowIdentity(
        const ActiveNavigationThumbnailRow& left, const ActiveNavigationThumbnailRow& right);
    static bool sameRows(const std::vector<ActiveNavigationThumbnailRow>& left,
        const std::vector<ActiveNavigationThumbnailRow>& right);
    static bool sameRowIdentities(const std::vector<ActiveNavigationThumbnailRow>& left,
        const std::vector<ActiveNavigationThumbnailRow>& right);

    std::vector<ActiveNavigationThumbnailRow> m_rows;
    std::vector<ThumbnailResultProjection> m_results;
    quint64 m_navigationGeneration = 0;
};
}

#endif
