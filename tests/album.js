// Collection (A206): cover, 6 names a page, page counter, picture and text of the selected collected item, fainter names for the ones not found yet
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }); let bad = 0; const ok = (n, c) => { console.log((c ? 'ok   ' : 'FAIL ') + n); if (!c) bad++; };
  const p = await b.newPage({ viewport: { width: 962, height: 720 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/menu.html?screen=stage&pack=1&unlock=all');
  await p.evaluate(() => { localStorage.removeItem('kl_lang'); localStorage.setItem('kam_col', JSON.stringify({ ach: {}, extra: [0, 0, 0], alb: { S001: { 'Red Pushpin': 1, 'Button': 2 } } })); });
  await p.reload(); await p.waitForTimeout(1200); await p.click('#stAlb'); await p.waitForTimeout(500);
  ok('cover starts with the three packs', (await p.$$eval('#abLst .abbtn', e => e.map(x => x.textContent))).join('|') === 'Have a nice trip!|Time Trip|Rolling Whopper');
  await p.click('#abLst .abbtn:nth-child(1)'); await p.waitForTimeout(300);
  ok('then the six stages of the pack', (await p.$$eval('#abLst .abbtn', e => e.length)) === 6 && (await p.textContent('#abLst .abbtn')) === "John's Room");
  await p.click('#abLst .abbtn:nth-child(1)'); await p.waitForFunction(() => document.querySelectorAll('#abBtns .abbtn').length === 6 && document.querySelector('#abBtns .abbtn').textContent, null, { timeout: 15000 });
  const names = await p.$$eval('#abBtns .abbtn', e => e.map(x => x.textContent));
  ok('first page names', names.join('|') === 'Red Pushpin|Button|Caramel|French Fry|Stylish Hairpin|Soft Marshmallow');
  ok('page counter 1 / 10', (await p.textContent('#abPg')).trim() === '1 / 10');
  ok('collected: text shown', (await p.textContent('#abDesc')).includes('landlord'));
  await p.click('#abBtns .abbtn:nth-child(2)'); await p.waitForTimeout(1500);
  ok('selected item changes the text', (await p.textContent('#abDesc')).includes('left and right sides'));
  const px = await p.evaluate(() => { const s = document.getElementById('abPic'), c = document.createElement('canvas'); c.width = s.width; c.height = s.height; const x = c.getContext('2d'); x.drawImage(s, 0, 0); const d = x.getImageData(0, 0, c.width, c.height).data; let n = 0; for (let i = 3; i < d.length; i += 4) if (d[i] > 40) n++; return n; });
  ok('the picture has a model in it (' + px + ' pixels)', px > 1500 && px < 288 * 290 * 0.8);
  await p.click('#abBtns .abbtn:nth-child(3)'); await p.waitForTimeout(500);
  ok('not found yet: no text, faint name', (await p.textContent('#abDesc')) === '' && await p.$eval('#abBtns .abbtn:nth-child(3)', e => e.classList.contains('no')));
  await p.click('#abNext'); await p.waitForTimeout(300);
  ok('next page', (await p.textContent('#abPg')).trim() === '2 / 10' && (await p.textContent('#abBtns .abbtn')) === 'Red Checker');
  await p.click('#abPrev'); await p.click('#abRet'); await p.waitForTimeout(300); ok('return goes to the cover', await p.$eval('#abCover', e => e.style.display !== 'none') && await p.$eval('#abItems', e => e.style.display === 'none'));
  ok('no page errors', errs.length === 0); await b.close(); process.exit(bad ? 1 : 0);
})();
