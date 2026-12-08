// Needs the bridge running and Node Playwright.
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch(), p = await b.newPage({ viewport: { width: +(process.env.W || 390), height: 800 } }), errs = [];
  p.on('pageerror', e => errs.push(e.message)); p.setDefaultTimeout(15000);
  const click = n => p.getByRole('button', { name: n, exact: true }).first().click();
  const check = async (name, fn) => { try { await fn(); console.log('PASS', name); } catch (e) { console.log('FAIL', name, e.message.split('\n')[0]); process.exitCode = 1; } };
  const wide = () => p.evaluate(() => document.documentElement.scrollWidth > innerWidth);
  await p.goto('http://127.0.0.1:8080/');
  for (const n of ['Home', 'Dashboard', 'Labs', 'Demo', 'Learn', 'Tests', 'Docs'])
    await check('page ' + n, async () => { await click(n); if (await wide()) throw Error('sideways scroll'); });
  await click('Labs');
  for (const lab of ['Race Condition', 'Producer-Consumer', 'Dining Philosophers', 'Readers-Writers'])
    for (const mode of ['unsafe', 'safe'])
      await check(`${lab} ${mode}`, async () => { await click(lab); await click('Run ' + mode); await p.getByRole('cell', { name: 'scenario' }).waitFor(); });
  await check('buffer animation', async () => { await click('Producer-Consumer'); await p.getByLabel('threads').fill('2'); await p.getByLabel('iterations / meals').fill('2'); await p.getByLabel('buffer').fill('2'); await p.getByRole('checkbox').check(); await click('Run safe'); for (let i = 0; i < 8; i++) await click('Step'); await p.getByText(/derived from events/).waitFor(); await p.getByRole('checkbox').uncheck(); });
  await check('compare', async () => { await click('Race Condition'); await click('Compare'); await p.getByRole('heading', { name: 'safe', exact: true }).waitFor(); });
  await check('tsan button', async () => { await click('ThreadSanitizer (4 × 1000)'); await p.getByRole('heading', { name: 'ThreadSanitizer' }).waitFor(); });
  await check('benchmark and CSV', async () => { await click('Benchmark'); await click('Run benchmark');
    const [d] = await Promise.all([p.waitForEvent('download'), p.getByText('Download CSV').click()]); if (!d.suggestedFilename().endsWith('.csv')) throw Error('no csv'); });
  await click('Demo');
  for (const n of ['Race condition', 'Race fixed', 'Producer-Consumer', 'Deadlock', 'Deadlock prevented', 'Starvation', 'Fair access'])
    await check('demo ' + n, async () => { await click(n); await p.getByText('Finished.').waitFor(); await click('Step'); await click('Play'); await click('Pause'); await click('Restart'); if (await wide()) throw Error('sideways scroll'); await click('Reset'); });
  await check('demo Performance', async () => { await click('Performance'); await p.getByText('Download CSV').waitFor(); });
  await check('test file view', async () => { await click('Tests'); await click('test-results.md'); await p.getByText('Test results').waitFor(); });
  await check('no page errors', async () => { if (errs.length) throw Error(errs[0]); });
  await b.close();
})();
