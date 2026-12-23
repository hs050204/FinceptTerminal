#include "screens/research_workspace/ResearchQueryPlan.h"

#include <QtTest/QtTest>

using fincept::screens::ResearchQueryPlan;

class ResearchQueryPlanTest final : public QObject {
    Q_OBJECT

  private slots:
    void shippingDisruptionSelectsRelevantSources() {
        const auto plan = ResearchQueryPlan::from_question(
            QStringLiteral("Assess Red Sea shipping disruption, ports, trade and Indian energy exposure."));
        QVERIFY(plan.domains.contains(QStringLiteral("Maritime")));
        QVERIFY(plan.domains.contains(QStringLiteral("Geopolitics")));
        QVERIFY(plan.domains.contains(QStringLiteral("Trade")));
        QVERIFY(plan.domains.contains(QStringLiteral("Markets")));
        QVERIFY(plan.prompt_block().contains(QStringLiteral("8")));
        QVERIFY(plan.prompt_block().contains(QStringLiteral("3 credits")));
    }

    void companyAndMacroSelectRelevantSources() {
        const auto plan = ResearchQueryPlan::from_question(
            QStringLiteral("Compare Reliance revenue, EBITDA, valuation, inflation and GDP growth."));
        QVERIFY(plan.domains.contains(QStringLiteral("Company")));
        QVERIFY(plan.domains.contains(QStringLiteral("Macro")));
        QVERIFY(plan.prompt_block().contains(QStringLiteral("SEC EDGAR")));
        QVERIFY(plan.prompt_block().contains(QStringLiteral("FRED_API_KEY")));
    }

    void humanitarianSearchUsesHdxCatalogueGuidance() {
        const auto plan = ResearchQueryPlan::from_question(
            QStringLiteral("Track refugee displacement and food security in Sudan."));
        QVERIFY(plan.domains.contains(QStringLiteral("Humanitarian")));
        QVERIFY(plan.prompt_block().contains(QStringLiteral("HDX CKAN")));
    }

    void generalPromptHasSafeFallback() {
        const auto plan = ResearchQueryPlan::from_question(QStringLiteral("What changed this week?"));
        QCOMPARE(plan.domains, QStringList{QStringLiteral("General research")});
        QVERIFY(plan.prompt_block().contains(QStringLiteral("candidate sources")));
    }
};

QTEST_GUILESS_MAIN(ResearchQueryPlanTest)
#include "tst_research_query_plan.moc"
