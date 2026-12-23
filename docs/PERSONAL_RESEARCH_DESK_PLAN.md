# Personal Research Desk — implementation plan

Status: architecture and scope baseline for the `personal/research-intelligence` branch.

## Product objective

Extend the native Fincept Terminal desktop application into a personal global financial, corporate and geopolitical research workstation. Keep the existing Qt/C++ application and its service boundaries. Do not create a separate web application or a second shell.

The application must work without paid subscriptions where public data is available. "Free application" does not mean every dataset is free, real-time, complete, or licensed for every use. Every connector must state its access tier, terms, geographic coverage, update cadence, key requirements and known gaps. Paid-only or restricted datasets must be labelled and must never be presented as included.

## Required research scope

### Markets and asset classes
- Global exchanges, indices, listed equities and ETFs, including multi-country coverage.
- Foreign exchange, spot commodities, energy, agriculture and critical minerals.
- Sovereign and corporate fixed income, rates, yield curves, central-bank policy and credit indicators.
- Listed options, futures, volatility surfaces, open interest, funding and derivatives analytics.
- Crypto spot and derivatives, exchange market data, funding/liquidations where accessible, and read-only on-chain metrics.
- Market breadth, technical indicators, factor/quant research, screening, portfolio analytics, backtesting and paper-trading simulation.

### Macroeconomics and country risk
- GDP, inflation, employment, production, trade, fiscal and monetary indicators.
- Central-bank decisions, minutes, speeches, policy rates and balance sheets.
- Country/sovereign risk, political stability, sanctions, export controls, tariffs, trade restrictions and supply-chain exposures.
- Cross-country and time-series comparisons, with source timestamps and revisions preserved where available.

### Geopolitics, events and physical-world intelligence
- Conflict, protest, disaster, election, legislative, sanctions and policy-event monitoring.
- Event timelines, geographic context, affected entities and possible market/supply-chain transmission channels.
- Maritime AIS, ports, anchorages, chokepoints, shipping routes, vessel activity and port disruption.
- Energy infrastructure, pipelines, refineries, power generation, data centres, mines and critical-material facilities.
- Aviation and satellite-derived indicators where lawfully available, plus weather, wildfire, agriculture and disaster layers.

### Companies and organisations
- Company profiles, financial statements, ratios, valuation, ownership, subsidiaries, peers and corporate relationships.
- Earnings, guidance, investor presentations, exchange announcements, regulatory filings and filing timelines.
- M&A, fundraising, private-market signals, patents, public procurement/contracts, sanctions exposure and litigation records where public.
- News timelines, source-attributed sentiment and entity-level event history.

### Research workflow
- Unified natural-language search across connected datasets and indexed local documents.
- Evidence-linked answers with source, retrieval time, period covered, unit, market, currency, data quality and caveats.
- Custom news/event monitors, watchlists, alerts, notes, local document library, dashboards and exportable reports.
- AI research agents and local Ollama support, with tool permissions separated from ordinary text generation.
- Prediction-market data where an accessible source permits read-only retrieval.

## Existing Fincept components to reuse

The upstream code already contains native screens and services for markets, equity research, derivatives/F&O, crypto, economics, geopolitics, maritime, news, portfolios, watchlists, prediction markets, backtesting, quant research, reports, notes, MCP and AI chat. The implementation should extend these bounded contexts rather than duplicate them.

The codebase documents a Qt6/C++20 desktop application with embedded Python, an in-process DataHub, SQLite-backed storage/cache, an MCP tool registry, multi-provider LLM tool loops and an Ollama provider at `http://localhost:11434`. Local Ollama requires a model installed by the user. Model choice must be based on the machine's actual memory and performance, not a fixed assumption.

The current screens and service directories are an inventory, not proof that every feature is complete or every data source is enabled. A feature is considered available only after its data path, source terms, error handling and UI have been verified.

## Data-source policy

Prioritise public-sector, exchange, company-filing and provider-documented sources. Candidate integrations include:
- Macro: FRED, IMF, World Bank, Eurostat, DBnomics and national statistical/central-bank sources.
- Corporate: SEC EDGAR and other official company registries, exchanges and regulators where public access is permitted.
- News/events: GDELT and official government, regulator, multilateral and emergency-agency feeds.
- Geospatial/infrastructure: OpenStreetMap and public government geospatial datasets; NASA FIRMS and other public satellite/environmental feeds where terms permit.
- Markets: official exchange/vendor APIs, public delayed feeds and documented free tiers; CCXT adapters and exchange public endpoints for crypto market data.
- Other specialist datasets only after their access terms and coverage have been checked.

This list is a candidate source register, not a promise that all feeds are free or currently wired. Each adapter must document: provider, dataset, public/free tier, key requirements, limits, delay, history depth, coverage, licence/terms, redistribution restrictions and last successful retrieval. Avoid scraping or unofficial endpoints where the provider's terms prohibit it. Mark delayed, estimated, partial, stale and unavailable data explicitly.

## Natural-language search contract

Use the existing AI chat and MCP/tool-dispatch infrastructure. Add a research-oriented route that:
1. Parses the query into entities, instruments, geography, event type, time period and requested metric.
2. Selects only tools relevant to that intent.
3. Retrieves structured records from configured sources.
4. Returns source citations/links, retrieval timestamps, units, period coverage and limitations.
5. Distinguishes observed facts from model-generated interpretation.
6. Says when data is unavailable instead of filling gaps with guessed figures.

Ollama is the preferred no-subscription LLM route when the user's Mac can run a suitable local model. Remote providers remain optional and may incur charges. Provider/API credentials stay in local secure storage and must never be committed or sent to this repository.

## Implementation sequence

1. **Safety and profile:** enforce local paper-only trading, block live broker execution, disable risky wallet actions, constrain AI/MCP execution and add explicit read-only tool policies. Preserve market-data reads.
2. **Research search:** add a single native search entry point, query routing, evidence/source metadata and a unified result view.
3. **Data foundation:** normalise instruments, entities, locations, events, units, currencies, timestamps and source-quality metadata; add caching and connector status.
4. **Company research:** consolidate fundamentals, filings, ownership, news, peers and event timelines around an entity workspace.
5. **Macro and geopolitical intelligence:** country profiles, policy/event timelines, sanctions/trade exposure, infrastructure and supply-chain views.
6. **Maritime and geospatial intelligence:** vessel/port/chokepoint workflows and public infrastructure/weather/satellite layers.
7. **Quant and portfolio workflows:** screening, analytics, strategy testing, portfolio/watchlist/alerts and local paper execution.
8. **Verification and packaging:** automated unit/self-tests, Mac build, UI smoke tests, source-by-source coverage audit and a clean install/update path.

Each phase should be committed independently. Do not advertise a capability as implemented merely because a directory, screen name or connector stub exists.

## Acceptance criteria

- Native macOS desktop UI; no browser-only replacement.
- Search works in ordinary language and returns sourced, timestamped results.
- No live orders, cancels, modifications, position closes, broker-side paper orders, wallet signatures or withdrawals can be triggered by the user interface, AI, agents, scripts, workflows or external MCP servers.
- Paper orders are simulated locally and labelled PAPER at every screen and in the audit log.
- Market-data reads remain available without execution permissions.
- Source limitations and paid/restricted tiers are visible to the user.
- No secrets, personal files, local database contents or API keys are committed.
- The modified macOS build passes compilation and targeted tests on the user's Mac before it is treated as usable.

## Build and licence constraints

The project is AGPL-3.0-or-later and requires its documented Qt/CMake/Clang/Python toolchain. This hosted workflow can inspect and modify repository files, but it cannot run Xcode, Qt or a native macOS build on the user's Mac. A successful GitHub commit is not a successful application build. Keep upstream history intact and build/test the personal branch locally before relying on it.
