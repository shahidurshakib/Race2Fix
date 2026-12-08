import React, { useEffect, useState } from "react";
import { createRoot } from "react-dom/client";
import Lab from "./App";
import { Bench, Replay } from "./views";
import { topics } from "./learn";

const demos: any[] = [
  ["Race condition", "race", "mode=unsafe&threads=2&iters=3&slow=1", "Watch two threads LOAD the same value, then both STORE. One update disappears."],
  ["Race fixed", "race", "mode=safe&threads=2&iters=3&slow=1", "The mutex makes each load-add-store finish before the next begins."],
  ["Producer-Consumer", "pc", "mode=safe&threads=2&iters=3&buffer=2&slow=1", "Producers wait when no slot is empty; consumers wait when none is full."],
  ["Deadlock", "dining", "mode=unsafe&iters=1&slow=1", "Each philosopher holds one fork and waits for the next, so no one eats."],
  ["Deadlock prevented", "dining", "mode=safe&iters=2&slow=1", "Taking the lower-numbered fork first removes circular wait."],
  ["Starvation", "rw", "mode=unsafe&threads=4&slow=1", "New readers keep arriving, so the writer is held off."],
  ["Fair access", "rw", "mode=safe&threads=4&slow=1", "First come, first served: later readers cannot pass the writer."],
  ["Performance", "bench", "threads=4&iters=50000&reps=3", "The same counter work is timed with three lock types."],
];

function Demo() {
  const [run, setRun] = useState<any>(null);
  const [status, setStatus] = useState("Choose a demo.");
  const [busy, setBusy] = useState(false);

  async function start(d: any) {
    setRun(null);
    setBusy(true);
    setStatus("Executing actual C backend...");

    try {
      const r = await fetch(
        `/api/run?scenario=${d[1]}&${d[2]}`,
        {
          method: "POST",
          headers: { "X-Race2Fix": "1" }
        }
      );

      const j = await r.json();
      if (!r.ok) throw new Error(j.error || j.log || "Run failed");

      const results = j.log
        .split("\n")
        .filter((l: string) => l.includes("RESULT"))
        .map((l: string) =>
          Object.fromEntries(
            [...l.matchAll(/(\w+)=(\S+)/g)]
              .map(m => [m[1], m[2]])
          )
        );

      setRun({
        d,
        log: j.log,
        results,
        exit: j.exit
      });

      setStatus("C backend execution completed.");
    } catch (e: any) {
      setStatus(e.message || "Run failed. Is the bridge running?");
    } finally {
      setBusy(false);
    }
  }

  return (
    <section>
      <h2>Demo Center</h2>

      <p>
        Each experiment executes the actual C/POSIX backend.
        Event playback is generated from the completed execution log.
      </p>

      {demos.map(d => (
        <button
          key={d[0]}
          disabled={busy}
          onClick={() => start(d)}
        >
          {d[0]}
        </button>
      ))}

      <button
        disabled={busy}
        onClick={() => {
          setRun(null);
          setStatus("Choose a demo.");
        }}
      >
        Reset
      </button>

      <p>{status}</p>

      {run && <>
        <h3>{run.d[0]}</h3>
        <p>{run.d[3]}</p>

        <p>
          <b>Backend exit code:</b> {run.exit}
        </p>

        {run.results.map((res: any, i: number) => (
          <div key={i}>
            <h3>Actual C Backend Results</h3>

            <table>
              <tbody>
                {Object.entries(res).map(([k, v]: any) => (
                  <tr key={k}>
                    <td>{k}</td>
                    <td>{v}</td>
                  </tr>
                ))}
              </tbody>
            </table>

            {res.expected !== undefined && (
              <>
                <p>Actual counter / Expected counter</p>
                <meter
                  min={0}
                  max={Math.max(1, +res.expected)}
                  value={Math.max(0, +res.actual)}
                />
              </>
            )}
          </div>
        ))}

        {run.d[1] === "bench"
          ? <Bench run={run} />
          : <Replay
              key={run.log}
              lab={run.d[1]}
              log={run.log}
            />
        }

        <details>
          <summary>View Raw Backend Event Log</summary>
          <pre>{run.log}</pre>
        </details>
      </>}
    </section>
  );
}

function Dash({ go }: any) {
  let h: any[] = []; try { h = JSON.parse(localStorage.getItem("r2f") || "[]"); } catch {}
  const n = (f: any) => h.filter(f).length, timed = h.filter(x => x.res?.time_ms);
  const cards = [["Experiments", h.length], ["Completed without bug", n(x => x.exit === 0)], ["Lost-update runs", n(x => +x.res?.lost > 0)], ["Deadlocks", n(x => x.res?.deadlock === "yes")], ["Starvations", n(x => x.res?.writer_starved === "yes")], ["Average time, ms", timed.length ? (timed.reduce((s, x) => s + +x.res.time_ms, 0) / timed.length).toFixed(2) : "-"]];
  return <><h2>Dashboard</h2><p>From the last 20 lab runs in this browser.</p><div className="grid">{cards.map(c => <section key={c[0]}>{c[0]}<h2>{c[1]}</h2></section>)}</div><section><h3>Activity log</h3>{h.length ? h.map((x, i) => <div key={i}>{x.at} · {x.lab} · {x.mode} · exit {x.exit}{x.res?.time_ms ? ` · ${x.res.time_ms} ms` : ""}</div>) : "No runs yet."}</section><button onClick={() => go("Labs")}>Open labs</button></>;
}
const files = { Tests: ["test-results.md", "bridge-test-results.txt", "testing-report.md", "browser-test-results.txt",, "browser-desktop-results.txt", "thread-sanitizer-report.md", "tsan-race-unsafe.txt", "helgrind-report.md"], Docs: ["user-guide.md", "architecture.md", "synchronization-concepts.md", "benchmark-report.md"] };
function Files({ names }: any) {
  const [text, setText] = useState("Choose a file.");
  return <section>{names.map((f: string) => <button key={f} onClick={() => fetch("/doc?name=" + f).then(r => r.ok ? r.text() : "File not found.").then(setText, () => setText("Bridge unreachable."))}>{f}</button>)}<pre>{text}</pre></section>;
}
function Shell() {
  const pages = ["Home", "Dashboard", "Labs", "Demo", "Learn", "Tests", "Docs"];
  const read = () => pages.includes(location.hash.slice(1)) ? location.hash.slice(1) : "Home";
  const [page, setPage] = useState(read);
  useEffect(() => { const f = () => setPage(read()); addEventListener("hashchange", f); return () => removeEventListener("hashchange", f); }, []);
  const go = (p: string) => { location.hash = p; };
  return <><nav className="top">{pages.map(p => <button key={p} className={p === page ? "on" : ""} onClick={() => go(p)}>{p}</button>)}</nav>
    {page === "Labs" ? <Lab /> : <main>
      {page === "Home" && <section><h1>Race2Fix</h1><h2>Understand Concurrency. Visualize Synchronization. Eliminate Race Conditions.</h2><p>Run real C/POSIX experiments, compare unsafe and safe code, and study the results.</p><button onClick={() => go("Labs")}>Explore Laboratory</button><button onClick={() => go("Docs")}>View Documentation</button></section>}
      {page === "Home" && <div className="grid">{[["Race condition", "Lost updates, then a mutex fix."], ["Producer-Consumer", "Bounded buffer with two semaphores and a mutex."], ["Dining Philosophers", "Deadlock and resource ordering."], ["Readers-Writers", "Writer starvation and FIFO fairness."], ["Benchmark", "Mutex, semaphore, spinlock, with CSV."], ["How it works", "Pick a lab, set values, run unsafe and safe, compare."]].map(c => <section key={c[0]}><h3>{c[0]}</h3><p>{c[1]}</p></section>)}</div>}
      {page === "Dashboard" && <Dash go={go} />}
      {page === "Demo" && <Demo />}
      {page === "Learn" && topics.map(t => <section key={t[0]}><h3>{t[0]}</h3>{["Definition", "Example", "Common mistake", "See it"].map((h, k) => <p key={h}><b>{h}:</b> {t[k + 1]}</p>)}</section>)}
      {(page === "Tests" || page === "Docs") && <Files key={page} names={files[page as "Tests"]} />}
    </main>}</>;
}
createRoot(document.getElementById("root")!).render(<Shell />);
