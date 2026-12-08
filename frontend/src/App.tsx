import React, { useEffect, useState } from "react";
import { Bench, Replay } from "./views";

const labs: any = {
  race: ["Race Condition", { threads: 4, iters: 250000 }],
  pc: ["Producer-Consumer", { threads: 4, iters: 2000, buffer: 8 }],
  dining: ["Dining Philosophers", { iters: 5 }],
  rw: ["Readers-Writers", { threads: 8 }],
  bench: ["Benchmark", { threads: 4, iters: 100000, reps: 5 }],
};
const parse = (log: string) => log.split("\n").filter(l => l.includes("RESULT"))
  .map(l => Object.fromEntries([...l.matchAll(/(\w+)=(\S+)/g)].map(m => [m[1], m[2]])));
const load = () => { try { return JSON.parse(localStorage.getItem("r2f") || "[]"); } catch { return []; } };

function App() {
  const [lab, setLab] = useState("race");
  const [cfg, setCfg] = useState<any>(labs.race[1]);
  const [slow, setSlow] = useState(false);
  const [online, setOnline] = useState(false);
  const [busy, setBusy] = useState(false);
  const [runs, setRuns] = useState<any[]>([]);
  const [error, setError] = useState("");
  const [history, setHistory] = useState<any[]>(load);

  useEffect(() => {
    const ping = () => fetch("/api/health").then(r => setOnline(r.ok), () => setOnline(false));
    ping(); const t = setInterval(ping, 3000); return () => clearInterval(t);
  }, []);
  const pick = (k: string) => { setLab(k); setCfg(labs[k][1]); setRuns([]); setError(""); };

  async function go(modes: string[], tsan = false) {
    setBusy(true); setError(""); setRuns([]);
    try {
      for (const mode of modes) {
        const q: any = { scenario: lab, ...cfg, ...(mode && { mode }), ...(slow && lab !== "bench" && { slow: 1 }), ...(tsan && { tsan: 1, threads: 4, iters: 1000 }) };
        const r = await fetch("/api/run?" + new URLSearchParams(q), { method: "POST", headers: { "X-Race2Fix": "1" } });
        const d = await r.json();
        if (!r.ok) throw new Error(d.error || d.log || "run failed");
        const run = { mode: tsan ? "ThreadSanitizer" : mode || "measured", log: d.log, results: parse(d.log) };
        setRuns(x => [...x, run]);
        setHistory(h => {
          const next = [{ at: new Date().toLocaleString(), lab, mode: run.mode, exit: d.exit, res: run.results[0] }, ...h].slice(0, 20);
          try { localStorage.setItem("r2f", JSON.stringify(next)); } catch {}
          return next;
        });
      }
    } catch (e: any) { setError(e.message); }
    setBusy(false);
  }

  return <main>
    <header><h1>Race2Fix <small>SyncLab</small></h1>
      <span className={online ? "ok" : "bad"}>● {busy ? "Running" : online ? "Connected" : "Disconnected"}</span></header>
    <nav>{Object.keys(labs).map(k => <button key={k} className={k === lab ? "on" : ""} disabled={busy} onClick={() => pick(k)}>{labs[k][0]}</button>)}</nav>
    <section><h2>{labs[lab][0]}</h2>
      {(lab === "race" || lab === "pc") && <p>Waits are measured in C, only when an acquisition blocks (otherwise zero). Average = total wait ÷ all acquisitions. Race: <code>blocked</code> is the mutex. Producer-Consumer: <code>blocked</code> is the semaphores, <code>mutex_blocked</code> the mutex; totals include both. Unsafe modes take no locks, so they show zero.</p>}
      {lab === "race" && <p><code>counter++</code> is load, add, store. Two threads can load the same value, and one update is lost. An unsafe run may still be correct by chance.</p>}
      {Object.keys(cfg).map(k => <label key={k}>{k === "iters" ? "iterations / meals" : k}<input type="number" value={cfg[k]} onChange={e => setCfg({ ...cfg, [k]: e.target.value })} /></label>)}
      {lab !== "bench" && <label><input type="checkbox" checked={slow} onChange={e => setSlow(e.target.checked)} /> slow motion (iterations ≤ 20)</label>}
      <div>{lab === "bench" ? <button disabled={busy} onClick={() => go([""])}>Run benchmark</button> : <>
        <button disabled={busy} onClick={() => go(["unsafe"])}>Run unsafe</button>
        <button disabled={busy} onClick={() => go(["safe"])}>Run safe</button>
        <button disabled={busy} onClick={() => go(["unsafe", "safe"])}>Compare</button></>}
        {lab === "race" && <button disabled={busy} onClick={() => go(["unsafe"], true)}>ThreadSanitizer (4 × 1000)</button>}
        <button disabled={busy} onClick={() => pick(lab)}>Reset</button></div>
      {error && <p className="bad">{error}</p>}
    </section>
    <div className="grid">{runs.map((r, i) => <section key={i}><h3>{r.mode}</h3>
      {r.results.map((res: any, j: number) => <table key={j}><tbody>{Object.entries(res).map(([k, v]: any) => <tr key={k}><td>{k}</td><td>{v}</td></tr>)}</tbody></table>)}
      {r.results[0]?.expected && <><meter min={0} max={+r.results[0].expected} value={+r.results[0].actual} /> counted / expected</>}
      {lab === "bench" ? <Bench run={r} /> : <Replay lab={lab} log={r.log} />}<pre>{r.log}</pre></section>)}</div>
    <section><h3>Recent experiments (this browser)</h3>{history.length ? history.map((h, i) => <div key={i}>{h.at} · {h.lab} · {h.mode} · exit {h.exit}</div>) : "None yet."}</section>
  </main>;
}
export default App;
