#pragma once

#include <QString>
#include <QStringList>

#include <initializer_list>

namespace fincept::screens {

/// Small, deterministic source shortlist for a research prompt.
///
/// This does not execute tools or claim that a source has data for a requested
/// entity. It only narrows the sources the AI Chat draft should inspect.
struct ResearchQueryPlan final {
    QStringList domains;
    QStringList source_guidance;

    static ResearchQueryPlan from_question(const QString& question) {
        const QString q = question.toLower();

        const auto has_any = [&q](std::initializer_list<const char*> terms) {
            for (const char* term : terms) {
                if (q.contains(QString::fromLatin1(term)))
                    return true;
            }
            return false;
        };

        ResearchQueryPlan plan;
        const auto add = [&plan](const QString& domain, const QString& sources) {
            if (!plan.domains.contains(domain)) {
                plan.domains.append(domain);
                plan.source_guidance.append(sources);
            }
        };

        if (has_any({"company", "ticker", "stock", "equity", "listed", "filing", "10-k", "10-q",
                     "earnings", "shareholder", "ownership", "peer", "valuation", "revenue", "ebitda"})) {
            add(QStringLiteral("Company"),
                QStringLiteral("CompanySnapshotService (Yahoo Finance; SEC EDGAR fallback for US filers). "
                               "Use Equity Research for filings, ownership, peers and valuation."));
        }
        if (has_any({"gdp", "inflation", "cpi", "pmi", "policy rate", "interest rate", "yield",
                     "unemployment", "central bank", "macroeconomic", "macro", "fiscal", "monetary",
                     "economic growth", "current account", "reserves"})) {
            add(QStringLiteral("Macro"),
                QStringLiteral("Use the country-relevant World Bank, IMF, OECD, ECB and central-bank connectors. "
                               "FRED requires FRED_API_KEY; BEA and BLS have their own credential requirements. "
                               "Keep units, frequency, release date and revision vintage."));
        }
        if (has_any({"trade", "tariff", "import", "export", "supply chain", "sanction", "embargo",
                     "comtrade", "customs", "trade balance"})) {
            add(QStringLiteral("Trade"),
                QStringLiteral("Check UN Comtrade, WITS and WTO connectors plus Geopolitics trade analysis. "
                               "Record reporter, partner, product/HS code, flow and period; observe each provider's quotas."));
        }
        if (has_any({"geopolit", "conflict", "war", "election", "protest", "military", "strike",
                     "country risk", "red sea", "suez", "taiwan", "strait", "chokepoint"})) {
            add(QStringLiteral("Geopolitics"),
                QStringLiteral("Cross-check RSS coverage against the Geopolitics events source. "
                               "The events endpoint costs 3 credits per non-cached fetch; do not refresh it automatically."));
        }
        if (has_any({"humanitarian", "displacement", "refugee", "food security", "famine", "aid",
                     "poverty", "health", "education", "humanitarian crisis"})) {
            add(QStringLiteral("Humanitarian"),
                QStringLiteral("Use the public HDX CKAN dataset catalogue. Treat dataset metadata and publication dates "
                               "as distinct from live incident counts; preserve dataset licence and publisher."));
        }
        if (has_any({"ship", "vessel", "port", "ais", "shipping", "freight", "maritime",
                     "shipping route", "chokepoint", "suez", "red sea"})) {
            add(QStringLiteral("Maritime"),
                QStringLiteral("Use the Maritime module and configured AIS providers. Fincept marine queries are credit-metered "
                               "(area search 8, history 5, multi-position 3, single position 1); AISStream, Global Fishing Watch "
                               "and MarineTraffic require provider credentials. Require explicit bounds; never infer a country's "
                               "AIS bounding box."));
        }
        if (has_any({"market", "price", "index", "crypto", "bitcoin", "bond", "funding",
                     "open interest", "exchange rate", "commodity", "commodit", "energy", "oil", "gas"})) {
            add(QStringLiteral("Markets"),
                QStringLiteral("Use the relevant market/venue connector. State venue, instrument, currency, observation time "
                               "and delay; call a quote real-time only when its source confirms that."));
        }

        if (plan.domains.isEmpty()) {
            plan.domains.append(QStringLiteral("General research"));
            plan.source_guidance.append(
                QStringLiteral("Start with the relevant specialist screens and current news sources; "
                               "identify the source before relying on any value."));
        }
        return plan;
    }

    QString prompt_block() const {
        QStringList lines;
        lines << QStringLiteral("SUGGESTED RESEARCH DOMAINS: %1").arg(domains.join(QStringLiteral(", ")));
        lines << QStringLiteral("SUGGESTED SOURCES AND LIMITS:");
        for (const QString& source : source_guidance)
            lines << QStringLiteral("- %1").arg(source);
        lines << QStringLiteral("These are candidate sources, not proof of availability. Use only connectors actually "
                                "available in this session and state when a source returns no data.");
        return lines.join(QLatin1Char('\n'));
    }
};

} // namespace fincept::screens
