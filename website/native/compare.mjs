// SPDX-License-Identifier: GPL-3.0-or-later
// Drive the native tour inside Chromium and compare to the Linux Vulkan frames.
import { chromium } from 'playwright-core'
import { readFileSync } from 'node:fs'
import { strict as assert } from 'node:assert'
const { layouts } = JSON.parse(readFileSync('src/data.json'))
const browser = await chromium.launch({
  executablePath: process.env.CHROME || '/usr/bin/chromium',
  args: ['--enable-unsafe-swiftshader'],
})
try {
  const page = await browser.newPage()
  const files = new Map(layouts.map((f) => [f.reference, 'image/png']))
  for (const ext of ['mjs', 'data', 'wasm'])
    files.set(
      'runtime/layouts.' + ext,
      ext === 'mjs'
        ? 'text/javascript'
        : ext === 'wasm'
          ? 'application/wasm'
          : 'application/octet-stream',
    )
  await page.route('**/*', (route) => {
    const file = new URL(route.request().url()).pathname.slice(1)
    if (!file)
      return route.fulfill({
        body: '<canvas id="layout-canvas" width="960" height="540"></canvas>',
        contentType: 'text/html',
      })
    if (!files.has(file)) throw Error('Unexpected asset ' + file)
    return route.fulfill({ path: 'dist/' + file, contentType: files.get(file) })
  })
  await page.goto('https://localhost/')
  page.on('console', (msg) => console.log(msg.text()))
  const errors = await page.evaluate(async (layouts) => {
    const canvas = document.querySelector('canvas')
    const create = (await import('/runtime/layouts.mjs')).default
    const lib = await create({ canvas, locateFile: (name) => '/runtime/' + name })
    const code = lib._initLayouts()
    if (code) throw Error('Layout startup failed ' + code)
    const ctx = document.createElement('canvas')
    ctx.width = 480
    ctx.height = 270
    const painter = ctx.getContext('2d', { willReadFrequently: true })
    function pixels(image) {
      painter.drawImage(image, 0, 0, 480, 270)
      return painter.getImageData(0, 0, 480, 270).data
    }
    const errors = []
    const gl = canvas.getContext('webgl2')
    for (const f of layouts) {
      const img = new Image()
      img.src = f.reference
      await img.decode()
      lib._replay(f.slot, 960, 540)
      const rendered = pixels(canvas),
        reference = pixels(img)
      const error = gl.getError()
      let sum = 0
      for (let i = 0; i < reference.length; i++)
        if (i % 4 !== 3) sum += Math.abs(rendered[i] - reference[i])
      const mean = sum / (480 * 270 * 3)
      console.log(f.name + ' ' + mean.toFixed(2) + ' / 255')
      if (error || !Number.isFinite(mean) || mean > 12) errors.push({ id: f.id, error, mean })
    }
    return errors
  }, layouts)
  assert.deepEqual(errors, [])
  console.log('PASS', layouts.length, 'WebGL tours compared with frame 300')
} finally {
  await browser.close()
}
