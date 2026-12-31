// SPDX-License-Identifier: GPL-3.0-or-later
import data from './data.json'
import './player.css'

type Layout = (typeof data.layouts)[number]
type Runtime = {
  FS: { readFile(path: string): Uint8Array; writeFile(path: string, data: Uint8Array): void }
  _storeSettings(): void
  _initLayouts(): number
  _openLayout(index: number): void
  _pad(mask: number, x: number, y: number, rx: number, ry: number, lt: number, rt: number): void
  _animate(dt: number, width: number, height: number): number
  _mixAudio(): number
  _rumble(): number
  HEAP16: Int16Array
}

const player = document.querySelector<HTMLDialogElement>('#player')!
const canvas = document.querySelector<HTMLCanvasElement>('#layout-canvas')!
const get = (id: string) => document.getElementById(id)!
const settingsKey = 'vulkan-kit-settings-v1'
const root = import.meta.env.BASE_URL.replace(/\/?$/, '/') + 'runtime/'
const registry = [...data.layouts].sort((a, b) => a.slot - b.slot)
let loading: Promise<Runtime> | undefined
let runtime: Runtime | undefined
let animation = 0,
  generation = 0,
  last = 0,
  slot = -1,
  optionsSince = 0
let close = () => {},
  changed = (_layout: Layout) => {}
let failed = false
export const isPlaying = () => player.open

async function load() {
  const { default: create } = await import(/* @vite-ignore */ root + 'layouts.mjs')
  const lib: Runtime = await create({ canvas, locateFile: (file: string) => root + file })
  try {
    const stored = localStorage.getItem(settingsKey)
    if (stored && stored.length < 8192)
      lib.FS.writeFile(
        '/tmp/settings.bin',
        Uint8Array.from(atob(stored), (ch) => ch.charCodeAt(0)),
      )
  } catch {}
  const code = lib._initLayouts()
  if (code) throw Error('Could not initialise the layout runtime (' + code + ')')
  return lib
}

// Web-standard gamepad order to the pad sample bits in core/input.hpp.
const masks = [
  0x4000, 0x2000, 0x8000, 0x1000, 0x400, 0x800, 0x100, 0x200, 0x100000, 8, 2, 4, 16, 64, 128, 32, 0,
  0x100000,
]
const keys: Record<string, number> = {
  Enter: 0,
  Space: 0,
  KeyX: 0,
  Backspace: 1,
  KeyB: 1,
  KeyF: 2,
  KeyT: 3,
  KeyQ: 4,
  KeyE: 5,
  KeyZ: 6,
  KeyC: 7,
  KeyI: 8,
  KeyO: 9,
  Digit1: 10,
  Digit2: 11,
  ArrowUp: 12,
  ArrowDown: 13,
  ArrowLeft: 14,
  ArrowRight: 15,
}
const stickKeys = ['KeyA', 'KeyD', 'KeyW', 'KeyS', 'KeyJ', 'KeyL', 'KeyU', 'KeyK']
const held = new Set<string>()
const pointers = new Map<number, number>()
const sticks = new Map<
  number,
  { x: number; y: number; startX: number; startY: number; right: boolean }
>()
let pad: Gamepad | undefined
let latched = 0
let previous = -1
const controls = Array.from(player.querySelectorAll<HTMLButtonElement>('[data-pad]'))
const axis = (n: number) => Math.max(0, Math.min(255, Math.round(127.5 * (1 + n))))
const readPad = () =>
  Array.from(navigator.getGamepads?.() ?? []).find((p) => p?.mapping === 'standard') ?? undefined
function sample() {
  if (!runtime) return
  let buttons = 0,
    physical = 0
  for (const k of held) buttons |= masks[keys[k]] ?? 0
  for (const n of pointers.values()) buttons |= masks[n]
  pad?.buttons.forEach((b, i) => {
    if (b.pressed) physical |= masks[i] ?? 0
  })
  const digital = buttons
  latched &= physical
  buttons |= physical & ~latched
  const axes = Array.from(
    { length: 4 },
    (_, i) =>
      (pad?.axes[i] ?? 0) + Number(held.has(stickKeys[i * 2 + 1])) - Number(held.has(stickKeys[i * 2])),
  )
  for (const stick of sticks.values()) {
    const offset = stick.right ? 2 : 0
    axes[offset] = stick.x
    axes[offset + 1] = stick.y
  }
  const trigger = (i: number) =>
    digital & masks[i] ? 255 : latched & masks[i] ? 0 : Math.round((pad?.buttons[i]?.value ?? 0) * 255)
  runtime._pad(
    buttons,
    axis(axes[0]),
    axis(axes[1]),
    axis(axes[2]),
    axis(axes[3]),
    trigger(6),
    trigger(7),
  )
  if (previous !== buttons) {
    for (const b of controls) b.classList.toggle('down', !!(buttons & masks[Number(b.dataset.pad)]))
    if (!(buttons & 8)) optionsSince = 0
    else if (!optionsSince) optionsSince = performance.now()
    previous = buttons
  }
}
function reset() {
  held.clear()
  pointers.clear()
  sticks.clear()
  optionsSince = 0
  pad = undefined
  previous = -1
  sample()
}

let audio: AudioContext | undefined
let nextSound = 0
function enableAudio() {
  if (audio?.state === 'running' || !window.AudioContext) return
  try {
    audio ??= new AudioContext()
    void audio.resume()
  } catch {
    get('sound').hidden = true
  }
}
// The kit mixer produces 48 kHz stereo PCM, independent of display cadence.
function playAudio(lib: Runtime) {
  const ctx = audio
  if (!ctx || ctx.state !== 'running') {
    lib._mixAudio()
    return
  }
  nextSound = Math.max(ctx.currentTime, nextSound)
  while (nextSound < ctx.currentTime + 0.045) {
    const start = lib._mixAudio() / 2
    if (get('sound').getAttribute('aria-pressed') === 'true') {
      const buffer = ctx.createBuffer(2, 1024, 48000)
      for (let c = 0; c < 2; c++) {
        const channel = buffer.getChannelData(c)
        for (let i = 0; i < 1024; i++) channel[i] = lib.HEAP16[start + 2 * i + c] / 32768
      }
      const node = ctx.createBufferSource()
      node.buffer = buffer
      node.connect(ctx.destination)
      node.start(nextSound)
    }
    nextSound += 1024 / 48000
  }
}
function select(layout: Layout) {
  slot = layout.slot
  canvas.dataset.layout = layout.id
  get('playing').textContent = layout.name
  get('instructions').textContent = layout.controls
  changed(layout)
}
function fail(error: unknown) {
  console.error(error)
  failed = true
  get('load').hidden = false
  get('load').textContent = 'Live view needs WebGL 2 and WebAssembly. Reload to retry or open Captures.'
  runtime = undefined
}
function tick(time: number) {
  if (!runtime || !player.open) return
  get('hold').hidden = !optionsSince || time - optionsSince < 150
  if (optionsSince && time - optionsSince >= 1000) {
    close()
    return
  }
  if (document.hidden || (!document.hasFocus() && get('load').hidden)) {
    last = time
    animation = requestAnimationFrame(tick)
    return
  }
  pad = readPad()
  sample()
  const width = Math.max(
    480,
    Math.min(1920, Math.round((canvas.clientWidth * devicePixelRatio) / 16) * 16),
  )
  if (canvas.width !== width) {
    canvas.width = width
    canvas.height = (width * 9) / 16
  }
  try {
    const current = runtime._animate(
      Math.max(0.001, Math.min(0.05, (time - last) / 1000)),
      width,
      canvas.height,
    )
    last = time
    if (current < 0) {
      close()
      return
    }
    if (current !== slot) select(registry[current])
    playAudio(runtime)
    const effect = runtime._rumble()
    if (effect > 255 && pad?.vibrationActuator?.playEffect) {
      const strength = (effect & 255) / 255
      void pad.vibrationActuator
        .playEffect('dual-rumble', {
          duration: effect >> 8,
          strongMagnitude: strength,
          weakMagnitude: strength * 0.6,
        })
        .catch(() => {})
    }
    get('load').hidden = true
    animation = requestAnimationFrame(tick)
  } catch (error) {
    fail(error)
  }
}

function persist() {
  if (!runtime) return
  try {
    runtime._storeSettings()
    const saved = runtime.FS.readFile('/tmp/settings.bin')
    localStorage.setItem(settingsKey, btoa(String.fromCharCode(...saved)))
  } catch {}
}
window.addEventListener('pagehide', persist)
export function stopPlaying() {
  persist()
  generation++
  cancelAnimationFrame(animation)
  reset()
  runtime = undefined
  if (player.open) player.close()
  player.classList.remove('wide')
}
export async function openPlayer(
  layout: Layout,
  onChange: (f: Layout) => void,
  onClose: () => void,
  captures: () => void,
) {
  stopPlaying()
  const id = generation
  close = onClose
  changed = onChange
  select(layout)
  get('captures').onclick = () => {
    stopPlaying()
    captures()
  }
  player.showModal()
  canvas.focus({ preventScroll: true })
  get('load').hidden = false
  if (failed) return
  get('load').textContent = 'Loading live layout…'
  try {
    const lib = await (loading ??= load())
    if (generation !== id) return
    runtime = lib
    latched = 0
    readPad()?.buttons.forEach((b, i) => {
      if (b.pressed) latched |= masks[i] ?? 0
    })
    runtime._openLayout(slot)
    last = performance.now()
    animation = requestAnimationFrame(tick)
  } catch (error) {
    if (id === generation) fail(error)
  }
}

player.addEventListener('click', (e) => {
  if (e.target !== player) return
  const r = player.getBoundingClientRect()
  if (e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom) close()
})
player.oncancel = (e) => {
  e.preventDefault()
  if (player.classList.contains('wide')) player.classList.remove('wide')
  else close()
}
get('exit-player').onclick = () => close()
get('wide').onclick = () => player.classList.toggle('wide')
get('sound').onclick = () => {
  const sound = get('sound')
  const off = sound.getAttribute('aria-pressed') === 'true'
  sound.setAttribute('aria-pressed', String(!off))
  sound.textContent = off ? 'Sound off' : 'Sound on'
}
canvas.addEventListener('webglcontextlost', () => fail(Error('Lost WebGL context')))
document.addEventListener('click', (e) => {
  if ((e.target as Element).closest('a[href^="#layouts/"],#demo,[data-action="live"]')) enableAudio()
})
player.addEventListener('pointerdown', enableAudio)
window.addEventListener('blur', reset)
window.addEventListener('keydown', (e) => {
  if (!player.open || e.metaKey || e.ctrlKey || e.altKey) return
  if (!(e.code in keys) && !stickKeys.includes(e.code)) return
  if ((e.code === 'Enter' || e.code === 'Space') && document.activeElement instanceof HTMLButtonElement)
    return
  e.preventDefault()
  if (e.repeat) return
  enableAudio()
  held.add(e.code)
  sample()
})
window.addEventListener('keyup', (e) => {
  if (held.delete(e.code)) sample()
})

for (const b of controls) {
  const n = Number(b.dataset.pad)
  b.onpointerdown = (e) => {
    e.preventDefault()
    b.setPointerCapture(e.pointerId)
    pointers.set(e.pointerId, n)
    sample()
  }
  b.onlostpointercapture = (e) => {
    pointers.delete(e.pointerId)
    sample()
  }
  b.onclick = (e) => {
    if (e.detail !== 0) return
    pointers.set(-1, n)
    sample()
    pointers.delete(-1)
    sample()
  }
}
// Drag either side of the canvas like the corresponding analogue stick.
canvas.onpointerdown = (e) => {
  canvas.focus({ preventScroll: true })
  canvas.setPointerCapture(e.pointerId)
  sticks.set(e.pointerId, {
    x: 0,
    y: 0,
    startX: e.clientX,
    startY: e.clientY,
    right: e.offsetX > canvas.clientWidth / 2,
  })
}
canvas.onpointermove = (e) => {
  const s = sticks.get(e.pointerId)
  if (!s) return
  const scale = Math.max(28, canvas.clientHeight * 0.14)
  s.x = (e.clientX - s.startX) / scale
  s.y = (e.clientY - s.startY) / scale
}
canvas.onlostpointercapture = (e) => {
  sticks.delete(e.pointerId)
  sample()
}
player.addEventListener('contextmenu', (e) => e.preventDefault())
