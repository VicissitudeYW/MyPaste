// input: Explicit isolated runtime profile with system clipboard disabled.
// output: Focused MCP contracts, a restart host and an isolated official SDK host.
// pos: Test-only application entry points before normal desktop startup.
// update: Keep tests/mcp/README.md and P16 verification in sync.
#pragma once
class QApplication;
int runLocalMcpContracts();
int runLocalMcpContractHost(QApplication &application);
int runLocalMcpSdkHost(QApplication &application);
