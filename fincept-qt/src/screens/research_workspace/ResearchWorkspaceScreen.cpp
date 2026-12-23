#include "screens/research_workspace/ResearchWorkspaceScreen.h"
#include "screens/research_workspace/ResearchQueryPlan.h"

#include "core/events/EventBus.h"
#include "core/logging/Logger.h"
#include "services/company_snapshot/CompanySnapshotService.h"
#include "services/economics/EconomicsService.h"
#include "services/geopolitics/GeopoliticsService.h"
#include "services/news/NewsMonitorService.h"
#include "services/news/NewsService.h"
#include "services/notifications/NotificationService.h"
#include "storage/repositories/SettingsRepository.h"
#include "ui/theme/Theme.h"
#include "ui/theme/ThemeManager.h"

#include <QFrame>
#include <QAbstractItemView>
#include <QDateTime>
#include <QDate>
#include <QDesktopServices>
#include <QHeaderView>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>
#include <QRegularExpression>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTabWidget>
#include <QTimer>
#include <QUrl>

#include <algorithm>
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
        tr("Company, country and cross-market research in one place."), page);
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
    prompt_layout->setContentsMargins(14, 11, 14, 11);
    prompt_layout->setSpacing(6);

    auto* prompt_heading = new QLabel(tr("Ask a research question"), prompt_panel);
    prompt_heading->setObjectName(QStringLiteral("researchSectionTitle"));
    prompt_layout->addWidget(prompt_heading);

    auto* prompt_help = new QLabel(
        tr("Ask across companies, countries, markets and supply chains. Review the draft in AI Chat before sending."),
        prompt_panel);
    prompt_help->setObjectName(QStringLiteral("researchMuted"));
    prompt_help->setWordWrap(true);
    prompt_layout->addWidget(prompt_help);

    prompt_edit_ = new QPlainTextEdit(prompt_panel);
    prompt_edit_->setObjectName(QStringLiteral("researchPrompt"));
    prompt_edit_->setPlaceholderText(
        tr("Example: Assess how Red Sea shipping disruption could affect Indian energy, logistics and listed shipping companies. "
           "Separate confirmed facts from estimates and cite the underlying sources."));
    prompt_edit_->setMinimumHeight(68);
    prompt_edit_->setMaximumHeight(86);
    prompt_edit_->setTabChangesFocus(true);
    prompt_layout->addWidget(prompt_edit_);

    auto* prompt_actions = new QHBoxLayout;
    auto* draft_button = new QPushButton(tr("ASK IN AI CHAT"), prompt_panel);
    draft_button->setObjectName(QStringLiteral("researchPrimary"));
    draft_button->setCursor(Qt::PointingHandCursor);
    connect(draft_button, &QPushButton::clicked, this, &ResearchWorkspaceScreen::draft_in_ai_chat);
    prompt_actions->addWidget(draft_button);

    auto* save_query_button = new QPushButton(tr("SAVE QUERY"), prompt_panel);
    save_query_button->setObjectName(QStringLiteral("researchSecondary"));
    save_query_button->setCursor(Qt::PointingHandCursor);
    connect(save_query_button, &QPushButton::clicked, this, &ResearchWorkspaceScreen::save_current_query);
    prompt_actions->addWidget(save_query_button);

    auto* prompt_note = new QLabel(tr("Requires a configured model. Ollama can run locally."), prompt_panel);
    prompt_note->setObjectName(QStringLiteral("researchMuted"));
    prompt_actions->addWidget(prompt_note, 1);
    prompt_layout->addLayout(prompt_actions);
    page_layout->addWidget(prompt_panel);

    // Keep the landing view focused. Detailed research, monitors and module
    // navigation live on separate tabs instead of one long scrolling page.
    workspace_tabs_ = new QTabWidget(page);
    workspace_tabs_->setObjectName(QStringLiteral("researchWorkspaceTabs"));
    workspace_tabs_->setDocumentMode(true);
    auto* workspace_tabs = workspace_tabs_;

    auto* research_tab = new QWidget(workspace_tabs);
    auto* research_layout = new QVBoxLayout(research_tab);
    research_layout->setContentsMargins(4, 12, 4, 8);
    research_layout->setSpacing(12);

    auto* monitor_tab = new QWidget(workspace_tabs);
    auto* monitor_layout = new QVBoxLayout(monitor_tab);
    monitor_layout->setContentsMargins(4, 12, 4, 8);
    monitor_layout->setSpacing(12);

    auto* modules_tab = new QWidget(workspace_tabs);
    auto* modules_tab_layout = new QVBoxLayout(modules_tab);
    modules_tab_layout->setContentsMargins(4, 12, 4, 8);
    modules_tab_layout->setSpacing(12);

    workspace_tabs->addTab(research_tab, tr("RESEARCH"));
    workspace_tabs->addTab(monitor_tab, tr("MONITORS"));
    workspace_tabs->addTab(modules_tab, tr("MODULES"));
    page_layout->addWidget(workspace_tabs, 1);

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
    company_title->setText(tr("COMPANY"));
    company_layout->addWidget(company_title);
    auto* company_row = new QHBoxLayout;
    company_row->setSpacing(8);
    company_edit_ = new QLineEdit(company_panel);
    company_edit_->setObjectName(QStringLiteral("researchLookup"));
    company_edit_->setPlaceholderText(tr("e.g. RELIANCE.NS, AAPL, MSFT"));
    connect(company_edit_, &QLineEdit::returnPressed, this, &ResearchWorkspaceScreen::open_company);
    company_row->addWidget(company_edit_, 1);
    company_fetch_button_ = new QPushButton(tr("LOOK UP"), company_panel);
    company_fetch_button_->setObjectName(QStringLiteral("researchSecondary"));
    company_fetch_button_->setCursor(Qt::PointingHandCursor);
    connect(company_fetch_button_, &QPushButton::clicked, this, &ResearchWorkspaceScreen::open_company);
    company_row->addWidget(company_fetch_button_);
    auto* company_research_button = new QPushButton(tr("DEEP RESEARCH"), company_panel);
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
    country_title->setText(tr("COUNTRY / REGION"));
    country_layout->addWidget(country_title);
    auto* country_row = new QHBoxLayout;
    country_row->setSpacing(8);
    country_edit_ = new QLineEdit(country_panel);
    country_edit_->setObjectName(QStringLiteral("researchLookup"));
    country_edit_->setPlaceholderText(tr("e.g. India, Taiwan, United States"));
    connect(country_edit_, &QLineEdit::returnPressed, this, &ResearchWorkspaceScreen::open_country);
    country_row->addWidget(country_edit_, 1);
    auto* country_button = new QPushButton(tr("LOOK UP"), country_panel);
    country_button->setObjectName(QStringLiteral("researchSecondary"));
    country_button->setCursor(Qt::PointingHandCursor);
    connect(country_button, &QPushButton::clicked, this, &ResearchWorkspaceScreen::open_country);
    country_row->addWidget(country_button);
    country_layout->addLayout(country_row);
    lookup_grid->addWidget(country_panel, 0, 1);
    research_layout->addLayout(lookup_grid);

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
    research_layout->addWidget(company_snapshot_panel_);

    build_dossier_timeline(research_layout);
    build_monitoring_panel(monitor_layout);

    // ── Existing research modules ────────────────────────────────────────────
    auto* modules_panel = new QFrame(modules_tab);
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
    modules_tab_layout->addWidget(modules_panel);

    // ── Query starters ───────────────────────────────────────────────────────
    auto* starters_panel = new QFrame(research_tab);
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
    research_layout->addWidget(starters_panel);

    auto* footer = new QLabel(
        tr("SOURCE DISCIPLINE  ·  Check provider, geography, observation time, delay, historical coverage and usage terms. "
           "A connector appearing in the catalogue does not guarantee free or real-time access."),
        page);
    footer->setObjectName(QStringLiteral("researchFooter"));
    footer->setWordWrap(true);
    page_layout->addWidget(footer);
    page_layout->addStretch(1);


    // One shared RSS fetch updates the dossier timeline and every enabled keyword monitor.
    auto& news_service = services::NewsService::instance();
    connect(&news_service, &services::NewsService::articles_updated, this,
            [this](const QVector<services::NewsArticle>& articles) {
                process_monitor_articles(articles, true);
                if (!active_entity_.isEmpty())
                    load_dossier_articles(articles);
            });
    connect(&news_service, &services::NewsService::articles_partial, this,
            [this](const QVector<services::NewsArticle>& articles, int, int) {
                // Partial RSS batches are useful for a fast timeline, but alerts are
                // emitted only from the completed article set.
                if (!active_entity_.isEmpty())
                    load_dossier_articles(articles);
            });

    connect(&services::EconomicsService::instance(), &services::EconomicsService::result_ready,
            this, &ResearchWorkspaceScreen::on_economics_result);

    auto& geopolitics = services::geo::GeopoliticsService::instance();
    connect(&geopolitics, &services::geo::GeopoliticsService::events_loaded,
            this, &ResearchWorkspaceScreen::on_geopolitics_events);
    connect(&geopolitics, &services::geo::GeopoliticsService::hdx_results_loaded,
            this, &ResearchWorkspaceScreen::on_hdx_results);
    connect(&geopolitics, &services::geo::GeopoliticsService::error_occurred,
            this, &ResearchWorkspaceScreen::on_hdx_error);
    connect(&geopolitics, &services::geo::GeopoliticsService::error_occurred,
            this, [this](const QString& context, const QString& message) {
                if (context == QLatin1String("events") && dossier_status_)
                    dossier_status_->setText(tr("Geopolitics source unavailable: %1").arg(message));
                if (context == QLatin1String("events") && dossier_geo_button_)
                    dossier_geo_button_->setEnabled(true);
            });

    // Saved natural-language queries are stored locally. If the settings read
    // fails or the stored value is malformed, keep persistence disabled rather
    // than replacing an unknown value with an empty list.
    const auto saved_queries = SettingsRepository::instance().get(QStringLiteral("research_workspace.saved_queries"));
    saved_queries_storage_ready_ = saved_queries.is_ok();
    if (saved_queries.is_ok() && !saved_queries.value().isEmpty()) {
        QJsonParseError parse_error;
        const QJsonDocument saved_doc =
            QJsonDocument::fromJson(saved_queries.value().toUtf8(), &parse_error);
        if (parse_error.error != QJsonParseError::NoError || !saved_doc.isArray()) {
            saved_queries_storage_ready_ = false;
            if (monitor_status_)
                monitor_status_->setText(tr("Saved query storage could not be parsed; existing data was left untouched."));
        } else {
            for (const auto& value : saved_doc.array()) {
                const QString query = value.toString().trimmed();
                if (!query.isEmpty() && !saved_research_queries_.contains(query))
                    saved_research_queries_.append(query);
            }
        }
    }
    refresh_saved_queries();

    // Alert keys survive restarts, preventing old RSS stories from notifying again.
    auto saved_alerts = SettingsRepository::instance().get(QStringLiteral("research_workspace.alerted_keys"));
    if (saved_alerts.is_ok() && !saved_alerts.value().isEmpty()) {
        const QJsonArray values = QJsonDocument::fromJson(saved_alerts.value().toUtf8()).array();
        for (const auto& value : values) {
            const QString key = value.toString();
            if (key.isEmpty() || alerted_keys_.contains(key))
                continue;
            alerted_keys_.insert(key);
            alerted_key_order_.append(key);
        }
    }

    QPointer<ResearchWorkspaceScreen> self(this);
    news_service.load_recent_from_db(QDateTime::currentSecsSinceEpoch() - 90LL * 86400, 1500,
        [self](bool ok, QVector<services::NewsArticle> articles) {
            if (!self)
                return;
            if (ok) {
                self->latest_monitor_articles_ = articles;
                self->process_monitor_articles(articles, false); // baseline only; no historical alerts
                if (!self->active_entity_.isEmpty())
                    self->load_dossier_articles(articles);
            } else if (self->monitor_status_) {
                self->monitor_status_->setText(tr("Stored news could not be loaded; establishing a fresh RSS baseline."));
            }

            bool has_enabled_monitors = false;
            for (const auto& monitor : services::NewsMonitorService::instance().get_monitors())
                has_enabled_monitors = has_enabled_monitors || (monitor.enabled && !monitor.keywords.isEmpty());
            if (!has_enabled_monitors) {
                self->monitor_bootstrapped_ = true;
                self->refresh_monitor_timer();
                return;
            }

            // Establish a current-feed baseline without alerting on old stories.
            services::NewsService::instance().fetch_all_news_progressive(
                false, [self](bool feed_ok, QVector<services::NewsArticle> current) {
                    if (!self)
                        return;
                    if (feed_ok)
                        self->process_monitor_articles(current, false);
                    else if (self->monitor_status_)
                        self->monitor_status_->setText(tr("RSS baseline failed; monitoring will remain paused until a successful refresh."));
                    self->monitor_bootstrapped_ = feed_ok;
                    self->refresh_monitor_timer();
                });
        });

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
    const QString research_tables =
        QStringLiteral("QTableWidget#researchDossierTimeline,QTableWidget#researchMonitorTable,"
                       "QTableWidget#researchMonitorAlerts{background:%1;color:%2;border:1px solid %3;"
                       "gridline-color:%3;selection-background-color:%4;selection-color:%2;}"
                       "QTableWidget#researchDossierTimeline QHeaderView::section,"
                       "QTableWidget#researchMonitorTable QHeaderView::section,"
                       "QTableWidget#researchMonitorAlerts QHeaderView::section{background:%5;color:%6;"
                       "border:0;padding:6px;font-weight:700;}"
                       "QLineEdit#researchMonitorInput{background:%1;color:%2;border:1px solid %3;"
                       "border-radius:5px;padding:7px 9px;}"
                       "QLineEdit#researchMonitorInput:focus{border:1px solid %7;}"
                       "QLabel#researchDossierStatus,QLabel#researchMonitorStatus{color:%8;padding:3px 0;}")
            .arg(ui::colors::BG_RAISED())
            .arg(ui::colors::TEXT_PRIMARY())
            .arg(ui::colors::BORDER_DIM())
            .arg(ui::colors::ACCENT_BG())
            .arg(ui::colors::BG_SURFACE())
            .arg(ui::colors::TEXT_SECONDARY())
            .arg(ui::colors::AMBER())
            .arg(ui::colors::TEXT_SECONDARY());
    setStyleSheet(sheet + research_tables);
}


void ResearchWorkspaceScreen::build_dossier_timeline(QVBoxLayout* page_layout) {
    dossier_panel_ = new QFrame(this);
    dossier_panel_->setObjectName(QStringLiteral("researchPanel"));
    auto* layout = new QVBoxLayout(dossier_panel_);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(8);

    dossier_title_ = new QLabel(tr("ENTITY DOSSIER  /  CROSS-SOURCE TIMELINE"), dossier_panel_);
    dossier_title_->setObjectName(QStringLiteral("researchSectionTitle"));
    layout->addWidget(dossier_title_);

    dossier_status_ = new QLabel(
        tr("Build a company or country dossier above. RSS coverage is read-only; geopolitics events require an explicit fetch."),
        dossier_panel_);
    dossier_status_->setObjectName(QStringLiteral("researchDossierStatus"));
    dossier_status_->setWordWrap(true);
    layout->addWidget(dossier_status_);

    auto* actions = new QHBoxLayout;
    dossier_refresh_button_ = new QPushButton(tr("REFRESH RSS TIMELINE"), dossier_panel_);
    dossier_refresh_button_->setObjectName(QStringLiteral("researchSecondary"));
    dossier_refresh_button_->setCursor(Qt::PointingHandCursor);
    connect(dossier_refresh_button_, &QPushButton::clicked, this, [this]() { refresh_dossier_news(true); });
    actions->addWidget(dossier_refresh_button_);

    dossier_geo_button_ = new QPushButton(tr("FETCH CONFLICT EVENTS  ·  3 CREDITS"), dossier_panel_);
    dossier_geo_button_->setObjectName(QStringLiteral("researchSecondary"));
    dossier_geo_button_->setCursor(Qt::PointingHandCursor);
    dossier_geo_button_->setVisible(false);
    dossier_geo_button_->setEnabled(false);
    connect(dossier_geo_button_, &QPushButton::clicked, this, &ResearchWorkspaceScreen::fetch_country_events);
    actions->addWidget(dossier_geo_button_);

    dossier_geopolitics_button_ = new QPushButton(tr("OPEN GEOPOLITICS"), dossier_panel_);
    dossier_geopolitics_button_->setObjectName(QStringLiteral("researchSecondary"));
    dossier_geopolitics_button_->setCursor(Qt::PointingHandCursor);
    dossier_geopolitics_button_->setEnabled(false);
    connect(dossier_geopolitics_button_, &QPushButton::clicked, this, [this]() {
        if (active_entity_is_country_ && !active_entity_.isEmpty())
            open_route(QStringLiteral("geopolitics"), QStringLiteral("country:") + active_entity_);
    });
    actions->addWidget(dossier_geopolitics_button_);

    dossier_maritime_button_ = new QPushButton(tr("OPEN MARITIME"), dossier_panel_);
    dossier_maritime_button_->setObjectName(QStringLiteral("researchSecondary"));
    dossier_maritime_button_->setCursor(Qt::PointingHandCursor);
    connect(dossier_maritime_button_, &QPushButton::clicked, this, [this]() {
        open_route(QStringLiteral("maritime"));
    });
    actions->addWidget(dossier_maritime_button_);

    dossier_hdx_button_ = new QPushButton(tr("FETCH HDX DATASETS"), dossier_panel_);
    dossier_hdx_button_->setObjectName(QStringLiteral("researchSecondary"));
    dossier_hdx_button_->setCursor(Qt::PointingHandCursor);
    dossier_hdx_button_->setToolTip(tr("Search the public HDX dataset catalogue. This retrieves dataset metadata, not live incident counts, and does not use Fincept API credits."));
    dossier_hdx_button_->setVisible(false);
    connect(dossier_hdx_button_, &QPushButton::clicked, this, &ResearchWorkspaceScreen::fetch_country_hdx);
    actions->addWidget(dossier_hdx_button_);

    dossier_public_data_button_ = new QPushButton(tr("FETCH MACRO + TRADE"), dossier_panel_);
    dossier_public_data_button_->setObjectName(QStringLiteral("researchSecondary"));
    dossier_public_data_button_->setCursor(Qt::PointingHandCursor);
    dossier_public_data_button_->setToolTip(tr("Fetches a World Bank country snapshot and UN Comtrade partner flows. Uses public endpoints; Comtrade preview is limited to 500 records per call without a subscription key."));
    dossier_public_data_button_->setVisible(false);
    connect(dossier_public_data_button_, &QPushButton::clicked, this, &ResearchWorkspaceScreen::fetch_country_public_data);
    actions->addWidget(dossier_public_data_button_);

    actions->addStretch(1);
    layout->addLayout(actions);

    dossier_timeline_ = new QTableWidget(0, 5, dossier_panel_);
    dossier_timeline_->setObjectName(QStringLiteral("researchDossierTimeline"));
    dossier_timeline_->setHorizontalHeaderLabels(
        {tr("OBSERVED"), tr("SOURCE"), tr("TYPE"), tr("LOCATION"), tr("EVENT / HEADLINE")});
    dossier_timeline_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    dossier_timeline_->setSelectionBehavior(QAbstractItemView::SelectRows);
    dossier_timeline_->setSelectionMode(QAbstractItemView::SingleSelection);
    dossier_timeline_->setAlternatingRowColors(true);
    dossier_timeline_->setWordWrap(true);
    dossier_timeline_->verticalHeader()->setVisible(false);
    dossier_timeline_->horizontalHeader()->setStretchLastSection(true);
    dossier_timeline_->setColumnWidth(0, 135);
    dossier_timeline_->setColumnWidth(1, 120);
    dossier_timeline_->setColumnWidth(2, 155);
    dossier_timeline_->setColumnWidth(3, 130);
    dossier_timeline_->setMinimumHeight(250);
    dossier_timeline_->setMaximumHeight(390);
    connect(dossier_timeline_, &QTableWidget::cellDoubleClicked,
            this, &ResearchWorkspaceScreen::open_timeline_link);
    layout->addWidget(dossier_timeline_);

    dossier_sources_tabs_ = new QTabWidget(dossier_panel_);
    dossier_sources_tabs_->setObjectName(QStringLiteral("researchDossierSources"));
    dossier_sources_tabs_->setDocumentMode(true);

    dossier_macro_tab_ = new QWidget(dossier_sources_tabs_);
    auto* macro_layout = new QVBoxLayout(dossier_macro_tab_);
    macro_layout->setContentsMargins(6, 6, 6, 6);
    macro_layout->setSpacing(6);
    dossier_macro_status_ = new QLabel(dossier_macro_tab_);
    dossier_macro_status_->setObjectName(QStringLiteral("researchDossierStatus"));
    dossier_macro_status_->setWordWrap(true);
    macro_layout->addWidget(dossier_macro_status_);
    dossier_macro_table_ = new QTableWidget(0, 3, dossier_macro_tab_);
    dossier_macro_table_->setObjectName(QStringLiteral("researchDossierMacroTable"));
    dossier_macro_table_->setHorizontalHeaderLabels({tr("INDICATOR"), tr("LATEST VALUE"), tr("OBSERVED")});
    dossier_macro_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    dossier_macro_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    dossier_macro_table_->setSelectionMode(QAbstractItemView::SingleSelection);
    dossier_macro_table_->verticalHeader()->setVisible(false);
    dossier_macro_table_->horizontalHeader()->setStretchLastSection(true);
    dossier_macro_table_->setColumnWidth(0, 360);
    dossier_macro_table_->setColumnWidth(1, 180);
    dossier_macro_table_->setMinimumHeight(110);
    dossier_macro_table_->setMaximumHeight(220);
    macro_layout->addWidget(dossier_macro_table_);
    dossier_sources_tabs_->addTab(dossier_macro_tab_, tr("MACRO"));

    dossier_trade_tab_ = new QWidget(dossier_sources_tabs_);
    auto* trade_layout = new QVBoxLayout(dossier_trade_tab_);
    trade_layout->setContentsMargins(6, 6, 6, 6);
    trade_layout->setSpacing(6);
    dossier_trade_status_ = new QLabel(dossier_trade_tab_);
    dossier_trade_status_->setObjectName(QStringLiteral("researchDossierStatus"));
    dossier_trade_status_->setWordWrap(true);
    trade_layout->addWidget(dossier_trade_status_);
    dossier_trade_table_ = new QTableWidget(0, 4, dossier_trade_tab_);
    dossier_trade_table_->setObjectName(QStringLiteral("researchDossierTradeTable"));
    dossier_trade_table_->setHorizontalHeaderLabels(
        {tr("FLOW"), tr("PARTNER"), tr("TRADE VALUE (USD)"), tr("PERIOD")});
    dossier_trade_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    dossier_trade_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    dossier_trade_table_->setSelectionMode(QAbstractItemView::SingleSelection);
    dossier_trade_table_->verticalHeader()->setVisible(false);
    dossier_trade_table_->horizontalHeader()->setStretchLastSection(true);
    dossier_trade_table_->setColumnWidth(0, 100);
    dossier_trade_table_->setColumnWidth(1, 280);
    dossier_trade_table_->setColumnWidth(2, 190);
    dossier_trade_table_->setMinimumHeight(110);
    dossier_trade_table_->setMaximumHeight(220);
    trade_layout->addWidget(dossier_trade_table_);
    dossier_sources_tabs_->addTab(dossier_trade_tab_, tr("TRADE PARTNERS"));

    dossier_hdx_tab_ = new QWidget(dossier_sources_tabs_);
    auto* hdx_layout = new QVBoxLayout(dossier_hdx_tab_);
    hdx_layout->setContentsMargins(6, 6, 6, 6);
    hdx_layout->setSpacing(6);
    dossier_hdx_status_ = new QLabel(dossier_hdx_tab_);
    dossier_hdx_status_->setObjectName(QStringLiteral("researchDossierStatus"));
    dossier_hdx_status_->setWordWrap(true);
    hdx_layout->addWidget(dossier_hdx_status_);
    dossier_hdx_table_ = new QTableWidget(0, 4, dossier_hdx_tab_);
    dossier_hdx_table_->setObjectName(QStringLiteral("researchDossierHdxTable"));
    dossier_hdx_table_->setHorizontalHeaderLabels(
        {tr("DATASET DATE"), tr("PUBLISHER"), tr("RESOURCES"), tr("HDX DATASET")});
    dossier_hdx_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    dossier_hdx_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    dossier_hdx_table_->setSelectionMode(QAbstractItemView::SingleSelection);
    dossier_hdx_table_->setWordWrap(true);
    dossier_hdx_table_->verticalHeader()->setVisible(false);
    dossier_hdx_table_->horizontalHeader()->setStretchLastSection(true);
    dossier_hdx_table_->setColumnWidth(0, 160);
    dossier_hdx_table_->setColumnWidth(1, 180);
    dossier_hdx_table_->setColumnWidth(2, 90);
    dossier_hdx_table_->setMinimumHeight(110);
    dossier_hdx_table_->setMaximumHeight(220);
    connect(dossier_hdx_table_, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        if (!dossier_hdx_table_)
            return;
        const auto* item = dossier_hdx_table_->item(row, 3);
        const QString url = item ? item->data(Qt::UserRole).toString() : QString();
        if (!url.isEmpty())
            QDesktopServices::openUrl(QUrl(url));
    });
    hdx_layout->addWidget(dossier_hdx_table_);
    dossier_sources_tabs_->addTab(dossier_hdx_tab_, tr("HDX DATASETS"));
    dossier_sources_tabs_->hide();
    layout->addWidget(dossier_sources_tabs_);

    dossier_panel_->hide();
    page_layout->addWidget(dossier_panel_);
}

void ResearchWorkspaceScreen::build_monitoring_panel(QVBoxLayout* page_layout) {
    auto* panel = new QFrame(this);
    panel->setObjectName(QStringLiteral("researchPanel"));
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(8);

    auto* title = new QLabel(tr("AUTOMATED RESEARCH MONITORS"), panel);
    title->setObjectName(QStringLiteral("researchSectionTitle"));
    layout->addWidget(title);

    auto* description = new QLabel(
        tr("Persistent keyword rules scan the RSS feed as it refreshes. New matches appear below and can trigger configured News Alert notifications."),
        panel);
    description->setObjectName(QStringLiteral("researchMuted"));
    description->setWordWrap(true);
    layout->addWidget(description);

    auto* editor = new QHBoxLayout;
    editor->setSpacing(8);
    monitor_label_edit_ = new QLineEdit(panel);
    monitor_label_edit_->setObjectName(QStringLiteral("researchMonitorInput"));
    monitor_label_edit_->setPlaceholderText(tr("Monitor name, e.g. Red Sea shipping"));
    editor->addWidget(monitor_label_edit_, 2);
    monitor_keywords_edit_ = new QLineEdit(panel);
    monitor_keywords_edit_->setObjectName(QStringLiteral("researchMonitorInput"));
    monitor_keywords_edit_->setPlaceholderText(tr("Keywords, comma separated: Bab el-Mandeb, Houthi, Suez"));
    editor->addWidget(monitor_keywords_edit_, 4);
    monitor_add_button_ = new QPushButton(tr("ADD MONITOR"), panel);
    monitor_add_button_->setObjectName(QStringLiteral("researchPrimary"));
    monitor_add_button_->setCursor(Qt::PointingHandCursor);
    connect(monitor_add_button_, &QPushButton::clicked, this, &ResearchWorkspaceScreen::add_monitor);
    editor->addWidget(monitor_add_button_);
    layout->addLayout(editor);

    auto* monitor_actions = new QHBoxLayout;
    monitor_status_ = new QLabel(panel);
    monitor_status_->setObjectName(QStringLiteral("researchMonitorStatus"));
    monitor_status_->setWordWrap(true);
    monitor_actions->addWidget(monitor_status_, 1);
    monitor_refresh_button_ = new QPushButton(tr("REFRESH NEWS NOW"), panel);
    monitor_refresh_button_->setObjectName(QStringLiteral("researchSecondary"));
    monitor_refresh_button_->setCursor(Qt::PointingHandCursor);
    connect(monitor_refresh_button_, &QPushButton::clicked, this, [this]() {
        if (!active_entity_.isEmpty())
            refresh_dossier_news(true);
        else
            refresh_monitoring();
    });
    monitor_actions->addWidget(monitor_refresh_button_);
    layout->addLayout(monitor_actions);

    monitor_table_ = new QTableWidget(0, 4, panel);
    monitor_table_->setObjectName(QStringLiteral("researchMonitorTable"));
    monitor_table_->setHorizontalHeaderLabels({tr("STATE"), tr("MONITOR"), tr("MATCH TERMS"), tr("ACTION")});
    monitor_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    monitor_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    monitor_table_->setSelectionMode(QAbstractItemView::SingleSelection);
    monitor_table_->verticalHeader()->setVisible(false);
    monitor_table_->horizontalHeader()->setStretchLastSection(true);
    monitor_table_->setColumnWidth(0, 72);
    monitor_table_->setColumnWidth(1, 180);
    monitor_table_->setColumnWidth(2, 460);
    monitor_table_->setMinimumHeight(100);
    monitor_table_->setMaximumHeight(190);
    layout->addWidget(monitor_table_);

    auto* alerts_title = new QLabel(tr("LATEST MATCHES"), panel);
    alerts_title->setObjectName(QStringLiteral("researchSectionTitle"));
    layout->addWidget(alerts_title);
    monitor_alert_table_ = new QTableWidget(0, 4, panel);
    monitor_alert_table_->setObjectName(QStringLiteral("researchMonitorAlerts"));
    monitor_alert_table_->setHorizontalHeaderLabels({tr("DETECTED"), tr("MONITOR"), tr("MATCHING STORY"), tr("SOURCE")});
    monitor_alert_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    monitor_alert_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    monitor_alert_table_->setSelectionMode(QAbstractItemView::SingleSelection);
    monitor_alert_table_->verticalHeader()->setVisible(false);
    monitor_alert_table_->horizontalHeader()->setStretchLastSection(true);
    monitor_alert_table_->setColumnWidth(0, 135);
    monitor_alert_table_->setColumnWidth(1, 150);
    monitor_alert_table_->setColumnWidth(2, 480);
    monitor_alert_table_->setMinimumHeight(150);
    monitor_alert_table_->setMaximumHeight(260);
    connect(monitor_alert_table_, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        if (!monitor_alert_table_)
            return;
        const QString url = monitor_alert_table_->item(row, 0)
                                ? monitor_alert_table_->item(row, 0)->data(Qt::UserRole).toString()
                                : QString();
        if (!url.isEmpty())
            QDesktopServices::openUrl(QUrl(url));
    });
    layout->addWidget(monitor_alert_table_);

    auto* saved_queries_title = new QLabel(tr("SAVED RESEARCH QUESTIONS"), panel);
    saved_queries_title->setObjectName(QStringLiteral("researchSectionTitle"));
    layout->addWidget(saved_queries_title);
    auto* saved_queries_help = new QLabel(
        tr("Keep reusable prompts here. DRAFT opens AI Chat for review; it never sends automatically."),
        panel);
    saved_queries_help->setObjectName(QStringLiteral("researchMuted"));
    saved_queries_help->setWordWrap(true);
    layout->addWidget(saved_queries_help);
    saved_queries_table_ = new QTableWidget(0, 2, panel);
    saved_queries_table_->setObjectName(QStringLiteral("researchSavedQueries"));
    saved_queries_table_->setHorizontalHeaderLabels({tr("QUESTION"), tr("ACTION")});
    saved_queries_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    saved_queries_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    saved_queries_table_->setSelectionMode(QAbstractItemView::SingleSelection);
    saved_queries_table_->verticalHeader()->setVisible(false);
    saved_queries_table_->horizontalHeader()->setStretchLastSection(true);
    saved_queries_table_->setColumnWidth(0, 650);
    saved_queries_table_->setMinimumHeight(90);
    saved_queries_table_->setMaximumHeight(180);
    layout->addWidget(saved_queries_table_);

    monitor_timer_ = new QTimer(this);
    monitor_timer_->setInterval(10 * 60 * 1000);
    connect(monitor_timer_, &QTimer::timeout, this, &ResearchWorkspaceScreen::refresh_monitoring);

    refresh_monitor_table();
    refresh_saved_queries();
    panel->setObjectName(QStringLiteral("researchPanel"));
    page_layout->addWidget(panel);
}

void ResearchWorkspaceScreen::refresh_dossier_news(bool force) {
    const QString requested_entity = active_entity_;
    if (requested_entity.isEmpty()) {
        if (force)
            refresh_monitoring();
        return;
    }

    const qint64 since = QDateTime::currentSecsSinceEpoch() - 90LL * 86400;
    QPointer<ResearchWorkspaceScreen> self(this);
    services::NewsService::instance().load_recent_from_db(
        since, 1500, [self, requested_entity](bool ok, QVector<services::NewsArticle> articles) {
            if (!self || self->active_entity_ != requested_entity)
                return;
            if (ok)
                self->load_dossier_articles(articles);
            else if (self->dossier_status_)
                self->dossier_status_->setText(tr("Stored news could not be loaded. Refresh the RSS source to retry."));
        });

    services::NewsService::instance().fetch_all_news_progressive(
        force, [self, requested_entity](bool ok, QVector<services::NewsArticle> articles) {
            if (!self)
                return;
            self->process_monitor_articles(articles, true);
            if (self->active_entity_ != requested_entity)
                return;
            if (ok) {
                self->load_dossier_articles(articles);
                if (self->dossier_status_)
                    self->dossier_status_->setText(tr("%1 RSS stories returned. The timeline is filtered to %2.")
                                                        .arg(articles.size())
                                                        .arg(requested_entity));
            } else if (self->dossier_status_) {
                self->dossier_status_->setText(tr("RSS refresh failed. Previously stored stories remain available."));
            }
        });
}

void ResearchWorkspaceScreen::load_dossier_articles(const QVector<services::NewsArticle>& articles) {
    if (active_entity_.isEmpty())
        return;

    timeline_items_.erase(
        std::remove_if(timeline_items_.begin(), timeline_items_.end(),
                       [](const TimelineItem& item) { return item.category.startsWith(QLatin1String("NEWS /")); }),
        timeline_items_.end());

    const QString entity = active_entity_.trimmed();
    const QString ticker = entity.toUpper();
    const QString ticker_root = ticker.section(QLatin1Char('.'), 0, 0);
    const QString company_name = active_entity_name_.trimmed();
    for (const auto& article : articles) {
        if (article.headline.trimmed().isEmpty())
            continue;
        const QString searchable = article.headline + QLatin1Char(' ') + article.summary + QLatin1Char(' ') +
                                   article.region + QLatin1Char(' ') + article.category;
        bool matched = false;
        if (active_entity_is_country_) {
            matched = article.region.contains(entity, Qt::CaseInsensitive) ||
                      searchable.contains(entity, Qt::CaseInsensitive);
        } else {
            matched = article.tickers.contains(ticker, Qt::CaseInsensitive) ||
                      article.tickers.contains(ticker_root, Qt::CaseInsensitive);
            if (!matched && company_name.size() >= 4)
                matched = searchable.contains(company_name, Qt::CaseInsensitive);
        }
        if (!matched)
            continue;

        TimelineItem item;
        item.id = QStringLiteral("news:") + article.id;
        item.timestamp = article.sort_ts;
        item.source = article.source.isEmpty() ? tr("RSS") : article.source;
        const QString kind = article.event_type.isEmpty() ? article.category : article.event_type;
        item.category = tr("NEWS / %1").arg(kind.isEmpty() ? tr("GENERAL") : kind);
        item.headline = article.headline;
        item.location = article.region;
        item.summary = article.summary;
        item.url = article.link;
        timeline_items_.append(item);
    }
    render_dossier_timeline();
}

void ResearchWorkspaceScreen::fetch_country_events() {
    if (!active_entity_is_country_ || active_entity_.isEmpty() || !dossier_geo_button_)
        return;
    dossier_geo_button_->setEnabled(false);
    dossier_status_->setText(tr("Requesting conflict-monitor events. This request costs up to 3 Fincept credits."));
    active_geo_request_key_ = services::geo::events_request_key(active_entity_, {}, {}, 100, 1, {}, {}, {});
    services::geo::GeopoliticsService::instance().fetch_events(active_entity_, {}, {}, 100, 1);
}

void ResearchWorkspaceScreen::on_geopolitics_events(const services::geo::EventsPage& page) {
    if (!active_entity_is_country_ || page.request_key.isEmpty() || page.request_key != active_geo_request_key_)
        return;

    timeline_items_.erase(
        std::remove_if(timeline_items_.begin(), timeline_items_.end(),
                       [](const TimelineItem& item) { return item.category.startsWith(QLatin1String("GEOPOLITICS /")); }),
        timeline_items_.end());

    for (const auto& event : page.events) {
        TimelineItem item;
        item.id = QStringLiteral("geo:") + (event.url.isEmpty()
                                                ? event.extracted_date + event.title + event.country
                                                : event.url);
        const QDateTime extracted = QDateTime::fromString(event.extracted_date, QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        const QDateTime created = QDateTime::fromString(event.created_at, Qt::ISODate);
        const QDateTime when = extracted.isValid() ? extracted : created;
        item.timestamp = when.isValid() ? when.toSecsSinceEpoch() : 0;
        item.source = event.source;
        item.category = tr("GEOPOLITICS / %1").arg(services::geo::pretty_category(event.event_category));
        item.headline = event.title;
        item.location = QStringList{event.city, event.country}.filter(QRegularExpression(QStringLiteral("\\S+"))).join(QStringLiteral(", "));
        item.summary = event.event_category;
        item.url = event.url;
        timeline_items_.append(item);
    }

    process_monitor_events(page.events);

    dossier_geo_button_->setEnabled(true);
    dossier_status_->setText(tr("%1 geopolitics events returned (page %2 of %3). Credits used: %4; balance reported: %5.")
                                  .arg(page.events.size())
                                  .arg(page.current_page)
                                  .arg(page.total_pages)
                                  .arg(page.credits_used, 0, 'f', 2)
                                  .arg(page.remaining_credits < 0 ? tr("not supplied")
                                                                 : QString::number(page.remaining_credits, 'f', 2)));
    render_dossier_timeline();
}

void ResearchWorkspaceScreen::render_dossier_timeline() {
    if (!dossier_timeline_)
        return;
    std::stable_sort(timeline_items_.begin(), timeline_items_.end(),
                     [](const TimelineItem& a, const TimelineItem& b) {
                         return a.timestamp > b.timestamp;
                     });
    dossier_timeline_->setRowCount(0);
    for (const auto& item : timeline_items_) {
        const int row = dossier_timeline_->rowCount();
        dossier_timeline_->insertRow(row);
        const QString observed = item.timestamp > 0
                                     ? QDateTime::fromSecsSinceEpoch(item.timestamp).toLocalTime()
                                           .toString(QStringLiteral("dd MMM yyyy HH:mm"))
                                     : tr("Undated");
        auto* time = new QTableWidgetItem(observed);
        time->setData(Qt::UserRole, item.url);
        time->setToolTip(item.summary);
        dossier_timeline_->setItem(row, 0, time);
        dossier_timeline_->setItem(row, 1, new QTableWidgetItem(item.source));
        dossier_timeline_->setItem(row, 2, new QTableWidgetItem(item.category));
        dossier_timeline_->setItem(row, 3, new QTableWidgetItem(item.location));
        auto* headline = new QTableWidgetItem(item.headline);
        headline->setToolTip(item.summary);
        dossier_timeline_->setItem(row, 4, headline);
    }
    dossier_timeline_->resizeRowsToContents();
}

void ResearchWorkspaceScreen::open_timeline_link(int row, int) {
    if (!dossier_timeline_)
        return;
    const auto* item = dossier_timeline_->item(row, 0);
    const QString url = item ? item->data(Qt::UserRole).toString() : QString();
    if (!url.isEmpty())
        QDesktopServices::openUrl(QUrl(url));
}

void ResearchWorkspaceScreen::save_current_query() {
    const QString query = prompt_edit_ ? prompt_edit_->toPlainText().trimmed() : QString();
    if (query.isEmpty()) {
        if (monitor_status_)
            monitor_status_->setText(tr("Enter a research question before saving it."));
        return;
    }
    if (query.size() > 5000) {
        if (monitor_status_)
            monitor_status_->setText(tr("Saved research questions are limited to 5,000 characters."));
        return;
    }
    if (!saved_queries_storage_ready_) {
        if (monitor_status_)
            monitor_status_->setText(tr("Saved query storage is unavailable. Existing settings were not overwritten."));
        return;
    }
    for (const QString& saved : saved_research_queries_) {
        if (saved.compare(query, Qt::CaseInsensitive) == 0) {
            if (monitor_status_)
                monitor_status_->setText(tr("That research question is already saved."));
            return;
        }
    }

    saved_research_queries_.append(query);
    while (saved_research_queries_.size() > 25)
        saved_research_queries_.removeFirst();
    persist_saved_queries();
    refresh_saved_queries();
    if (monitor_status_)
        monitor_status_->setText(tr("Research question saved locally."));
}

void ResearchWorkspaceScreen::persist_saved_queries() {
    if (!saved_queries_storage_ready_)
        return;
    QJsonArray values;
    for (const QString& query : saved_research_queries_)
        values.append(query);
    const auto saved = SettingsRepository::instance().set(
        QStringLiteral("research_workspace.saved_queries"),
        QString::fromUtf8(QJsonDocument(values).toJson(QJsonDocument::Compact)),
        QStringLiteral("research"));
    if (saved.is_err()) {
        saved_queries_storage_ready_ = false;
        if (monitor_status_)
            monitor_status_->setText(tr("Could not save research questions. Further writes were paused to protect existing settings."));
    }
}

void ResearchWorkspaceScreen::refresh_saved_queries() {
    if (!saved_queries_table_)
        return;
    saved_queries_table_->setRowCount(0);
    for (const QString& query : saved_research_queries_) {
        const int row = saved_queries_table_->rowCount();
        saved_queries_table_->insertRow(row);
        auto* item = new QTableWidgetItem(query.size() > 180 ? query.left(177) + QStringLiteral("…") : query);
        item->setToolTip(query);
        saved_queries_table_->setItem(row, 0, item);

        auto* actions = new QWidget(saved_queries_table_);
        auto* action_layout = new QHBoxLayout(actions);
        action_layout->setContentsMargins(3, 2, 3, 2);
        action_layout->setSpacing(5);
        auto* draft = new QPushButton(tr("DRAFT"), actions);
        draft->setObjectName(QStringLiteral("researchSecondary"));
        draft->setCursor(Qt::PointingHandCursor);
        connect(draft, &QPushButton::clicked, this, [this, query]() { run_saved_query(query); });
        action_layout->addWidget(draft);

        auto* remove = new QPushButton(tr("REMOVE"), actions);
        remove->setObjectName(QStringLiteral("researchSecondary"));
        remove->setCursor(Qt::PointingHandCursor);
        connect(remove, &QPushButton::clicked, this, [this, query]() { delete_saved_query(query); });
        action_layout->addWidget(remove);
        saved_queries_table_->setCellWidget(row, 1, actions);
    }
    saved_queries_table_->resizeRowsToContents();
}

void ResearchWorkspaceScreen::run_saved_query(const QString& query) {
    if (!prompt_edit_ || query.trimmed().isEmpty())
        return;
    prompt_edit_->setPlainText(query);
    if (workspace_tabs_)
        workspace_tabs_->setCurrentIndex(0);
    draft_in_ai_chat(); // Opens an editable AI Chat draft; it never presses SEND.
}

void ResearchWorkspaceScreen::delete_saved_query(const QString& query) {
    saved_research_queries_.removeAll(query);
    persist_saved_queries();
    refresh_saved_queries();
}

void ResearchWorkspaceScreen::refresh_monitor_table() {
    if (!monitor_table_)
        return;
    const auto monitors = services::NewsMonitorService::instance().get_monitors();
    monitor_table_->setRowCount(0);
    for (const auto& monitor : monitors) {
        const int row = monitor_table_->rowCount();
        monitor_table_->insertRow(row);

        auto* state = new QPushButton(monitor.enabled ? tr("ON") : tr("OFF"), monitor_table_);
        state->setCursor(Qt::PointingHandCursor);
        state->setProperty("monitorId", monitor.id);
        state->setStyleSheet(monitor.enabled
                                 ? QStringLiteral("QPushButton{color:#16a34a;border:1px solid #16a34a;padding:4px 7px;}")
                                 : QStringLiteral("QPushButton{color:#9ca3af;border:1px solid #6b7280;padding:4px 7px;}"));
        connect(state, &QPushButton::clicked, this, [this, id = monitor.id]() { toggle_monitor(id); });
        monitor_table_->setCellWidget(row, 0, state);
        monitor_table_->setItem(row, 1, new QTableWidgetItem(monitor.label));
        monitor_table_->setItem(row, 2, new QTableWidgetItem(monitor.keywords.join(QStringLiteral(", "))));

        auto* remove = new QPushButton(tr("DELETE"), monitor_table_);
        remove->setCursor(Qt::PointingHandCursor);
        connect(remove, &QPushButton::clicked, this, [this, id = monitor.id]() { delete_monitor(id); });
        monitor_table_->setCellWidget(row, 3, remove);
    }
    refresh_monitor_timer();
}

void ResearchWorkspaceScreen::add_monitor() {
    const QString label = monitor_label_edit_ ? monitor_label_edit_->text().trimmed() : QString();
    const QString raw_keywords = monitor_keywords_edit_ ? monitor_keywords_edit_->text() : QString();
    QStringList keywords = raw_keywords.split(QRegularExpression(QStringLiteral("[,;]")), Qt::SkipEmptyParts);
    for (auto& keyword : keywords)
        keyword = keyword.trimmed();
    keywords.removeAll(QString());
    keywords.removeDuplicates();
    if (label.isEmpty() || keywords.isEmpty()) {
        if (monitor_status_)
            monitor_status_->setText(tr("Enter a monitor name and at least one keyword."));
        return;
    }

    services::NewsMonitorService::instance().add_monitor(label, keywords);
    // Seed matches from the already-loaded news set without sending historical alerts.
    process_monitor_articles(latest_monitor_articles_, false);
    monitor_label_edit_->clear();
    monitor_keywords_edit_->clear();
    refresh_monitor_table();
    if (monitor_status_)
        monitor_status_->setText(tr("Monitor saved. New RSS matches will be checked on refresh."));
}

void ResearchWorkspaceScreen::toggle_monitor(const QString& id) {
    services::NewsMonitorService::instance().toggle_monitor(id);
    process_monitor_articles(latest_monitor_articles_, false);
    refresh_monitor_table();
}

void ResearchWorkspaceScreen::delete_monitor(const QString& id) {
    services::NewsMonitorService::instance().delete_monitor(id);
    refresh_monitor_table();
    if (monitor_status_)
        monitor_status_->setText(tr("Monitor deleted."));
}

void ResearchWorkspaceScreen::refresh_monitor_timer() {
    if (!monitor_timer_)
        return;
    bool enabled = false;
    for (const auto& monitor : services::NewsMonitorService::instance().get_monitors())
        enabled = enabled || (monitor.enabled && !monitor.keywords.isEmpty());
    if (enabled && monitor_bootstrapped_) {
        if (!monitor_timer_->isActive())
            monitor_timer_->start();
    } else {
        monitor_timer_->stop();
    }
    if (monitor_status_) {
        monitor_status_->setText(enabled
                                      ? tr("Monitoring active while the app is running. RSS refresh interval: 10 minutes. External News Alert delivery follows Settings.")
                                      : tr("No enabled monitors. Add a keyword rule to begin monitoring."));
    }
}

void ResearchWorkspaceScreen::refresh_monitoring() {
    bool enabled = false;
    for (const auto& monitor : services::NewsMonitorService::instance().get_monitors())
        enabled = enabled || (monitor.enabled && !monitor.keywords.isEmpty());
    if (!enabled)
        return;

    QPointer<ResearchWorkspaceScreen> self(this);
    services::NewsService::instance().fetch_all_news_progressive(
        true, [self](bool ok, QVector<services::NewsArticle> articles) {
            if (!self)
                return;
            if (ok)
                self->process_monitor_articles(articles, true);
            else if (self->monitor_status_)
                self->monitor_status_->setText(tr("News refresh failed; monitoring will retry on the next interval."));
        });
}

void ResearchWorkspaceScreen::process_monitor_articles(const QVector<services::NewsArticle>& articles,
                                                       bool allow_notifications) {
    latest_monitor_articles_ = articles;
    const auto monitors = services::NewsMonitorService::instance().get_monitors();
    const auto matches = services::NewsMonitorService::instance().scan_monitors(monitors, articles);
    bool changed = false;
    for (const auto& monitor : monitors) {
        const auto found = matches.value(monitor.id);
        for (const auto& article : found) {
            if (article.id.isEmpty())
                continue;
            const QString key = monitor.id + QLatin1Char('|') + article.id;
            if (alerted_keys_.contains(key))
                continue;
            alerted_keys_.insert(key);
            alerted_key_order_.append(key);
            changed = true;
            add_monitor_alert(monitor, article);

            if (allow_notifications && monitor_bootstrapped_) {
                notifications::NotificationRequest request;
                request.title = tr("Research monitor: %1").arg(monitor.label);
                request.message = article.headline + (article.source.isEmpty() ? QString() : tr(" — %1").arg(article.source));
                request.level = article.impact == services::Impact::HIGH ? notifications::NotifLevel::Alert
                                                                         : notifications::NotifLevel::Info;
                request.trigger = notifications::NotifTrigger::NewsAlert;
                notifications::NotificationService::instance().send(request);
            }
        }
    }
    if (changed) {
        while (alerted_key_order_.size() > 2000) {
            const QString oldest = alerted_key_order_.takeFirst();
            alerted_keys_.remove(oldest);
        }
        persist_alert_keys();
    }
}

void ResearchWorkspaceScreen::process_monitor_events(
    const QVector<services::geo::NewsEvent>& events) {
    if (events.isEmpty())
        return;

    QVector<services::NewsArticle> articles;
    articles.reserve(events.size());
    for (const auto& event : events) {
        services::NewsArticle article;
        const QString identity = event.url.isEmpty()
                                     ? event.extracted_date + QLatin1Char('|') + event.title +
                                           QLatin1Char('|') + event.country
                                     : event.url;
        article.id = QStringLiteral("geo-event:") + identity;
        article.headline = event.title;
        article.summary = services::geo::pretty_category(event.event_category);
        article.category = article.summary;
        article.source = event.source;
        article.region = QStringList{event.city, event.country}
                             .filter(QRegularExpression(QStringLiteral("\\S+")))
                             .join(QStringLiteral(", "));
        article.link = event.url;
        article.time = event.extracted_date;

        const QDateTime extracted =
            QDateTime::fromString(event.extracted_date, QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        const QDateTime created = QDateTime::fromString(event.created_at, Qt::ISODate);
        const QDateTime when = extracted.isValid() ? extracted : created;
        article.sort_ts = when.isValid() ? when.toSecsSinceEpoch() : 0;
        // The conflict feed does not expose the same calibrated market-impact
        // score as RSS, so retain the NewsArticle default rather than inventing one.
        articles.append(article);
    }

    const auto monitors = services::NewsMonitorService::instance().get_monitors();
    const auto matches = services::NewsMonitorService::instance().scan_monitors(monitors, articles);
    bool changed = false;
    int match_count = 0;
    for (const auto& monitor : monitors) {
        for (const auto& article : matches.value(monitor.id)) {
            if (article.id.isEmpty())
                continue;
            const QString key = monitor.id + QLatin1Char('|') + article.id;
            if (alerted_keys_.contains(key))
                continue;
            alerted_keys_.insert(key);
            alerted_key_order_.append(key);
            changed = true;
            ++match_count;
            add_monitor_alert(monitor, article);
        }
    }

    if (changed) {
        while (alerted_key_order_.size() > 2000) {
            const QString oldest = alerted_key_order_.takeFirst();
            alerted_keys_.remove(oldest);
        }
        persist_alert_keys();
    }
    if (match_count > 0 && monitor_status_) {
        monitor_status_->setText(
            tr("%1 new geopolitics matches added from the manually fetched event feed. "
               "These matches do not trigger push notifications.")
                .arg(match_count));
    }
}

void ResearchWorkspaceScreen::add_monitor_alert(const services::NewsMonitor& monitor,
                                                 const services::NewsArticle& article) {
    if (!monitor_alert_table_)
        return;
    const int row = 0;
    monitor_alert_table_->insertRow(row);
    const QString observed = article.sort_ts > 0
                                 ? QDateTime::fromSecsSinceEpoch(article.sort_ts).toLocalTime()
                                       .toString(QStringLiteral("dd MMM HH:mm"))
                                 : tr("Undated");
    auto* time = new QTableWidgetItem(observed);
    time->setData(Qt::UserRole, article.link);
    time->setToolTip(article.summary);
    monitor_alert_table_->setItem(row, 0, time);
    monitor_alert_table_->setItem(row, 1, new QTableWidgetItem(monitor.label));
    auto* headline = new QTableWidgetItem(article.headline);
    headline->setToolTip(article.summary);
    monitor_alert_table_->setItem(row, 2, headline);
    monitor_alert_table_->setItem(row, 3, new QTableWidgetItem(article.source));
    if (monitor_alert_table_->rowCount() > 100)
        monitor_alert_table_->removeRow(monitor_alert_table_->rowCount() - 1);
    monitor_alert_table_->resizeRowsToContents();
}

void ResearchWorkspaceScreen::render_monitor_alerts() {
    // Alerts are added as new matches arrive; keeping the widget bounded avoids
    // an ever-growing table during long-running monitoring sessions.
}

void ResearchWorkspaceScreen::persist_alert_keys() {
    QJsonArray values;
    for (const auto& key : alerted_key_order_)
        values.append(key);
    const QString json = QString::fromUtf8(QJsonDocument(values).toJson(QJsonDocument::Compact));
    auto saved = SettingsRepository::instance().set(QStringLiteral("research_workspace.alerted_keys"),
                                                     json, QStringLiteral("research_workspace"));
    if (saved.is_err())
        LOG_WARN("ResearchWorkspace", "Could not persist research alert deduplication keys.");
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
    active_entity_ = company_requested_symbol_;
    active_entity_name_ = company_requested_symbol_;
    active_entity_is_country_ = false;
    active_geo_request_key_.clear();
    active_hdx_context_.clear();
    ++hdx_request_serial_;
    clear_country_public_data();
    if (dossier_public_data_button_)
        dossier_public_data_button_->setVisible(false);
    if (dossier_hdx_button_)
        dossier_hdx_button_->setVisible(false);
    if (dossier_hdx_status_)
        dossier_hdx_status_->hide();
    if (dossier_hdx_table_) {
        dossier_hdx_table_->setRowCount(0);
        dossier_hdx_table_->hide();
    }
    timeline_items_.clear();
    dossier_panel_->show();
    dossier_title_->setText(tr("COMPANY DOSSIER  /  %1").arg(company_requested_symbol_));
    dossier_status_->setText(tr("Loading the company snapshot and matching recent RSS coverage."));
    dossier_geo_button_->setEnabled(false);
    dossier_geo_button_->setVisible(false);
    dossier_geopolitics_button_->setEnabled(false);
    render_dossier_timeline();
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
            active_entity_name_ = display_name;
            dossier_title_->setText(tr("COMPANY DOSSIER  /  %1").arg(display_name));
            load_dossier_articles(latest_monitor_articles_);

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
    refresh_dossier_news(false);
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

void ResearchWorkspaceScreen::clear_country_public_data() {
    active_public_data_context_.clear();
    country_list_request_id_.clear();
    worldbank_macro_request_id_.clear();
    comtrade_exports_request_id_.clear();
    comtrade_imports_request_id_.clear();
    if (dossier_sources_tabs_)
        dossier_sources_tabs_->hide();
    if (dossier_macro_table_)
        dossier_macro_table_->setRowCount(0);
    if (dossier_trade_table_)
        dossier_trade_table_->setRowCount(0);
    if (dossier_hdx_table_)
        dossier_hdx_table_->setRowCount(0);
    if (dossier_macro_status_)
        dossier_macro_status_->clear();
    if (dossier_trade_status_)
        dossier_trade_status_->clear();
    if (dossier_hdx_status_)
        dossier_hdx_status_->clear();
}

void ResearchWorkspaceScreen::fetch_country_public_data() {
    if (!active_entity_is_country_ || active_entity_.trimmed().isEmpty() || !dossier_public_data_button_)
        return;

    active_public_data_context_ = QStringLiteral("country_data_%1").arg(++country_data_run_serial_);
    country_list_request_id_ = active_public_data_context_ + QStringLiteral("_countries");
    worldbank_macro_request_id_.clear();
    comtrade_exports_request_id_.clear();
    comtrade_imports_request_id_.clear();

    dossier_public_data_button_->setEnabled(false);
    dossier_public_data_button_->setText(tr("RESOLVING COUNTRY…"));
    dossier_sources_tabs_->setCurrentWidget(dossier_macro_tab_);
    dossier_sources_tabs_->show();

    dossier_macro_table_->setRowCount(0);
    dossier_trade_table_->setRowCount(0);
    dossier_macro_status_->setText(tr("Resolving %1 against the World Bank country catalogue…").arg(active_entity_));
    dossier_trade_status_->setText(tr("Trade data will load after a country code is resolved."));
    dossier_hdx_status_->setText(tr("HDX catalogue data has not been requested."));

    // A name-to-ISO lookup is explicit and uses the public World Bank country list.
    // The following snapshot/trade calls are made only after a defensible code match.
    services::EconomicsService::instance().execute(
        QStringLiteral("research_workspace"), QStringLiteral("worldbank_data.py"),
        QStringLiteral("countries"), {}, country_list_request_id_);
}

void ResearchWorkspaceScreen::on_economics_result(
    const QString& request_id, const services::EconomicsResult& result) {
    if (result.source_id != QLatin1String("research_workspace") || active_public_data_context_.isEmpty())
        return;

    const auto error_text = [&result]() {
        if (!result.error.trimmed().isEmpty())
            return result.error;
        const QString script_error = result.data.value(QStringLiteral("error")).toString();
        return script_error.isEmpty() ? QObject::tr("The source returned no usable data.") : script_error;
    };

    if (request_id == country_list_request_id_) {
        if (!result.success) {
            dossier_macro_status_->setText(tr("World Bank country lookup failed: %1").arg(error_text()));
            dossier_public_data_button_->setEnabled(true);
            dossier_public_data_button_->setText(tr("RETRY MACRO + TRADE"));
            return;
        }

        const QJsonArray countries = result.data.value(QStringLiteral("data")).toArray();
        auto country_key = [](QString value) {
            value = value.toCaseFolded();
            value.remove(QRegularExpression(QStringLiteral("[^a-z0-9]")));
            return value;
        };

        QString wanted = country_key(active_entity_);
        static const QHash<QString, QString> aliases = {
            {QStringLiteral("us"), QStringLiteral("unitedstates")},
            {QStringLiteral("usa"), QStringLiteral("unitedstates")},
            {QStringLiteral("uk"), QStringLiteral("unitedkingdom")},
            {QStringLiteral("gb"), QStringLiteral("unitedkingdom")},
            {QStringLiteral("uae"), QStringLiteral("unitedarabemirates")},
            {QStringLiteral("russia"), QStringLiteral("russianfederation")},
            {QStringLiteral("southkorea"), QStringLiteral("korearep")},
            {QStringLiteral("koreasouth"), QStringLiteral("korearep")},
            {QStringLiteral("vietnam"), QStringLiteral("vietnam")},
            {QStringLiteral("iran"), QStringLiteral("iranislamicrep")},
            {QStringLiteral("syria"), QStringLiteral("syrianarabrepublic")},
            {QStringLiteral("laos"), QStringLiteral("laopdr")}
        };
        wanted = aliases.value(wanted, wanted);

        QString iso2;
        QString iso3;
        QString matched_name;
        for (const auto& value : countries) {
            const QJsonObject country = value.toObject();
            const QString name = country.value(QStringLiteral("name")).toString();
            const QString code2 = country.value(QStringLiteral("iso2Code")).toString();
            const QString code3 = country.value(QStringLiteral("id")).toString();
            const QString code2_key = country_key(code2);
            const QString code3_key = country_key(code3);
            if (country_key(name) == wanted || (!wanted.isEmpty() && wanted == code2_key) ||
                (!wanted.isEmpty() && wanted == code3_key)) {
                iso2 = code2;
                iso3 = code3;
                matched_name = name;
                break;
            }
        }

        if (iso2.isEmpty()) {
            dossier_macro_status_->setText(
                tr("Could not match “%1” to a World Bank country. Use the official World Bank country name or a two/three-letter country code.")
                    .arg(active_entity_));
            dossier_public_data_button_->setEnabled(true);
            dossier_public_data_button_->setText(tr("RETRY MACRO + TRADE"));
            dossier_sources_tabs_->setCurrentWidget(dossier_macro_tab_);
            return;
        }

        dossier_public_data_button_->setEnabled(true);
        dossier_public_data_button_->setText(tr("REFRESH MACRO + TRADE"));
        dossier_macro_status_->setText(tr("Loading World Bank indicators for %1…").arg(matched_name));
        dossier_trade_status_->setText(tr("Loading UN Comtrade partner flows for %1…").arg(matched_name));

        worldbank_macro_request_id_ = active_public_data_context_ + QStringLiteral("_worldbank");
        services::EconomicsService::instance().execute(
            QStringLiteral("research_workspace"), QStringLiteral("worldbank_data.py"),
            QStringLiteral("economic_snapshot"), {iso2}, worldbank_macro_request_id_);

        const int trade_year = QDate::currentDate().year() - 2;
        if (iso3.isEmpty()) {
            dossier_trade_status_->setText(tr("World Bank did not provide an ISO-3 code; the UN Comtrade query was skipped."));
            return;
        }

        comtrade_exports_request_id_ = active_public_data_context_ + QStringLiteral("_comtrade_exports");
        comtrade_imports_request_id_ = active_public_data_context_ + QStringLiteral("_comtrade_imports");
        services::EconomicsService::instance().execute(
            QStringLiteral("research_workspace"), QStringLiteral("un_comtrade_data.py"),
            QStringLiteral("top_partners"), {iso3, QString::number(trade_year), QStringLiteral("X")},
            comtrade_exports_request_id_);
        services::EconomicsService::instance().execute(
            QStringLiteral("research_workspace"), QStringLiteral("un_comtrade_data.py"),
            QStringLiteral("top_partners"), {iso3, QString::number(trade_year), QStringLiteral("M")},
            comtrade_imports_request_id_);
        return;
    }

    if (request_id == worldbank_macro_request_id_) {
        const QJsonValue script_error = result.data.value(QStringLiteral("error"));
        if (!result.success || (!script_error.isNull() && !script_error.isUndefined() &&
                                !script_error.toString().isEmpty())) {
            dossier_macro_status_->setText(tr("World Bank snapshot unavailable: %1").arg(error_text()));
            return;
        }

        const QJsonObject data = result.data.value(QStringLiteral("data")).toObject();
        dossier_macro_table_->setRowCount(0);
        for (auto it = data.constBegin(); it != data.constEnd(); ++it) {
            const QJsonObject item = it.value().toObject();
            const QJsonValue raw_value = item.value(QStringLiteral("value"));
            if (raw_value.isNull() || raw_value.isUndefined())
                continue;
            QString shown_value;
            if (raw_value.isDouble())
                shown_value = QLocale().toString(raw_value.toDouble(), 'f', 2);
            else
                shown_value = raw_value.toString();
            const QString unit = item.value(QStringLiteral("unit")).toString();
            if (!unit.isEmpty())
                shown_value += QStringLiteral(" ") + unit;

            const int row = dossier_macro_table_->rowCount();
            dossier_macro_table_->insertRow(row);
            dossier_macro_table_->setItem(row, 0, new QTableWidgetItem(
                item.value(QStringLiteral("name")).toString(it.key())));
            dossier_macro_table_->setItem(row, 1, new QTableWidgetItem(shown_value));
            dossier_macro_table_->setItem(row, 2, new QTableWidgetItem(
                item.value(QStringLiteral("date")).toString(tr("Undated"))));
        }

        const QString last_updated = result.data.value(QStringLiteral("metadata")).toObject()
                                         .value(QStringLiteral("last_updated")).toString();
        QString status = dossier_macro_table_->rowCount() == 0
                             ? tr("No recent indicator values were returned by World Bank.")
                             : tr("%1 World Bank indicators returned. Each row keeps its own observation year.")
                                   .arg(dossier_macro_table_->rowCount());
        if (!last_updated.isEmpty())
            status += tr(" Retrieved: %1.").arg(last_updated);
        if (result.from_cache)
            status += tr(" Cached response.");
        dossier_macro_status_->setText(status);
        dossier_macro_table_->resizeRowsToContents();
        return;
    }

    if (request_id == comtrade_exports_request_id_ || request_id == comtrade_imports_request_id_) {
        const QString flow = request_id == comtrade_exports_request_id_ ? tr("Exports") : tr("Imports");
        if (!result.success || !result.data.value(QStringLiteral("success")).toBool()) {
            const QString error = result.data.value(QStringLiteral("error")).toString();
            dossier_trade_status_->setText(tr("%1 query unavailable: %2")
                                                .arg(flow, error.isEmpty() ? error_text() : error));
            return;
        }

        QJsonArray rows = result.data.value(QStringLiteral("data")).toArray();
        QVector<QJsonObject> records;
        records.reserve(rows.size());
        for (const auto& value : rows)
            records.append(value.toObject());
        std::stable_sort(records.begin(), records.end(), [](const QJsonObject& a, const QJsonObject& b) {
            return a.value(QStringLiteral("primaryValue")).toDouble() >
                   b.value(QStringLiteral("primaryValue")).toDouble();
        });

        for (int i = 0; i < std::min(20, static_cast<int>(records.size())); ++i) {
            const QJsonObject record = records.at(i);
            const int row = dossier_trade_table_->rowCount();
            dossier_trade_table_->insertRow(row);
            dossier_trade_table_->setItem(row, 0, new QTableWidgetItem(
                record.value(QStringLiteral("flowDesc")).toString(flow)));
            dossier_trade_table_->setItem(row, 1, new QTableWidgetItem(
                record.value(QStringLiteral("partnerDesc")).toString(
                    record.value(QStringLiteral("partnerCode")).toVariant().toString())));
            dossier_trade_table_->setItem(row, 2, new QTableWidgetItem(
                research_amount(record.value(QStringLiteral("primaryValue")).toDouble(),
                                QStringLiteral("USD"), true)));
            dossier_trade_table_->setItem(row, 3, new QTableWidgetItem(
                record.value(QStringLiteral("period")).toString()));
        }

        const QString year = result.data.value(QStringLiteral("year")).toString();
        const QString note = records.isEmpty()
                                 ? tr("%1: no trade records returned for this period.").arg(flow)
                                 : tr("%1: %2 partner records returned for %3; showing the largest 20 by reported trade value.")
                                       .arg(flow).arg(records.size()).arg(year);
        const QString cap = tr("UN Comtrade unauthenticated preview is capped at 500 records per call; this is not a complete exposure model.");
        dossier_trade_status_->setText(note + QStringLiteral(" ") + cap +
                                        (result.from_cache ? tr(" Cached response.") : QString()));
        dossier_trade_table_->resizeRowsToContents();
        dossier_sources_tabs_->setCurrentWidget(dossier_trade_tab_);
    }
}

void ResearchWorkspaceScreen::open_country() {
    const QString country = country_edit_ ? country_edit_->text().trimmed() : QString();
    if (country.isEmpty() || !dossier_panel_)
        return;

    // Invalidate any company snapshot that is still in flight. Its callback
    // must not overwrite the country dossier or re-enable the wrong controls.
    ++company_request_serial_;
    if (company_fetch_button_) {
        company_fetch_button_->setEnabled(true);
        company_fetch_button_->setText(tr("FETCH SNAPSHOT"));
    }
    active_entity_ = country;
    active_entity_name_ = country;
    active_entity_is_country_ = true;
    active_geo_request_key_.clear();
    active_hdx_context_.clear();
    ++hdx_request_serial_;
    clear_country_public_data();
    if (dossier_public_data_button_) {
        dossier_public_data_button_->setVisible(true);
        dossier_public_data_button_->setEnabled(true);
        dossier_public_data_button_->setText(tr("FETCH MACRO + TRADE"));
    }
    if (dossier_hdx_button_) {
        dossier_hdx_button_->setVisible(true);
        dossier_hdx_button_->setEnabled(true);
        dossier_hdx_button_->setText(tr("FETCH HDX DATASETS"));
    }
    if (dossier_hdx_status_)
        dossier_hdx_status_->hide();
    if (dossier_hdx_table_) {
        dossier_hdx_table_->setRowCount(0);
        dossier_hdx_table_->hide();
    }
    timeline_items_.clear();
    company_snapshot_panel_->hide();
    dossier_panel_->show();
    dossier_title_->setText(tr("COUNTRY DOSSIER  /  %1").arg(country.toUpper()));
    dossier_status_->setText(tr("RSS and HDX metadata are public. Geopolitics conflict events are a separate 3-credit request."));
    dossier_geo_button_->setEnabled(true);
    dossier_geo_button_->setVisible(true);
    dossier_geopolitics_button_->setEnabled(true);
    render_dossier_timeline();
    refresh_dossier_news(false);
}

void ResearchWorkspaceScreen::fetch_country_hdx() {
    if (!active_entity_is_country_ || active_entity_.trimmed().isEmpty() || !dossier_hdx_button_)
        return;

    active_hdx_context_ = QStringLiteral("research_country_%1").arg(++hdx_request_serial_);
    dossier_hdx_button_->setEnabled(false);
    dossier_hdx_button_->setText(tr("SEARCHING HDX…"));
    dossier_sources_tabs_->setCurrentWidget(dossier_hdx_tab_);
    dossier_sources_tabs_->show();
    dossier_hdx_status_->setText(
        tr("Searching the public HDX dataset catalogue for %1. Results are dataset metadata, not live incident counts.")
            .arg(active_entity_));
    dossier_hdx_status_->show();
    dossier_hdx_table_->setRowCount(0);
    dossier_hdx_table_->show();

    services::geo::GeopoliticsService::instance().search_hdx_by_country(
        active_entity_, 20, active_hdx_context_);
}

void ResearchWorkspaceScreen::on_hdx_results(
    const QString& context, const QVector<services::geo::HDXDataset>& datasets) {
    if (context != active_hdx_context_ || !active_entity_is_country_ || !dossier_hdx_table_)
        return;

    dossier_hdx_button_->setEnabled(true);
    dossier_hdx_button_->setText(tr("REFRESH HDX DATASETS"));
    dossier_hdx_table_->setRowCount(0);

    for (const auto& dataset : datasets) {
        const int row = dossier_hdx_table_->rowCount();
        dossier_hdx_table_->insertRow(row);
        dossier_hdx_table_->setItem(row, 0, new QTableWidgetItem(
            dataset.date.isEmpty() ? tr("Undated") : dataset.date));
        dossier_hdx_table_->setItem(row, 1, new QTableWidgetItem(
            dataset.organization.isEmpty() ? tr("Unknown publisher") : dataset.organization));
        dossier_hdx_table_->setItem(row, 2, new QTableWidgetItem(
            QString::number(dataset.num_resources)));

        auto* title = new QTableWidgetItem(
            dataset.title.isEmpty() ? tr("Untitled dataset") : dataset.title);
        const QString license = dataset.raw.value(QStringLiteral("license_title")).toString();
        const QString notes = dataset.notes.simplified();
        QStringList details;
        if (!license.isEmpty())
            details << tr("Licence: %1").arg(license);
        if (!notes.isEmpty())
            details << notes;
        if (!dataset.tags.isEmpty())
            details << tr("Tags: %1").arg(dataset.tags.join(QStringLiteral(", ")));
        title->setToolTip(details.join(QStringLiteral("\n\n")));

        QString slug = dataset.raw.value(QStringLiteral("name")).toString();
        if (slug.isEmpty())
            slug = dataset.id;
        const QString dataset_url = slug.isEmpty()
                                        ? QString()
                                        : QStringLiteral("https://data.humdata.org/dataset/") +
                                              QString::fromUtf8(QUrl::toPercentEncoding(slug));
        title->setData(Qt::UserRole, dataset_url);
        dossier_hdx_table_->setItem(row, 3, title);
    }

    dossier_hdx_table_->resizeRowsToContents();
    dossier_hdx_status_->setText(
        datasets.isEmpty()
            ? tr("No HDX datasets matched %1. This does not mean no humanitarian activity is occurring.")
                  .arg(active_entity_)
            : tr("%1 HDX datasets returned. Double-click a dataset to open its record. Check its publisher, date and licence before using the underlying data.")
                  .arg(datasets.size()));
}

void ResearchWorkspaceScreen::on_hdx_error(const QString& context, const QString& message) {
    if (context != QStringLiteral("hdx_") + active_hdx_context_ || active_hdx_context_.isEmpty())
        return;
    if (dossier_hdx_button_) {
        dossier_hdx_button_->setEnabled(true);
        dossier_hdx_button_->setText(tr("RETRY HDX SEARCH"));
    }
    if (dossier_hdx_status_) {
        dossier_hdx_status_->setText(tr("HDX catalogue request failed: %1").arg(message));
        dossier_hdx_status_->show();
    }
}

void ResearchWorkspaceScreen::draft_in_ai_chat() {
    const QString question = prompt_edit_ ? prompt_edit_->toPlainText().trimmed() : QString();
    if (question.isEmpty())
        return;

    // Research-mode instructions travel with the draft, not as hidden system
    // policy. The selected model can use only the tools and sources configured
    // by the user. The AI Chat send button remains an explicit user action.
    const ResearchQueryPlan plan = ResearchQueryPlan::from_question(question);
    const QString prompt =
        tr("RESEARCH MODE\\n"
           "Answer as a source-disciplined research analyst. Use only relevant read-only tools and connectors that are enabled in this chat; "
           "do not attempt trading, transactions, wallet signing, fund transfers or other external mutations. "
           "Cite sources for material factual claims and give publication/observation dates when available. "
           "Separate verified facts, estimates and analytical inference. State geography, historical coverage, source freshness, "
           "units, missing information and access limits. Never claim a source was queried unless it was actually queried. "
           "Do not invent values, events, citations or source availability.\\n\\n"
           "%1\\n\\n"
           "RESEARCH QUESTION\\n%2").arg(plan.prompt_block(), question);
    open_route(QStringLiteral("ai_chat"), QStringLiteral("research_prompt"), prompt);
}

void ResearchWorkspaceScreen::set_example_prompt(const QString& prompt) {
    if (!prompt_edit_)
        return;
    prompt_edit_->setPlainText(prompt);
    prompt_edit_->setFocus();
}

} // namespace fincept::screens
