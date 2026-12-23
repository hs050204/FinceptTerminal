#pragma once
// PersonalResearchPolicy.h — immutable safety policy for this personal fork.
//
// This profile is deliberately compile-time only. There is no UI toggle, model
// instruction, saved account mode, broker capability flag or external tool
// that can re-enable live execution.

#include <QString>

namespace fincept::trading::policy {

inline constexpr bool kLiveExecutionEnabled = false;
inline constexpr bool kNativeBrokerPaperEnabled = false;
inline constexpr bool kExternalMcpExecutionEnabled = false;
inline constexpr bool kWalletSigningEnabled = false;

static_assert(!kLiveExecutionEnabled, "Personal research builds must not enable live execution");
static_assert(!kNativeBrokerPaperEnabled, "Personal research builds must use the local paper simulator");
static_assert(!kExternalMcpExecutionEnabled, "External MCP execution must remain disabled");
static_assert(!kWalletSigningEnabled, "Wallet transaction signing must remain disabled");

inline bool exchange_rpc_is_read_only(const QString& method) {
    return method.startsWith(QStringLiteral("fetch_")) ||
           method == QLatin1String("find_order") ||
           method == QLatin1String("warm") ||
           method == QLatin1String("prepare_order");
}

inline QString live_execution_disabled_message() {
    return QStringLiteral("Live trading is disabled in this personal research build. Use local paper trading.");
}

inline QString external_mcp_disabled_message() {
    return QStringLiteral("External MCP execution is disabled in this personal research build.");
}

inline QString wallet_signing_disabled_message() {
    return QStringLiteral("Wallet transaction signing and on-chain transfers are disabled in this personal research build.");
}

} // namespace fincept::trading::policy
