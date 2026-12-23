#include "screens/research_workspace/ResearchWorkspaceScreen.h"

#include "core/events/EventBus.h"
#include "services/company_snapshot/CompanySnapshotService.h"
#include "ui/theme/Theme.h"
#include "ui/theme/ThemeManager.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QPair>
#include <QScrollArea>
#include <QVector>
#include <cmath>
#include <QVBoxLayout>

namespace {

QString research_amount(double value, const QString& currency, bool compact) {
    if (!std::isfinite(value))
        return QStringLiteral("—");

    double shown = value;
    QString suffix;
    if (compact) {
        const double magnitude = std::fabs(value);
        if (magnitude >= 1.0e12) {
            shown /= 1.0e12;
            suffix = QStringLiteral("T");
        } else if (magnitude >= 1.0e9) {
            shown /= 1.0e9;
            suffix = QStringLiteral("B");
        } else if (magnitude >= 1.0e6) {
            shown /= 1.0e6;
            suffix = QStringLiteral("M");
        } else if (magnitude >= 1.0e3) {
            shown /= 1.0e3;
            suffix = QStringLiteral("K");
        }
    }
    const QString number = QLocale().toString(shown, 'f', compact ? 1 : 2);
    const QString unit = currency.trimmed();
    return (unit.isEmpty() ? QString() : unit + QLatin1Char(' ')) + number + suffix;
}

} // namespace

namespace fincept::screens {

ResearchWorkspaceScreen::ResearchWorkspaceScreen(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("researchWorkspace"));

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setObjectName(QStringLiteral("researchWorkspaceScroll"));
    outer->addWidget(scroll, 1);

    auto* page = new QWidget(scroll);
    auto* page_layout = new QVBoxLayout(page);
    page_layout->setContentsMargins(24, 22, 24, 28);
    page_layout->setSpacing(16);
    scroll->setWidget(page);

    // ── Header ──────────────────────────────────────────────────────────────
    auto* header = new QHBoxLayout;
    header->setSpacing(12);
    auto* heading_col = new QVBoxLayout;
    heading_col->setSpacing(3);

    auto* eyebrow = new QLabel(tr("FINCEPT TERMINAL  /  RESEARCH INTELLIGENCE"), page);
    eyebrow->setObjectName(QStringLiteral("researchEyebrow"));
    heading_col->addWidget(eyebrow);

    auto* title = new QLabel(tr("Research Workspace"), page);
    title->setObjectName(QStringLiteral("researchTitle"));
    heading_col->addWidget(title);

    auto* subtitle = new QLabel(
        tr("Investigate companies, countries, markets and supply chains from one workspace."), page);
    subtitle->setObjectName(QStringLiteral("researchSubtitle"));
    heading_col->addWidget(subtitle);

    header->addLayout(heading_col, 1);

    auto* policy = new QLabel(tr("PAPER-ONLY POLICY · VERIFY"), page);
    policy->setObjectName(QStringLiteral("researchPolicy"));
    policy->setAlignment(Qt::AlignCenter);
    policy->setToolTip(tr("Live order, wallet-signing and fund-transfer paths are blocked in this fork. Complete the manual verification checklist before relying on the restriction."));
    header->addWidget(policy, 0, Qt::AlignTop);
    page_layout->addLayout(header);

    // ── Natural-language research composer ───────────────────────────────────
    auto* prompt_panel = new QFrame(page);
    prompt_panel->setObjectName(QStringLiteral("researchPanel"));
    auto* prompt_layout = new QVBoxLayout(prompt_panel);
    prompt_layout->setContentsMargins(16, 14, 16, 14);
    prompt_layout->setSpacing(9);

    auto* prompt_heading = new QLabel(tr("Ask a research question"), prompt_panel);
    prompt_heading->setObjectName(QStringLiteral("researchSectionTitle"));
    prompt_layout->addWidget(prompt_heading);

    auto* prompt_help = new QLabel(
        tr("Describe the question, entities and time period. The draft opens in AI Chat for review; it is never sent automatically."),
        prompt_panel);
    prompt_help->setObjectName(QStringLiteral("researchMuted"));
    prompt_help->setWordWrap(true);
    prompt_layout->addWidget(prompt_help);

    prompt_edit_ = new QPlainTextEdit(prompt_panel);
    prompt_edit_->setObjectName(QStringLiteral("researchPrompt"));
    prompt_edit_->setPlaceholderText(
        tr("Example: Assess how Red Sea shipping disruption could affect Indian energy, logistics and listed shipping companies. "
           "Separate confirmed facts from estimates and cite the underlying sources."));
    prompt_edit_->setMinimumHeight(104);
    prompt_edit_->setMaximumHeight(150);
    prompt_edit_->setTabChangesFocus(true);
    prompt_layout->addWidget(prompt_edit_);

    auto* prompt_actions = new QHBoxLayout;
    auto* draft_button = new QPushButton(tr("DRAFT IN AI CHAT"), prompt_panel);
    draft_button->setObjectName(QStringLiteral("researchPrimary"));
    draft_button->setCursor(Qt::PointingHandCursor);
    connect(draft_button, &QPushButton::clicked, this, &ResearchWorkspaceScreen::draft_in_ai_chat);
    prompt_actions->addWidget(draft_button);

    auto* prompt_note = new QLabel(tr("Requires a configured model. Ollama can run locally."), prompt_panel);
    prompt_note->setObjectName(QStringLiteral("researchMuted"));
    prompt_actions->addWidget(prompt_note, 1);
    prompt_layout->addLayout(prompt_actions);
    page_layout->addWidget(prompt_panel);

    // ── Direct entity lookup ─────────────────────────────────────────────────
    auto* lookup_grid = new QGridLayout;
    lookup_grid->setContentsMargins(0, 0, 0, 0);
    lookup_grid->setHorizontalSpacing(12);
    lookup_grid->setVerticalSpacing(12);

    auto* company_panel = new QFrame(page);
    company_panel->setObjectName(QStringLiteral("researchPanel"));
    auto* company_layout = new QVBoxLayout(company_panel);
    company_layout->setContentsMargins(14, 12, 14, 12);
    company_layout->setSpacing(8);
    auto* company_title = new QLabel(tr("COMPANY / TICKER"), company_panel);
    company_title->setObjectName(QStringLiteral("researchLookupTitle"));
    company_layout->addWidget(company_title);
    auto* company_row = new QHBoxLayout;
    company_row->setSpacing(8);
    company_edit_ = new QLineEdit(company_panel);
    company_edit_->setObjectName(QStringLiteral("researchLookup"));
    company_edit_->setPlaceholderText(tr("e.g. RELIANCE.NS, AAPL, MSFT"));
    connect(company_edit_, &QLineEdit::returnPressed, this, &ResearchWorkspaceScreen::open_company);
    company_row->addWidget(company_edit_, 1);
    company_fetch_button_ = new QPushButton(tr("FETCH SNAPSHOT"), company_panel);
    company_fetch_button_->setObjectName(QStringLiteral("researchSecondary"));
    company_fetch_button_->setCursor(Qt::PointingHandCursor);
    connect(company_fetch_button_, &QPushButton::clicked, this, &ResearchWorkspaceScreen::open_company);
    company_row->addWidget(company_fetch_button_);
    auto* company_research_button = new QPushButton(tr("FULL RESEARCH"), company_panel);
    company_research_button->setObjectName(QStringLiteral("researchSecondary"));
    company_research_button->setCursor(Qt::PointingHandCursor);
    connect(company_research_button, &QPushButton::clicked, this, &ResearchWorkspaceScreen::open_company_research);
    company_row->addWidget(company_research_button);
    company_layout->addLayout(company_row);
    lookup_grid->addWidget(company_panel, 0, 0);

    auto* country_panel = new QFrame(page);
    country_panel->setObjectName(QStringLiteral("researchPanel"));
    auto* country_layout = new QVBoxLayout(country_panel);
    country_layout->setContentsMargins(14, 12, 14, 12);
    country_layout->setSpacing(8);
    auto* country_title = new QLabel(tr("COUNTRY / REGION"), country_panel);
    country_title->setObjectName(QStringLiteral("researchLookupTitle"));
    country_layout->addWidget(country_title);
    auto* country_row = new QHBoxLayout;
    country_row->setSpacing(8);
    country_edit_ = new QLineEdit(country_panel);
    country_edit_->setObjectName(QStringLiteral("researchLookup"));
    country_edit_->setPlaceholderText(tr("e.g. India, Taiwan, United States"));
    connect(country_edit_, &QLineEdit::returnPressed, this, &ResearchWorkspaceScreen::open_country);
    country_row->addWidget(country_edit_, 1);
    auto* country_button = new QPushButton(tr("OPEN COUNTRY RISK"), country_panel);
    country_button->setObjectName(QStringLiteral("researchSecondary"));
    country_button->setCursor(Qt::PointingHandCursor);
    connect(country_button, &QPushButton::clicked, this, &ResearchWorkspaceScreen::open_country);
    country_row->addWidget(country_button);
    country_layout->addLayout(country_row);
    lookup_grid->addWidget(country_panel, 0, 1);
    page_layout->addLayout(lookup_grid);

    // ── Company snapshot (explicitly fetched by the user) ────────────────────
    company_snapshot_panel_ = new QFrame(page);
    company_snapshot_panel_->setObjectName(QStringLiteral("researchPanel"));
    auto* snapshot_layout = new QVBoxLayout(company_snapshot_panel_);
    snapshot_layout->setContentsMargins(16, 13, 16, 14);
    snapshot_layout->setSpacing(7);

    company_snapshot_name_ = new QLabel(tr("Company snapshot"), company_snapshot_panel_);
    company_snapshot_name_->setObjectName(QStringLiteral("researchSectionTitle"));
    snapshot_layout->addWidget(company_snapshot_name_);

    company_snapshot_caption_ = new QLabel(company_snapshot_panel_);
    company_snapshot_caption_->setObjectName(QStringLiteral("researchMuted"));
    company_snapshot_caption_->setWordWrap(true);
    snapshot_layout->addWidget(company_snapshot_caption_);

    auto* snapshot_grid = new QGridLayout;
    snapshot_grid->setContentsMargins(0, 2, 0, 0);
    snapshot_grid->setHorizontalSpacing(10);
    snapshot_grid->setVerticalSpacing(8);

    const QVector<QPair<QString, QString>> metric_titles = {
        {tr("SHARE PRICE"), tr("Price")},
        {tr("MARKET CAPITALISATION"), tr("Market cap")},
        {tr("ENTERPRISE VALUE"), tr("Enterprise value")},
        {tr("REVENUE · LTM"), tr("Revenue")},
        {tr("EBITDA · LTM"), tr("EBITDA")},
        {tr("NET INCOME · LTM"), tr("Net income")},
        {tr("TOTAL DEBT"), tr("Total debt")},
        {tr("CASH"), tr("Cash")}
    };
    for (int i = 0; i < metric_titles.size(); ++i) {
        auto* tile = new QFrame(company_snapshot_panel_);
        tile->setObjectName(QStringLiteral("researchMetricCard"));
        auto* tile_layout = new QVBoxLayout(tile);
        tile_layout->setContentsMargins(10, 8, 10, 8);
        tile_layout->setSpacing(3);

        auto* label = new QLabel(metric_titles.at(i).first, tile);
        label->setObjectName(QStringLiteral("researchMetricLabel"));
        tile_layout->addWidget(label);

        auto* value = new QLabel(QStringLiteral("—"), tile);
        value->setObjectName(QStringLiteral("researchMetricValue"));
        tile_layout->addWidget(value);
        company_metric_values_.append(value);
        snapshot_grid->addWidget(tile, i / 4, i % 4);
    }
    snapshot_layout->addLayout(snapshot_grid);

    company_snapshot_status_ = new QLabel(company_snapshot_panel_);
    company_snapshot_status_->setObjectName(QStringLiteral("researchSnapshotStatus"));
    company_snapshot_status_->setWordWrap(true);
    snapshot_layout->addWidget(company_snapshot_status_);
    company_snapshot_panel_->hide();
    page_layout->addWidget(company_snapshot_panel_);

    // ── Existing research modules ────────────────────────────────────────────
    auto* modules_panel = new QFrame(page);
    modules_panel->setObjectName(QStringLiteral("researchPanel"));
    auto* modules_layout = new QVBoxLayout(modules_panel);
    modules_layout->setContentsMargins(16, 14, 16, 16);
    modules_layout->setSpacing(11);

    auto* modules_title = new QLabel(tr("RESEARCH MODULES"), modules_panel);
    modules_title->setObjectName(QStringLiteral("researchSectionTitle"));
    modules_layout->addWidget(modules_title);

    auto* modules_grid = new QGridLayout;
    modules_grid->setContentsMargins(0, 0, 0, 0);
    modules_grid->setHorizontalSpacing(10);
    modules_grid->setVerticalSpacing(10);

    auto add_module = [this, modules_panel, modules_grid](int row, int col, const QString& name,
                                                          const QString& description, const QString& route, const QString& section) {
        auto* card = new QFrame(modules_panel);
        card->setObjectName(QStringLiteral("researchModuleCard"));
        card->setMinimumHeight(92);
        auto* card_layout = new QVBoxLayout(card);
        card_layout->setContentsMargins(12, 10, 12, 10);
        card_layout->setSpacing(5);

        auto* name_label = new QLabel(name, card);
        name_label->setObjectName(QStringLiteral("researchModuleTitle"));
        card_layout->addWidget(name_label);

        auto* description_label = new QLabel(description, card);
        description_label->setObjectName(QStringLiteral("researchMuted"));
        description_label->setWordWrap(true);
        description_label->setMinimumHeight(30);
        card_layout->addWidget(description_label, 1);

        auto* open = new QPushButton(tr("OPEN MODULE  →"), card);
        open->setObjectName(QStringLiteral("researchModuleOpen"));
        open->setCursor(Qt::PointingHandCursor);
        connect(open, &QPushButton::clicked, this, [this, route, section]() { open_route(route, section); });
        card_layout->addWidget(open, 0, Qt::AlignLeft);

        modules_grid->addWidget(card, row, col);
    };

    add_module(0, 0, tr("Company Research"), tr("Filings, financials, valuation, peers and company news."),
               QStringLiteral("equity_research"), QString());
    add_module(0, 1, tr("Macro & Economics"), tr("Economic indicators, rates, central banks and government data."),
               QStringLiteral("economics"), QString());
    add_module(0, 2, tr("Geopolitics & Conflict"), tr("Conflict monitoring, country filters, trade analysis and HDX."),
               QStringLiteral("geopolitics"), QStringLiteral("monitor"));
    add_module(0, 3, tr("Maritime & Logistics"), tr("Vessel and port intelligence, AIS-related research and routes."),
               QStringLiteral("maritime"), QString());
    add_module(1, 0, tr("News & Events"), tr("News feeds, market context and developing event coverage."),
               QStringLiteral("news"), QString());
    add_module(1, 1, tr("Entity Relationships"), tr("Explore company and entity connections in the relationship map."),
               QStringLiteral("relationship_map"), QString());
    add_module(1, 2, tr("Markets"), tr("Cross-asset prices, charts and market context."),
               QStringLiteral("markets"), QString());
    add_module(1, 3, tr("Data Sources"), tr("Inspect available connectors and configure data-provider access."),
               QStringLiteral("data_sources"), QString());

    modules_layout->addLayout(modules_grid);
    page_layout->addWidget(modules_panel);

    // ── Query starters ───────────────────────────────────────────────────────
    auto* starters_panel = new QFrame(page);
    starters_panel->setObjectName(QStringLiteral("researchPanel"));
    auto* starters_layout = new QVBoxLayout(starters_panel);
    starters_layout->setContentsMargins(16, 13, 16, 13);
    starters_layout->setSpacing(8);
    auto* starters_title = new QLabel(tr("START WITH A RESEARCH BRIEF"), starters_panel);
    starters_title->setObjectName(QStringLiteral("researchSectionTitle"));
    starters_layout->addWidget(starters_title);

    auto* starters_grid = new QGridLayout;
    starters_grid->setContentsMargins(0, 0, 0, 0);
    starters_grid->setHorizontalSpacing(8);
    starters_grid->setVerticalSpacing(8);

    const QVector<QPair<QString, QString>> starters = {
        {tr("Company exposure"), tr("Assess a listed company's exposure to a specified geopolitical or commodity shock. "
                                    "Separate direct exposure from indirect exposure and show supporting evidence.")},
        {tr("Country risk brief"), tr("Prepare a country risk brief covering political stability, conflict, trade exposure, "
                                      "macroeconomic conditions and material changes over the last 90 days.")},
        {tr("Shipping disruption"), tr("Summarise recent disruption around the Red Sea and Suez route, identify affected "
                                       "ports and shipping links, and distinguish verified events from unconfirmed reports.")},
        {tr("Macro regime"), tr("Compare inflation, policy rates, growth and labour-market trends for the US, euro area, "
                                "China and India over the last five years. Include source and observation dates.")}
    };
    for (int i = 0; i < starters.size(); ++i) {
        const auto& item = starters.at(i);
        auto* button = new QPushButton(item.first, starters_panel);
        button->setObjectName(QStringLiteral("researchStarter"));
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QPushButton::clicked, this, [this, prompt = item.second]() { set_example_prompt(prompt); });
        starters_grid->addWidget(button, i / 2, i % 2);
    }
    starters_layout->addLayout(starters_grid);
    page_layout->addWidget(starters_panel);

    auto* footer = new QLabel(
        tr("SOURCE DISCIPLINE  ·  Check provider, geography, observation time, delay, historical coverage and usage terms. "
           "A connector appearing in the catalogue does not guarantee free or real-time access."),
        page);
    footer->setObjectName(QStringLiteral("researchFooter"));
    footer->setWordWrap(true);
    page_layout->addWidget(footer);
    page_layout->addStretch(1);

    connect(&ui::ThemeManager::instance(), &ui::ThemeManager::appearance_settled,
            this, [this]() { refresh_theme(); });
    refresh_theme();
}

void ResearchWorkspaceScreen::refresh_theme() {
    const QString sheet =
        QStringLiteral(
            "QWidget#researchWorkspace{background:%1;color:%2;}"
            "QScrollArea#researchWorkspaceScroll{background:%1;border:none;}"
            "QWidget#researchWorkspaceScroll QWidget{color:%2;}"
            "QFrame#researchPanel{background:%3;border:1px solid %4;border-radius:9px;}"
            "QLabel#researchEyebrow{color:%5;font-size:%6px;font-weight:800;}"
            "QLabel#researchTitle{color:%2;font-size:%7px;font-weight:800;}"
            "QLabel#researchSubtitle{color:%8;font-size:%9px;}"
            "QLabel#researchPolicy{color:%10;background:%11;border:1px solid %12;border-radius:5px;"
            "padding:6px 9px;font-size:%13px;font-weight:800;}"
            "QLabel#researchSectionTitle{color:%2;font-size:%14px;font-weight:800;}"
            "QLabel#researchLookupTitle{color:%5;font-size:%15px;font-weight:800;}"
            "QLabel#researchMuted{color:%8;font-size:%16px;}"
            "QPlainTextEdit#researchPrompt{background:%17;color:%2;border:1px solid %4;border-radius:6px;"
            "padding:9px;font-size:%18px;selection-background-color:%19;}"
            "QLineEdit#researchLookup{background:%17;color:%2;border:1px solid %4;border-radius:5px;"
            "padding:7px 9px;font-size:%18px;}"
            "QLineEdit#researchLookup:focus,QPlainTextEdit#researchPrompt:focus{border:1px solid %5;}"
            "QPushButton#researchPrimary{background:%5;color:%20;border:1px solid %5;border-radius:5px;"
            "padding:7px 13px;font-size:%15px;font-weight:800;}"
            "QPushButton#researchPrimary:hover{background:%21;border-color:%21;}"
            "QPushButton#researchSecondary{background:%22;color:%2;border:1px solid %4;border-radius:5px;"
            "padding:7px 10px;font-size:%15px;font-weight:700;}"
            "QPushButton#researchSecondary:hover{border-color:%5;color:%5;}"
            "QFrame#researchModuleCard,QFrame#researchMetricCard{background:%17;border:1px solid %4;border-radius:7px;}"
            "QLabel#researchModuleTitle{color:%2;font-size:%23px;font-weight:800;}"
            "QLabel#researchMetricLabel{color:%8;font-size:%16px;font-weight:800;}"
            "QLabel#researchMetricValue{color:%2;font-size:%23px;font-weight:800;}"
            "QLabel#researchSnapshotStatus{color:%8;font-size:%16px;padding-top:3px;}"
            "QPushButton#researchModuleOpen{background:transparent;color:%5;border:none;padding:2px 0;"
            "font-size:%15px;font-weight:800;text-align:left;}"
            "QPushButton#researchModuleOpen:hover{color:%21;}"
            "QPushButton#researchStarter{background:%22;color:%2;border:1px solid %4;border-radius:5px;"
            "padding:7px 10px;text-align:left;font-size:%16px;}"
            "QPushButton#researchStarter:hover{border-color:%5;color:%5;}"
            "QLabel#researchFooter{color:%8;font-size:%16px;padding:4px 2px;}")
            .arg(ui::colors::BG_BASE())
            .arg(ui::colors::TEXT_PRIMARY())
            .arg(ui::colors::BG_SURFACE())
            .arg(ui::colors::BORDER_DIM())
            .arg(ui::colors::AMBER())
            .arg(ui::fonts::px(-4))
            .arg(ui::fonts::px(5))
            .arg(ui::colors::TEXT_SECONDARY())
            .arg(ui::fonts::px(-1))
            .arg(ui::colors::WARNING())
            .arg(ui::colors::ACCENT_BG())
            .arg(ui::colors::AMBER_DIM())
            .arg(ui::fonts::px(-5))
            .arg(ui::fonts::px(1))
            .arg(ui::fonts::px(-3))
            .arg(ui::fonts::px(-2))
            .arg(ui::colors::BG_RAISED())
            .arg(ui::fonts::px(0))
            .arg(ui::colors::ACCENT_BG())
            .arg(ui::colors::TEXT_ON_ACCENT())
            .arg(ui::colors::AMBER_DIM())
            .arg(ui::colors::BG_HOVER())
            .arg(ui::fonts::px(0));
    setStyleSheet(sheet);
}

void ResearchWorkspaceScreen::open_route(const QString& screen_id, const QString& section, const QString& focus) {
    if (screen_id.trimmed().isEmpty())
        return;
    QVariantMap data{{QStringLiteral("screen_id"), screen_id}};
    if (!section.isEmpty())
        data.insert(QStringLiteral("section"), section);
    if (!focus.isEmpty())
        data.insert(QStringLiteral("focus"), focus);
    EventBus::instance().publish(QStringLiteral("nav.switch_screen"), data);
}

void ResearchWorkspaceScreen::open_company() {
    const QString symbol = company_edit_ ? company_edit_->text().trimmed() : QString();
    if (symbol.isEmpty() || !company_snapshot_panel_ || !company_fetch_button_)
        return;

    company_requested_symbol_ = symbol.toUpper();
    const quint64 request_serial = ++company_request_serial_;
    company_snapshot_panel_->show();
    company_snapshot_name_->setText(company_requested_symbol_);
    company_snapshot_caption_->setText(tr("Yahoo Finance snapshot with SEC EDGAR fallback for US filers."));
    company_snapshot_status_->setText(tr("Fetching company information and financial statements…"));
    for (QLabel* value : company_metric_values_)
        value->setText(QStringLiteral("…"));
    company_fetch_button_->setEnabled(false);
    company_fetch_button_->setText(tr("FETCHING…"));

    services::CompanySnapshotService::instance().fetch(
        company_requested_symbol_, this,
        [this, request_serial](const services::CompanySnapshot& snapshot) {
            // A slow response for a previously-entered ticker must not replace
            // the newer company the user is currently looking up.
            if (request_serial != company_request_serial_)
                return;
            company_fetch_button_->setEnabled(true);
            company_fetch_button_->setText(tr("REFRESH SNAPSHOT"));

            const QString result_symbol = snapshot.symbol.isEmpty() ? company_requested_symbol_ : snapshot.symbol;
            const QString display_name = snapshot.name.isEmpty() ? result_symbol : snapshot.name;
            company_snapshot_name_->setText(display_name + QStringLiteral("  ·  ") + result_symbol);
            company_snapshot_caption_->setText(snapshot.caption());

            static const char* const kFields[] = {
                services::CompanySnapshot::kPrice,
                services::CompanySnapshot::kMarketCap,
                services::CompanySnapshot::kEnterpriseValue,
                services::CompanySnapshot::kRevenue,
                services::CompanySnapshot::kEbitda,
                services::CompanySnapshot::kNetIncome,
                services::CompanySnapshot::kTotalDebt,
                services::CompanySnapshot::kCash
            };
            for (int i = 0; i < company_metric_values_.size(); ++i) {
                QString value = QStringLiteral("—");
                const char* field = kFields[i];
                if (snapshot.has(field)) {
                    const bool price = i == 0;
                    const bool statements = i >= 3;
                    const QString currency = statements ? snapshot.financial_currency : snapshot.currency;
                    value = research_amount(snapshot.value(field), currency, !price);
                    const QString source = snapshot.field_source.value(QString::fromLatin1(field));
                    company_metric_values_.at(i)->setToolTip(
                        source.isEmpty() ? tr("Provider did not identify the field source.")
                                         : tr("Field source: %1").arg(source));
                } else {
                    company_metric_values_.at(i)->setToolTip(tr("No value returned by configured sources."));
                }
                company_metric_values_.at(i)->setText(value);
            }

            if (!snapshot.ok) {
                company_snapshot_status_->setText(
                    snapshot.error.isEmpty() ? tr("No usable company data was returned.") : snapshot.error);
                return;
            }

            QStringList status_parts;
            if (!snapshot.missing.isEmpty())
                status_parts << tr("Unavailable from configured sources: %1").arg(snapshot.missing_labels().join(", "));
            for (const QString& note : snapshot.notes)
                status_parts << note;
            if (snapshot.from_cache)
                status_parts << tr("Cached snapshot");
            company_snapshot_status_->setText(status_parts.isEmpty()
                                                   ? tr("Snapshot loaded. Figures are provider-reported, not estimates.")
                                                   : status_parts.join(QStringLiteral("  ·  ")));
        });
}

void ResearchWorkspaceScreen::open_company_research() {
    const QString symbol = company_edit_ ? company_edit_->text().trimmed() : QString();
    if (symbol.isEmpty())
        return;
    EventBus::instance().publish(
        QStringLiteral("nav.open_symbol"),
        QVariantMap{{QStringLiteral("screen_id"), QStringLiteral("equity_research")},
                    {QStringLiteral("symbol"), symbol},
                    {QStringLiteral("asset_class"), QStringLiteral("equity")}});
}

void ResearchWorkspaceScreen::open_country() {
    const QString country = country_edit_ ? country_edit_->text().trimmed() : QString();
    if (country.isEmpty())
        return;
    // GeopoliticsScreen only fills its country filter here. The user explicitly
    // clicks APPLY FILTERS inside that screen before any provider request runs.
    open_route(QStringLiteral("geopolitics"), QStringLiteral("country:") + country);
}

void ResearchWorkspaceScreen::draft_in_ai_chat() {
    const QString question = prompt_edit_ ? prompt_edit_->toPlainText().trimmed() : QString();
    if (question.isEmpty())
        return;

    // Research-mode instructions travel with the draft, not as hidden system
    // policy. The selected model can use only the tools and sources configured
    // by the user. The AI Chat send button remains an explicit user action.
    const QString prompt =
        tr("RESEARCH MODE\n"
           "Answer as a source-disciplined research analyst. Use relevant read-only tools and connectors that are enabled in this chat; "
           "do not attempt trading, transactions, wallet signing, fund transfers or other external mutations. "
           "Cite sources for material factual claims and give publication/observation dates when available. "
           "Separate verified facts, estimates and analytical inference. State the geographic, historical and provider coverage, "
           "data freshness, missing information and access limitations. Do not invent values or sources.\n\n"
           "RESEARCH QUESTION\n%1").arg(question);
    open_route(QStringLiteral("ai_chat"), QStringLiteral("research_prompt"), prompt);
}

void ResearchWorkspaceScreen::set_example_prompt(const QString& prompt) {
    if (!prompt_edit_)
        return;
    prompt_edit_->setPlainText(prompt);
    prompt_edit_->setFocus();
}

} // namespace fincept::screens
