'use strict';

const byId = id => document.getElementById(id);
const viewport = byId('viewport');
const world = byId('world');
const pins = byId('pins');
const routeLines = byId('route-lines');
const routeLine = byId('route-line');
const routeOutline = byId('route-outline');
const confirmButton = byId('confirm');
const status = byId('status');
const buttons = { start: byId('pick-start'), end: byId('pick-end') };
const names = { start: byId('start-name'), end: byId('end-name') };
const roles = { start: '起点', end: '终点' };
const endpoints = { start: null, end: null };
const vertices = new Map(campusVertices.map(point => [point.id, point]));
const markers = new Map();
const mapSize = { width: 1699, height: 926 };
const frame = { width: 0, height: 0 };
const view = { x: 0, y: 0, scale: 1 };
const labelOffsets = [[0, 0], [0, -17], [-28, -15], [28, -15], [-36, 0], [36, 0],
  [-48, -28], [48, -28], [0, -34], [-48, 15], [48, 15], [0, 48], [-66, 36], [66, 36]];
let mode = null;
let activeRequest = null;
let fitted = true;
let paintedScale = 0;
let drag = null;
let suppressClick = false;

function svgElement(name, attributes, label) {
  const element = document.createElementNS('http://www.w3.org/2000/svg', name);
  for (const [attribute, value] of Object.entries(attributes)) {
    element.setAttribute(attribute, value);
  }
  if (label !== undefined) element.textContent = label;
  return element;
}

function addMarker(point) {
  const group = svgElement('g', { class: 'pin', 'data-id': point.id, role: 'button' });
  const balloon = svgElement('g', { class: 'balloon', 'aria-hidden': 'true' });
  balloon.append(
    svgElement('path', {
      class: 'balloon-fill',
      d: 'M0 0 C-5 -5 -15 -11 -15 -22 C-15 -31 -8 -37 0 -37 C8 -37 15 -31 15 -22 C15 -11 5 -5 0 0 Z',
    }),
    svgElement('path', {
      fill: 'none', stroke: 'white', 'stroke-opacity': '.42',
      d: 'M0 -1 C-2 -9 -8 -16 -8 -24 C-8 -31 -4 -35 0 -36 M0 -1 C2 -9 8 -16 8 -24 C8 -31 4 -35 0 -36',
    }),
  );
  const leader = svgElement('line', { class: 'pin-leader', hidden: '', 'aria-hidden': 'true' });
  const name = svgElement('text', { class: 'pin-name', x: 0, y: -31, 'aria-hidden': 'true' }, point.name);
  const role = svgElement('text', { class: 'pin-role', x: 0, y: -19, 'aria-hidden': 'true' });
  group.append(leader, svgElement('circle', { class: 'pin-dot', cx: 0, cy: 0, r: 4.5 }), balloon, name, role);
  pins.append(group);
  markers.set(point.id, { group, name, role, leader, x: point.x, y: point.y });
}

function showStatus(message, kind = '') {
  status.textContent = message;
  status.dataset.kind = kind;
}

function renderSelection() {
  viewport.classList.toggle('choosing', mode !== null);
  for (const role of ['start', 'end']) {
    buttons[role].setAttribute('aria-pressed', String(mode === role));
    names[role].textContent = vertices.get(endpoints[role])?.name ?? '未选择';
  }
  confirmButton.disabled = activeRequest !== null || endpoints.start === null || endpoints.end === null;
  for (const [id, marker] of markers) {
    const role = id === endpoints.start ? 'start' : id === endpoints.end ? 'end' : null;
    if (role) marker.group.dataset.role = role;
    else delete marker.group.dataset.role;
    marker.group.setAttribute('tabindex', mode === null ? '-1' : '0');
    marker.group.setAttribute('aria-disabled', String(mode === null));
    marker.group.setAttribute('aria-label', vertices.get(id).name + (role ? '，' + roles[role] : ''));
    marker.role.textContent = role ? roles[role] : '';
    marker.leader.setAttribute('hidden', '');
  }
  layoutLabels();
}

function layoutLabels() {
  const visible = [...markers.values()].filter(marker => mode !== null || marker.group.dataset.role);
  visible.sort((a, b) => Number(Boolean(b.group.dataset.role)) - Number(Boolean(a.group.dataset.role)));
  const occupied = visible.map(marker => {
    const x = marker.x * view.scale;
    const y = marker.y * view.scale;
    const selected = Boolean(marker.group.dataset.role);
    const half = selected ? 18 : 12;
    return { left: x - half, right: x + half, top: y - (selected ? 43 : 27), bottom: y + 1 };
  });
  for (const marker of visible) {
    const top = marker.group.dataset.role ? -49 : -31;
    const halfWidth = marker.name.getComputedTextLength() / 2 + 3;
    const x = marker.x * view.scale;
    const y = marker.y * view.scale;
    const boxAt = ([dx, dy]) => ({ left: x + dx - halfWidth, right: x + dx + halfWidth,
      top: y + top + dy - 13, bottom: y + top + dy + 3 });
    const offset = labelOffsets.find(candidate => {
      const box = boxAt(candidate);
      return !occupied.some(other => box.left < other.right && box.right > other.left
        && box.top < other.bottom && box.bottom > other.top);
    }) ?? labelOffsets[0];
    const [dx, dy] = offset;
    occupied.push(boxAt(offset));
    marker.name.setAttribute('x', dx);
    marker.name.setAttribute('y', top + dy);
    marker.leader.setAttribute('x1', 0);
    marker.leader.setAttribute('y1', top + 7);
    marker.leader.setAttribute('x2', dx);
    marker.leader.setAttribute('y2', top + dy + 3);
    marker.leader.toggleAttribute('hidden', dx === 0 && dy === 0);
  }
}

function chooseMode(role) {
  mode = role;
  renderSelection();
  showStatus('请点击地图上的地点，将它设为' + roles[role] + '。');
}

function choosePoint(id) {
  if (mode === null || !markers.has(id)) return;
  const other = mode === 'start' ? 'end' : 'start';
  if (endpoints[other] === id) {
    showStatus('请为起点和终点选择不同的地点。', 'error');
    return;
  }
  if (endpoints[mode] !== id) {
    activeRequest?.abort();
    activeRequest = null;
    endpoints[mode] = id;
    routeLines.setAttribute('hidden', '');
  }
  renderSelection();
  const name = vertices.get(id).name;
  showStatus(endpoints[other] === null
    ? '已选择' + roles[mode] + '「' + name + '」，请继续选择' + roles[other] + '。'
    : '已选择' + roles[mode] + '「' + name + '」。可以更换地点，或点击「确认」。');
}

function fitScale() {
  return Math.min(1, Math.max(1, frame.width - 24) / mapSize.width,
    Math.max(1, frame.height - 24) / mapSize.height);
}

function renderMap() {
  world.setAttribute('transform', `translate(${view.x} ${view.y}) scale(${view.scale})`);
  if (paintedScale === view.scale) return;
  paintedScale = view.scale;
  for (const marker of markers.values()) {
    marker.group.setAttribute('transform', `translate(${marker.x} ${marker.y}) scale(${1 / view.scale})`);
  }
  layoutLabels();
}

function fitMap() {
  view.scale = fitScale();
  view.x = (frame.width - mapSize.width * view.scale) / 2;
  view.y = (frame.height - mapSize.height * view.scale) / 2;
  renderMap();
}

function resizeMap() {
  const { width, height } = viewport.getBoundingClientRect();
  const dx = (width - frame.width) / 2;
  const dy = (height - frame.height) / 2;
  frame.width = width;
  frame.height = height;
  if (fitted) fitMap();
  else {
    view.x += dx;
    view.y += dy;
    renderMap();
  }
}

function zoomAt(x, y, multiplier) {
  const scale = Math.max(fitScale(), Math.min(6, view.scale * multiplier));
  if (scale === view.scale) return;
  const factor = scale / view.scale;
  view.x = x - (x - view.x) * factor;
  view.y = y - (y - view.y) * factor;
  view.scale = scale;
  fitted = false;
  renderMap();
}

function drawRoute(payload, start, end) {
  if (!Array.isArray(payload?.path) || payload.path[0] !== start || payload.path.at(-1) !== end
      || !payload.path.every(id => vertices.has(id))
      || !Number.isFinite(payload.distance_m) || payload.distance_m < 0) {
    throw new Error('算路接口返回的路径或距离无法识别。');
  }
  const points = payload.path.map(id => {
    const { x, y } = vertices.get(id);
    return `${x},${y}`;
  }).join(' ');
  routeLine.setAttribute('points', points);
  routeOutline.setAttribute('points', points);
  routeLines.removeAttribute('hidden');
  showStatus('路线距离 ' + payload.distance_m + ' 米', 'success');
}

async function requestRoute() {
  const { start, end } = endpoints;
  if (start === null || end === null || activeRequest !== null) return;
  const controller = new AbortController();
  activeRequest = controller;
  mode = null;
  routeLines.setAttribute('hidden', '');
  renderSelection();
  showStatus('正在规划路线…');

  const requestBase = location.protocol === 'file:' ? 'http://127.0.0.1:8000' : location.origin;
  const url = new URL('/api/route', requestBase);
  url.search = new URLSearchParams({ from: String(start), to: String(end) });
  const timeout = setTimeout(() => controller.abort('timeout'), 10000);
  try {
    const response = await fetch(url, {
      signal: controller.signal,
      headers: { Accept: 'application/json' },
    });
    if (activeRequest !== controller) return;
    if (response.status === 404 && !response.headers.get('content-type')?.includes('application/json')) {
      throw new Error('当前服务还没有提供算路接口。');
    }
    if (!response.ok) {
      const payload = await response.json().catch(() => null);
      throw new Error(typeof payload?.message === 'string' ? payload.message : '算路请求失败，请重试。');
    }
    const payload = await response.json().catch(() => {
      throw new Error('算路接口未返回 JSON。');
    });
    if (activeRequest === controller) drawRoute(payload, start, end);
  } catch (error) {
    if (activeRequest !== controller) return;
    const message = controller.signal.reason === 'timeout' ? '算路请求超时，请重试。'
      : error instanceof TypeError ? '无法连接算路服务。服务启动后，请从本地服务地址打开页面再试。'
      : error.message;
    showStatus(message, 'error');
  } finally {
    clearTimeout(timeout);
    if (activeRequest === controller) {
      activeRequest = null;
      renderSelection();
    }
  }
}

for (const point of vertices.values()) {
  if (point.type === '建筑入口') addMarker(point);
}

for (const role of ['start', 'end']) {
  buttons[role].addEventListener('click', () => chooseMode(role));
}
confirmButton.addEventListener('click', requestRoute);

pins.addEventListener('click', event => {
  if (suppressClick) return;
  const marker = event.target.closest('[data-id]');
  if (marker) choosePoint(Number(marker.dataset.id));
});

pins.addEventListener('keydown', event => {
  if (event.key !== 'Enter' && event.key !== ' ') return;
  const marker = event.target.closest('[data-id]');
  if (marker) {
    event.preventDefault();
    choosePoint(Number(marker.dataset.id));
  }
});

viewport.addEventListener('wheel', event => {
  event.preventDefault();
  const bounds = viewport.getBoundingClientRect();
  zoomAt(event.clientX - bounds.left, event.clientY - bounds.top, event.deltaY < 0 ? 1.18 : 1 / 1.18);
}, { passive: false });

viewport.addEventListener('pointerdown', event => {
  if (event.button !== 0 || !event.isPrimary) return;
  suppressClick = false;
  drag = { id: event.pointerId, x: event.clientX, y: event.clientY, viewX: view.x, viewY: view.y, moved: false };
});

viewport.addEventListener('pointermove', event => {
  if (event.pointerId !== drag?.id) return;
  const dx = event.clientX - drag.x;
  const dy = event.clientY - drag.y;
  if (!drag.moved && Math.hypot(dx, dy) < 5) return;
  if (!drag.moved) {
    drag.moved = true;
    viewport.setPointerCapture(event.pointerId);
    viewport.classList.add('dragging');
  }
  view.x = drag.viewX + dx;
  view.y = drag.viewY + dy;
  fitted = false;
  renderMap();
});

function endDrag(event) {
  if (event.pointerId !== drag?.id) return;
  suppressClick = drag.moved;
  drag = null;
  viewport.classList.remove('dragging');
}

viewport.addEventListener('pointerup', endDrag);
viewport.addEventListener('pointercancel', endDrag);
viewport.addEventListener('lostpointercapture', endDrag);
new ResizeObserver(resizeMap).observe(viewport);
resizeMap();
renderSelection();
