# Research Intelligence Fork — Roadmap

## Objective

Build a native macOS research workstation on top of Fincept Terminal. Keep Fincept's existing screens and data connectors, add a coherent research workflow, and expose natural-language discovery through the existing AI Chat and local model providers.

The fork is not a promise that every data feed is free, global, real-time or available without credentials. Source coverage, delays, usage limits and licences must be visible in the product.

## Implemented: Research Workspace v2

The native Research Workspace is integrated on `work/research-intelligence`:

- The workspace is registered in the dock router and exposed in Navigate, Float Panel and Quick Switch. Fresh windows open on it; a one-time migration redirects a Dashboard-only saved layout.
- Company lookup displays the existing Yahoo Finance / SEC EDGAR snapshot, including the financial fields the configured source returns, and builds a ticker/name-filtered RSS timeline. FULL RESEARCH still opens the deeper native Equity Research screen.
- Country lookup builds a country dossier in the workspace from matching RSS coverage. A separate, clearly labelled button fetches country-filtered geopolitics events (the endpoint is documented by the service as a 3-credit request). The returned events are merged into the same timeline.
- Timeline rows show observation time, source, type, location and headline. Double-click opens the original source URL. Missing dates stay marked as undated; the UI does not fabricate event times.
- Persistent keyword monitors use the existing NewsMonitorService / SQLite repository. They scan new RSS results, deduplicate alert keys across restarts, and can send through the existing News Alert notification pipeline when that trigger is enabled in Settings.
- Enabled monitors trigger a 10-minute RSS refresh while the Research Workspace screen has been materialized and the app is running. Monitoring does not run after the app exits.
- Research starters still populate AI Chat as a draft. The user presses SEND. Existing Economics, Geopolitics, Maritime, Relationship Map and other screens remain available as linked specialist modules.

This is an integrated research workflow, not a complete intelligence graph. The unified timeline currently joins the RSS article corpus and the geopolitics news-events source. It does not claim that every provider covers every country or that every event can be linked to a listed company. There is no automatic AIS bounding-box inference from a country name. Maritime, macro/trade analysis, HDX, filings, ownership, peers and deeper valuation remain available in their respective modules, but their records are not yet joined into one dossier.

### Verification status

The source changes are committed but have not been compiled on the user's Mac. No successful CI run or native runtime verification is available for this revision. Treat this code as requiring a fresh macOS rebuild and functional test before relying on alerts or data results.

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
| Company intelligence | Filings, financials, earnings, ownership, peers, valuation, DCF, news and sentiment | Extend the current snapshot + RSS dossier with filings, ownership, peers and source-backed exposure joins |
| Macro and central banks | Economics screens and FRED/IMF/BLS/World Bank/Eurostat-type connectors | Normalize series metadata, units, frequency, revisions and release dates |
| FX, rates and fixed income | Market and economics connectors; bond-related instrument support | Audit government-bond yield coverage, curve construction, credit spreads and historical depth |
| Commodities and energy | Commodity, energy and agriculture data integrations | Verify source licensing, instrument coverage, unit conversion and update cadence |
| Crypto | Spot and derivatives market services, exchange connectors and wallet read views | Separate market research from transaction execution; improve on-chain source coverage and data timestamps |
| Derivatives and quantitative research | Options/futures, technical studies, backtesting, QuantLib and notebooks | Cross-asset contract metadata, clean survivorship assumptions and reproducible backtest settings |
| Geopolitics and country risk | Conflict/HDX data, trade analysis, relationships and news | Current timeline merges RSS and conflict events; still add event confidence, structured entity links and a joined event-to-market workflow |
| Maritime and logistics | Maritime screen, AIS services and ports catalogue | Show source coverage and last-seen timestamps; add chokepoint, port and vessel-to-company joins where source data supports them |
| Satellite and aviation | Satellite/aviation-related connectors | Verify provider access, geographic coverage, historical depth and imagery/data terms |
| Agriculture, weather and minerals | Weather, agriculture, energy and commodity connectors | Add common geographic identifiers, units, time ranges and source-specific limits |
| Corporate networks | Relationship mapping, M&A and company data services | Add structured patents, public-contract and litigation sources only after licensing and coverage review |
| News and monitoring | News screen, feeds, notifications and AI tools | Persistent RSS keyword monitors and alert deduplication are in place; extend entity tagging and multi-source deduplication |
| Portfolio and simulation | Portfolio, watchlists, alerts and local paper trading | Keep all order mutations isolated to the local simulator; verify all direct broker and wallet paths |
| Natural-language research | AI Chat, tool-calling loop, Python scripts and MCP | Add a research-oriented prompt/preset, reliable intent-to-connector routing, citations, timestamps and explicit missing-data messages |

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
- [ ] Join filings, ownership, peers, macro series, trade data, HDX and maritime observations into the dossier only where source identifiers support a defensible link.
- [ ] Add a maritime/logistics view linking vessels, ports, routes and exposed companies where data is available.

### Phase 4 — Research query and monitoring
- [x] Add a research landing composer and source-discipline instructions for AI Chat; sending remains user-controlled.
- [ ] Route natural-language requests to a small, relevant set of read-only tools with structured citations and source timestamps.
- [x] Add persistent RSS keyword monitors, deduplicated matches and an app-running 10-minute refresh while the workspace is materialized.
- [ ] Add geopolitics, macro and maritime monitor providers, saved natural-language queries and cross-source event deduplication.

### Phase 5 — Quality and release
- Add repeatable data fixtures and connector tests.
- Test stale, missing, rate-limited and malformed upstream responses.
- Verify no research workflow can call live order, wallet-signing or transfer paths.
- Package a signed/notarized native macOS app only after the local build and release checks pass.

## Non-goals

- No live brokerage orders.
- No real exchange order placement or cancellation.
- No wallet signing, token swaps, transfers or on-chain broadcasting.
- No claim that private-market, litigation, patent, satellite or global real-time data is universally available for free.
