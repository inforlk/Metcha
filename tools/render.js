const { chromium } = require('playwright');
(async () => {
  const [svg, png, scale] = process.argv.slice(2);
  const b = await chromium.launch(); const p = await b.newPage({ deviceScaleFactor: 1 });
  const s = require('fs').readFileSync(svg, 'utf8'); const px = parseFloat(scale || '8');
  await p.setViewportSize({ width: Math.round(142.24 * px), height: Math.round(128.5 * px) });
  await p.setContent(`<html><body style="margin:0;background:#000">${s.replace(/width="[^"]+mm" height="[^"]+mm"/, `width="${142.24*px}" height="${128.5*px}"`)}</body></html>`);
  await p.screenshot({ path: png }); await b.close();
})();
