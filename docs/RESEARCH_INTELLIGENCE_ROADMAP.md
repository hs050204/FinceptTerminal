# Research Intelligence Fork — Roadmap

## Objective

Build a native macOS research workstation on top of Fincept Terminal. Keep Fincept's existing screens and data connectors, add a coherent research workflow, and expose natural-language discovery through the existing AI Chat and local model providers.

The fork is not a promise that every data feed is free, global, real-time or available without credentials. Source coverage, delays, usage limits and licences must be visible in the product.

## Implemented: Research Workspace v3

The native Research Workspace is integrated on `work/research-intelligence`:

- The workspace is registered in the dock router and exposed in Navigate, Float Panel and Quick Switch. Fresh windows open on it; a one-time migration redirects a Dashboard-only saved layout.
- The landing view is split into Research, Monitors and Modules tabs. The query composer is shorter; detailed monitor tables and module cards no longer extend the first research screen into one long page. The duplicate Maritime shortcut was removed from country actions; Maritime remains in Modules.
- Company lookup displays the existing Yahoo Finance / SEC EDGAR snapshot, including the financial fields the configured source returns, and builds a ticker/name-filtered RSS timeline. FULL RESEARCH still opens the deeper native Equity Research screen.
- Country lookup builds a country dossier in the workspace from matching RSS coverage. Separate user-triggered actions fetch country-filtered geopolitics events (the endpoint is documented by the service as a 3-credit request), public HDX dataset metadata, a World Bank macro snapshot and UN Comtrade partner flows. The returned conflict events merge into the timeline; the public country datasets and indicators appear in source tabs.
- Timeline rows show observation time, source, type, location and headline. Double-click opens the original source URL. Missing dates stay marked as undated; the UI does not fabricate event times.
- Persistent keyword monitors use the existing NewsMonitorService / SQLite repository. They scan new RSS results and manually fetched geopolitics events, deduplicating exact normalized headline + UTC-day matches across providers and restarts. This is exact-title deduplication, not semantic near-duplicate detection. RSS alerts can use the existing News Alert notification pipeline when enabled in Settings; geopolitics backfill matches are displayed but do not trigger push notifications.
- Enabled monitors trigger a 10-minute RSS refresh while the Research Workspace screen has been materialized and the app is running. Monitoring does not run after the app exits.
- Research starters and saved natural-language questions populate AI Chat as drafts. Saved prompts persist in Settings; the user must press SEND. A deterministic keyword planner adds candidate source guidance (including credential, credit and coverage limits) to a draft. It does not execute connectors itself. Existing Economics, Geopolitics, Maritime, Relationship Map and other screens remain available as specialist modules.

This is an integrated research workflow, not a complete intelligence graph. The timeline joins RSS articles and fetched geopolitics news-events. Country source tabs add World Bank macro observations, UN Comtrade partner flows and HDX dataset metadata. They do not imply that a macro change caused a conflict, that a trade partner is a company's supplier, or that a vessel call establishes listed-company exposure. Company filings, ownership and peers still route to Equity Research; maritime remains a separate specialist module because AIS providers require credentials and/or credit-metered requests. There is no automatic AIS bounding-box inference from a country name. See [the source audit](RESEARCH_DATA_SOURCE_AUDIT.md) for credentials, quotas and known limits.

### Verification status

- A branch-scoped macOS Apple Silicon workflow now builds the Research app and the Qt unit-test target, then runs CTest. Its result must be checked on the latest commit; adding the workflow is not itself proof that it passed.
- The new query-planner unit test is registered in the opt-in Qt test suite. The rest of the connector integration still needs fixture coverage for empty, stale, rate-limited and malformed responses.
- No native runtime verification on the user's Mac is claimed for this revision. Rebuild and test the app locally before relying on monitors or data results.

## Starting point

Fincept already has substantial relevant infrastructure:

- Global markets, equities, company research, financial statements, filings, ownership, peers, valuation and DCF.
- Crypto market data and a crypto trading screen with a local paper portfolio.
- FX, commodities, options, futures and derivatives support.
- Economics and government data connectors.
- Geopolitics, conflict and trade analysis, HDX data and relationship mapping.
- Maritime and AIS-related research, plus satellite/aviation data integrations.
- News, screeners, quantitative analytics, notebooks, backtesting and portfolio functions.
- AI Chat, a multi-round LLM tool loop, MCP tool registration and Python analytics scripts.
- An Ollama provider for local models at the standard local Ollama endpoint.

The first stage is therefore integration and verification, not a ground-up rewrite of those modules.

## Research coverage matrix

| Research area | Existing foundation | Work still required |
|---|---|---|
| Equities and exchanges | Markets, equity research, company snapshots, screeners and country/region services | Verify country-by-country symbol coverage, quote delays, exchange mappings and corporate-action quality |
| Company intelligence | Snapshot + RSS dossier; deeper filings, financials, ownership, peers, valuation and DCF in Equity Research | Pull the deeper company datasets into the dossier only after stable issuer/filing identifiers and source provenance are preserved |
| Macro and central banks | Economics screens and FRED/IMF/BLS/World Bank/Eurostat-type connectors | Normalize series metadata, units, frequency, revisions and release dates |
| FX, rates and fixed income | Market and economics connectors; bond-related instrument support | Audit government-bond yield coverage, curve construction, credit spreads and historical depth |
| Commodities and energy | Commodity, energy and agriculture data integrations | Verify source licensing, instrument coverage, unit conversion and update cadence |
| Crypto | Spot and derivatives market services, exchange connectors and wallet read views | Separate market research from transaction execution; improve on-chain source coverage and data timestamps |
| Derivatives and quantitative research | Options/futures, technical studies, backtesting, QuantLib and notebooks | Cross-asset contract metadata, clean survivorship assumptions and reproducible backtest settings |
| Geopolitics and country risk | RSS + manually fetched conflict timeline; HDX catalogue metadata; UN Comtrade country partner profile | Add structured entity links, event confidence, event-to-market joins and additional regional coverage |
| Maritime and logistics | Maritime screen, AIS services and ports catalogue | Show source coverage and last-seen timestamps; add chokepoint, port and vessel-to-company joins where source data supports them |
| Satellite and aviation | Satellite/aviation-related connectors | Verify provider access, geographic coverage, historical depth and imagery/data terms |
| Agriculture, weather and minerals | Weather, agriculture, energy and commodity connectors | Add common geographic identifiers, units, time ranges and source-specific limits |
| Corporate networks | Relationship mapping, M&A and company data services | Add structured patents, public-contract and litigation sources only after licensing and coverage review |
| News and monitoring | RSS keyword monitors and manual geopolitics-event monitor evaluation; saved research questions | Add source-specific macro and maritime alert rules, cross-provider entity resolution and stronger near-duplicate story grouping |
| Portfolio and simulation | Portfolio, watchlists, alerts and local paper trading | Keep all order mutations isolated to the local simulator; verify all direct broker and wallet paths |
| Natural-language research | AI Chat draft with deterministic domain/source shortlist and saved prompts | Implement actual intent-to-connector dispatch with structured result provenance and source citations; current planner does not execute tools |

## Natural-language workflow

Use the existing AI Chat as the first natural-language interface. It can discover bundled Python scripts, invoke approved analytics tools, open terminal screens and read their current data.

Target examples:

- "Compare Reliance, TCS and Infosys on revenue growth, margins, valuation and recent filings."
- "Show India's inflation, policy rate, unemployment and manufacturing PMI over five years."
- "What changed around the Red Sea shipping corridor this week, and which listed shipping or energy companies have direct exposure?"
- "Compare Bitcoin and Ethereum spot/perpetual funding, open interest and recent on-chain activity."
- "Find companies exposed to a specified commodity or trade restriction and show the evidence."

The research assistant should state the exact source, timestamp, currency/unit, period and any limitations. It must not invent missing values or silently mix delayed quotes with real-time feeds.

## Data-source rules

Every connector should be catalogued with:

- Provider and endpoint.
- Data type, geography, instrument universe and historical depth.
- Update cadence and known delays.
- API key requirement and free-tier limits.
- Terms of use, commercial-use restrictions and redistribution rules.
- Last successful retrieval, last observation timestamp and data freshness.
- Whether the source is official, licensed, community-maintained or unofficial.

A free application does not imply free underlying data. Unofficial scraping, rate-limited free tiers and academic/non-commercial licences must not be labelled as unrestricted free feeds.

## Local AI

Ollama support already exists in the LLM provider layer. It should be the preferred zero-cloud-billing option for natural-language research, subject to the Mac's memory and the chosen model's quality. The model itself is not bundled with Fincept. Cloud model providers remain optional and may charge for API use.

Do not download a model or select a model size until the machine's unified memory is known. Keep model selection and Ollama setup in the normal graphical settings flow wherever possible.

## Implementation phases

### Phase 1 — Safety and baseline
- Enforce local-paper-only order execution across all in-app trading routes.
- Block wallet signing and on-chain transaction broadcast.
- Block AI access to unverified external MCP tools and direct exchange-mutating scripts.
- Run the native macOS build and the paper-only verification checklist.

### Phase 2 — Source and connector audit
- Inventory all bundled research scripts and their real data sources.
- Test each connector's no-key/free-key path.
- Record coverage, delays, quotas, licences and failure modes.
- Label sources and returned observations in the UI.

### Phase 3 — Unified research workspace
- [x] Add a company snapshot dossier and ticker/name-filtered RSS coverage.
- [x] Add a country dossier with RSS coverage and an explicit, credit-metered geopolitics event fetch.
- [x] Merge RSS and geopolitics records into one source-linked timeline.
- [x] Add country-level World Bank macro observations, UN Comtrade partner records and HDX dataset metadata as separate, source-labelled tabs.
- [ ] Join filings, ownership, peers, macro series, trade data, HDX and maritime observations into a defensible entity/event graph only where source identifiers support a link.
- [ ] Add a maritime/logistics view linking vessels, ports, routes and exposed companies where data is available; keep all credit-metered requests explicit and require user-selected geographic bounds.

### Phase 4 — Research query and monitoring
- [x] Add a research landing composer and source-discipline instructions for AI Chat; sending remains user-controlled.
- [x] Add a deterministic domain/source shortlist to AI Chat research drafts, with credential and usage-limit guidance.
- [x] Save and reopen reusable natural-language research questions locally; reopening creates a draft and does not send it.
- [ ] Replace keyword-only source planning with tested intent-to-connector routing and structured citations from actual tool results.
- [x] Add persistent RSS keyword monitors, deduplicated matches and an app-running 10-minute refresh while the workspace is materialized.
- [x] Evaluate manually fetched geopolitics events against the existing keyword monitor rules; exact normalized headline/day deduplication applies across RSS and geopolitics sources without automatically polling the credit-metered endpoint.
- [ ] Add macro and maritime alert rules, saved monitor schedules and cross-provider near-duplicate detection; keep credential- and credit-metered sources user-triggered.

### Phase 5 — Quality and release
- [x] Add a macOS Apple Silicon build/test workflow, deterministic research-query planner tests and exact cross-provider alert-deduplication tests.
- [ ] Add repeatable fixtures and connector contract tests for World Bank, Comtrade, HDX and Geopolitics result parsing.
- Test stale, missing, rate-limited and malformed upstream responses.
- Verify no research workflow can call live order, wallet-signing or transfer paths.
- Package a signed/notarized native macOS app only after the local build and release checks pass.

## Non-goals

- No live brokerage orders.
- No real exchange order placement or cancellation.
- No wallet signing, token swaps, transfers or on-chain broadcasting.
- No claim that private-market, litigation, patent, satellite or global real-time data is universally available for free.
