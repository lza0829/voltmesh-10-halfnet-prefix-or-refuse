# -*- coding: utf-8 -*-
"""伏络观测合取：编译求解、黄金对照、守恒核验、堆栈体检；只产出可展示字段。"""
from __future__ import annotations

import os
import subprocess
from pathlib import Path
from typing import Any

ROOT = Path(os.environ.get("VOLTMESH_ROOT", "/app"))
FIX = ROOT / "data" / "fixtures"
RUNS = ROOT / "data" / "runs"
BUILD = ROOT / "build"


def _read(path: Path) -> str:
    return path.read_text(encoding="utf-8") if path.exists() else ""


def _default_case() -> str:
    return (_read(FIX / "default_case.txt").strip() or "divider_equal")


def _ensure_built() -> dict[str, Any]:
    normal = BUILD / "normal" / "volt_solve"
    asan = BUILD / "asan" / "volt_solve"
    if normal.exists() and asan.exists():
        return {"ok": True, "summary": "求解算子已就绪", "lines": [str(normal), str(asan)]}
    proc = subprocess.run(
        ["bash", str(ROOT / "scripts" / "build_solver.sh")],
        cwd=str(ROOT),
        capture_output=True,
        text=True,
        timeout=600,
    )
    lines = [ln for ln in (proc.stdout + "\n" + proc.stderr).splitlines() if ln.strip()][-12:]
    ok = proc.returncode == 0 and normal.exists() and asan.exists()
    return {"ok": ok, "summary": "编译完成" if ok else "编译未通过", "lines": lines or ["无编译输出"]}


def _parse(text: str) -> dict[str, Any]:
    ok = None
    max_err = None
    max_kcl = None
    summary = ""
    lines: list[str] = []
    for ln in text.splitlines():
        if ln.startswith("OK="):
            ok = ln.split("=", 1)[1].strip() == "1"
        elif ln.startswith("MAX_ABS_ERR="):
            try:
                max_err = float(ln.split("=", 1)[1].strip())
            except ValueError:
                pass
        elif ln.startswith("MAX_KCL="):
            try:
                max_kcl = float(ln.split("=", 1)[1].strip())
            except ValueError:
                pass
        elif ln.startswith("SUMMARY="):
            summary = ln.split("=", 1)[1].strip()
        elif ln.startswith("LINE="):
            lines.append(ln.split("=", 1)[1].strip())
    return {"ok": ok, "max_abs_err": max_err, "max_kcl": max_kcl, "summary": summary, "lines": lines}


def _run_case(case: str, bin_path: Path | None = None) -> dict[str, Any]:
    RUNS.mkdir(parents=True, exist_ok=True)
    build = _ensure_built()
    if not build["ok"]:
        return {"title": "静点推算", "summary": "求解算子未就绪", "lines": build["lines"], "ok": False}
    bin_path = bin_path or (BUILD / "normal" / "volt_solve")
    case_dir = FIX / "cases" / case
    out_dir = RUNS / case
    proc = subprocess.run(
        [str(bin_path), str(case_dir), str(out_dir)],
        cwd=str(ROOT),
        capture_output=True,
        text=True,
        timeout=180,
    )
    parsed = _parse(proc.stdout)
    lines = list(parsed["lines"])
    if proc.stderr.strip():
        lines.extend([ln for ln in proc.stderr.splitlines() if ln.strip()][-4:])
    ok = parsed["ok"] if parsed["ok"] is not None else proc.returncode == 0
    return {
        "title": "静点推算",
        "summary": parsed["summary"] or ("求解完成" if ok else "求解未过"),
        "lines": lines or [f"图册={case}", f"返回码={proc.returncode}"],
        "ok": bool(ok),
        "max_abs_err": parsed["max_abs_err"],
        "max_kcl": parsed["max_kcl"],
        "case": case,
    }


def catalog_view() -> dict[str, Any]:
    names = [ln.strip() for ln in _read(FIX / "catalog.txt").splitlines() if ln.strip()]
    rows = []
    for name in names:
        label = _read(FIX / "cases" / name / "label.txt").strip() or name
        meta = _read(FIX / "cases" / name / "meta.txt")
        mode = "?"
        for ln in meta.splitlines():
            if ln.startswith("mode "):
                mode = ln.split()[1]
        rows.append([name, label, mode])
    return {
        "title": "图册装入",
        "summary": f"已登记 {len(rows)} 张电路图，默认用 {_default_case()}",
        "lines": [f"默认图册={_default_case()}"],
        "table": {"headers": ["编号", "说明", "工况"], "rows": rows},
        "ok": len(rows) > 0,
    }


def solve_view() -> dict[str, Any]:
    r = _run_case(_default_case())
    r["title"] = "静点推算"
    return r


def nodes_view() -> dict[str, Any]:
    case = _default_case()
    out = RUNS / case / "node_v.txt"
    if not out.exists():
        _run_case(case)
    vals = [ln.strip() for ln in _read(out).splitlines() if ln.strip()]
    rows = []
    for i, v in enumerate(vals):
        if i == 0:
            continue
        rows.append([f"节点{i}", v])
    return {
        "title": "节点电压册",
        "summary": f"图册 {case} 共 {len(rows)} 个非地节点",
        "lines": [f"输出={out}"],
        "table": {"headers": ["节点", "电压"], "rows": rows},
        "ok": len(rows) > 0,
    }


def branches_view() -> dict[str, Any]:
    case = _default_case()
    out = RUNS / case / "branch_i.txt"
    if not out.exists():
        _run_case(case)
    vals = [ln.strip() for ln in _read(out).splitlines() if ln.strip()]
    net = _read(FIX / "cases" / case / "netlist.txt").splitlines()
    names = []
    for ln in net:
        s = ln.strip()
        if not s or s[0] in "*#.":
            continue
        names.append(s.split()[0])
    rows = []
    for i, v in enumerate(vals):
        nm = names[i] if i < len(names) else f"支路{i+1}"
        rows.append([nm, v])
    return {
        "title": "支路电流册",
        "summary": f"图册 {case} 共 {len(rows)} 条支路电流",
        "lines": [f"输出={out}"],
        "table": {"headers": ["器件", "电流"], "rows": rows},
        "ok": len(rows) > 0,
    }


def kcl_view() -> dict[str, Any]:
    r = _run_case(_default_case())
    kcl = r.get("max_kcl")
    ok = r.get("ok") and (kcl is None or kcl < 1e-3)
    return {
        "title": "守恒核验",
        "summary": "节点电流代数和在容差内" if ok else "守恒残差偏大",
        "lines": r.get("lines") or [],
        "report": f"最大守恒残差={kcl}" if kcl is not None else "尚未测得残差",
        "ok": bool(ok),
    }


def tran_view() -> dict[str, Any]:
    case = "rc_step_be"
    r = _run_case(case)
    wave = RUNS / case / "wave.csv"
    lines = list(r.get("lines") or [])
    if wave.exists():
        nlines = len(_read(wave).splitlines()) - 1
        lines.append(f"波形行数={nlines}")
    r["title"] = "瞬态走线"
    r["lines"] = lines
    return r


def devices_view() -> dict[str, Any]:
    case = _default_case()
    net = _read(FIX / "cases" / case / "netlist.txt").splitlines()
    rows = []
    for ln in net:
        s = ln.strip()
        if not s or s[0] in "*#.":
            continue
        parts = s.split()
        kind = {"R": "电阻", "C": "电容", "L": "电感", "V": "电压源", "I": "电流源", "D": "二极管", "G": "压控源"}.get(
            parts[0][0].upper(), "器件"
        )
        rows.append([parts[0], kind, " ".join(parts[1:])])
    return {
        "title": "器件清册",
        "summary": f"图册 {case} 列出 {len(rows)} 只器件",
        "lines": [f"图册={case}"],
        "table": {"headers": ["名称", "类型", "连接与参数"], "rows": rows},
        "ok": len(rows) > 0,
    }


def converge_view() -> dict[str, Any]:
    r = _run_case(_default_case())
    lines = [ln for ln in (r.get("lines") or []) if "牛顿" in ln or "守恒" in ln or "节点" in ln]
    return {
        "title": "收敛诊断",
        "summary": r.get("summary") or "",
        "lines": lines or (r.get("lines") or []),
        "ok": bool(r.get("ok")),
    }


def memory_view() -> dict[str, Any]:
    build = _ensure_built()
    if not build["ok"]:
        return {"title": "堆栈体检", "summary": "安检算子未编译", "lines": build["lines"], "ok": False}
    asan = BUILD / "asan" / "volt_solve"
    r = _run_case(_default_case(), bin_path=asan)
    return {
        "title": "堆栈体检",
        "summary": "带内存安检复跑通过" if r.get("ok") else "带内存安检复跑未过",
        "lines": (r.get("lines") or [])[:10],
        "ok": bool(r.get("ok")),
    }


def dual_view() -> dict[str, Any]:
    case = (_read(FIX / "dual_case.txt").strip() or "dual_divider")
    r = _run_case(case)
    r["title"] = "双册对读"
    return r


def batch_view() -> dict[str, Any]:
    names = [ln.strip() for ln in _read(FIX / "batch_list.txt").splitlines() if ln.strip()]
    items = []
    all_ok = True
    for name in names:
        r = _run_case(name)
        ok = bool(r.get("ok"))
        all_ok = all_ok and ok
        items.append([name, "过" if ok else "未过", r.get("summary") or ""])
    return {
        "title": "联批验收",
        "summary": f"联批 {len(names)} 张图，{'全部通过' if all_ok else '存在未过'}",
        "lines": [f"清单={','.join(names)}"],
        "table": {"headers": ["图册", "结论", "摘要"], "rows": items},
        "ok": all_ok,
    }


def suite_view() -> dict[str, Any]:
    checks = [
        ("图册装入", catalog_view()),
        ("静点推算", solve_view()),
        ("守恒核验", kcl_view()),
        ("堆栈体检", memory_view()),
        ("联批验收", batch_view()),
    ]
    rows = [[n, "过" if v.get("ok") else "未过", v.get("summary") or ""] for n, v in checks]
    ok = all(v.get("ok") for _, v in checks)
    return {
        "title": "合取总览",
        "summary": "五项合取全部通过" if ok else "合取未齐，缺项即未完成",
        "lines": ["电压误差帽、守恒残差、堆栈体检、联批结论须同轮成立"],
        "table": {"headers": ["项目", "结论", "摘要"], "rows": rows},
        "ok": ok,
    }


def guide_view() -> dict[str, Any]:
    return {
        "title": "使用指引",
        "summary": "伏络：电路图册入算 → 静点与瞬态走线 → 电压/电流册与守恒核验同轮合取",
        "lines": [
            "先打开图册装入，确认默认图",
            "再跑静点推算或瞬态走线",
            "对照节点电压册与支路电流册",
            "守恒核验与堆栈体检都要过，合取总览才算齐",
            "页面只展示可读表格与文句，不抛原始结构包",
        ],
        "ok": True,
    }
