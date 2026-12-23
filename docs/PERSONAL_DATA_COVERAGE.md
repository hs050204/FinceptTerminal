# Personal research desk — data coverage and access audit

Audit date: 2026-12-23  
Audited file: `fincept-qt/resources/data_connectors.json` (schema 1)

## Scope and interpretation

This is a source-code and connector-catalogue audit. It counts declared connector entries and records their published key metadata. It does **not** prove that every script is currently operational, that every endpoint is reachable, or that the advertised data is complete, current, free for every use, or licensed for redistribution.

A screen, service directory or catalogue entry is not treated as proof of a working feed. Runtime verification and source-by-source terms review remain required.

## Connector catalogue

The current catalogue declares 204 connectors:

| Category | Entries | Notes |
|---|---:|---|
| Government & Statistics | 48 | National open-data portals, official statistics, legislative and development datasets. Coverage varies by country. |
| Macro & Central Banks | 45 | Central-bank, IMF, BIS, OECD, World Bank, FX and economic series. Mostly historical or periodic data. |
| Markets & Equities | 34 | SEC filings, quotes, fundamentals, exchanges, screeners and market history. Many broad-market vendors require an API key or have tier limits. |
| Energy, Commodities & Climate | 28 | Energy balances, commodity prices, agriculture, weather, climate and emissions. |
| Geospatial & Geopolitics | 14 | Humanitarian datasets, conflict data, geocoding, map features, satellite imagery and governance indicators. |
| Crypto & DeFi | 12 | Market prices, DeFi metrics, derivatives indicators and on-chain data. |
| Academic & Research | 8 | Research papers, datasets and scholarly metadata. |
| News & Alternative Data | 6 | Company news and supplementary public indicators. |
| China & Asia | 5 | Regional data connectors. |
| Shipping | 3 | AISStream, Global Fishing Watch and MarineTraffic. |
| Other | 1 | Local CSV, JSON, Excel, Parquet and Arrow files. |

The catalogue uses 34 region labels, including the broad label Global. A region label does not mean every country or exchange in that region is covered.

### Credential metadata

- 87 connectors declare one or more `env_keys`.
- 59 set `key_required=true`.
- 28 declare environment keys while setting `key_required=false`. These appear to be optional credentials, higher-rate access or metadata mismatches; the actual script must be checked before calling one keyless.
- 117 declare no environment key.

A free API key is still a credential requirement. A free tier may have rate limits, history caps, delayed data, personal-use conditions or redistribution restrictions. No connector is classified as unrestricted solely because its API key is free.

## Coverage by domain

### Macro, central banks and government

Useful declared sources include the IMF DataMapper/SDMX feeds, World Bank Open Data and Pink Sheet, BIS, OECD SDMX, ECB, Bank of England, Bank of Japan, Bank of Canada, Norges Bank, Riksbank, Reserve Bank of Australia, Brazil's BCB, Eurostat and national statistics offices. FRED, several US government APIs and some specialised datasets require a registered key.

This is the strongest public-data area in the catalogue. Expect different release frequencies, revisions, base years and definitions. It is not a live macro terminal: most series are monthly, quarterly, annual or published after a delay.

### Listed companies and markets

The catalogue includes SEC EDGAR and XBRL Company Facts without an API key, plus Cboe delayed data, Cboe volatility indices, public Yahoo Finance endpoints, TradingView screener data, and commercial/free-tier vendors such as Alpha Vantage, EODHD, Finnhub, Financial Modeling Prep, Marketstack, Polygon, SimFin, Tiingo and Twelve Data.

The native Equity Research screen already has company overview, financials, filings, ownership, peers, earnings, valuation, options and technical analysis sections. The Company Snapshot service combines SEC company facts with Yahoo-derived fields.

Limits:
- SEC filing coverage is for US registrants; it does not provide equivalent filings for every country.
- Yahoo Finance is an unofficial integration and must be treated as best-effort, not a contractually stable market-data feed.
- Cboe data is described in the connector catalogue as delayed/public CDN data.
- Commercial vendor free tiers vary by endpoint and can change. They are not a guarantee of free real-time quotes on every exchange.
- Exchange real-time data is subject to venue licensing and entitlement rules. A free application cannot make all exchange feeds unrestricted.

### Crypto and DeFi

Keyless catalogue entries include CoinPaprika, DeFiLlama, DexScreener, Blockchain.com network statistics and Alternative.me sentiment. CoinGecko, CoinGlass, CoinMarketCap, CoinCap, CryptoCompare, Glassnode and other specialist connectors declare API keys.

The native crypto terminal supports market-data reads through exchange sessions. In this personal branch, authenticated exchange RPC is restricted to read methods; live order placement, cancellation, leverage and margin changes are blocked. Crypto order entry is not a live exchange execution feature.

Public price/volume data is not equivalent to full exchange-grade derivatives coverage. Funding, open interest, liquidations, order-book depth and on-chain history may be provider-limited or require credentials.

### Energy, commodities, agriculture and weather

Declared keyless sources include FAOSTAT, World Bank commodity prices, Open-Meteo, IRENA, Climate TRACE, Our World in Data, Global Solar Atlas, ENTSOG gas transparency and several open energy datasets. EIA, USDA, NOAA, Copernicus, ENTSO-E, metals-price providers and some specialist datasets require keys or accounts.

Coverage is uneven by commodity, geography and frequency. A global indicator may be annual or monthly; it is not a substitute for exchange-traded futures quotes or continuous intraday curves.

### Geospatial and geopolitics

Declared public sources include HDX, NASA GIBS imagery, OpenStreetMap Nominatim and Overpass, Worldwide Governance Indicators, RSF Press Freedom and WMO OSCAR. ACLED requires an account credential; Global Trade Alert, ReliefWeb and satellite providers declare keys.

The native Geopolitics screen has a separate service path to Fincept's `/research/news-events` endpoint. The service source code records a 3-credit charge per request and sign-in/credit restrictions. In this branch the event and reference-list API calls are blocked by the free-data policy. Cached events and reference data remain viewable; a cache miss returns an explicit warning. This is not an unlimited free public feed.

GDELT is not a declared entry in the current 204-connector catalogue. A dedicated, verifiable event-ingestion route remains a gap.

### Shipping and maritime

The catalogue contains three dedicated shipping sources:
- AISStream — API key declared.
- Global Fishing Watch — API key declared.
- MarineTraffic — API key declared.

The native Maritime screen uses Fincept's `/marine` service endpoint. Its source code documents credit-metered calls for vessel positions, area searches and voyage history. In this branch those billed API calls are blocked by the free-data policy. Existing cached positions, area searches and history can still be displayed; a cache miss returns an explicit warning. It is not a free unlimited AIS feed.

A free account or free API key does not guarantee unrestricted global coverage, historical depth or commercial-use permission. The app must show the source, age of last AIS fix, coverage and any provider limits.

### Aviation, satellites and infrastructure

The catalogue includes NASA GIBS imagery, N2YO satellite tracking, Sentinel Hub, OpenStreetMap and other public infrastructure/geospatial feeds. This is useful for imagery discovery, satellite tracking and mapping public infrastructure.

Aviation tracking is not represented by a dedicated connector in this catalogue. OpenStreetMap infrastructure points are not a live asset-status feed. Commercial high-resolution imagery, persistent monitoring and reliable asset-level detection are not guaranteed by the public sources listed here.

### Corporate relationships, legal and private markets

The app has a relationship-map screen and the data catalogue includes SEC filings, GLEIF legal-entity identifiers, OpenCorporates and Quiver Quantitative. These do not amount to complete global ownership, private-market, M&A, patents, public procurement or litigation coverage.

A dedicated connector and field-by-field source audit is still required for:
- Patent applications and grants across major patent offices.
- Court cases, dockets and regulatory enforcement.
- Public procurement awards and contract amendments across countries.
- M&A, private fundraising and private-market ownership.
- Global subsidiary and beneficial-ownership relationships.

## Existing native capabilities to reuse

The source tree contains native screens/services for markets, equity research, crypto, economics, geopolitics, maritime, news, portfolios, screeners, options, backtesting, quant research, reports, AI chat and prediction markets.

These are the base UI and service boundaries for the fork. Feature depth and data access must still be verified at the endpoint and operation level.

The native AI Chat already has tool-calling support through the internal MCP layer, including screen navigation, reading UI state and running bundled data scripts. This branch adds a cross-domain research prompt that instructs the model to use connected sources, cite claims, report timestamps/units and disclose data gaps. It is a prompt-assisted natural-language entry point, not yet a deterministic unified search/index service across all 204 connectors.

## Priority gaps for this fork

1. Build a source registry that exposes access type (keyless, free-key, metered, paid, delayed), rate limit, history depth, coverage, last success, licence and data freshness.
2. Add a deterministic natural-language research router over approved read-only connectors. It must identify the required sources, query only what is relevant, and return provenance and retrieval time. It must not invent connector coverage.
3. Add or verify broader public event ingestion, especially GDELT and official sanctions/export-control lists.
4. Build dedicated aviation tracking and infrastructure-watch sources, with coverage and licensing visible.
5. Add public-source connectors for patents, litigation, public contracts, corporate registries and M&A/private-market signals.
6. Establish a tested free-first market data matrix by exchange and asset class. Make delays, missing exchanges and API limits visible; do not advertise universal real-time coverage.
7. Replace or clearly label the credit-metered Fincept geopolitics/maritime paths where an equivalent free public source can meet the use case.

## Free-first rule

The desktop codebase is open source, and the catalogue includes substantial public/keyless data. That does not make every data feed free. This personal build should:
- Prefer keyless public endpoints and official datasets.
- Allow optional free API keys only when the provider's terms permit the intended use.
- Keep metered Fincept services and paid provider tiers off by default.
- Never silently fall back to a paid endpoint.
- Known Fincept credit-billed geopolitics and maritime REST paths are compile-time disabled in `PersonalResearchDataPolicy.h`; stale cached results remain available.
- Apply the same guard before adding any other credit-billed source.
- Do not create a runtime toggle for metered sources without an explicit request.
- Never imply that delayed, partial or estimated data is live or complete.

Source catalogue metadata is maintained in `fincept-qt/resources/data_connectors.json`; runtime rules and access costs are defined in the corresponding scripts/services and provider terms.
