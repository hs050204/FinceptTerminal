# Research data-source audit

This file describes the source catalogue and the Research Workspace's current use of it. It is not a legal opinion or a promise that a provider's free tier permits commercial use, redistribution or unrestricted automated polling.

## Catalogue inventory

The generated `fincept-qt/resources/data_connectors.json` catalogue contains 204 connector definitions across 11 categories. It is the machine-readable source of truth for connector names, scripts, commands, credential keys, key-required flags and command argument hints. The catalogue is generated; edit its generator or overrides rather than hand-editing the JSON.

A connector marked `key_required: false` is not necessarily unlimited, real-time, free for commercial use, or suitable for redistribution. Some providers apply anonymous preview caps, IP throttles, fair-use terms or separate paid plans.

## Sources currently used by the country dossier

| Data | Connector | Request | Credentials / limits | What the UI displays |
|---|---|---|---|---|
| Macroeconomic snapshot | World Bank Open Data, `worldbank_data.py` | Explicit user action; country name is resolved against the World Bank country catalogue before requesting the snapshot | No API key is required by the connector; provider availability and response freshness still apply | GDP per capita, GDP growth, inflation, unemployment, population and life expectancy when returned; each value retains its own observation year and unit |
| Trade partners | UN Comtrade, `un_comtrade_data.py` | Explicit user action; country ISO-3 code and the selected annual period are passed to the connector | No key is required for the preview path. The script documents a 500-record per-call unauthenticated cap. A subscription key increases limits (documented by the script as 500 calls/day and up to 100,000 records/call) | Export and import partner records, sorted by reported trade value, showing up to 20 rows per flow from the response. The UI states the period and preview limitation |
| Humanitarian datasets | HDX CKAN, `hdx_data.py` | Separate explicit user action | Public CKAN API; no Fincept credit charge | Dataset title, publisher, dataset date, resource count, licence, tags and link. These are catalogue metadata, not verified live incident counts |
| Conflict and geopolitical events | Fincept Geopolitics service | Separate explicit user action | The service documents a 3-credit request for the events endpoint; not run by the background RSS monitor | Returned events merge with the RSS timeline and retain provider/source fields |
| Company snapshot | Yahoo Finance with SEC EDGAR fallback for US filers | Company lookup | Yahoo endpoint coverage, delay and reuse conditions can vary; SEC fallback is limited to US filers | Provider-reported snapshot and financial fields with field-source and missing-data notes |

The macro and trade queries are initiated by the user and are not part of the 10-minute RSS monitor. The Comtrade request currently uses the year two calendar years before the current year as a conservative annual comparison period; it does not claim that this is the latest available period for every reporter. Missing values and absent records are shown as missing, not estimated.

## Other available connectors and access constraints

The generated connector catalogue currently marks these as not requiring a key: IMF, OECD, ECB, World Bank, WITS, WTO and HDX. FRED, BEA and BLS are marked as requiring credentials in the catalogue. AISStream, Global Fishing Watch and MarineTraffic are marked as requiring provider credentials. Credential status, plan entitlement and endpoint limits should be checked before a connector is called.

The Fincept Macro service and the Maritime service have separate credit-metered endpoints. The Maritime service's source comments document these request costs:

- Area vessel search: 8 credits.
- Vessel history: 5 credits.
- Multi-position lookup: 3 credits.
- Single-position lookup: 1 credit.

These are not triggered by the workspace's automatic monitor timer. A country name is not a defensible geographic bounding box. The Research Workspace does not infer AIS coordinates from a country name; users must select a maritime query with explicit bounds or use the Maritime module.

The Research Workspace does not currently claim a joined vessel-to-company, port-to-company, commodity-to-company or conflict-to-equity exposure graph. These joins need stable identifiers and provider coverage on both sides. A coincident country name or similar headline is not enough to assert direct exposure.

## Natural-language research

The query planner in `ResearchQueryPlan.h` classifies common research wording into candidate domains (company, macro, trade, geopolitics, humanitarian, maritime and markets) and adds a source shortlist to the AI Chat draft. This is a deterministic prompt-planning aid, not a connector execution engine. The AI Chat draft still requires the user to press SEND; the planner does not claim that a source was queried.

The draft instructs the model to use only read-only connectors available in the chat, cite sources and dates, preserve units and periods, and state missing coverage. Connector calls and returned results must be checked in the AI Chat/tool layer.

## Required metadata for future integrations

Before adding another feed or joining it to a dossier, record:

- Provider, endpoint, command and source identifier.
- Required credentials, plan level, quotas, credit cost and backoff behaviour.
- Geography, instruments/entities, historical depth and known coverage gaps.
- Observation time, publication/release time, retrieval time, frequency, units, currency and revision/vintage where relevant.
- Provider status, error code, cache age and missing-data behaviour.
- Terms of use, licence, commercial-use and redistribution restrictions.

Do not label a connector "free" based only on the absence of an API key. Do not label data "real-time" unless the provider or returned metadata supports that claim.
