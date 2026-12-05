// input: Explicit isolated runtime profile with system clipboard disabled.
// output: Two focused MCP contracts and a bounded restart host.
// pos: Test-only application entry points before normal desktop startup.
// update: Keep tests/mcp/README.md and P16 verification in sync.
#pragma once
class QApplication;
int runLocalMcpContracts();
int runLocalMcpContractHost(QApplication &application);
