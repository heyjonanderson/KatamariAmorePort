// Public release only (tools/make_release.js fills in the version and the file list): keeps the program for offline play. The game's own files are never here, they come from the player's import (IndexedDB).
// Online the server always wins, so an update is there on the next start; after 4 seconds without an answer, or offline, the kept copy is used
const V = '__VERSION__', FILES = __FILES__;
self.addEventListener('install', e => e.waitUntil(caches.open(V).then(c => Promise.all(FILES.map(f => c.add(new Request(f, { cache: 'reload' }))))).then(() => self.skipWaiting())));
self.addEventListener('activate', e => e.waitUntil(caches.keys().then(k => Promise.all(k.filter(n => n.startsWith('kport-') && n !== V).map(n => caches.delete(n)))).then(() => self.clients.claim())));
self.addEventListener('fetch', e => {
  const u = new URL(e.request.url); if (e.request.method !== 'GET' || u.origin !== location.origin) return;
  const kept = () => caches.open(V).then(c => c.match(u.pathname.endsWith('/') ? u.origin + u.pathname + 'index.html' : u.origin + u.pathname, { ignoreSearch: true }));
  e.respondWith((async () => {
    const ctl = new AbortController(), t = setTimeout(() => ctl.abort(), 4000);
    try { const r = await fetch(e.request.mode === 'navigate' ? e.request.url : e.request, { signal: ctl.signal, credentials: 'same-origin' }); clearTimeout(t); if (r.ok || r.status === 0) return r; return (await kept()) || r; }
    catch (x) { clearTimeout(t); return (await kept()) || Response.error(); }
  })());
});
