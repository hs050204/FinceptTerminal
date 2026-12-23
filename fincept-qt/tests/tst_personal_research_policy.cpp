#include "services/PersonalResearchDataPolicy.h"
#include "trading/PersonalTradingPolicy.h"

#include <QtTest>

using namespace fincept::trading::policy;

class TestPersonalResearchPolicy : public QObject {
    Q_OBJECT

  private slots:
    void execution_modes_are_compile_time_disabled() {
        QVERIFY(!kLiveExecutionEnabled);
        QVERIFY(!kNativeBrokerPaperEnabled);
        QVERIFY(!kExternalMcpExecutionEnabled);
        QVERIFY(!kWalletSigningEnabled);
        QVERIFY(!fincept::services::research_policy::kFinceptCreditBilledDataEnabled);
    }

    void crypto_exchange_allowlist_is_read_only() {
        for (const QString& method : {
                 QStringLiteral("fetch_ticker"),
                 QStringLiteral("fetch_orderbook"),
                 QStringLiteral("fetch_balance"),
                 QStringLiteral("fetch_positions"),
                 QStringLiteral("fetch_open_orders"),
                 QStringLiteral("fetch_my_trades"),
                 QStringLiteral("find_order"),
                 QStringLiteral("warm"),
                 QStringLiteral("prepare_order")}) {
            QVERIFY2(exchange_rpc_is_read_only(method), qPrintable(method));
        }
    }

    void crypto_exchange_writes_are_blocked() {
        for (const QString& method : {
                 QStringLiteral("place_order"),
                 QStringLiteral("create_order"),
                 QStringLiteral("cancel_order"),
                 QStringLiteral("cancel_all_orders"),
                 QStringLiteral("set_leverage"),
                 QStringLiteral("set_margin_mode"),
                 QStringLiteral("withdraw"),
                 QStringLiteral("transfer"),
                 QStringLiteral("sign_transaction")}) {
            QVERIFY2(!exchange_rpc_is_read_only(method), qPrintable(method));
        }
    }

    void refusal_messages_are_explicit() {
        QVERIFY(live_execution_disabled_message().contains(QStringLiteral("disabled")));
        QVERIFY(external_mcp_disabled_message().contains(QStringLiteral("disabled")));
        QVERIFY(wallet_signing_disabled_message().contains(QStringLiteral("disabled")));
        QVERIFY(fincept::services::research_policy::metered_data_disabled_message().contains(
            QStringLiteral("credit-metered")));
    }
};

QTEST_GUILESS_MAIN(TestPersonalResearchPolicy)
#include "tst_personal_research_policy.moc"
