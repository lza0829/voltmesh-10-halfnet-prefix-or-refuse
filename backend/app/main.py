"""
伏络控制面：只回 title/summary/lines/table/report/ok，禁止把原始结构包甩给页面。
"""
from __future__ import annotations

from typing import Any

from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware

from harness import suite

app = FastAPI(title="伏络", version="0.1.0")
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)


def ui_only(payload: dict) -> dict:
    out: dict[str, Any] = {
        "title": payload.get("title") or "",
        "summary": payload.get("summary") or "",
        "lines": list(payload.get("lines") or []),
    }
    if payload.get("table") is not None:
        out["table"] = payload["table"]
    if payload.get("report"):
        out["report"] = payload["report"]
    if "ok" in payload:
        out["ok"] = bool(payload["ok"])
    return out


@app.get("/api/health")
def health():
    return ui_only(
        {
            "title": "健康",
            "summary": "伏络控制面可用",
            "lines": ["电路图册求解观测就绪"],
            "ok": True,
        }
    )


@app.get("/api/catalog")
def api_catalog():
    return ui_only(suite.catalog_view())


@app.post("/api/solve")
def api_solve():
    return ui_only(suite.solve_view())


@app.get("/api/nodes")
def api_nodes():
    return ui_only(suite.nodes_view())


@app.get("/api/branches")
def api_branches():
    return ui_only(suite.branches_view())


@app.get("/api/kcl")
def api_kcl():
    return ui_only(suite.kcl_view())


@app.post("/api/tran")
def api_tran():
    return ui_only(suite.tran_view())


@app.get("/api/devices")
def api_devices():
    return ui_only(suite.devices_view())


@app.get("/api/converge")
def api_converge():
    return ui_only(suite.converge_view())


@app.post("/api/memory")
def api_memory():
    return ui_only(suite.memory_view())


@app.post("/api/dual")
def api_dual():
    return ui_only(suite.dual_view())


@app.post("/api/batch")
def api_batch():
    return ui_only(suite.batch_view())


@app.post("/api/suite")
def api_suite():
    return ui_only(suite.suite_view())


@app.get("/api/guide")
def api_guide():
    return ui_only(suite.guide_view())
