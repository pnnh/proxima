#pragma once

#include <QVector>
#include <optional>

#include "models/location.h"
#include "quark/infra/result/result.h"

#include <expected>

namespace proxima {
    class LocationService {
    public:
        LocationService();

        [[nodiscard]] std::optional<proxima::PSLocationModel>
        FindLocation(const QString &uid) const;

        [[nodiscard]] std::expected<QVector<proxima::PSLocationModel>, quark::MTCode>
        SelectLocations() const;

        void
        InsertOrUpdateLocation(const QVector<proxima::PSLocationModel> &libraryList);

        void InsertOrUpdateLocation(const proxima::PSLocationModel &libraryModel);

    private:
        std::string dbPath;
    };
} // namespace proxima
