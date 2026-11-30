// Spielt den ESP32 nach, um die eingebettete Seite am PC zu testen: node tools/mock_server.js  -> http://127.0.0.1:8081
const http = require('http'), fs = require('fs'), path = require('path');
const h = fs.readFileSync(path.join(__dirname, '../RC_Pruefstand_ESP32/webseite.h'), 'utf8');
const gz = Buffer.from(h.slice(h.indexOf('{') + 1, h.lastIndexOf('}')).match(/0x[0-9a-f]{2}/g).map(Number));

let state = 'bereit', t0 = 0, weg = 0, lt = Date.now();
let runs = [
  '{"nr":1,"auto":"Mock \\"A\\"","fahrer":"Test","ue":5.00,"rad":100.0,"volt":7.40,"marken":[0.212,0.451,0.738,1.102,1.689],"max":3.410,"maxKmh":31.4,"maxRpm":2776}',
  '{"nr":2,"auto":"Kaputt","fahr',
  '{"nr":3,"auto":"Langsam","fahrer":"","ue":0.00,"rad":0.0,"volt":0.00,"marken":[null,null,null,null,null],"max":0.500,"maxKmh":3.2,"maxRpm":283}',
];
http.createServer((req, res) => {
  let body = '';
  req.on('data', c => body += c).on('end', () => {
    console.log(req.method, req.url, body);
    if (req.url === '/') { res.setHeader('Content-Encoding', 'gzip'); res.setHeader('Content-Type', 'text/html'); return res.end(gz); }
    if (req.url === '/live') {
      const t = state === 'laeuft' ? (Date.now() - t0) / 1000 : 0, kmh = Math.min(30, t * 20);
      if (state === 'scharf' && Date.now() - t0 > 1000) { state = 'laeuft'; t0 = Date.now(); }
      if (state === 'laeuft' && t > 3) state = 'bereit';
      const mk = [5, 10, 15, 20, 25].map(v => t * 20 >= v ? v / 20 : null);
      if (state === 'laeuft') weg += kmh / 3.6 * (Date.now() - lt) / 1000;
      lt = Date.now();
      res.setHeader('Content-Type', 'application/json');
      return res.end(JSON.stringify({ state, rpm: Math.round(kmh / 0.0113097), kmh, mph: kmh / 1.609344, maxKmh: kmh, maxRpm: Math.round(kmh / 0.0113097), weg: +weg.toFixed(2), marken: [...mk, null] }));
    }
    if (req.url === '/runs') return res.end(runs.join('\n') + '\n');
    if (req.url === '/start' && req.method === 'POST') { state = 'scharf'; t0 = Date.now(); weg = 0; return res.end('ok'); }
    if (req.url === '/reset' && req.method === 'POST') { runs = []; return res.end('ok'); }
    res.statusCode = 404; res.end();
  });
}).listen(8081, () => console.log('Mock-ESP32 auf http://127.0.0.1:8081'));
