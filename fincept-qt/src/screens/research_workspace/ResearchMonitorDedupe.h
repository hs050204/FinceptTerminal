#pragma once

#include <QDateTime>
#include <QRegularExpression>
#include <QString>

namespace fincept::screens {

/// Stable exact-headline deduplication across news providers.
///
/// The source/article ID is intentionally excluded so the same story found in
/// RSS and a manually fetched geopolitics event feed collapses to one alert.
/// This is exact normalized-title matching, not semantic or fuzzy matching.
inline QString research_monitor_dedup_key(const QString& monitor_id, const QString& headline,
                                          qint64 observed_timestamp) {
    QString normalized = headline.toCaseFolded().trimmed();
    normalized.replace(QRegularExpression(QStringLiteral("[\\p{P}\\p{S}]+")), QStringLiteral(" "));
    normalized = normalized.simplified();
    if (normalized.isEmpty())
        return {};

    const QString day = observed_timestamp > 0
                            ? QDateTime::fromSecsSinceEpoch(observed_timestamp, Qt::UTC)
                                  .date().toString(Qt::ISODate)
                            : QStringLiteral("undated");
    return monitor_id + QStringLiteral("|story:") + normalized + QLatin1Char('|') + day;
}

} // namespace fincept::screens
