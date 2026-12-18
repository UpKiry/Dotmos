import fs from 'node:fs'
import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import { fileURLToPath } from 'node:url'

process.chdir(fileURLToPath(new URL('..', import.meta.url)))
const pkg = process.argv[2] || 'build/Dotmos.hachiapp'
const wasm = new WebAssembly.Module(execFileSync('unzip', ['-p', pkg, 'runtime/app.wasm']))
const base = {
  current: JSON.parse(fs.readFileSync('tests/fixtures/current.json')),
  hours: JSON.parse(fs.readFileSync('tests/fixtures/hours.json')),
  air: JSON.parse(fs.readFileSync('tests/fixtures/air.json')),
}
const baseMidnight = base.current.daily.time[0]
const manual = { 0: '郑州 / 金水区', 5: '34.8000', 6: '113.6700' }

// 20x20, half-step dot lattice used by tools/art.py.
const dots = []
for (let yi = -19; yi <= 19; yi += 2) {
  for (let xi = -19; xi <= 19; xi += 2) {
    const x = xi / 2, y = yi / 2
    if (x * x + y * y <= 101) dots.push([x * 6, y * 6])
  }
}
assert.equal(dots.length, 316)
const rightDot = dots.findIndex(([dx, dy]) => dx === 57 && dy === 3)
const leftDot = dots.findIndex(([dx, dy]) => dx === -57 && dy === 3)
assert.ok(rightDot >= 0 && leftDot >= 0)

const header = fs.readFileSync('src/generated/art.h', 'utf8')
function generated(name) {
  const m = header.match(new RegExp(name + '\\[\\]=\\{([0-9,]+)\\}'))
  assert.ok(m, name + ' is generated')
  return m[1].split(',').map(Number)
}
const starts = generated('moonStarts')
const illum = generated('moonIllum')
assert.equal(starts.length, 100)
assert.ok(starts.every(s => s >= 0 && s <= 255))
assert.equal(illum.length, 360)
assert.equal(illum[0], 0)
assert.equal(illum[90], 50)
assert.equal(illum[180], 100)
assert.equal(illum[270], 50)
for (let d = 1; d < 360; d++) {
  assert.equal(illum[d], illum[360 - d], 'illumination mirror at ' + d)
  if (d <= 180) assert.ok(illum[d] >= illum[d - 1], 'waxing illumination is monotonic at ' + d)
  else assert.ok(illum[d] <= illum[d - 1], 'waning illumination is monotonic at ' + d)
  const ideal = (1 - Math.cos(d * Math.PI / 180)) * 50
  assert.ok(Math.abs(illum[d] - ideal) <= 2, `degree ${d}: ${illum[d]}% vs ${ideal.toFixed(2)}%`)
}
assert.doesNotMatch(header, /moonMasks/)

const digits=JSON.parse(fs.readFileSync('tests/font-digits.json'))
let data, app, mem, rows = [], pixelChars = []
let state = {}, vault = {}, req = 0, pending = 0, payload = null, clockSec = 0
const read = (p, n) => mem.toString('utf8', p, p + n)

function fixturesAt(epochSec, code = null, still = false) {
  const cur = structuredClone(base.current)
  const hrs = structuredClone(base.hours)
  const air = structuredClone(base.air)
  const midnight = Math.floor((epochSec + 8 * 3600) / 86400) * 86400 - 8 * 3600
  const dayShift = Math.round((midnight - baseMidnight) / 86400)
  cur.current.time = epochSec
  cur.daily.time = cur.daily.time.map(t => t + dayShift * 86400)
  cur.daily.sunrise = cur.daily.sunrise.map(t => t + dayShift * 86400)
  cur.daily.sunset = cur.daily.sunset.map(t => t + dayShift * 86400)
  if (code != null) {
    cur.current.weather_code = code
    cur.daily.weather_code.fill(code)
  }
  hrs.hourly.time = hrs.hourly.time.map((_, i) => Math.floor(epochSec / 3600) * 3600 - 2 * 3600 + i * 3600)
  air.current.time = Math.floor(epochSec / 3600) * 3600
  data = [cur, hrs, air].map(v => Buffer.from(JSON.stringify(v)))
  clockSec = epochSec
  vault = Object.fromEntries(Object.entries(manual).map(([k, v]) => [k, Buffer.from(v)]))
  if (still) vault[7] = Buffer.from('still')
}

function init() {
  app = new WebAssembly.Instance(wasm, { hachi: {
    canvas640() {},
    load: (k, d) => state[k] ?? d,
    save: (k, v) => (state[k] = v),
    credential_read(k, p, n) { if (vault[k]?.length > n) return -2; return vault[k]?.copy(mem, p, 0, n) ?? -1 },
    credential_erase(k) { delete vault[k]; return 0 },
    credential_write(k, p, n) { vault[k] = Buffer.from(mem.subarray(p, p + n)); return 0 },
    clock_read(k, p) { mem.writeBigInt64LE(BigInt(clockSec) * 1000n, p); mem.writeInt32LE(480, p + 8); return 1 },
    service_submit(p, n) {
      const j = JSON.parse(read(p, n))
      assert.ok(j.origin === 'https://api.open-meteo.com' || j.origin === 'https://air-quality-api.open-meteo.com')
      assert.equal(j.method, 'GET')
      payload = data[j.origin.includes('air-quality') || j.path.startsWith('/v1/air-quality') ? 2 : j.path.includes('hourly') ? 1 : 0]
      return (pending = ++req)
    },
    service_poll(p) {
      if (!pending) return 0
      const r = mem.write(JSON.stringify({ request: pending, status: 200, handle: 4, bytes: payload.length }), p)
      pending = 0
      return r
    },
    service_read(h, o, p, n) { return payload.copy(mem, p, o, o + n) },
    service_release() { return 0 },
    rect(x, y, w, h, c) { rows.push([x, y, w, h, c]) },
    text(x, y, s, c, p, n) {
      assert.doesNotMatch(read(p, n), /[°μ³›–]/)
      rows.push([x, y, s, c, read(p, n)])
    },
    sprite(x, y, w, h, p, n) {
      let a = p + 1, colors = [0, 0]
      for (let i = 0; i < mem[p]; i++, a += 2) {
        const v = mem.readUInt16LE(a)
        colors.push((v >> 11) * 524288 + ((v >> 5) & 63) * 1024 + (v & 31) * 8)
      }
      let z = 0
      while (a < p + n) {
        const v = mem[a++], r = (v & 127) + 1
        assert(z % w + r <= w, 'run crosses row')
        for (let i = 0; i < r; i++, z++) {
          const b = mem[a]
          assert(b >= 2 && b < colors.length, 'transparent or invalid index')
          if (b > 1) rows.push([x + z % w, y + Math.floor(z / w), 1, 1, colors[b]])
          if (v < 128) a++
        }
        if (v >= 128) a++
      }
      assert.equal(z, w * h)
      let dh = 2166136261
      for (let i = p + 5; i < p + n; i++) dh = Math.imul(dh ^ mem[i], 16777619) >>> 0
      const ch = digits[w + ':' + h + ':' + dh]
      if (ch) pixelChars.push([ch, Math.round(y + h / 2), x, x + w])
    },
  } }).exports
  mem = Buffer.from(app.memory.buffer)
  app.hachi_init()
}

function frame(ms = 300) {
  rows = []
  pixelChars = []
  app.hachi_frame(ms)
  const out = rows.filter(r => typeof r[4] === 'string').map(r => r[4])
  let num = '', line = null, end = 0
  for (const [ch, cy, gx, gx2] of pixelChars) {
    if (ch.length === 1 && '0123456789%-:./°CF'.includes(ch)) {
      if (num && (cy !== line || gx !== end)) { out.push(num); num = '' }
      num += ch; line = cy; end = gx2
    } else { if (num) { out.push(num); num = '' } out.push(ch) }
  }
  if (num) out.push(num)
  return out
}

function boot(epochSec, opts = {}) {
  fixturesAt(epochSec, opts.code ?? null, !!opts.still)
  state = {}; req = 0; pending = 0; payload = null
  init()
  for (let i = 0; i < 8; i++) frame()
  assert.equal(req, 3, 'all three mock feeds are consumed')
}

function extractDots(cx, cy) {
  const want = new Map(dots.map(([dx, dy], i) => [(cx + dx) + ',' + (cy + dy), i]))
  const pts = new Array(dots.length)
  const pixels = new Map()
  for (const r of rows) {
    if (r[2] !== 1 || r[3] !== 1 || typeof r[4] !== 'number') continue
    const [x, y, , , c] = r
    if (x >= cx - 64 && x <= cx + 64 && y >= cy - 64 && y <= cy + 64) pixels.set(c, (pixels.get(c) || 0) + 1)
    const at = want.get(x + ',' + y)
    if (at !== undefined) pts[at] = c
  }
  assert.ok(pts.every(c => c !== undefined), 'all 316 dot centers are present')
  return { pts, pixels }
}

function countsOf(pts) {
  const counts = new Map()
  for (const c of pts) counts.set(c, (counts.get(c) || 0) + 1)
  return counts
}

function analyzeAstro(text) {
  const phaseNames = ['新月', '娥眉月', '上弦月', '盈凸月', '满月', '亏凸月', '下弦月', '残月']
  const phase = text.find(s => phaseNames.includes(s))
  assert.ok(phase, 'phase label present')
  const after = text.slice(text.indexOf(phase) + 1)
  const shown = Number(after.find(s => /^\d+%$/.test(s)).slice(0, -1))
  const { pts, pixels } = extractDots(473, 150)
  const counts = countsOf(pts)
  assert.ok(counts.size === 1 || counts.size === 2, 'moon uses one or two dot colors')
  // The whole 129x129 moon sprite is present, with background and dot pixels.
  let bg = 0, bgColor = null
  for (const [c, n] of pixels) if (n > bg) { bg = n; bgColor = c }
  assert.equal([...pixels.values()].reduce((a, b) => a + b, 0), 129 * 129)
  assert.equal(129 * 129 - bg, 316 * 13, 'all dot pixels are drawn')
  void bgColor

  let litColor = null
  if (shown === 0) {
    assert.equal(counts.size, 1)
  } else if (shown === 100) {
    assert.equal(counts.size, 1)
    litColor = pts[0]
  } else {
    const waxing = phase === '娥眉月' || phase === '上弦月' || phase === '盈凸月'
    const waning = phase === '亏凸月' || phase === '下弦月' || phase === '残月'
    const matches = [...counts].filter(([, n]) => Math.round(n * 100 / dots.length) === shown)
    assert.ok(matches.length >= 1, `${phase} ${shown}%: dot counts do not match shown percentage`)
    if (waxing) litColor = pts[rightDot]
    else if (waning) litColor = pts[leftDot]
    else litColor = matches[0][0]
    assert.ok(counts.has(litColor), `${phase} ${shown}%: lit-side color missing`)
    assert.equal(Math.round(counts.get(litColor) * 100 / dots.length), shown,
      `${phase} ${shown}%: rendered lit side does not match percentage`)
  }
  return { phase, shown, pts, litColor }
}

function litMask(pts, litColor) {
  return pts.map(c => c === litColor)
}

// Scan a full lunation every 4 hours through the real compiled component.
const seen = new Set(), percents = new Set()
let newMoon = null, fullMoon = null, waxHalf = null, waningHalf = null
const samples = []
const start = Date.parse('2026-12-09T00:00:00+08:00') / 1000
for (let i = 0; i < 180; i++) {
  const t = start + i * 4 * 3600
  boot(t)
  app.hachi_event(4, 1, 0)
  const text = frame()
  const a = analyzeAstro(text)
  seen.add(a.phase); percents.add(a.shown)
  samples.push({ t, ...a })
  if (a.shown === 0 && !newMoon) newMoon = a
  if (a.shown === 100 && !fullMoon) fullMoon = a
  if (a.phase === '上弦月' && a.shown === 50 && !waxHalf) waxHalf = a
  if (a.phase === '下弦月' && a.shown === 50 && !waningHalf) waningHalf = a
  // Every daylight/converted sample must stay on a valid phase label.
  assert.ok(['新月', '娥眉月', '上弦月', '盈凸月', '满月', '亏凸月', '下弦月', '残月'].includes(a.phase))
}
assert.equal(seen.size, 8, 'all eight phase names are exercised')
assert.ok(percents.has(0) && percents.has(100), 'new/full extrema are exercised')
assert.ok(waxHalf && waningHalf, 'both 50% quarter phases are exercised')
assert.equal(waxHalf.pts.filter(c => c === waxHalf.litColor).length, 158)
assert.equal(waningHalf.pts.filter(c => c === waningHalf.litColor).length, 158)
const mirror = new Map(dots.map(([dx, dy], i) => [dx + ',' + dy, i]))
for (let i = 0; i < dots.length; i++) {
  const j = mirror.get((-dots[i][0]) + ',' + dots[i][1])
  assert.equal(waxHalf.pts[i] === waxHalf.litColor, waningHalf.pts[j] === waningHalf.litColor, 'mirrored quarter at dot ' + i)
}
assert.equal(newMoon.pts.length, 316)
assert.equal(fullMoon.pts.filter(c => c === fullMoon.litColor).length, 316)

// Home's clear-night moon must use the same phase and mask as the astronomy page.
const homeTime = Date.parse('2026-12-22T21:00:00+08:00') / 1000
boot(homeTime, { code: 0, still: true })
const home = extractDots(478, 171)
const homeCounts = countsOf(home.pts)
assert.equal(homeCounts.size, 2)
const lum = c => ((c >> 16) & 255) + ((c >> 8) & 255) + (c & 255)
const homeBright = [...homeCounts.keys()].sort((a, b) => lum(b) - lum(a))[0]
const homeMask = litMask(home.pts, homeBright)
app.hachi_event(4, 1, 0)
const astroHome = analyzeAstro(frame())
assert.deepEqual(homeMask, litMask(astroHome.pts, astroHome.litColor), 'home and astronomy moon masks agree')

const maxDelta = Math.max(...illum.map((v, d) => Math.abs(v - (1 - Math.cos(d * Math.PI / 180)) * 50)))
console.log(`月相 360 档 OK：${samples.length} 个回放点，8 种相位，月面亮点与文字一致；上下弦镜像、满/新月、首页同源；最大量化误差 ${maxDelta.toFixed(2)} 个百分点`)
