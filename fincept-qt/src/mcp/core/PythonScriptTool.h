#pragma once
// PythonScriptTool.h — the `python` core tool: find, describe and run the
// terminal's bundled analytics scripts (scripts/**, ~490 runnable entry points:
// market & macro data connectors, Analytics/*, AI Quant Lab, technicals …).
//
//   python(action="search", query="fred gdp")         ranked catalogue matches
//   python(action="info",   script="fred_data")        docstring, commands, options, API keys, main()
//   python(action="run",    script="fred_data", args=["series","GDP"])
//        → the result inline when it finishes within wait_s (≤ 25 s), otherwise a job id
//   python(action="status", job_id="job_000012", wait_s=25)   → long-poll; returns the result when done
//   python(action="cancel", job_id="job_000012")       → kills the process
//
// Policy (per script, never per tool):
//   blocked    — never runnable here: live order/money commands, wallet/broker/
//                prediction-market adapters, wallet signing, live strategies,
//                arbitrary-code runners, maintenance tools, tests and packaging
//   sensitive  — asks the user first (ToolApprovalDialog): non-execution work such
//                as read-only exchange account reads, LLM agent runners and voice I/O
//   normal     — bundled read-only research and analytics scripts run directly
// Scripts run through PythonRunner (P4: concurrency cap, venv routing, per-tree
// watchdog), never a raw QProcess.

#include "mcp/McpTypes.h"
#include "mcp/core/PythonScriptPolicy.h"

#include <QString>
#include <QStringList>

namespace fincept::mcp::core {

/// The `python` ToolDef.
ToolDef make_python_tool();

// The policy (blocked / sensitive / normal, approval kinds, PAPER refusal) is
// mcp/core/PythonScriptPolicy.h: python_scripts::classify, gate_run, ….

} // namespace fincept::mcp::core
