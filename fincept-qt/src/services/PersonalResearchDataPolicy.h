#pragma once

#include <QString>

namespace fincept::services::research_policy {

// This fork is configured for free-first research. The known geopolitics and
// maritime account-credit endpoints check this policy before any network call.
// Apply the same guard before adding other credit-billed Fincept endpoints.
inline constexpr bool kFinceptCreditBilledDataEnabled = false;

inline QString metered_data_disabled_message() {
    return QStringLiteral(
        "This Fincept data endpoint is credit-metered and is disabled in the personal free-data profile. "
        "Use a public data connector or a previously cached result.");
}

} // namespace fincept::services::research_policy
