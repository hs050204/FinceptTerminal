#include "screens/research_workspace/ResearchMonitorDedupe.h"

#include <QtTest/QtTest>

using fincept::screens::research_monitor_dedup_key;

class ResearchMonitorDedupeTest final : public QObject {
    Q_OBJECT

  private slots:
    void identicalTitlesAcrossSourcesShareKey() {
        const qint64 timestamp = QDateTime::fromString(
            QStringLiteral("2026-12-23T11:00:00Z"), Qt::ISODate).toSecsSinceEpoch();
        const auto rss = research_monitor_dedup_key(
            QStringLiteral("red-sea"), QStringLiteral("Port closes after drone strike!"), timestamp);
        const auto event = research_monitor_dedup_key(
            QStringLiteral("red-sea"), QStringLiteral("PORT CLOSES AFTER DRONE STRIKE"), timestamp + 3600);
        QCOMPARE(rss, event);
    }

    void separateDaysRemainDistinct() {
        const qint64 day_one = QDateTime::fromString(
            QStringLiteral("2026-12-23T23:30:00Z"), Qt::ISODate).toSecsSinceEpoch();
        const auto first = research_monitor_dedup_key(
            QStringLiteral("macro"), QStringLiteral("Central bank holds rates"), day_one);
        const auto second = research_monitor_dedup_key(
            QStringLiteral("macro"), QStringLiteral("Central bank holds rates"), day_one + 3600);
        QVERIFY(first != second);
    }

    void differentMonitorsRemainDistinct() {
        const auto first = research_monitor_dedup_key(
            QStringLiteral("energy"), QStringLiteral("Oil export limits announced"), 1798020000);
        const auto second = research_monitor_dedup_key(
            QStringLiteral("macro"), QStringLiteral("Oil export limits announced"), 1798020000);
        QVERIFY(first != second);
    }

    void emptyTitleDoesNotCreateAKey() {
        QVERIFY(research_monitor_dedup_key(QStringLiteral("watch"), QStringLiteral("  "), 0).isEmpty());
    }
};

QTEST_GUILESS_MAIN(ResearchMonitorDedupeTest)
#include "tst_research_monitor_dedupe.moc"
