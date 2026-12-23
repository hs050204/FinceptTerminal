#include "services/alpha_arena/HyperliquidLiveVenue.h"

namespace fincept::arena {

HyperliquidLiveVenue::HyperliquidLiveVenue(ArenaStore& store, const QString& competition_id)
    : PaperExchange(store, competition_id) {}

Result<OrderRow> HyperliquidLiveVenue::execute(const QString& agent_id, const AgentAction& action, int round_seq) {
    // Compatibility path: execute only against the local paper ledger.
    return PaperExchange::execute(agent_id, action, round_seq);
}

} // namespace fincept::arena
