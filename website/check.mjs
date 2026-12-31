// SPDX-License-Identifier: GPL-3.0-or-later
import { chromium } from 'playwright-core'
import { readFileSync, existsSync, mkdirSync } from 'node:fs'
import assert from 'node:assert/strict'
import { resolve, sep } from 'node:path'

const dir = resolve('dist')
const data = JSON.parse(readFileSync('src/data.json'))
const url = 'https://localhost' + (process.env.SITE_BASE || '/PS5_VulkanTemplate/')
const browser = await chromium.launch({
  executablePath: process.env.CHROME || '/usr/bin/chromium',
  args: ['--enable-unsafe-swiftshader'],
})
const failures = []
const shots = process.env.SHOTS
const mime = {
  css: 'text/css',
  html: 'text/html',
  js: 'text/javascript',
  mjs: 'text/javascript',
  wasm: 'application/wasm',
  svg: 'image/svg+xml',
  woff2: 'font/woff2',
}
if (shots) mkdirSync(shots, { recursive: true })
try {
  for (const width of [1440, 390, 320, 768]) {
    const page = await browser.newPage({
      viewport: { width, height: width === 1440 ? 950 : 844 },
      reducedMotion: 'reduce',
      hasTouch: width === 390,
    })
    page.setDefaultTimeout(8000)
    page.on('pageerror', (error) => failures.push(error.message))
    await page.route('**/*', async (route) => {
      const src = route.request().url()
      const path = resolve(dir, src.slice(url.length) || 'index.html')
      if (!src.startsWith(url) || !path.startsWith(dir + sep) || !existsSync(path)) {
        failures.push(src)
        return route.abort()
      }
      return route.fulfill({ path, contentType: mime[path.split('.').pop()] })
    })
    const get = (s) => page.locator(s)
    const click = (s) => get(s).first().click()
    const go = async (section) => {
      await click('header a[href="#' + section + '"]')
      await get('header a[href="#' + section + '"][aria-current="page"]')
        .first()
        .waitFor()
    }
    async function check(label) {
      await page.evaluate(async () => {
        await document.fonts.ready
        await Promise.all(
          Array.from(document.images).map((img) => {
            img.loading = 'eager'
            return img.decode()
          }),
        )
      })
      const overflow = await page.evaluate(() =>
        [document.documentElement, ...document.querySelectorAll('dialog[open],main,.panel,.pane')]
          .filter((el) => el.scrollWidth > el.clientWidth + 2)
          .map((el) => el.tagName + ' ' + el.className),
      )
      if (overflow.length) failures.push({ label, width, overflow })
      if (shots && (width === 1440 || width === 390))
        await page.screenshot({ path: `${shots}/${label}-${width}.png`, animations: 'disabled' })
    }
    await page.goto(url)
    await get('.card').first().waitFor()
    assert.equal(await get('.card').count(), data.layouts.length)
    await check('layouts')
    await click('[data-filter="Library"]')
    assert.equal(await get('.card').count(), data.layouts.filter((l) => l.category === 'Library').length)
    await get('.search input').fill('mariachii')
    assert.equal(await get('.card').count(), 1)
    await click('[data-save="layouts/mariachii"]')
    await click('.card a')
    await page.waitForSelector('#player[open] #load[hidden]', { state: 'attached', timeout: 30000 })
    await check('live')
    await page.keyboard.press('ArrowRight')
    await page.waitForTimeout(240)
    assert.equal(await get('#playing').textContent(), 'Mariachii')
    if (width === 390) {
      await page.setViewportSize({ width: 844, height: 390 })
      await get('[data-pad="2"]').tap()
      const overlap = await page.evaluate(() => {
        const canvas = document.querySelector('#layout-canvas').getBoundingClientRect()
        return [...document.querySelectorAll('[data-pad]')].some((b) => {
          const r = b.getBoundingClientRect()
          return r.right > canvas.left && r.left < canvas.right
        })
      })
      assert(!overlap, 'Landscape buttons overlap the live layout')
      await check('landscape')
    } else await click('[data-pad="2"]')
    await page.waitForTimeout(300)
    if (shots && width === 1440) await page.screenshot({ path: shots + '/details-open.png' })
    await page.keyboard.press('Backspace')
    await page.waitForTimeout(180)
    assert(await get('#player').isVisible())
    await page.keyboard.press('e')
    await page.waitForURL('**/#layouts/atelier')
    await page.keyboard.press('q')
    await page.waitForURL('**/#layouts/mariachii')
    if (width === 1440) {
      await page.evaluate(() => {
        const buttons = Array.from({ length: 18 }, () => ({ pressed: false, value: 0 }))
        const pad = { mapping: 'standard', buttons, axes: [0, 0, 0, 0] }
        Object.defineProperty(navigator, 'getGamepads', { value: () => [pad], configurable: true })
        window.dispatchEvent(new Event('gamepadconnected'))
        buttons[5].pressed = true
      })
      await page.waitForURL('**/#layouts/atelier')
      await page.evaluate(() => delete navigator.getGamepads)
      await page.keyboard.press('q')
      await page.waitForURL('**/#layouts/mariachii')
    }
    if (width === 390) await page.setViewportSize({ width, height: 844 })
    await click('#captures')
    await get('dialog.detail').waitFor()
    await check('detail')
    await click('[data-action="reference"]')
    assert.match(await get('.position').textContent(), /Linux reference/)
    await click('[data-action="reference"]')
    await click('[data-action="expand"]')
    await page.keyboard.press('Escape')
    await click('[data-action="start"]')
    assert.match(await get('#command').textContent(), /--ui mariachii/)
    await get('#ppsa').fill('PPSA99130')
    assert(await get('#copy').isDisabled())
    await get('#ppsa').fill('PPSA99122')
    await get('#title').fill('Wild "name')
    assert(await get('#copy').isDisabled())
    await get('#title').fill('Alpine Studio')
    await get('#hz').selectOption('60')
    await get('#mem').selectOption('448')
    assert.match(await get('#command').textContent(), /--refresh 60 --flexible-memory 448$/)
    await check('project')
    await page.keyboard.press('Escape')
    await click('#demo')
    await get('#player[open] #load[hidden]').waitFor({ state: 'attached' })
    await page.keyboard.down('o')
    await get('#player').waitFor({ state: 'hidden' })
    await page.keyboard.up('o')
    await go('themes')
    await click('[data-action="home-preview"]')
    await get('#demo-theme').selectOption('grove')
    await click('#live [data-go="Themes"]')
    await page.waitForURL('**/#themes/grove')
    await get('#theme').waitFor()
    await click('[data-action="compare"]')
    await get('#other').selectOption('orchid')
    await page.waitForURL('**/#themes/grove/orchid')
    await page.reload()
    await get('#other').waitFor()
    assert.equal(await get('.mini').count(), data.themes.length)
    assert.equal(await get('#other').inputValue(), 'orchid')
    await check('themes')
    if (width === 1440) {
      for (const t of data.themes) {
        await get('#theme').selectOption(t.id)
        await page.waitForURL('**/#themes/' + t.id + '/orchid')
        assert.equal(await get('.scene strong').first().textContent(), t.name)
      }
    }
    await go('components')
    await get('#theme').selectOption('petal')
    await page.waitForURL('**/#components/petal')
    await click('.tabs button:nth-child(2)')
    await check('components')
    await get('[data-prop="size"]').fill('24')
    await get('#primary').fill('#3a5522')
    await check('large')
    await click('#apply')
    await click('[data-answer="apply"]')
    await go('samples')
    assert.equal(await get('.card').count(), data.samples.length)
    await check('samples')
    await click('.card a')
    await get('#heading').waitFor()
    await page.keyboard.press('ArrowRight')
    assert.equal(await get('#heading').textContent(), data.samples[1].name)
    await page.keyboard.press('Escape')
    await go('components')
    assert.equal(await get('[data-prop="size"]').inputValue(), '24')
    await go('saved')
    assert.equal(await get('.card').count(), 1)
    await click('.save')
    await get('.empty').waitFor()
    await page.close()
    console.log('Checked', width)
  }
  assert.deepEqual(failures, [])
  console.log(
    'PASS static assets, responsive views, filters, viewer, palette links, saved items and project commands',
  )
} finally {
  await browser.close()
}
