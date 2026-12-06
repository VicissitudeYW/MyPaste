"""Verify MyPaste through the locally installed official Python MCP SDK."""
from __future__ import annotations

import argparse
import asyncio
import hashlib
import importlib
import importlib.metadata
import inspect
import json
import os
import platform
import site
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

REPOSITORY = Path(__file__).resolve().parents[2]
SDK_DIRECTORY = Path(os.environ.get("MYPASTE_MCP_SDK_DIR", REPOSITORY / "build/p16b/sdk_packages")).resolve()
sys.path.insert(0, str(SDK_DIRECTORY))
# Process the official pywin32.pth, including its portable DLL bootstrap.
site.addsitedir(str(SDK_DIRECTORY))

import mcp
import mcp_types
from mcp import Client, Implementation, MCPError, StdioServerParameters, stdio_client

WINDOWS_SUPPORT = importlib.import_module("mcp.os.win32.utilities")


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def file_record(path: Path) -> dict[str, Any]:
    return {"path": str(path), "bytes": path.stat().st_size, "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}


def sdk_evidence() -> dict[str, Any]:
    require(sys.platform == "win32" and sys.version_info[:2] == (3, 12), "Use Windows and Python 3.12")
    require(WINDOWS_SUPPORT.win32api is not None and WINDOWS_SUPPORT.win32job is not None, "pywin32 Job Object support unavailable")
    module_files = {
        "mcp": Path(mcp.__file__).resolve(),
        "mcp_types": Path(mcp_types.__file__).resolve(),
        "client": Path(inspect.getfile(Client)).resolve(),
        "stdio_client": Path(inspect.getfile(inspect.unwrap(stdio_client))).resolve(),
        "windows_transport": Path(WINDOWS_SUPPORT.__file__).resolve(),
        "win32api": Path(WINDOWS_SUPPORT.win32api.__file__).resolve(),
        "win32job": Path(WINDOWS_SUPPORT.win32job.__file__).resolve(),
    }
    require(all(path.is_relative_to(SDK_DIRECTORY) for path in module_files.values()), "SDK module resolved outside the local installation")
    packages = sorted(
        ({"name": distribution.metadata["Name"], "version": distribution.version,
          "location": str(distribution.locate_file(""))}
         for distribution in importlib.metadata.distributions(path=[str(SDK_DIRECTORY)])),
        key=lambda package: package["name"].lower(),
    )
    versions = {package["name"].lower().replace("_", "-"): package["version"] for package in packages}
    require(versions.get("mcp") == "2.3.0" and versions.get("mcp-types") == "2.3.0", "Unexpected official SDK version")
    return {
        "directory": str(SDK_DIRECTORY), "packages": packages,
        "sources": {name: file_record(path) for name, path in module_files.items()},
        "lock": file_record(Path(__file__).with_name("requirements-sdk-win-py312.lock")),
        "job_object_available": True,
        "bridge_creation_flags": "Official mcp.os.win32.utilities uses CREATE_NO_WINDOW on normal and fallback spawn paths",
    }


async def wait_ready(host: subprocess.Popen[bytes], stdout_path: Path) -> dict[str, Any]:
    deadline = time.monotonic() + 30
    with stdout_path.open(encoding="utf-8") as stream:
        while time.monotonic() < deadline:
            line = stream.readline()
            if line:
                try:
                    document = json.loads(line)
                except json.JSONDecodeError:
                    continue
                if isinstance(document, dict) and document.get("event") == "mcp-sdk-host-ready":
                    return document
            elif host.poll() is not None:
                raise RuntimeError(f"SDK host exited before readiness, exit={host.returncode}")
            else:
                await asyncio.sleep(0.05)
    raise TimeoutError("SDK host did not become ready within 30 seconds")


def validate_ready(ready: dict[str, Any], *, host: subprocess.Popen[bytes], binary: Path, profile: Path) -> None:
    require(set(ready) == {"event", "bridge", "clientId", "boardId", "deniedBoardId", "itemId", "text", "query", "hostPid"}, "Unexpected host readiness fields")
    require(ready["hostPid"] == host.pid, "Host PID does not belong to this client")
    require(all(isinstance(ready[key], str) and ready[key] for key in ("clientId", "boardId", "deniedBoardId", "itemId", "text", "query")), "Missing fixture identity or text")
    require(ready["boardId"] != ready["deniedBoardId"], "Denied board must be distinct")
    bridge = ready["bridge"]
    require(isinstance(bridge, dict) and set(bridge) == {"command", "args"}, "Unexpected bridge configuration")
    require(Path(bridge["command"]).resolve() == binary.with_name("MPasteMcpBridge.exe"), "Bridge is not beside the supplied host")
    require(bridge["args"][:2] == ["--client", ready["clientId"]] and len(bridge["args"]) == 4, "Unexpected bridge arguments")
    require(bridge["args"][2] == "--test-profile" and Path(bridge["args"][3]).resolve() == profile, "Bridge profile mismatch")
    require(any("\u3400" <= character <= "\u9fff" for character in ready["query"]), "Fixture query must contain Chinese")
    require(ready["query"] in ready["text"] and any(ord(character) > 0xffff for character in ready["text"]), "Fixture must include the query and supplementary Unicode")
    require(len(ready["text"].encode("utf-8")) <= 65536, "Fixture exceeds the full-text read limit")


async def exercise(ready: dict[str, Any], result: dict[str, Any], bridge_stderr: Any) -> None:
    environment = {name: os.environ[name] for name in (
        "QT_QPA_PLATFORM", "QT_QPA_PLATFORM_PLUGIN_PATH", "QT_PLUGIN_PATH", "QT_QUICK_BACKEND",
        "QML_IMPORT_PATH", "QML2_IMPORT_PATH",
    ) if name in os.environ}
    parameters = StdioServerParameters(**ready["bridge"], env=environment)
    # This fixed-version private registry is observed only, never patched. The
    # official stdio context retains responsibility for spawning and Job cleanup.
    previous_processes = set(WINDOWS_SUPPORT._process_jobs)
    owned_processes = []
    try:
        async with Client(
            stdio_client(parameters, errlog=bridge_stderr), mode="auto", read_timeout_seconds=15,
            client_info=Implementation(name="MyPasteOfficialSdkIntegration", version="1"),
        ) as client:
            owned_processes = [process for process in WINDOWS_SUPPORT._process_jobs if process not in previous_processes]
            require(len(owned_processes) == 1, "Expected one new SDK-owned bridge with an assigned Job Object")
            bridge = owned_processes[0]
            result["processes"]["bridge"] = {
                "pid": bridge.pid, "parent_client_pid": os.getpid(), "job_object_assigned": True,
                "pid_observation": "Read-only mcp 2.3.0 private _process_jobs registry",
            }
            require(client.protocol_version == "2026-07-28", "Unexpected negotiated protocol version")
            require(client.server_info is not None and client.server_info.name == "MyPaste" and bool(client.server_info.version), "Missing MyPaste server identity")
            discovery = client.session.discover_result
            require(discovery is not None and client.session.initialize_result is None, "Auto mode did not complete modern discovery")
            result["negotiation"] = {
                "mode": "auto", "protocol_version": client.protocol_version,
                "server_info": client.server_info.model_dump(by_alias=True, exclude_none=True),
                "discovery": discovery.model_dump(by_alias=True, exclude_none=True),
                "request_metadata": "Generated by the unmodified official SDK, no per-call meta supplied",
            }
            listing = await client.list_tools()
            result["tools_list"] = listing.model_dump(by_alias=True, exclude_none=True)
            require({tool.name for tool in listing.tools} == {"search_items", "get_item_text"} and listing.next_cursor is None, "Unexpected granted tool listing")
            for tool in listing.tools:
                require(tool.input_schema["properties"]["boardId"]["enum"] == [ready["boardId"]], "Tool schema exposed an unauthorized board")
            search = await client.call_tool("search_items", {"boardId": ready["boardId"], "query": ready["query"], "limit": 1})
            result["search"] = search.model_dump(by_alias=True, exclude_none=True)
            require(not search.is_error and isinstance(search.structured_content, dict), "Chinese search failed")
            found = search.structured_content
            require(found["boardId"] == ready["boardId"] and [item["itemId"] for item in found["items"]] == [ready["itemId"]], "Chinese search returned the wrong item")
            read = await client.call_tool("get_item_text", {"boardId": ready["boardId"], "itemId": ready["itemId"]})
            result["read"] = read.model_dump(by_alias=True, exclude_none=True)
            require(not read.is_error and isinstance(read.structured_content, dict), "Unicode text read failed")
            body = read.structured_content
            require(body["boardId"] == ready["boardId"] and body["itemId"] == ready["itemId"] and body["text"] == ready["text"] and body["truncated"] is False, "Full Unicode body differs from the synthetic source")
            try:
                await client.call_tool("get_item_text", {"boardId": ready["deniedBoardId"], "itemId": ready["itemId"]})
            except MCPError as denied:
                result["denied_board"] = {"exception_type": type(denied).__name__, "error": denied.error.model_dump(by_alias=True, exclude_none=True)}
                require(denied.code == -32001 and denied.message == "Permission denied.", "Unauthorized board failed for an unexpected reason")
            else:
                raise AssertionError("Unauthorized board call unexpectedly succeeded")
    finally:
        # Let the SDK finish its stdin-close / Job Object cleanup before observing
        # exit or terminating a surviving process object owned by this invocation.
        for process in owned_processes:
            deadline = time.monotonic() + 3
            while process.returncode is None and time.monotonic() < deadline:
                await asyncio.sleep(0.02)
            forced = process.returncode is None
            if forced:
                process.terminate()
                await asyncio.wait_for(process.wait(), timeout=3)
            result["processes"]["bridge"].update({
                "exited": process.returncode is not None, "exit_code": process.returncode,
                "fallback_termination": forced, "job_registration_released": process not in WINDOWS_SUPPORT._process_jobs,
            })


async def run(arguments: argparse.Namespace) -> int:
    binary = arguments.binary.resolve()
    profile = arguments.profile
    output = arguments.output.resolve()
    require(profile.is_absolute() and not profile.exists(), "Supply a new absolute test profile directory")
    require(binary.is_file(), "Host binary does not exist")
    require(not output.exists(), "Result file already exists")
    output.parent.mkdir(parents=True, exist_ok=True)
    profile = profile.resolve()
    result: dict[str, Any] = {
        "status": "running", "python": {"executable": sys.executable, "version": platform.python_version()},
        "sdk": sdk_evidence(), "binary": file_record(binary), "profile": str(profile),
        "client_script": file_record(Path(__file__).resolve()),
        "processes": {"client": {"pid": os.getpid()}},
    }
    host_stdout = output.with_suffix(".host.stdout.txt")
    host_stderr = output.with_suffix(".host.stderr.txt")
    bridge_stderr = output.with_suffix(".bridge.stderr.txt")
    host = None
    started = time.monotonic()
    with host_stdout.open("wb") as stdout, host_stderr.open("wb") as stderr, bridge_stderr.open("w", encoding="utf-8") as bridge_log:
        try:
            environment = os.environ.copy()
            environment.update(QT_QPA_PLATFORM="offscreen", QT_QUICK_BACKEND="software")
            host = subprocess.Popen(
                [str(binary), "--test-profile", str(profile), "--mcp-sdk-host"],
                cwd=str(binary.parent), env=environment, stdin=subprocess.DEVNULL,
                stdout=stdout, stderr=stderr, creationflags=subprocess.CREATE_NO_WINDOW,
            )
            result["processes"]["host"] = {"pid": host.pid, "creationflags": "CREATE_NO_WINDOW"}
            ready = await wait_ready(host, host_stdout)
            validate_ready(ready, host=host, binary=binary, profile=profile)
            result["host_ready"] = ready
            async with asyncio.timeout(60):
                await exercise(ready, result, bridge_log)
            require(not result["processes"]["bridge"]["fallback_termination"], "Official SDK cleanup left a live bridge")
            require(result["processes"]["bridge"]["job_registration_released"], "Official SDK retained the bridge Job Object registration")
            require(host.poll() is None, "Host exited before the SDK session completed")
            result["status"] = "passed"
        except Exception as error:
            result["status"] = "failed"
            result["failure"] = {"type": type(error).__name__, "message": str(error)}
        finally:
            if host is not None:
                terminated = host.poll() is None
                if terminated:
                    host.terminate()
                try:
                    host.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    host.kill()
                    host.wait(timeout=3)
                result["processes"]["host"].update({"exited": host.returncode is not None, "exit_code": host.returncode, "client_terminated": terminated})
    result["elapsed_ms"] = round((time.monotonic() - started) * 1000)
    result["logs"] = [file_record(path) for path in (host_stdout, host_stderr, bridge_stderr)]
    output.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"status": result["status"], "output": str(output), "processes": result["processes"]}, ensure_ascii=False))
    return 0 if result["status"] == "passed" else 1


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True, help="Quick test-build MPaste.exe")
    parser.add_argument("--profile", type=Path, required=True, help="New absolute isolated profile directory")
    parser.add_argument("--output", type=Path, required=True, help="New JSON evidence file")
    return asyncio.run(run(parser.parse_args()))


if __name__ == "__main__":
    raise SystemExit(main())
