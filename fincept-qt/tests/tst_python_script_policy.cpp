// tst_python_script_policy.cpp — personal research build: the Python MCP tool must
// refuse live orders, arbitrary code and wallet / broker / prediction execution paths
// before starting a process. Bundled read-only research scripts remain available.

#include "mcp/core/PythonScriptPolicy.h"
#include "mcp/server/ApprovalPolicy.h"
#include "trading/PersonalTradingPolicy.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QtTest>

using namespace fincept::mcp;
using namespace fincept::mcp::core::python_scripts;

namespace {

const char kSecret[] = "Zq9vKx3SecretValue";

RunCall order_call() {
    RunCall c;
    c.key = QStringLiteral("exchange/place_order");
    c.summary = QStringLiteral("Place an order on an exchange");
    c.argv = {QStringLiteral("binance"), QStringLiteral("BTC/USDT"), QStringLiteral("buy"), QStringLiteral("limit"),
              QStringLiteral("0.01"), QStringLiteral("50000")};
    c.stdin_data = QByteArrayLiteral("{\"api_key\":\"AK1234\",\"secret\":\"") + QByteArray(kSecret) +
                   QByteArrayLiteral("\"}");
    c.origin = QStringLiteral("Codex");
    c.client_id = QStringLiteral("codex");
    c.run_id = QStringLiteral("run-00aa11bb22cc33dd");
    return c;
}

QString everything_shown(const ToolApprovalRequest& r) {
    return r.description + QLatin1Char(' ') + QString::fromUtf8(QJsonDocument(r.args).toJson());
}

} // namespace

class TestPythonScriptPolicy : public QObject {
    Q_OBJECT

  private slots:
    void exchange_orders_are_refused_before_execution() {
        const RunGate g = gate_run(order_call());
        QCOMPARE(g.risk, ScriptRisk::Blocked);
        QVERIFY(g.moves_money);
        QCOMPARE(g.refusal, fincept::trading::policy::live_execution_disabled_message());
        QVERIFY(g.request.kind.isEmpty());
        QVERIFY(g.request.args.isEmpty());
    }

    void prediction_market_scripts_are_refused_even_for_read_commands() {
        RunCall c;
        c.key = QStringLiteral("prediction_polymarket");
        c.argv = {QStringLiteral("place_order"), QStringLiteral("--stdin")};
        c.stdin_data = QByteArrayLiteral("{\"private_key\":\"0xdeadbeefcafe\",\"api_passphrase\":\"pp-77\","
                                         "\"token_id\":\"7123\",\"price\":0.65,\"size\":100,\"side\":\"BUY\"}");
        RunGate g = gate_run(c);
        QCOMPARE(g.risk, ScriptRisk::Blocked);
        QVERIFY(!g.refusal.isEmpty());
        QVERIFY(g.request.kind.isEmpty());

        // A command passed only on stdin counts too.
        c.key = QStringLiteral("prediction_kalshi");
        c.argv = {QStringLiteral("--stdin")};
        c.stdin_data = QByteArrayLiteral("{\"action\":\"place_orders_batch\",\"orders\":[]}");
        g = gate_run(c);
        QCOMPARE(g.risk, ScriptRisk::Blocked);
        QVERIFY(!g.refusal.isEmpty());
        QVERIFY(g.request.kind.isEmpty());

        // The whole adapter script is denied, including reads. Native C++
        // read-only public-market endpoints remain available outside this path.
        c.argv = {QStringLiteral("get_orders")};
        c.stdin_data.clear();
        g = gate_run(c);
        QCOMPARE(g.risk, ScriptRisk::Blocked);
        QVERIFY(!g.refusal.isEmpty());
    }

    void restricted_script_families_and_arbitrary_code_are_refused() {
        for (const QString& key : {
                 QStringLiteral("wallet/sign_transaction"),
                 QStringLiteral("wallet_sign_transaction"),
                 QStringLiteral("broker/place_order"),
                 QStringLiteral("broker_place_order"),
                 QStringLiteral("prediction_polymarket"),
                 QStringLiteral("polymarket/place_order"),
                 QStringLiteral("kalshi/cancel_order"),
                 QStringLiteral("staking/claim"),
                 QStringLiteral("swap/execute"),
                 QStringLiteral("bridge/transfer")}) {
            RunCall c;
            c.key = key;
            c.argv = {QStringLiteral("status")};
            const RunGate g = gate_run(c);
            QCOMPARE(g.risk, ScriptRisk::Blocked);
            QVERIFY2(!g.refusal.isEmpty(), qPrintable(key));
            QVERIFY2(g.request.kind.isEmpty(), qPrintable(key));
        }

        RunCall arbitrary;
        arbitrary.key = QStringLiteral("local_expression");
        arbitrary.runs_code = true;
        const RunGate g = gate_run(arbitrary);
        QCOMPARE(g.risk, ScriptRisk::Blocked);
        QVERIFY(!g.refusal.isEmpty());
        QVERIFY(g.request.kind.isEmpty());
    }

    void paper_runs_refuse_orders_and_code() {
        RunCall c = order_call();
        c.paper_run = true;
        RunGate g = gate_run(c);
        QCOMPARE(g.risk, ScriptRisk::Blocked);
        QVERIFY(g.moves_money);
        QCOMPARE(g.refusal, fincept::trading::policy::live_execution_disabled_message());
        QVERIFY(g.request.kind.isEmpty());

        // The caller label of a paper run counts even without the flag.
        c = order_call();
        c.origin = QStringLiteral("Workflow agent (paper run)");
        QVERIFY(!gate_run(c).refusal.isEmpty());

        // Agents (code) too.
        RunCall agent;
        agent.key = QStringLiteral("agents/deepagents/cli");
        agent.paper_run = true;
        g = gate_run(agent);
        QCOMPARE(g.risk, ScriptRisk::Sensitive);
        QVERIFY(!g.refusal.isEmpty());

        // A normal data script still runs in a paper run.
        RunCall data;
        data.key = QStringLiteral("fred_data");
        data.argv = {QStringLiteral("series"), QStringLiteral("GDP")};
        data.paper_run = true;
        g = gate_run(data);
        QCOMPARE(g.risk, ScriptRisk::Normal);
        QVERIFY(g.refusal.isEmpty());
    }

    void non_execution_sensitive_scripts_require_approval() {
        RunCall c;
        c.key = QStringLiteral("agents/deepagents/cli");
        c.argv = {QStringLiteral("--model"), QStringLiteral("x"), QStringLiteral("--api-key"), QLatin1String(kSecret),
                  QStringLiteral("--token=") + QLatin1String(kSecret)};
        RunGate g = gate_run(c);
        QCOMPARE(g.request.kind, QStringLiteral("code"));
        QVERIFY(!g.request.live_trading);
        QCOMPARE(g.request.trading_mode, ApprovalTradingMode::Unknown);
        QVERIFY(g.request.description.contains(QStringLiteral("agents/deepagents/cli with --model x --api-key")));
        QVERIFY2(!everything_shown(g.request).contains(QLatin1String(kSecret)), qPrintable(everything_shown(g.request)));
        QVERIFY(!g.request.description.contains(QStringLiteral("straight to")));

        // An exchange read uses the stored keys (asks) but places nothing.
        c = RunCall{};
        c.key = QStringLiteral("exchange/fetch_balance");
        c.argv = {QStringLiteral("binance")};
        g = gate_run(c);
        QCOMPARE(g.risk, ScriptRisk::Sensitive);
        QVERIFY(!g.moves_money);
        QCOMPARE(g.request.kind, QStringLiteral("code"));

        // A delete-style command asks, as code; on an order it is an order.
        c = RunCall{};
        c.key = QStringLiteral("some_connector");
        c.argv = {QStringLiteral("delete_cache")};
        g = gate_run(c);
        QCOMPARE(g.request.kind, QStringLiteral("code"));
        c.argv = {QStringLiteral("delete_order"), QStringLiteral("42")};
        g = gate_run(c);
        QCOMPARE(g.risk, ScriptRisk::Blocked);
        QVERIFY(!g.refusal.isEmpty());
        QVERIFY(g.request.kind.isEmpty());

        // Neither kind is ever covered by a timed grant.
        QVERIFY(!approval::timed_grant_allowed(QStringLiteral("order")));
        QVERIFY(!approval::timed_grant_allowed(QStringLiteral("code")));
    }

    void blocked_scripts_are_refused_and_normal_ones_run() {
        RunCall c;
        c.key = QStringLiteral("notebook_cell_runner");
        RunGate g = gate_run(c);
        QCOMPARE(g.risk, ScriptRisk::Blocked);
        QVERIFY(!g.refusal.isEmpty());
        c.key = QStringLiteral("fred_data");
        g = gate_run(c);
        QCOMPARE(g.risk, ScriptRisk::Normal);
        QVERIFY(g.refusal.isEmpty());
        QVERIFY(g.request.kind.isEmpty());
    }

    void venue_names() {
        QCOMPARE(order_venue(QStringLiteral("exchange/cancel_order"),
                             {QStringLiteral("--prepare-only"), QStringLiteral("kraken"), QStringLiteral("1")}),
                 QStringLiteral("kraken"));
        QCOMPARE(order_venue(QStringLiteral("exchange/exchange_daemon"),
                             {QStringLiteral("{\"method\":\"place_order\",\"exchange\":\"okx\"}")}),
                 QStringLiteral("okx"));
        QCOMPARE(order_venue(QStringLiteral("exchange/place_order"), {QStringLiteral("not a name!")}), QString());
        QCOMPARE(order_venue(QStringLiteral("prediction_kalshi"), {}), QStringLiteral("Kalshi"));
    }
};

QTEST_GUILESS_MAIN(TestPythonScriptPolicy)
#include "tst_python_script_policy.moc"
