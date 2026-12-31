// SPDX-License-Identifier: GPL-3.0-or-later
// Keep motion optional, including on browsers without WebGL.
export function motion() {
  const canvas = document.querySelector<HTMLCanvasElement>('#embers')!
  const toggle = document.querySelector<HTMLButtonElement>('#motion')!
  const gl = canvas.getContext('webgl2', { alpha: true })
  if (!gl) return
  const program = gl.createProgram()!
  function shader(type: number, src: string) {
    const part = gl!.createShader(type)!
    gl!.shaderSource(part, src)
    gl!.compileShader(part)
    gl!.attachShader(program, part)
  }
  shader(
    gl.VERTEX_SHADER,
    `#version 300 es
        uniform float time;
        out float light;
        void main(){
            float i=float(gl_VertexID);
            float k=fract(sin(i*12.5)*4831.5);
            float phase=fract(i*.67+time*(.02+.03*k));
            float x=fract(i*.618+sin(time*.5+i)*.03);
            gl_Position=vec4(x*2.-1.,phase*2.-1.,0.,1.);
            gl_PointSize=2.+k*6.;
            light=(.5+.4*sin(time*2.+i))*sin(phase*3.14159);
        }`,
  )
  shader(
    gl.FRAGMENT_SHADER,
    `#version 300 es
        precision mediump float;
        in float light;
        out vec4 colour;
        void main(){
            float shine=1.-smoothstep(.0,.5,distance(gl_PointCoord,vec2(.5)));
            colour=vec4(1.,.69,.39,shine*light);
        }`,
  )
  gl.linkProgram(program)
  if (!gl.getProgramParameter(program, gl.LINK_STATUS)) return
  gl.useProgram(program)
  gl.enable(gl.BLEND)
  gl.blendFuncSeparate(gl.SRC_ALPHA, gl.ONE, gl.ONE, gl.ONE_MINUS_SRC_ALPHA)
  const time = gl.getUniformLocation(program, 'time')
  let paused = matchMedia('(prefers-reduced-motion: reduce)').matches
  let onscreen = false,
    animation = 0,
    elapsed = 0,
    last = 0
  function draw(t: number) {
    elapsed += Math.min(40, t - last)
    last = t
    gl!.clear(gl!.COLOR_BUFFER_BIT)
    gl!.uniform1f(time, elapsed / 1000)
    gl!.drawArrays(gl!.POINTS, 0, 92)
    animation = requestAnimationFrame(draw)
  }
  function update() {
    cancelAnimationFrame(animation)
    toggle.hidden = false
    toggle.setAttribute('aria-label', paused ? 'Play animation' : 'Pause animation')
    toggle.querySelector('use')!.setAttribute('href', paused ? '#i-play' : '#i-pause')
    if (!paused && onscreen) animation = requestAnimationFrame(draw)
  }
  new ResizeObserver(() => {
    canvas.width = canvas.clientWidth * devicePixelRatio
    canvas.height = canvas.clientHeight * devicePixelRatio
    gl.viewport(0, 0, canvas.width, canvas.height)
  }).observe(canvas)
  new IntersectionObserver(([entry]) => {
    onscreen = entry.isIntersecting
    update()
  }).observe(canvas)
  toggle.onclick = () => {
    paused = !paused
    update()
  }
}

export function gamepad(back: () => void, slide: (n: number) => boolean) {
  if (!navigator.getGamepads) return
  let previous = -1
  let polling = false
  function poll() {
    const pad = Array.from(navigator.getGamepads()).find((p) => p?.mapping === 'standard')
    polling = Boolean(pad)
    if (!pad) return
    const key = pad.buttons.findIndex((b) => b.pressed)
    if (key >= 0 && previous !== key && !document.querySelector('#player[open]')) {
      const scope = document.querySelector('dialog[open]') ?? document.body
      const items = Array.from(scope.querySelectorAll<HTMLElement>('a,button,input,select')).filter(
        (b) => b.offsetWidth > 0 && !b.matches(':disabled'),
      )
      const index = items.indexOf(document.activeElement as HTMLElement)
      const focused = items[index]
      if (key === 0) focused?.click()
      if (key === 1) back()
      if (key >= 12 && key <= 15) {
        const delta = key === 12 || key === 14 ? -1 : 1
        if (key >= 14 && focused instanceof HTMLSelectElement) {
          focused.selectedIndex = (focused.selectedIndex + delta + focused.length) % focused.length
          focused.dispatchEvent(new Event('input', { bubbles: true }))
          focused.dispatchEvent(new Event('change', { bubbles: true }))
        } else if (key >= 14 && focused instanceof HTMLInputElement && focused.type === 'range') {
          focused.stepUp(delta)
          focused.dispatchEvent(new Event('input', { bubbles: true }))
        } else if (key < 14 || !slide(delta)) {
          items[index < 0 ? 0 : (index + delta + items.length) % items.length]?.focus()
        }
      }
    }
    previous = key
    requestAnimationFrame(poll)
  }
  window.addEventListener('gamepadconnected', () => {
    if (!polling) poll()
  })
  poll()
}
