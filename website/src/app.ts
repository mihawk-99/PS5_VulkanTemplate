// SPDX-License-Identifier: GPL-3.0-or-later
import data from './data.json'
import { isPlaying, openPlayer, stopPlaying } from './player'
import { motion, gamepad } from './input'

const { themes, layouts, samples, repo } = data
type Theme = (typeof themes)[number]
type Frame = (typeof layouts)[number] | (typeof samples)[number]
const $ = <T extends HTMLElement = HTMLElement>(selector: string) => document.querySelector<T>(selector)!
const base = import.meta.env.BASE_URL.replace(/\/?$/, '/')
const modal = $<HTMLDialogElement>('#modal')
const notice = $<HTMLDialogElement>('#notice')
const content = $('#content')
const icon = (name: string) => `<svg aria-hidden="true"><use href="#i-${name}"/></svg>`
const square = (action: string, image: string, label: string, disabled = false) =>
  `<button class="square" data-action="${action}" aria-label="${label}" title="${label}" ${disabled ? 'disabled' : ''}>${icon(image)}</button>`
const esc = (value: string) =>
  value.replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('"', '&quot;')
const opts = (items: { id: string; name: string }[], id: string) =>
  items
    .map((t) => `<option value="${t.id}" ${id === t.id ? 'selected' : ''}>${esc(t.name)}</option>`)
    .join('')
const theme = (id?: string) => themes.find((t) => t.id === id) ?? themes[0]
const storageKey = 'vulkan-saved-v1'
let saved = new Set<string>()
try {
  saved = new Set(JSON.parse(localStorage.getItem(storageKey) || '[]'))
} catch {}
let page = '',
  filter = 'All',
  query = '',
  current = themes[0],
  comparison: Theme | undefined
let visible: Frame[] = [],
  selected: Frame | undefined
const featured = ['mariachii', 'atelier', 'orrery', 'neon', 'paper', 'aurora']
const rank = (x: Frame) => (featured.includes(x.id) ? featured.indexOf(x.id) : featured.length)
layouts.sort((a, b) => rank(a) - rank(b))

let timer = 0
function toast(text: string) {
  const output = $('#toast')
  ;(modal.open ? modal : document.body).append(output)
  output.textContent = text
  clearTimeout(timer)
  timer = window.setTimeout(() => ($('#toast').textContent = ''), 2400)
}
async function copy(value: string) {
  try {
    await navigator.clipboard.writeText(value)
    toast('Copied to clipboard')
  } catch {
    window.prompt('Copy this text', value)
  }
}
function counts() {
  const n = $('#saved-count')
  n.textContent = String(saved.size)
  n.hidden = !saved.size
}
function favourite(key: string) {
  return `<button class="square save" data-save="${key}" aria-label="Save ${key.split('/')[1]}" aria-pressed="${saved.has(key)}">${icon('heart')}</button>`
}
const keyOf = (f: Frame) => ('category' in f ? 'layouts/' : 'samples/') + f.id
function frameCard(f: Frame) {
  const category = 'category' in f ? f.category : f.features
  return `<article class="card">
      <a href="#${keyOf(f)}"><div class="shot"><img loading="lazy" src="${base + f.image}" alt="${esc(f.name)} · ${f.origin}"/><span>${icon('category' in f ? 'play' : 'expand')}</span></div>
      <div class="caption"><strong>${esc(f.name)}</strong><small>${esc(category)}</small></div></a>
      ${favourite(keyOf(f))}</article>`
}
const vars = (t: Theme) =>
  Object.entries(t.colours)
    .map(([k, v]) => `--${k}:${v}`)
    .join(';') + `;--r:${t.radius / 1.6}px;--rc:${t.card / 1.6}px`
const dots = (t: Theme) =>
  `<span class="dots">${Object.values(t.colours)
    .slice(0, 5)
    .map((c) => `<i style="background:${c}"></i>`)
    .join('')}</span>`
function themeCard(t: Theme) {
  return `<article class="card mini" style="${vars(t)}"><a href="#themes/${t.id}" aria-current="${current === t && page === 'themes'}">
      <div class="specimen"><div><b>Aa</b>${dots(t)}</div></div>
      <div class="caption"><strong>${t.name}</strong><small>${esc(t.family)}</small></div></a>${favourite('themes/' + t.id)}</article>`
}

function grid() {
  const matches = (s: string) => s.toLowerCase().includes(query.trim().toLowerCase())
  const include = (key: string) => page !== 'saved' || saved.has(key)
  const list: Frame[] =
    page === 'layouts'
      ? layouts
      : page === 'samples'
        ? samples
        : page === 'saved'
          ? [...layouts, ...samples]
          : []
  visible = list.filter(
    (f) =>
      include(keyOf(f)) &&
      (filter === 'All' || ('category' in f && filter === f.category)) &&
      matches([f.name, f.id, f.custom, 'category' in f ? f.category : f.features].join(' ')),
  )
  const palettes =
    page === 'themes' || page === 'saved'
      ? themes.filter(
          (t) =>
            include('themes/' + t.id) &&
            (filter === 'All' || filter === (t.dark ? 'Dark' : 'Light')) &&
            matches(t.name + ' ' + t.family),
        )
      : []
  $('#total').textContent = String(visible.length + palettes.length)
  $('#grid').innerHTML =
    visible.map(frameCard).join('') + palettes.map(themeCard).join('') ||
    `<div class="empty">${page === 'saved' && !saved.size ? 'Select a heart to save layouts, themes and samples on this device.' : 'No matches. Try another search or filter.'}</div>`
}

function gallery() {
  const labels: Record<string, string> = {
    layouts: 'Interface layouts',
    samples: 'Vulkan samples',
    themes: 'Theme library',
    saved: 'Saved items',
  }
  const groups =
    page === 'layouts'
      ? ['All', ...new Set(layouts.map((f) => f.category))]
      : page === 'themes'
        ? ['All', 'Dark', 'Light']
        : []
  content.innerHTML = `${page === 'themes' ? comparePanel() : ''}
      <div class="section-head"><h2>${labels[page]} <span id="total"></span></h2>
       <label class="search">${icon('search')}<input type="search" placeholder="Search ${page === 'saved' ? 'saved items' : page}…" aria-label="Search ${page}" value="${esc(query)}"></label>
      </div>
      ${groups.length ? `<div class="filters">${groups.map((g) => `<button aria-pressed="${g === filter}" data-filter="${g}">${g}</button>`).join('')}</div>` : ''}
      <div id="grid" class="grid ${page === 'themes' ? 'palettes' : ''}"></div>`
  grid()
  $<HTMLInputElement>('.search input').oninput = (e) => {
    query = (e.target as HTMLInputElement).value
    grid()
  }
  if (page === 'themes') bindThemes()
}

function show(body: string, mode: string) {
  document.body.append($('#toast'))
  modal.className = mode
  modal.innerHTML = `<div class="close">${square('close', 'close', 'Close')}</div>` + body
  if (!modal.open) modal.showModal()
  modal.scrollTop = 0
}
function frame(f: Frame, capture = false) {
  if ('category' in f && !capture) {
    selected = f
    void openPlayer(
      f,
      (layout) => {
        selected = layout
        history.replaceState(null, '', '#' + keyOf(layout))
      },
      close,
      () => {
        if (selected) frame(selected, true)
      },
    )
    return
  }
  selected = f
  const layout = 'category' in f
  const stats = layout ? undefined : f.stats
  const category = layout ? f.category : 'Vulkan'
  if (!visible.includes(f)) visible = layouts
  const index = visible.indexOf(f)
  show(
    `<div class="viewer">
        <img id="capture" src="${base + f.image}" alt="${esc(f.name)} · ${f.origin}"/>
        <div class="position">${f.origin} · ${index + 1} / ${visible.length}</div>
        ${square('prev', 'left', 'Previous', visible.length < 2)}${square('next', 'right', 'Next', visible.length < 2)}
        ${square('expand', 'expand', 'Toggle full screen')}
      </div>
      <div class="info">
        <div class="row"><div><span class="tag">${category}</span><h2 id="heading">${esc(f.name)}</h2></div>
         <div class="actions">${favourite(keyOf(f))}${square('share', 'link', 'Copy link')}</div>
        </div>
        <p>${esc(f.custom)}</p>
        ${
          layout
            ? `<p><b>On console</b> · ${esc(f.controls)}</p>`
            : `<p><b>GPU features</b> · ${esc(f.features)}</p>${stats ? `<p><a href="${repo}/blob/main/ps5/README.md#the-samples">PS5 · 3 Oct 2026</a> · 4K · ${stats.fps} fps · Mean difference ${stats.error} / 255</p>` : ''}`
        }
        <div class="actions">
        ${
          layout
            ? f.starter
              ? ' <button class="button hot" data-action="start">Use layout</button>'
              : '<span>Gallery only</span>'
            : f.shaders
              ? `<a class="button" href="${f.shaders}">Shaders ${icon('arrow')}</a>`
              : ''
        }
        ${layout ? '<button class="button" data-action="live">Play layout</button>' : ''}
        <a class="button" href="${f.source}">Source code ${icon('arrow')}</a>
        ${f.image === f.reference ? '' : `<button class="button" data-action="reference">View Linux frame</button>`}
        <button class="button" data-action="command">${icon('copy')}Copy preview command</button>
        </div>
      </div>`,
    'detail',
  )
  let x = 0
  const shot = $('#capture')
  shot.ontouchstart = (e) => (x = e.touches[0].clientX)
  shot.ontouchend = (e) => {
    const dx = e.changedTouches[0].clientX - x
    if (Math.abs(dx) > 55) step(dx > 0 ? -1 : 1)
  }
}
function step(n: number) {
  if (!selected || !visible.length) return
  const f = visible[(visible.indexOf(selected) + n + visible.length) % visible.length]
  history.replaceState(null, '', '#' + keyOf(f))
  const expanded = modal.classList.contains('expanded')
  frame(f, true)
  if (expanded) modal.classList.add('expanded')
}

function home(t: Theme) {
  return `<div class="console" style="${vars(t)}">
      <div class="row"><b><img width="25" src="${base}mark.svg" alt=""/> Vulkan Template</b>${dots(t)}</div>
      <div class="scene"><div><small>Home</small><strong>${t.name}</strong><span>${esc(t.family)}</span></div></div>
      <div class="tiles">${[
        ['Samples', 'samples'],
        ['Designs', 'layout'],
        ['Themes', 'palette'],
      ]
        .map(
          ([label, img]) =>
            `<button data-go="${label}" data-colour="${t.id}">${icon(img)}${label}</button>`,
        )
        .join('')}</div>
    </div>`
}
const picker = (t: Theme, id = 'theme') =>
  `<select id="${id}" aria-label="${id === 'other' ? 'Compare with' : 'Theme'}">${opts(themes, t.id)}</select>`
function themePanel(t: Theme, secondary: boolean) {
  return `<div class="pane"><div class="row">${picker(t, secondary ? 'other' : 'theme')}
        <div class="actions">${favourite('themes/' + t.id)}<button class="button" data-json="${t.id}">${icon('copy')}Palette</button></div>
        </div>${home(t)}
        <div class="swatches">${Object.entries(t.colours)
          .slice(0, 5)
          .map(
            ([k, c]) =>
              `<button data-hex="${c}" title="Copy ${c}"><i style="background:${c}"></i>${k}<small>${c}</small></button>`,
          )
          .join('')}</div>
      </div>`
}
function comparePanel() {
  return `<div class="row title"><div><h1>Theme explorer</h1><p>Browser preview using the title’s palette. Select a swatch to copy its value.</p></div>
      <div class="actions">${square('share', 'link', 'Copy link')}<button class="button" data-action="home-preview">Preview Home</button><button class="button light" data-action="compare">${comparison ? 'End comparison' : 'Compare themes'}</button></div></div>
      <div class="compare ${comparison ? 'dual' : ''}">${themePanel(current, false)}${comparison ? themePanel(comparison, true) : ''}</div>`
}
function bindThemes() {
  $<HTMLSelectElement>('#theme').onchange = (e) =>
    choose(theme((e.target as HTMLSelectElement).value), comparison)
  if (comparison)
    $<HTMLSelectElement>('#other').onchange = (e) =>
      choose(current, theme((e.target as HTMLSelectElement).value))
}
function choose(t: Theme, other?: Theme) {
  location.hash = 'themes/' + t.id + (other ? '/' + other.id : '')
}
function demo() {
  show(
    `<div class="row"><div><span class="tag">Browser preview</span><h2 id="heading">Home</h2></div>${picker(current, 'demo-theme')}</div>
        <div id="live">${home(current)}</div><p>Choose a theme and open a section. The designs keep their own colours.</p>`,
    'demo',
  )
  $<HTMLSelectElement>('#demo-theme').onchange = (e) => {
    current = theme((e.target as HTMLSelectElement).value)
    $('#live').innerHTML = home(current)
  }
}

const applied = new Map<string, string[]>()
function playground() {
  const control = (
    label: string,
    id: string,
    min: number,
    max: number,
    value: number,
  ) => `<label>${label} <output>${value}</output>
       <input type="range" data-prop="${id}" min="${min}" max="${max}" value="${value}"></label>`
  content.innerHTML = `<div class="title"><h1>Component playground</h1><p>Adjust a browser preview of the kit’s controls. Apply your changes to keep them in this tab.</p></div>
      <div class="lab"><div class="tools"><label>Theme ${picker(current)}</label>
       ${control('Text size', 'size', 13, 24, 16)}${control('Corner radius', 'radius', 0, 40, Math.round(current.radius / 1.6))}
       ${control('Opacity', 'opacity', 55, 100, 96)}${control('Backdrop blur', 'blur', 0, 32, 16)}
       ${control('Progress', 'value', 0, 100, 65)}
       <label class="colour">Primary colour<input type="color" id="primary" value="${current.colours.primary}"/></label>
       <label>Navigation<select id="direction"><option>Horizontal</option><option>Vertical</option></select></label>
      </div>
      <div class="stage" style="${vars(current)}">
       <div class="panel"><h2>Display settings</h2>
        <div class="tabs"><button aria-pressed="true">Display</button><button aria-pressed="false">Audio</button><button aria-pressed="false">Input</button></div>
        <label class="row"><span id="setting">High frame rate</span><input type="checkbox" role="switch" checked/></label>
        <div class="row"><span id="setting2">Brightness</span><span id="percent">65%</span></div>
        <progress value="65" max="100"></progress>
        <div class="actions"><button id="reset">Reset</button><button id="apply">Apply</button></div>
       </div>
      </div></div>`
  const stage = $('.stage')
  $<HTMLSelectElement>('#theme').onchange = (e) =>
    (location.hash = 'components/' + (e.target as HTMLSelectElement).value)
  const rangeInputs = document.querySelectorAll<HTMLInputElement>('input[type=range]')
  for (const slider of rangeInputs) {
    slider.oninput = () => {
      const prop = slider.dataset.prop!
      slider.previousElementSibling!.textContent = slider.value
      if (prop === 'value') {
        $<HTMLProgressElement>('progress').value = +slider.value
        $('#percent').textContent = slider.value + '%'
      } else stage.style.setProperty('--' + prop, slider.value + (prop === 'opacity' ? '%' : 'px'))
    }
    slider.dispatchEvent(new Event('input'))
  }
  $('#direction').onchange = (e) =>
    $('.tabs').classList.toggle('vertical', (e.target as HTMLSelectElement).value === 'Vertical')
  $<HTMLInputElement>('#primary').oninput = (e) => {
    const hex = (e.target as HTMLInputElement).value
    const [r, g, b] = [1, 3, 5]
      .map((i) => parseInt(hex.slice(i, i + 2), 16) / 255)
      .map((v) => (v <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4))
    stage.style.setProperty('--primary', hex)
    stage.style.setProperty(
      '--onPrimary',
      0.2126 * r + 0.7152 * g + 0.0722 * b > 0.179 ? '#000000' : '#ffffff',
    )
  }
  const controls = Array.from(
    document.querySelectorAll<HTMLInputElement | HTMLSelectElement>(
      '.tools input,#direction,.panel input',
    ),
  )
  const values = applied.get(current.id)
  if (values)
    controls.forEach((input, i) => {
      if (input instanceof HTMLInputElement && input.type === 'checkbox')
        input.checked = values[i] === 'true'
      else input.value = values[i]
      input.dispatchEvent(new Event('input'))
      input.dispatchEvent(new Event('change'))
    })
  notice.onclose = () => {
    if (notice.returnValue === 'apply') {
      applied.set(
        current.id,
        controls.map((i) =>
          i instanceof HTMLInputElement && i.type === 'checkbox' ? String(i.checked) : i.value,
        ),
      )
      toast('Preview applied')
    }
    notice.returnValue = ''
  }
  $('#reset').onclick = () => {
    applied.delete(current.id)
    playground()
  }
  $('#apply').onclick = () => notice.showModal()
  const tabs = document.querySelectorAll<HTMLButtonElement>('.tabs button')
  const states = [
    ['High frame rate', 'Brightness'],
    ['Sound effects', 'Volume'],
    ['Vibration', 'Intensity'],
  ]
  tabs.forEach(
    (b, i) =>
      (b.onclick = () => {
        tabs.forEach((other) => other.setAttribute('aria-pressed', String(b === other)))
        $('.panel h2').textContent = b.textContent + ' settings'
        $('#setting').textContent = states[i][0]
        $('#setting2').textContent = states[i][1]
      }),
  )
}

function project(id = '') {
  const starters = [{ id: '', name: '3D starter' }, ...layouts.filter((f) => f.starter)]
  show(
    `<span class="tag">Project configurator</span><h2 id="heading">New project</h2>
      <p>Pick a unique title ID for your console. Run the command from the template checkout.</p>
      <form id="config">
       <label>Project name<input id="title" value="My App" maxlength="40" required/></label>
       <label>Title ID<input id="ppsa" value="PPSA99122" maxlength="9" required/></label>
       <label>Starter<select id="layout">${opts(starters, id)}</select></label>
       <label>Refresh rate<select id="hz"><option value="120">120 Hz</option><option value="60">60 Hz</option></select></label>
       <label>Flexible memory<select id="mem"><option value="1024">1 GiB</option><option value="448">448 MiB</option></select></label>
       <label>Palette reference ${picker(current, 'palette')}</label>
      </form>
      <div class="row"><span id="licence"></span><button class="button" id="palette-copy">${icon('copy')}Palette JSON</button></div>
      <p>The palette is a separate design reference. The generator uses the starter’s own colours.</p>
      <code id="command"></code><div class="row"><a href="${repo}#make-a-homebrew">Setup guide ↗</a>
      <button id="copy" class="button hot">${icon('copy')}Copy command</button></div>`,
    'project',
  )
  const val = (id: string) => $<HTMLInputElement>('#' + id).value
  function refresh() {
    const name = val('title').trim(),
      code = val('ppsa').toUpperCase(),
      layout = val('layout')
    const error = !/^[A-Za-z0-9][A-Za-z0-9 ._-]{0,39}$/.test(name)
      ? 'Start with a letter or digit. Use letters, digits, spaces, dots, underscores or hyphens.'
      : !/^PPSA\d{5}$/.test(code)
        ? 'Use PPSA and five digits.'
        : data.reserved.includes(code)
          ? 'Reserved title ID. Choose another.'
          : ''
    $('#licence').textContent = layout ? 'GPL-3.0+ source' : 'MIT source'
    $('#command').textContent =
      error ||
      `python3 ps5/tools/new-title.py ../PS5_${name.replaceAll(' ', '_')} --title-id ${code} --name "${name}"${layout ? ' --ui ' + layout : ''} --refresh ${val('hz')} --flexible-memory ${val('mem')}`
    $<HTMLButtonElement>('#copy').disabled = !!error
  }
  $('#config').oninput = refresh
  $('#config').onsubmit = (e) => e.preventDefault()
  $('#palette-copy').onclick = () => copy(JSON.stringify(theme(val('palette')), null, 2))
  $('#copy').onclick = () => copy($('#command').textContent!)
  refresh()
}

function close() {
  stopPlaying()
  if (selected) history.replaceState(null, '', '#' + page)
  selected = undefined
  document.body.append($('#toast'))
  modal.close()
}
function route() {
  stopPlaying()
  const [section, id, other] = location.hash.slice(1).split('/')
  const next = ['themes', 'components', 'saved', 'samples'].includes(section) ? section : 'layouts'
  if (modal.open) {
    document.body.append($('#toast'))
    modal.close()
  }
  selected = undefined
  const changed = page !== next
  if (changed) {
    filter = 'All'
    query = ''
  }
  page = next
  if ((page === 'themes' || page === 'components') && id) current = theme(id)
  comparison = page === 'themes' && other ? theme(other) : undefined
  $('#hero').hidden = page !== 'layouts'
  document
    .querySelectorAll<HTMLAnchorElement>('header a')
    .forEach((a) => a.setAttribute('aria-current', a.hash === '#' + page ? 'page' : 'false'))
  document.title = `${page[0].toUpperCase() + page.slice(1)} · PS5 Vulkan Template`
  const found = (page === 'samples' ? samples : page === 'layouts' ? layouts : []).find(
    (f) => f.id === id,
  )
  if (found && !changed && visible.includes(found)) {
    frame(found)
    return
  }
  if (found) {
    filter = 'All'
    query = ''
  }
  if (page === 'components') playground()
  else gallery()
  if (changed || page === 'themes') scrollTo(0, 0)
  if (found) frame(found)
}

$('#demo').onclick = () => {
  location.hash = keyOf(layouts[0])
}
$('#new').onclick = () => project()
modal.oncancel = (e) => {
  e.preventDefault()
  if (modal.classList.contains('expanded')) modal.classList.remove('expanded')
  else close()
}
modal.onclick = (e) => {
  if (
    e.target === modal &&
    (e.clientX < modal.getBoundingClientRect().left ||
      e.clientX > modal.getBoundingClientRect().right ||
      e.clientY < modal.getBoundingClientRect().top ||
      e.clientY > modal.getBoundingClientRect().bottom)
  )
    close()
}
document.addEventListener('click', (e) => {
  const btn = (e.target as Element).closest('button')
  if (!btn) return
  const d = btn.dataset
  if (d.save) {
    const key = d.save
    if (saved.has(key)) saved.delete(key)
    else saved.add(key)
    try {
      localStorage.setItem(storageKey, JSON.stringify([...saved]))
    } catch {
      toast('Saved for this session')
    }
    counts()
    document
      .querySelectorAll('[data-save="' + key + '"]')
      .forEach((b) => b.setAttribute('aria-pressed', String(saved.has(key))))
    if (page === 'saved') grid()
  }
  if (d.filter) {
    filter = d.filter
    document
      .querySelectorAll('[data-filter]')
      .forEach((b) => b.setAttribute('aria-pressed', String(b === btn)))
    grid()
  }
  if (d.go) {
    current = theme(d.colour)
    close()
    if (d.go === 'Themes') choose(current)
    else if (d.go === 'Samples') location.hash = 'samples'
    else {
      location.hash = 'layouts'
      requestAnimationFrame(() => content.scrollIntoView())
    }
  }
  if (d.json) copy(JSON.stringify(theme(d.json), null, 2))
  if (d.hex) copy(d.hex)
  if (d.answer) notice.close(d.answer)
  switch (d.action) {
    case 'home-preview':
      demo()
      break
    case 'compare':
      choose(current, comparison ? undefined : current === themes[0] ? themes[1] : themes[0])
      break
    case 'live':
      modal.close()
      if (selected) frame(selected)
      break
    case 'reference': {
      if (!selected) return
      const img = $<HTMLImageElement>('#capture')
      const host = img.getAttribute('src') !== base + selected.reference
      img.src = base + (host ? selected.reference : selected.image)
      const label = host ? 'Linux reference' : selected.origin
      img.alt = selected.name + ' · ' + label
      $('.position').textContent =
        label + ' · ' + (visible.indexOf(selected) + 1) + ' / ' + visible.length
      btn.textContent = host ? 'View PS5 frame' : 'View Linux frame'
      break
    }
    case 'prev':
      step(-1)
      break
    case 'next':
      step(1)
      break
    case 'share':
      copy(
        page === 'themes' && !selected
          ? location.href.split('#')[0] +
              '#themes/' +
              current.id +
              (comparison ? '/' + comparison.id : '')
          : location.href,
      )
      break
    case 'expand':
      modal.classList.toggle('expanded')
      break
    case 'close':
      close()
      break
    case 'start':
      if (selected) {
        const id = selected.id
        close()
        project(id)
      }
      break
    case 'command':
      if (selected) copy(selected.command)
      break
  }
})
window.addEventListener('hashchange', route)
window.addEventListener('keydown', (e) => {
  if (!isPlaying() && selected && (e.key === 'ArrowLeft' || e.key === 'ArrowRight')) {
    e.preventDefault()
    step(e.key === 'ArrowLeft' ? -1 : 1)
  }
})
counts()
route()
motion()
gamepad(
  () => {
    if (notice.open) notice.close()
    else if (modal.open) close()
    else history.back()
  },
  (n) => {
    if (!selected) return false
    step(n)
    return true
  },
)
