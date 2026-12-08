import React, { useEffect, useState } from "react";

export function Bench({ run }: any) {
  const csv = run.log.match(/CSV \S*\/(bench_\w+\.csv)/)?.[1];
  return <>{[["avg_ms", "Average time, ms (lower is faster)"], ["throughput", "Throughput, ops/s (higher is faster)"]].map(([k, title]) => {
    const max = Math.max(...run.results.map((r: any) => +r[k]));
    return <div key={k}><h4>{title}</h4>{run.results.map((r: any) => <div className="row" key={r.mechanism}><span>{r.mechanism}</span><i style={{ width: `${(+r[k] / max) * 55}%` }} />{r[k]}</div>)}</div>;
  })}<p>Measured on this machine only. A spinlock uses CPU while it waits.</p>{csv && <a href={`/csv?name=${csv}`} download>Download CSV</a>}</>;
}

export function Replay({ lab, log }: any) {
  const lines: string[] = log.split("\n").filter((l: string) => l && !l.includes("RESULT"));
  const [i, setI] = useState(0);
  const [play, setPlay] = useState(false);
  useEffect(() => {
    if (!play) return;
    if (i >= lines.length) { setPlay(false); return; }
    const t = setTimeout(() => setI(i + 1), 500); return () => clearTimeout(t);
  }, [play, i, lines.length]);
  if (!lines.length) return <p>Turn on slow motion to record events for replay.</p>;
  const seen = lines.slice(0, i), last = (re: RegExp) => [...seen].reverse().map(l => l.match(re)).find(Boolean);
  let view = null;
  if (lab === "pc") {
    const cap = +(lines.join(" ").match(/buffer=-?\d+\/(\d+)/)?.[1] || 0);
    const slots: Record<string, string> = {}, who: Record<string, string> = {};
    let empty = cap, full = 0, mutex = "free";
    seen.forEach(l => {
      const m = l.match(/(PRODUCER|CONSUMER)(\d+) (.*)/); if (!m) return;
      const id = m[1][0] + m[2], t = m[3], item = t.match(/item=(\d+).*slot=(\d+)/);
      if (item) { if (m[1] === "PRODUCER") slots[item[2]] = item[1]; else delete slots[item[2]]; return; }
      who[id] = t;
      if (t === "got empty") empty--; if (t === "got full") full--;
      if (t === "posting empty") empty++; if (t === "posting full") full++;
      if (t.startsWith("locked")) mutex = id; if (t === "unlocking mutex") mutex = "free";
    });
    const synced = lines.some(l => l.includes("mutex"));
    view = <><div>{Array.from({ length: cap }, (_, k) => <b className={slots[k] ? "slot full" : "slot"} key={k}>{slots[k]}</b>)}</div>
      <p>{synced ? `empty=${empty}, full=${full} (derived from events), mutex: ${mutex}` : "Unsafe mode: no semaphores or mutex"}</p>
      <table><tbody>{Object.entries(who).map(([k, v]) => <tr key={k} className={v.startsWith("blocked") ? "bad" : ""}><td>{k}</td><td>{v}</td></tr>)}</tbody></table></>;
  } else if (lab === "dining") {
    const state: any = {}, owner: any = {};
    seen.forEach(l => {
      const m = l.match(/P(\d) (.*)/); if (!m) return;
      const p = m[1], f = m[2].match(/^holds fork (\d)/);
      if (f) owner[f[1]] = p;
      else { state[p] = m[2].split(/[ :]/)[0]; if (m[2] === "releasing forks") Object.keys(owner).forEach(k => owner[k] === p && delete owner[k]); }
    });
    const at = (a: number) => ({ left: `${50 + 40 * Math.sin(a)}%`, top: `${50 - 40 * Math.cos(a)}%` });
    view = <div className="table">{[0, 1, 2, 3, 4].map(p => <React.Fragment key={p}>
      <b className={"seat " + (state[p] || "")} style={at(p * 1.2566)}>P{p}<br />{state[p] || "-"}</b>
      <span className="seat fork" style={at(p * 1.2566 - 0.6283)}>F{p}{owner[p] !== undefined && `→P${owner[p]}`}</span></React.Fragment>)}</div>;
  } else if (lab === "rw") {
    const m = last(/active_r=(\d+) waiting_r=(\d+) writer=(\d+) waiting_w=(\d+)/);
    view = <table><tbody>{["Active readers", "Waiting readers", "Active writer", "Waiting writers"].map((t, k) => <tr key={t}><td>{t}</td><td>{"● ".repeat(m ? +m[k + 1] : 0) || "0"}</td></tr>)}</tbody></table>;
  }
  return <div><p><small>Event replay from the actual C backend execution</small></p>{view}
    <p><code>{seen[seen.length - 1] || "Press Play or Step"}</code> ({i}/{lines.length})</p>
    <button onClick={() => { if (i >= lines.length) setI(0); setPlay(!play); }}>{play ? "Pause" : "Play"}</button>
    <button onClick={() => { setPlay(false); setI(Math.min(i + 1, lines.length)); }}>Step</button>
    <button onClick={() => { setPlay(false); setI(0); }}>Restart</button></div>;
}
