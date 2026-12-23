# Personal build trading and tool-safety policy

Status: mandatory policy for the `personal/research-intelligence` branch.

## Non-negotiable mode

This build is a research terminal with local paper simulation. It is not an execution terminal. There is no supported live-trading mode.

The policy applies to manual UI actions, AI chat, autonomous agents, scheduled jobs, Python scripts, workflow nodes, MCP tools, broker adapters and crypto exchange adapters. A UI toggle or an agent prompt is not a security boundary.

## Permitted operations

- Read market quotes, historical prices, order books, company data, public filings, news, macroeconomic series and public intelligence datasets.
- Calculate indicators, valuations, risk measures, options analytics and backtests.
- Read portfolio/broker positions and balances only where the connected API credential is explicitly read-only and the provider permits it.
- Create, amend and cancel simulated orders only in Fincept's local paper-trading engine and local database.
- Simulate crypto spot, derivatives and portfolio exposures locally.
- Create local research notes, watchlists, alerts and reports.

## Prohibited operations

- Submit, modify or cancel a live broker order.
- Close or liquidate a live broker position or holding.
- Submit broker-side "paper" orders. To avoid accidental environment/key mismatches, even native broker paper endpoints are excluded; use only the local simulator.
- Submit, amend, cancel or redeem prediction-market positions through Polymarket, Kalshi or another remote venue. Prediction-market screens remain research-only until a local simulator exists.
- Run broker-side basket, split, smart, algo, GTT, bracket, stop-loss, square-off, broadcast or other execution workflows.
- Sign blockchain transactions, approve token allowances, transfer assets, withdraw funds or connect wallet-signing capabilities.
- Invoke an external MCP tool that may mutate a broker, exchange, account or wallet.
- Let an LLM, agent, script or workflow bypass the same execution policy.
- Run arbitrary Python snippets or unclassified wallet, broker, prediction-market, staking, swap or bridge scripts that could call a venue directly.

## Enforcement requirements

1. Make the live-execution policy a central code-level rule. Enforce it at the last application boundary before any broker/exchange execution request, not only in the screen or model prompt.
2. Force every account/session order route to the local paper engine. A stored account mode, broker capability flag, API-key shape, user prompt or provider response must not change this.
3. Keep broker and exchange market-data methods read-only. Separate read operations from every write operation in the adapter interface and MCP catalog.
4. Remove prohibited tools from the model/agent catalogue and reject attempts at dispatch. Hiding a tool is insufficient because a model can guess a tool name or an external server can expose a write operation.
5. Default external MCP servers to disabled for this profile. Do not dispatch unclassified external tools. Only explicitly reviewed read-only tools may be enabled.
6. Apply policy to both structured provider tool calls and text/XML tool-call fallback paths, the agent bridge, background jobs and workflows.
7. Reject direct requests for execution with a clear message: "Live trading is disabled in this personal research build. Use local paper trading."
8. Audit every paper order with `venue=local-paper` and `mode=paper`. Audit and reject every attempted live execution without sending the network request.
9. Tests must verify direct calls, AI tool calls, external MCP calls, agent calls, workflows and account/session legacy routes are blocked. Include negative tests for native-paper accounts with credentials that happen to be live.
10. Keep policy disabled by default in the shipped personal build. Do not add a runtime setting that can re-enable live execution.
11. Verify that Polymarket and Kalshi adapter writes return explicit refusals and never reach their Python bridges.
12. Verify that wallet transaction-signing requests return before starting the signing bridge.
13. Verify that arbitrary-code and money-moving Python scripts are refused before process execution.

## Credentials and data access

- Prefer no broker credentials. If a provider credential is needed for market data, use read-only scopes and verify those scopes in the provider's own dashboard.
- Never request, store or commit trading passwords, private keys, seed phrases, withdrawal credentials or API secrets with write permissions.
- Store required read-only keys locally through the app's secure-storage mechanism. Do not paste them into chat, GitHub issues, source files or logs.
- Wallet transaction signing and direct Solana transaction broadcast are blocked at the wallet service, signing bridge and RPC submission method.
- Do not assume that a provider's "paper" setting means the endpoint is safe. Verify the actual endpoint and credential environment, or use the local simulator.
- Data access is independently permissioned from execution. A read-only market-data connection must never imply order permission.

## Implementation status

Source-level guards have been added to the legacy and account-aware stock-broker router, the crypto exchange session and daemon boundary, Polymarket and Kalshi write adapters, wallet signing and Solana transaction broadcast, external MCP dispatch, and Python script execution. Known credit-billed Fincept geopolitics and maritime endpoints are cache-only under the separate free-data policy.

Regression tests have been added for the Python execution policy and a compile-time test target covers the immutable policy constants and crypto RPC allowlist. These tests have **not yet been compiled or run**. The full application has not been built on macOS. Treat enforcement as unverified until the branch builds and the targeted tests pass. Do not use this branch for trading or connect write-enabled credentials.
