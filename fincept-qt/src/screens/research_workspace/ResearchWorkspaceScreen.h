#pragma once

#include "services/geopolitics/GeopoliticsTypes.h"
#include "services/economics/EconomicsService.h"
#include "services/news/NewsService.h"
#include "services/news/NewsMonitorService.h"

#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>

class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QPlainTextEdit;
class QTableWidget;
class QTabWidget;
class QTimer;
class QVBoxLayout;

namespace fincept::screens {

/// Research-first landing screen that unifies the existing Fincept research modules.
/// It routes users into the native company, macro, geopolitical, maritime, news and
/// source screens. AI prompts are handed to AI Chat as drafts; this screen never
/// submits a model request itself.
class ResearchWorkspaceScreen : public QWidget {
    Q_OBJECT
  public:
    explicit ResearchWorkspaceScreen(QWidget* parent = nullptr);

  private:
    void refresh_theme();
    void open_route(const QString& screen_id, const QString& section = {}, const QString& focus = {});
    void open_company();
    void open_company_research();
    void open_country();
    void draft_in_ai_chat();
    void set_example_prompt(const QString& prompt);


    struct TimelineItem {
        QString id;
        qint64 timestamp = 0;
        QString source;
        QString category;
        QString headline;
        QString location;
        QString summary;
        QString url;
    };

    void build_dossier_timeline(QVBoxLayout* page_layout);
    void build_monitoring_panel(QVBoxLayout* page_layout);
    void refresh_dossier_news(bool force);
    void load_dossier_articles(const QVector<services::NewsArticle>& articles);
    void on_geopolitics_events(const services::geo::EventsPage& page);
    void fetch_country_hdx();
    void on_hdx_results(const QString& context, const QVector<services::geo::HDXDataset>& datasets);
    void on_hdx_error(const QString& context, const QString& message);
    void process_monitor_events(const QVector<services::geo::NewsEvent>& events);
    void fetch_country_public_data();
    void on_economics_result(const QString& request_id, const services::EconomicsResult& result);
    void clear_country_public_data();
    void render_dossier_timeline();
    void open_timeline_link(int row, int column);
    void fetch_country_events();
    void refresh_monitor_table();
    void add_monitor();
    void toggle_monitor(const QString& id);
    void delete_monitor(const QString& id);
    void refresh_monitoring();
    void save_current_query();
    void persist_saved_queries();
    void refresh_saved_queries();
    void run_saved_query(const QString& query);
    void delete_saved_query(const QString& query);
    void process_monitor_articles(const QVector<services::NewsArticle>& articles, bool allow_notifications);
    void add_monitor_alert(const services::NewsMonitor& monitor, const services::NewsArticle& article);
    void render_monitor_alerts();
    void persist_alert_keys();
    void refresh_monitor_timer();

    QLineEdit* company_edit_ = nullptr;
    QLineEdit* country_edit_ = nullptr;
    QPushButton* company_fetch_button_ = nullptr;
    QFrame* company_snapshot_panel_ = nullptr;
    QLabel* company_snapshot_name_ = nullptr;
    QLabel* company_snapshot_caption_ = nullptr;
    QLabel* company_snapshot_status_ = nullptr;
    QVector<QLabel*> company_metric_values_;
    QString company_requested_symbol_;
    quint64 company_request_serial_ = 0;
    QPlainTextEdit* prompt_edit_ = nullptr;

    // Unified company/country dossier and source-linked event timeline.
    QFrame* dossier_panel_ = nullptr;
    QLabel* dossier_title_ = nullptr;
    QLabel* dossier_status_ = nullptr;
    QPushButton* dossier_refresh_button_ = nullptr;
    QPushButton* dossier_geo_button_ = nullptr;
    QPushButton* dossier_geopolitics_button_ = nullptr;
    QPushButton* dossier_maritime_button_ = nullptr;
    QPushButton* dossier_hdx_button_ = nullptr;
    QPushButton* dossier_public_data_button_ = nullptr;
    QTabWidget* dossier_sources_tabs_ = nullptr;
    QLabel* dossier_macro_status_ = nullptr;
    QTableWidget* dossier_macro_table_ = nullptr;
    QLabel* dossier_trade_status_ = nullptr;
    QTableWidget* dossier_trade_table_ = nullptr;
    QWidget* dossier_hdx_tab_ = nullptr;
    QWidget* dossier_macro_tab_ = nullptr;
    QWidget* dossier_trade_tab_ = nullptr;
    QString active_public_data_context_;
    quint64 country_data_run_serial_ = 0;
    QString country_list_request_id_;
    QString worldbank_macro_request_id_;
    QString comtrade_exports_request_id_;
    QString comtrade_imports_request_id_;
    QLabel* dossier_hdx_status_ = nullptr;
    QTableWidget* dossier_hdx_table_ = nullptr;
    QTableWidget* dossier_timeline_ = nullptr;
    QString active_hdx_context_;
    quint64 hdx_request_serial_ = 0;
    QString active_entity_;
    QString active_entity_name_;
    bool active_entity_is_country_ = false;
    QString active_geo_request_key_;
    QVector<TimelineItem> timeline_items_;

    // Persistent keyword monitors evaluate newly fetched RSS articles.
    QLineEdit* monitor_label_edit_ = nullptr;
    QLineEdit* monitor_keywords_edit_ = nullptr;
    QPushButton* monitor_add_button_ = nullptr;
    QPushButton* monitor_refresh_button_ = nullptr;
    QLabel* monitor_status_ = nullptr;
    QTableWidget* monitor_table_ = nullptr;
    QTableWidget* monitor_alert_table_ = nullptr;
    QTimer* monitor_timer_ = nullptr;
    QVector<services::NewsArticle> latest_monitor_articles_;
    QSet<QString> alerted_keys_;
    QStringList alerted_key_order_;
    bool monitor_bootstrapped_ = false;
    QTableWidget* saved_queries_table_ = nullptr;
    QTabWidget* workspace_tabs_ = nullptr;
    QStringList saved_research_queries_;
    bool saved_queries_storage_ready_ = false;
};

} // namespace fincept::screens
