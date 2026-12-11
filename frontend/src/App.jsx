import React, { useCallback, useEffect, useState } from "react";
import { NavLink, Route, Routes } from "react-router-dom";

async function api(path, opts) {
  const res = await fetch(path, {
    headers: { "Content-Type": "application/json" },
    ...opts,
  });
  const data = await res.json();
  if (!res.ok) throw new Error(data.summary || data.detail || res.statusText);
  return data;
}

// 底部坞导航：刻意避开谱折/热格/脉宽/路存/串帧/纹深菜单用词
const NAV = [
  ["/", "图册装入"],
  ["/solve", "静点推算"],
  ["/nodes", "节点电压册"],
  ["/branches", "支路电流册"],
  ["/conserv", "守恒核验"],
  ["/tran", "瞬态走线"],
  ["/devices", "器件清册"],
  ["/diag", "收敛诊断"],
  ["/memory", "堆栈体检"],
  ["/dual", "双册对读"],
  ["/batch", "联批验收"],
  ["/final", "合取总览"],
  ["/guide", "使用指引"],
];

function Panel({ title, data, err, busy, onRun, runLabel, onReload }) {
  const verdict =
    data?.ok === true ? "本项过关" : data?.ok === false ? "本项未过" : "";
  return (
    <article className="sheet">
      <div className="sheet-head">
        <h1>{data?.title || title}</h1>
        {verdict && (
          <span className={`pill ${data.ok ? "pass" : "fail"}`}>{verdict}</span>
        )}
      </div>
      {err && <p className="fault">{err}</p>}
      <p className="lead">{data?.summary || (busy ? "正在取数…" : "尚未取数")}</p>
      {!!data?.lines?.length && (
        <ul className="bullets">
          {data.lines.map((line, i) => (
            <li key={i}>{line}</li>
          ))}
        </ul>
      )}
      {data?.report && <div className="note">{data.report}</div>}
      {data?.table?.headers && (
        <table className="sheet-table">
          <thead>
            <tr>
              {data.table.headers.map((h) => (
                <th key={h}>{h}</th>
              ))}
            </tr>
          </thead>
          <tbody>
            {(data.table.rows || []).map((row, i) => (
              <tr key={i}>
                {row.map((cell, j) => (
                  <td key={j}>{cell}</td>
                ))}
              </tr>
            ))}
          </tbody>
        </table>
      )}
      <div className="actions">
        {onRun && (
          <button type="button" disabled={busy} onClick={onRun}>
            {busy ? "执行中…" : runLabel || "执行"}
          </button>
        )}
        {onReload && (
          <button type="button" className="ghost" disabled={busy} onClick={onReload}>
            {busy ? "读取中…" : "重新读取"}
          </button>
        )}
      </div>
    </article>
  );
}

function usePage(path, method = "GET") {
  const [data, setData] = useState(null);
  const [err, setErr] = useState("");
  const [busy, setBusy] = useState(false);
  const load = useCallback(async () => {
    setBusy(true);
    setErr("");
    try {
      const d = await api(path, method === "POST" ? { method: "POST", body: "{}" } : undefined);
      setData(d);
    } catch (e) {
      setErr(String(e.message || e));
    } finally {
      setBusy(false);
    }
  }, [path, method]);
  useEffect(() => {
    if (method === "GET") load();
  }, [load, method]);
  return { data, err, busy, load };
}

function CatalogPage() {
  const { data, err, busy, load } = usePage("/api/catalog");
  return <Panel title="图册装入" data={data} err={err} busy={busy} onReload={load} />;
}
function SolvePage() {
  const { data, err, busy, load } = usePage("/api/solve", "POST");
  return <Panel title="静点推算" data={data} err={err} busy={busy} onRun={load} runLabel="开始推算" />;
}
function NodesPage() {
  const { data, err, busy, load } = usePage("/api/nodes");
  return <Panel title="节点电压册" data={data} err={err} busy={busy} onReload={load} />;
}
function BranchesPage() {
  const { data, err, busy, load } = usePage("/api/branches");
  return <Panel title="支路电流册" data={data} err={err} busy={busy} onReload={load} />;
}
function ConservPage() {
  const { data, err, busy, load } = usePage("/api/kcl");
  return <Panel title="守恒核验" data={data} err={err} busy={busy} onReload={load} />;
}
function TranPage() {
  const { data, err, busy, load } = usePage("/api/tran", "POST");
  return <Panel title="瞬态走线" data={data} err={err} busy={busy} onRun={load} runLabel="开跑瞬态" />;
}
function DevicesPage() {
  const { data, err, busy, load } = usePage("/api/devices");
  return <Panel title="器件清册" data={data} err={err} busy={busy} onReload={load} />;
}
function DiagPage() {
  const { data, err, busy, load } = usePage("/api/converge");
  return <Panel title="收敛诊断" data={data} err={err} busy={busy} onReload={load} />;
}
function MemoryPage() {
  const { data, err, busy, load } = usePage("/api/memory", "POST");
  return <Panel title="堆栈体检" data={data} err={err} busy={busy} onRun={load} runLabel="开检" />;
}
function DualPage() {
  const { data, err, busy, load } = usePage("/api/dual", "POST");
  return <Panel title="双册对读" data={data} err={err} busy={busy} onRun={load} runLabel="对读" />;
}
function BatchPage() {
  const { data, err, busy, load } = usePage("/api/batch", "POST");
  return <Panel title="联批验收" data={data} err={err} busy={busy} onRun={load} runLabel="联批开跑" />;
}
function FinalPage() {
  const { data, err, busy, load } = usePage("/api/suite", "POST");
  return <Panel title="合取总览" data={data} err={err} busy={busy} onRun={load} runLabel="汇总合取" />;
}
function GuidePage() {
  const { data, err, busy, load } = usePage("/api/guide");
  return <Panel title="使用指引" data={data} err={err} busy={busy} onReload={load} />;
}

export default function App() {
  return (
    <div className="desk">
      <header className="status">
        <span className="brand">伏络</span>
        <span className="tag">电路图册 · 静点与瞬态 · 守恒合取</span>
      </header>
      <main className="stage">
        <Routes>
          <Route path="/" element={<CatalogPage />} />
          <Route path="/solve" element={<SolvePage />} />
          <Route path="/nodes" element={<NodesPage />} />
          <Route path="/branches" element={<BranchesPage />} />
          <Route path="/conserv" element={<ConservPage />} />
          <Route path="/tran" element={<TranPage />} />
          <Route path="/devices" element={<DevicesPage />} />
          <Route path="/diag" element={<DiagPage />} />
          <Route path="/memory" element={<MemoryPage />} />
          <Route path="/dual" element={<DualPage />} />
          <Route path="/batch" element={<BatchPage />} />
          <Route path="/final" element={<FinalPage />} />
          <Route path="/guide" element={<GuidePage />} />
        </Routes>
      </main>
      <nav className="dock" aria-label="主导航">
        {NAV.map(([to, label]) => (
          <NavLink key={to} to={to} end={to === "/"} className={({ isActive }) => (isActive ? "on" : undefined)}>
            {label}
          </NavLink>
        ))}
      </nav>
    </div>
  );
}
