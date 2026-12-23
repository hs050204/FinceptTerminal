# Research Intelligence Fork — Roadmap

## Objective

Build a native macOS research workstation on top of Fincept Terminal. Keep Fincept's existing screens and data connectors, add a coherent research workflow, and expose natural-language discovery through the existing AI Chat and local model providers.

The fork is not a promise that every data feed is free, global, real-time or available without credentials. Source coverage, delays, usage limits and licences must be visible in the product.

## Implemented: Research Workspace v1

The first visible workspace is now implemented on `work/research-intelligence`:

- A Research Workspace landing screen is registered in the native screen router and exposed in Navigate, Float Panel and Quick Switch.
- Fresh, unrestored windows open on Research Workspace instead of the generic dashboard.
- Company/ticker lookup hands the symbol to the existing Equity Research screen through the app's symbol-link mechanism.
- Country/region lookup opens Geopolitics with its country filter prefilled. It does not click APPLY FILTERS or initiate a provider request.
- Module cards open the existing Equity Research, Economics, Geopolitics, Maritime, News, Relationship Map, Markets and Data Sources screens.
- Research starters populate a natural-language question. DRAFT IN AI CHAT opens AI Chat with a new prompt draft; the user must press SEND.
- The interface labels local-paper-only execution and reminds users that provider coverage, freshness, licensing and cost vary.

This is an integration shell over existing modules. It is not yet the unified dossier/event platform described in Phases 3 and 4. In particular, company-to-geopolitical exposure joins, a consolidated event timeline, maritime-to-company joins, saved research monitors and source-level provenance/freshness panels remain unimplemented. The connector inventory has not yet been audited or tested source by source.

### Verification status

The preceding macOS build compiled and launched on Apple Silicon after the code-signing fix. The Research Workspace commits were made after that build and still require a fresh native compile and runtime check. No claim is made that the new screen has compiled successfully yet.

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
| Company intelligence | Filings, financials, earnings, ownership, peers, valuation, DCF, news and sentiment | Add a unified company dossier, timeline and source-linked evidence trail |
| Macro and central banks | Economics screens and FRED/IMF/BLS/World Bank/Eurostat-type connectors | Normalize series metadata, units, frequency, revisions and release dates |
| FX, rates and fixed income | Market and economics connectors; bond-related instrument support | Audit government-bond yield coverage, curve construction, credit spreads and historical depth |
| Commodities and energy | Commodity, energy and agriculture data integrations | Verify source licensing, instrument coverage, unit conversion and update cadence |
| Crypto | Spot and derivatives market services, exchange connectors and wallet read views | Separate market research from transaction execution; improve on-chain source coverage and data timestamps |
| Derivatives and quantitative research | Options/futures, technical studies, backtesting, QuantLib and notebooks | Cross-asset contract metadata, clean survivorship assumptions and reproducible backtest settings |
| Geopolitics and country risk | Conflict/HDX data, trade analysis, relationships and news | Build an event taxonomy, country/entity links, confidence levels and an auditable event-to-market workflow |
| Maritime and logistics | Maritime screen, AIS services and ports catalogue | Show source coverage and last-seen timestamps; add chokepoint, port and vessel-to-company joins where source data supports them |
| Satellite and aviation | Satellite/aviation-related connectors | Verify provider access, geographic coverage, historical depth and imagery/data terms |
| Agriculture, weather and minerals | Weather, agriculture, energy and commodity connectors | Add common geographic identifiers, units, time ranges and source-specific limits |
| Corporate networks | Relationship mapping, M&A and company data services | Add structured patents, public-contract and litigation sources only after licensing and coverage review |
| News and monitoring | News screen, feeds, notifications and AI tools | Unified entity tagging, event deduplication, user-defined monitors and source/date provenance |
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
- Build a company dossier from existing filings, financials, valuation, peers, news and ownership data.
- Add a country/region dossier from macro, trade, risk, conflict and news data.
- Add an event timeline with entity linking and source provenance.
- Add a maritime/logistics view linking vessels, ports, routes and exposed companies where data is available.

### Phase 4 — Research query and monitoring
- Add a research-specific AI mode and prompt.
- Route natural-language requests to a small, relevant set of read-only tools.
- Add source-linked answers, retrieval timestamps and explicit partial-coverage messages.
- Add saved queries, watchlists and event alerts.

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
