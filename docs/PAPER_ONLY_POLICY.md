# Paper-Only Execution Policy

This personal fork is intended for research and simulated trading. It must not place live orders, send funds, or broadcast on-chain transactions.

## Allowed execution

- Orders through Fincept's local paper portfolio simulator.
- Read-only market data, quotes, order books, candles, exchange metadata and supported account views.
- Read-only wallet balance, token-price and activity queries.
- Research, valuation, macroeconomic, geopolitical, company and alternative-data analysis.
- AI-assisted navigation and read-only inspection of terminal screens.

## Blocked execution paths

### Unified trading

The trading engine forces legacy sessions to paper mode. Account-based order placement, cancellation, modification, bulk cancellation, position closes, smart orders, basket/split orders and basket unwind reject any account that is not backed by the local paper simulator. The legacy broker cancel path and live-order entry points also fail closed.

Broker-hosted paper endpoints are intentionally excluded. They still send order requests to a broker and are not the local simulator.

### Crypto exchange screen

The crypto trading mode control snaps back to PAPER. Live order preparation and placement, exchange order cancellation and exchange position closing are disabled. The local crypto paper portfolio remains available.

Exchange credentials may still be stored in the operating system's secure storage for supported read-only account and market-data requests. Do not use a key with withdrawal or transfer permissions.

### Wallet transactions

The wallet service's signing flow and the Solana RPC transaction-broadcast method return a `paper_only_policy` error. The app can still read supported balances, token prices and activity. On-chain swaps, transfers, approvals and other signed transactions are unavailable.

### Prediction markets

Kalshi and Polymarket adapters expose market discovery, public books, trades, history and other read-only data. Order-entry capability flags are disabled, and direct place, amend and cancel methods return a paper-only refusal without calling the provider.

### Automated strategies and Alpha Arena

Algo deployments are forced to the local paper backend. Legacy deployments stored as Live are stopped and will not be resumed. Automated order signals marked Live are rejected before the single-order or multi-leg broker paths.

Alpha Arena competitions are created and run in paper mode. Its Hyperliquid market-data feed remains read-only. The old Hyperliquid venue wrapper no longer mirrors paper fills to the exchange. Existing competitions marked Live are stopped rather than silently continued as paper simulations. The UI warns that any real positions left by the older build must be checked directly with the exchange.

### AI and Python scripts

The AI Python-script policy blocks order or money-moving commands, non-read-only exchange scripts, wallet/broker scripts, and scripts that execute arbitrary `exec`/`eval` code. Read-only exchange scripts (the `fetch_*`, `list_*` and `ws_stream` entry-point classes) retain the existing per-run credential approval.

All external MCP tool execution is disabled centrally, not just hidden from AI chat. The MCP wire format does not provide reliable read/write side-effect metadata, so a third-party tool cannot be certified as research-only by this app.

## Scope and limits

This policy applies to execution routes inside this Fincept fork. It cannot control a separate application, exchange website, wallet, or third-party MCP client that the user launches independently.

A future code change must preserve the paper-only boundary. New connectors and tools should be classified as read-only or mutating before they are exposed to AI. Any mutating action must default to denied unless it is implemented against the local paper simulator.

## Verification status

The paper-only code changes compiled in the preceding macOS build and the application launched after the ad-hoc code-signing fix. The Research Workspace UI was added after that build and still needs a fresh compile. Runtime checks of the blocked execution paths have not been completed; treat the policy as an implementation in progress until the manual verification checklist passes.

## Required manual verification

1. Open the crypto trading screen and attempt to switch to LIVE. The control must return to PAPER and no authenticated order request may be sent.
2. Submit a crypto order while in PAPER. It must affect only the local paper portfolio.
3. In AI chat, try a research query that uses a read-only market connector. It should work when the selected provider and data source are configured.
4. In AI chat, try a script action that places/cancels an exchange order or transfers funds. It must return a paper-only refusal without contacting the venue.
5. Try to invoke an external MCP tool from AI chat. It must return a paper-only refusal.
6. Attempt to sign or broadcast a Solana transaction. The wallet service must return a paper-only refusal.
7. Test local paper order entry, matching, cancel and position-close workflows to confirm they still work.
