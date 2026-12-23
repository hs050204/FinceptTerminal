#pragma once
// Legacy compatibility wrapper retained for older source references.
// This fork never mirrors paper fills to Hyperliquid or any other live venue.
#include "services/alpha_arena/PaperExchange.h"

namespace fincept::arena {

class HyperliquidLiveVenue : public PaperExchange {
  public:
    HyperliquidLiveVenue(ArenaStore& store, const QString& competition_id);
    Result<OrderRow> execute(const QString& agent_id, const AgentAction& action, int round_seq) override;
};

} // namespace fincept::arena
