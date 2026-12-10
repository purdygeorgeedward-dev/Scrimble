const $ = (id) => document.getElementById(id);
const width = 600;
const height = 800;
const icons = {
  select: '<path fill="currentColor" stroke="none" d="M5 2.5v17l4.6-4 3.1 6 2.5-1.2-3-5.8 6.2-.6z"/>',
  type: '<path d="M5 7V4h14v3M12 4v16m-4.5 0h9"/>',
  text: '<path d="M3.5 4.5h17v15h-17z"/><path d="M8 10V8h8v2m-4-2v8m-2.5 0h5"/>',
  image: '<path d="M3.5 4.5h17v15h-17zM3.5 4.5l17 15m0-15-17 15"/>',
  rectangle: '<path d="M3.5 4.5h17v15h-17z"/>',
  pages: '<path d="M6 3h8l4 4v14H6zM14 3v5h4M9 12h6m-6 4h6"/>',
  layers: '<path d="m12 3 9 5-9 5-9-5 9-5zm-9 9 9 5 9-5M3 16l9 5 9-5"/>',
  properties: '<path d="M4 6h16M4 12h16M4 18h16M8 4v4m8 2v4m-5 2v4"/>',
  dock: '<path d="M3.5 5h17v14h-17zM15 5v14"/>',
  undock: '<path d="M8 4h12v12M4 8h12v12H4z"/>',
  undo: '<path d="M9 5 4 10l5 5m-5-5h9a5 5 0 0 1 0 10h-3"/>',
  redo: '<path d="m15 5 5 5-5 5m5-5h-9a5 5 0 0 0 0 10h3"/>',
};
const tools = {
  select: {
    label: 'Selection Tool', group: 'editing-tools',
    hint: 'Drag a frame to move it. Pull its corner to resize.',
  },
  type: {
    label: 'Type Tool', group: 'editing-tools',
    hint: 'Tap a text frame to edit its text.',
  },
  text: {
    label: 'Text Frame', group: 'frame-tools',
    hint: 'Tap the page to add a text frame.',
  },
  image: {
    label: 'Place Image', group: 'frame-tools',
    hint: 'Choose an image to place on the page.',
  },
  rectangle: {
    label: 'Rectangle Tool', group: 'frame-tools',
    hint: 'Tap the page to add a rectangle.',
  },
};
function icon(name) {
  return '<svg viewBox="0 0 24 24" aria-hidden="true">' + icons[name] + '</svg>';
}
function id() {
  return Date.now().toString(36) + Math.random().toString(36).slice(2);
}
function frame(kind, x, y, w, h, extras = {}) {
  return { id: id(), kind, x, y, w, h, ...extras };
}
function textFrame(x, y, w, h, text, size, extras = {}) {
  return frame('text', x, y, w, h, { text, size, family: 'sans-serif', weight: '400', align: 'left', color: '#172526', ...extras });
}
function starter() {
  const cover = [
    frame('rectangle', 0, 0, 600, 800, { color: '#f2eadb' }),
    textFrame(38, 28, 440, 35, 'F I E L D N O T E S   /   T H E   A L P I N E   I S S U E', 15, { weight: '700' }),
    textFrame(505, 28, 55, 32, '01 / 02', 13, { align: 'right' }),
    frame('rectangle', 38, 64, 524, 2, { color: '#172526' }),
    textFrame(34, 81, 532, 92, 'Above the tree', 76, { family: 'Georgia', weight: '700' }),
    textFrame(34, 163, 532, 90, 'line.', 76, { family: 'Georgia', weight: '700' }),
    frame('image', 38, 270, 524, 381, { src: 'assets/alpine.jpg', fit: 'cover' }),
    textFrame(39, 671, 510, 38, 'A field guide to the quiet places.', 25, { family: 'Georgia' }),
    frame('rectangle', 38, 738, 524, 2, { color: '#172526' }),
    textFrame(38, 753, 450, 27, 'P H O T O   E S S A Y     /     V O L .   0 1', 13, { weight: '700' }),
  ];
  return { title: 'Fieldnotes', facingPages: wideWorkspace.matches, pages: [{ id: id(), frames: cover }, { id: id(), frames: [
    frame('rectangle', 0, 0, 600, 800, { color: '#f2eadb' }),
    textFrame(40, 35, 520, 30, 'F I E L D N O T E S   /   C O N T E N T S', 15, { weight: '700' }),
    textFrame(40, 90, 520, 95, 'The ascent', 69, { family: 'Georgia' }),
    textFrame(40, 210, 500, 130, 'Beyond the last trees, the landscape opens up. Follow the contours of the ridge and make time to stop and look back.', 29, { family: 'Georgia' }),
    frame('image', 40, 365, 520, 380, { src: 'assets/alpine.jpg', fit: 'cover' }),
  ] }] };
}
const storageKey = 'scrimble-library-v1';
const statusBarKey = 'scrimble-status-bar';
const rulersKey = 'scrimble-rulers';
const wideWorkspace = matchMedia('(min-width: 1050px)');
let library;
try { library = JSON.parse(localStorage.getItem(storageKey)); } catch { /* Start with the sample when storage is unavailable. */ }
if (!library?.documents) {
  library = { active: id(), documents: {} };
  library.documents[library.active] = starter();
}
let doc = library.documents[library.active];
let activePage = doc.pages[0].id;
let selected = null;
let activeTool = 'select';
const defaultPanel = () => wideWorkspace.matches ? 'properties' : null;
let panel = defaultPanel();
let zoom = null;
let fitSinglePage = false;
let scale = 1;
let guides = false;
let drag;
let imagePlacement;
let statusTimer;
const undo = [];
const redo = [];
let copiedFrame;
let lastFind;
const tableLimit = { rows: 12, columns: 8 };
const page = () => doc.pages.find((entry) => entry.id === activePage);
const pageIndex = () => doc.pages.indexOf(page());
const selection = () => page().frames.find((entry) => entry.id === selected);
const fontFamilies = ['sans-serif', 'Georgia', 'serif', 'monospace'];
const textAlignments = ['left', 'center', 'right', 'justify'];
const clamp = (number, min, max) => Math.min(max, Math.max(min, number));
function positionLimits(size, pageSize) {
  const visible = Math.min(size, 12);
  return { min: visible - size, max: pageSize - visible };
}
function sizeLimits(position, pageSize, minimum = 12) {
  return { min: minimum + Math.max(0, -position), max: pageSize };
}
const geometry = {
  x: { label: 'X', limits: (item) => positionLimits(item.w, width) },
  y: { label: 'Y', limits: (item) => positionLimits(item.h, height) },
  w: { label: 'Width', limits: (item) => sizeLimits(item.x, width) },
  h: { label: 'Height', limits: (item) => sizeLimits(item.y, height) },
};
function announce(message) {
  $('status').textContent = message;
  clearTimeout(statusTimer);
  statusTimer = setTimeout(() => { $('status').textContent = ''; }, 2700);
}
function save() {
  try {
    localStorage.setItem(storageKey, JSON.stringify(library));
    return true;
  } catch {
    announce('Device storage is full or unavailable. This layout is held in memory.');
    return false;
  }
}
function snapshot() { return { doc: structuredClone(doc), activePage, selected }; }
function record(previous, refresh = render) {
  undo.push(previous);
  if (undo.length > 20) undo.shift();
  redo.length = 0;
  save();
  refresh();
}
function openDocument(documentId) {
  library.active = documentId;
  doc = library.documents[documentId];
  activePage = doc.pages[0].id;
  selected = null;
  activeTool = 'select';
  panel = defaultPanel();
  setPanelFloating(false);
  zoom = null;
  fitSinglePage = false;
  undo.length = 0;
  redo.length = 0;
  save();
  $('document-list').close();
  render();
}
function change(update) {
  const previous = snapshot();
  update();
  record(previous);
}
function restore(source, destination) {
  if (!source.length) return;
  destination.push(snapshot());
  ({ doc, activePage, selected } = source.pop());
  library.documents[library.active] = doc;
  save();
  render();
}

function node(tag, className, label) {
  const element = document.createElement(tag);
  if (className) element.className = className;
  if (label !== undefined) element.textContent = label;
  return element;
}
function button(label, action, className = 'outline') {
  const control = node('button', className, label);
  control.onclick = action;
  return control;
}
function applyGeometry(el, item) {
  Object.assign(el.style, { left: item.x + 'px', top: item.y + 'px', width: item.w + 'px', height: item.h + 'px' });
  const handle = el.querySelector('.handle');
  if (handle) {
    handle.style.right = Math.max(0, item.x + item.w - width) + 'px';
    handle.style.bottom = Math.max(0, item.y + item.h - height) + 'px';
  }
}
function frameLabel(item) {
  if (item.kind === 'text') return item.text.slice(0, 45) || 'Text Frame';
  return { image: 'Image Frame', rectangle: 'Rectangle', table: 'Table' }[item.kind];
}
function renderFrame(item, editable) {
  const el = node('div', 'frame');
  const content = node('div', 'frame-content');
  if (item.kind === 'text') {
    content.textContent = item.text;
    Object.assign(content.style, { fontFamily: item.family, fontSize: item.size + 'px', fontWeight: item.weight, textAlign: item.align, color: item.color, lineHeight: '1.11' });
  } else if (item.kind === 'image') {
    const photo = node('img');
    photo.src = item.src;
    photo.alt = '';
    photo.style.objectFit = item.fit;
    content.append(photo);
  } else if (item.kind === 'table') {
    const table = node('table', 'frame-table');
    table.style.fontSize = item.size + 'px';
    table.style.backgroundColor = item.color;
    const body = table.createTBody();
    for (const values of item.cells) {
      const row = body.insertRow();
      for (const value of values) row.insertCell().textContent = value;
    }
    content.append(table);
  } else {
    content.style.backgroundColor = item.color;
  }
  el.append(content);
  if (editable) {
    el.dataset.frame = item.id;
    el.onpointerdown = (event) => beginDrag(event, item, el);
    el.onclick = (event) => {
      if (activeTool !== 'type' || !['text', 'table'].includes(item.kind)) return;
      event.stopPropagation();
      selected = item.id;
      panel = 'properties';
      render();
      if (item.kind === 'table') editTable(item);
      else $('panel').querySelector('textarea')?.focus();
    };
    if (item.id === selected) {
      el.classList.add('selected');
      if (activeTool === 'select') {
        const grip = node('button', 'handle');
        grip.setAttribute('aria-label', 'Resize frame');
        grip.onpointerdown = (event) => beginDrag(event, item, el, true);
        el.append(grip);
      }
    }
  }
  applyGeometry(el, item);
  return el;
}
function drawPage(entry) {
  const surface = node('div', 'print-page');
  surface.append(...entry.frames.map((item) => renderFrame(item, false)));
  return surface;
}
function spreadStart() {
  const index = pageIndex();
  return doc.facingPages ? index - (index % 2) : index;
}
function fitSheet() {
  const board = $('pasteboard');
  const padding = getComputedStyle(board);
  const horizontal = parseFloat(padding.paddingLeft) + parseFloat(padding.paddingRight);
  const vertical = parseFloat(padding.paddingTop) + parseFloat(padding.paddingBottom);
  const companion = $('companion-page');
  const pageCount = companion.hidden ? 1 : 2;
  const gap = pageCount === 2 ? 2 : 0;
  const fitCount = fitSinglePage ? 1 : pageCount;
  const fit = Math.min((board.clientWidth - horizontal - (fitCount - 1) * gap) / (width * fitCount),
    (board.clientHeight - vertical) / height, 1);
  scale = Math.max(0.08, zoom ?? fit);
  const holder = $('sheet-holder');
  const scaledWidth = width * scale;
  holder.style.width = scaledWidth * pageCount + gap + 'px';
  holder.style.height = height * scale + 'px';
  holder.style.setProperty('--view-scale', scale);
  const sheet = $('sheet');
  sheet.style.transform = 'scale(' + scale + ')';
  sheet.style.setProperty('--inverse-scale', 1 / scale);
  const isRight = pageCount === 2 && pageIndex() !== spreadStart();
  sheet.style.left = (isRight ? scaledWidth + gap : 0) + 'px';
  companion.style.left = (isRight ? 0 : scaledWidth + gap) + 'px';
  companion.style.width = scaledWidth + 'px';
  companion.style.height = height * scale + 'px';
  $('fit').textContent = Math.round(scale * 100) + '%';
  const fitLabel = pageCount === 2 ? 'Fit Spread in Window' : 'Fit Page in Window';
  $('fit').title = fitLabel;
  $('fit').setAttribute('aria-label', fitLabel);
  scheduleRulers();
}
function fitInWindow(singlePage) {
  fitSinglePage = singlePage;
  zoom = null;
  fitSheet();
  revealActivePage();
}
function revealActivePage() {
  const board = $('pasteboard');
  const bounds = board.getBoundingClientRect();
  const sheet = $('sheet').getBoundingClientRect();
  if (sheet.left < bounds.left || sheet.right > bounds.right) {
    board.scrollLeft += sheet.left + sheet.width / 2 - bounds.left - bounds.width / 2;
  }
}
let rulerFrame = 0;
function scheduleRulers() {
  if (rulerFrame || !$('workspace-stage').hasAttribute('data-rulers')) return;
  rulerFrame = requestAnimationFrame(() => {
    rulerFrame = 0;
    if (!$('workspace-stage').hasAttribute('data-rulers')) return;
    const sheet = $('sheet').getBoundingClientRect();
    drawRuler($('ruler-x'), sheet.left, false);
    drawRuler($('ruler-y'), sheet.top, true);
  });
}
function drawRuler(canvas, pageOrigin, vertical) {
  const bounds = canvas.getBoundingClientRect();
  if (!bounds.width || !bounds.height) return;
  const ratio = window.devicePixelRatio || 1;
  const pixelWidth = Math.round(bounds.width * ratio);
  const pixelHeight = Math.round(bounds.height * ratio);
  if (canvas.width !== pixelWidth) canvas.width = pixelWidth;
  if (canvas.height !== pixelHeight) canvas.height = pixelHeight;
  const ctx = canvas.getContext('2d');
  ctx.setTransform(ratio, 0, 0, ratio, 0, 0);
  ctx.clearRect(0, 0, bounds.width, bounds.height);

  const origin = pageOrigin - (vertical ? bounds.top : bounds.left);
  const length = vertical ? bounds.height : bounds.width;
  const depth = vertical ? canvas.clientWidth : canvas.clientHeight;
  const majorUnits = [25, 50, 100, 200, 500, 1000].find((step) => step * scale >= 46) ?? 1000;
  const minorUnits = majorUnits / 5;
  const interval = minorUnits * scale;
  ctx.strokeStyle = '#828282';
  ctx.fillStyle = '#d0d0d0';
  ctx.font = '9px monospace';
  ctx.beginPath();
  for (let tick = Math.ceil(-origin / interval); tick * interval + origin < length; tick++) {
    const pos = Math.round(origin + tick * interval) + 0.5;
    const major = tick % 5 === 0;
    const mark = major ? 7 : 3;
    if (vertical) {
      ctx.moveTo(depth - mark, pos);
      ctx.lineTo(depth, pos);
    } else {
      ctx.moveTo(pos, depth - mark);
      ctx.lineTo(pos, depth);
    }
    if (!major) continue;
    if (vertical) {
      ctx.save();
      ctx.translate(9, pos + 2);
      ctx.rotate(-Math.PI / 2);
      ctx.textAlign = 'right';
      ctx.fillText(tick * minorUnits, 0, 0);
      ctx.restore();
    } else {
      ctx.fillText(tick * minorUnits, pos + 2, depth - 9);
    }
  }
  ctx.stroke();
}
function appendGuides(surface) {
  if (!guides) return;
  const guide = node('div', 'guide');
  guide.style.inset = (doc.margin ?? 25) + 'px';
  const columns = doc.columns ?? 1;
  for (let i = 1; i < columns; i++) {
    const line = node('span', 'column-guide');
    line.style.left = (i * 100 / columns) + '%';
    guide.append(line);
  }
  surface.append(guide);
}
function drawSheet() {
  const sheet = $('sheet');
  sheet.dataset.toolMode = activeTool;
  sheet.replaceChildren(...page().frames.map((item) => renderFrame(item, true)));
  appendGuides(sheet);
  const companion = $('companion-page');
  const start = spreadStart();
  const otherIndex = pageIndex() === start ? start + 1 : start;
  const other = doc.facingPages && doc.pages[otherIndex];
  companion.hidden = !other;
  if (!other) {
    companion.replaceChildren();
    return;
  }
  const surface = drawPage(other);
  surface.setAttribute('aria-hidden', 'true');
  appendGuides(surface);
  companion.replaceChildren(surface);
  companion.setAttribute('aria-label', 'Edit page ' + (otherIndex + 1));
  companion.onclick = () => goToPage(otherIndex);
}
function pageCard(entry, index) {
  const card = button('Page ' + (index + 1), () => goToPage(index), 'page-card');
  card.setAttribute('aria-current', String(entry.id === activePage));
  const thumb = node('span', 'thumbnail');
  thumb.setAttribute('aria-hidden', 'true');
  thumb.append(drawPage(entry));
  card.prepend(thumb);
  return card;
}
function drawPageDock() {
  const dock = $('page-dock');
  const rail = document.querySelector('[data-panel="pages"]');
  rail.setAttribute('aria-controls', wideWorkspace.matches ? 'page-dock' : 'sidebar');
  rail.setAttribute('aria-pressed', String(wideWorkspace.matches ? !dock.hidden : panel === 'pages'));
  if (!wideWorkspace.matches || dock.hidden) return;
  const entries = doc.pages;
  const delta = doc.facingPages ? 2 : 1;
  const rows = [];
  for (let i = 0; i < entries.length; i += delta) {
    const row = node('div', 'dock-spread');
    row.append(...entries.slice(i, i + delta).map((entry, pos) => pageCard(entry, i + pos)));
    rows.push(row);
  }
  $('page-dock-list').replaceChildren(...rows);
  $('page-dock-count').textContent = entries.length + (entries.length === 1 ? ' page' : ' pages');
  $('delete-dock-page').disabled = entries.length < 2;
}
function drawDocumentProperties(target) {
  const section = node('section', 'document-properties');
  const info = node('dl');
  const entries = [
    ['Page size', width + ' × ' + height + ' px'],
    ['Pages', doc.pages.length],
    ['Margin', (doc.margin ?? 25) + ' px'],
    ['Columns', doc.columns ?? 1],
  ];
  for (const [label, value] of entries) info.append(node('dt', '', label), node('dd', '', String(value)));
  const checkbox = node('input');
  checkbox.type = 'checkbox';
  checkbox.checked = Boolean(doc.facingPages);
  checkbox.onchange = () => setFacingPages(checkbox.checked);
  const label = node('label', '', 'Facing Pages');
  label.prepend(checkbox);
  section.append(node('h3', '', 'Document'), info, label, button('Margins and Columns…', editPageGuides));
  target.append(section);
}
function drawPanel() {
  const target = $('panel');
  target.replaceChildren();
  $('sidebar').hidden = !panel;
  document.querySelectorAll('[data-panel]:not([data-panel="pages"])').forEach((el) => el.setAttribute('aria-pressed', String(el.dataset.panel === panel)));
  if (!wideWorkspace.matches) document.querySelector('[data-panel="pages"]').setAttribute('aria-pressed', String(panel === 'pages'));
  if (!panel) return;
  $('panel-title').textContent = panel[0].toUpperCase() + panel.slice(1);
  if (panel === 'pages') {
    const header = node('div', 'panel-head');
    header.append(button('+ Page', addPage));
    target.append(header);
    const list = node('div', 'page-list');
    doc.pages.forEach((entry, i) => list.append(pageCard(entry, i)));
    target.append(list);
    const controls = node('div', 'row');
    const previous = button('Move up', () => movePage(-1));
    const next = button('Move down', () => movePage(1));
    previous.disabled = doc.pages.indexOf(page()) === 0;
    next.disabled = doc.pages.indexOf(page()) === doc.pages.length - 1;
    const remove = button('Delete page', deletePage);
    remove.disabled = doc.pages.length < 2;
    controls.append(previous, next, remove);
    target.append(controls);
  } else if (panel === 'layers') {
    [...page().frames].reverse().forEach((item) => {
      const layer = button(frameLabel(item), () => { selected = item.id; render(); }, 'layer');
      layer.setAttribute('aria-pressed', String(selected === item.id));
      target.append(layer);
    });
    if (!page().frames.length) target.append(node('p', '', 'No frames on this page.'));
    if (selection()) drawFrameActions(target, selection());
  } else if (selection()) {
    const item = selection();
    const fields = node('div', 'fields');
    const add = (label, key, options) => fields.append(field(item, label, key, options));
    if (item.kind === 'text') {
      add('Text', 'text', { type: 'textarea' });
      add('Font Family', 'family', { values: fontFamilies });
      add('Font Size', 'size', { min: 6, max: 240 });
      add('Font Weight', 'weight', { values: ['400', '700'] });
      add('Alignment', 'align', { values: textAlignments });
    }
    if (item.kind === 'table') {
      add('Cell Text Size', 'size', { min: 6, max: 48 });
      target.append(button('Edit Cells…', () => editTable(item)));
    }
    if (item.kind === 'image') add('Fitting', 'fit', { values: ['cover', 'contain', 'fill'] });
    else add(item.kind === 'text' ? 'Text Color' : 'Fill', 'color', { type: 'color' });
    for (const [key, { label, limits }] of Object.entries(geometry)) {
      add(label, key, { limits: () => limits(item) });
    }
    target.append(fields);
    drawFrameActions(target, item);
  } else {
    drawDocumentProperties(target);
  }
  constrainPanel();
}
function goToPage(index) {
  const entry = doc.pages[index];
  if (!entry) return;
  activePage = entry.id;
  selected = null;
  render();
  revealActivePage();
}
function setFacingPages(facing) {
  zoom = null;
  fitSinglePage = false;
  change(() => { doc.facingPages = facing; });
}
function addPage() {
  change(() => {
    const entry = { id: id(), frames: [] };
    doc.pages.splice(doc.pages.indexOf(page()) + 1, 0, entry);
    activePage = entry.id;
    selected = null;
  });
}
function deletePage() {
  if (doc.pages.length < 2) return;
  change(() => {
    const index = pageIndex();
    doc.pages.splice(index, 1);
    activePage = doc.pages[Math.min(index, doc.pages.length - 1)].id;
    selected = null;
  });
}
function movePage(offset) {
  change(() => {
    const index = doc.pages.indexOf(page());
    const [entry] = doc.pages.splice(index, 1);
    doc.pages.splice(index + offset, 0, entry);
  });
}
function field(item, label, key, options) {
  const wrap = node('label', 'field', label);
  const input = node(options.values ? 'select' : options.type === 'textarea' ? 'textarea' : 'input');
  if (options.values) {
    options.values.forEach((value) => {
      const option = node('option', '', value);
      option.value = value;
      input.append(option);
    });
  } else if (options.type === 'textarea') {
    wrap.classList.add('full');
  } else {
    input.type = options.type || 'number';
    const syncLimits = () => {
      const { min, max } = options.limits?.() ?? options;
      if (min === undefined) return;
      input.min = min;
      input.max = max;
    };
    syncLimits();
    input.onfocus = syncLimits;
  }
  input.value = item[key];
  input.setAttribute('aria-label', label);
  input.dataset.inspectorKey = key;
  input.onchange = () => commitField(input, item, key, options.limits?.() ?? options);
  wrap.append(input);
  return wrap;
}
function commitField(input, item, key, { min, max }) {
  const value = min === undefined ? input.value : clamp(input.valueAsNumber, min, max);
  if (!(typeof value === 'number' && !Number.isFinite(value)) && value !== item[key]) {
    const previous = snapshot();
    item[key] = value;
    record(previous, () => {
      if (Object.hasOwn(geometry, key)) {
        const element = $('sheet').querySelector('[data-frame="' + CSS.escape(item.id) + '"]');
        if (element) applyGeometry(element, item);
        if (panel === 'pages') drawPanel();
      } else {
        drawSheet();
      }
      updateHistory();
      syncFrameControls();
      drawPageDock();
      const inspector = $('panel').querySelector('[data-inspector-key="' + key + '"]');
      if (inspector && inspector !== input) inspector.value = value;
    });
  }
  input.value = item[key];
}
const frameInputs = [...document.querySelectorAll('[data-frame-key]')];
const typography = [
  { input: $('bar-font'), key: 'family', values: fontFamilies },
  { input: $('bar-weight'), key: 'weight' },
  { input: $('bar-size'), key: 'size', limits: { min: 6, max: 240 } },
  { input: $('bar-alignment'), key: 'align', values: textAlignments },
];
for (const { input, key, values, limits } of typography) {
  if (values) input.append(...values.map((value) => new Option(value, value)));
  input.onchange = () => {
    const item = selection();
    if (item?.kind === 'text') commitField(input, item, key, limits ?? {});
  };
  input.onkeydown = (event) => {
    if (input.type === 'number' && event.key === 'Enter') input.blur();
  };
}
function syncFrameControls(item = selection()) {
  for (const input of frameInputs) {
    const key = input.dataset.frameKey;
    input.disabled = !item;
    if (item && input === document.activeElement) continue;
    input.value = item?.[key] ?? '';
    if (item) {
      const { min, max } = geometry[key].limits(item);
      input.min = min;
      input.max = max;
    }
  }
  for (const { input, key } of typography) {
    input.disabled = item?.kind !== 'text';
    if (input.disabled || input !== document.activeElement) input.value = input.disabled ? '' : item[key];
  }
}
for (const input of frameInputs) {
  input.onchange = () => {
    const item = selection();
    const key = input.dataset.frameKey;
    if (item) commitField(input, item, key, geometry[key].limits(item));
  };
  input.onkeydown = (event) => {
    if (event.key === 'Enter') input.blur();
  };
}
function canMoveFrame(item, offset) {
  const frames = page().frames;
  const index = frames.indexOf(item);
  return index !== -1 && index + offset >= 0 && index + offset < frames.length;
}
function moveFrame(item, offset) {
  if (!canMoveFrame(item, offset)) return;
  change(() => {
    const frames = page().frames;
    const index = frames.indexOf(item);
    frames.splice(index, 1);
    frames.splice(index + offset, 0, item);
  });
}
function deleteFrame(item) {
  if (!item) return;
  change(() => {
    const frames = page().frames;
    frames.splice(frames.indexOf(item), 1);
    selected = null;
  });
}
function drawFrameActions(target, item) {
  const row = node('div', 'row');
  const forward = button('Bring Forward', () => moveFrame(item, 1));
  const backward = button('Send Backward', () => moveFrame(item, -1));
  forward.disabled = !canMoveFrame(item, 1);
  backward.disabled = !canMoveFrame(item, -1);
  row.append(forward, backward, button('Delete Frame', () => deleteFrame(item)));
  if (item.kind === 'image') row.append(button('Place…', () => requestImage({ pageId: activePage, frameId: item.id })));
  target.append(row);
}
function updateHistory() {
  $('undo').disabled = !undo.length;
  $('redo').disabled = !redo.length;
}
function render() {
  if (document.activeElement !== $('title')) $('title').value = doc.title;
  const currentPage = doc.pages.indexOf(page());
  $('page-label').textContent = 'Page ' + (currentPage + 1) + ' of ' + doc.pages.length;
  $('previous-page').disabled = currentPage === 0;
  $('next-page').disabled = currentPage === doc.pages.length - 1;
  const hint = tools[activeTool].hint;
  if ($('tool-hint').textContent !== hint) $('tool-hint').textContent = hint;
  $('control-tool').textContent = tools[activeTool].label;
  syncFrameControls();
  $('guides').setAttribute('aria-pressed', String(guides));
  document.querySelectorAll('[data-tool]').forEach((el) => el.setAttribute('aria-pressed', String(el.dataset.tool === activeTool)));
  updateHistory();
  drawSheet();
  drawPanel();
  drawPageDock();
  fitSheet();
}
function beginDrag(event, item, el, resize = false) {
  if (drag || activeTool !== 'select' || event.button !== 0 || !event.isPrimary) return;
  event.stopPropagation();
  event.preventDefault();
  if (frameInputs.includes(document.activeElement)) document.activeElement.blur();
  drag = {
    item, el, resize, scale, start: { ...item }, previous: snapshot(),
    startX: event.clientX, startY: event.clientY, pointer: event.pointerId, moved: false,
  };
  selected = item.id;
  const lastSelected = $('sheet').querySelector('.selected');
  if (lastSelected !== el) {
    lastSelected?.classList.remove('selected');
    lastSelected?.querySelector('.handle')?.remove();
  }
  el.classList.add('selected');
  syncFrameControls(item);
  el.setPointerCapture(event.pointerId);
}
$('sheet').onpointerdown = (event) => {
  if (activeTool !== 'select' || event.target !== $('sheet') || !event.isPrimary || event.button !== 0 || drag || !selected) return;
  selected = null;
  render();
};
$('sheet').onpointermove = (event) => {
  if (!drag || event.pointerId !== drag.pointer) return;
  const dx = event.clientX - drag.startX;
  const dy = event.clientY - drag.startY;
  if (!drag.moved && Math.hypot(dx, dy) < 4) return;
  drag.moved = true;
  const { item, start } = drag;
  const xDelta = Math.round(dx / drag.scale);
  const yDelta = Math.round(dy / drag.scale);
  if (drag.resize) {
    const horizontal = sizeLimits(start.x, width, Math.min(start.w, 12));
    const vertical = sizeLimits(start.y, height, Math.min(start.h, 12));
    item.w = clamp(start.w + xDelta, horizontal.min, horizontal.max);
    item.h = clamp(start.h + yDelta, vertical.min, vertical.max);
  } else {
    const horizontal = positionLimits(start.w, width);
    const vertical = positionLimits(start.h, height);
    item.x = clamp(start.x + xDelta, horizontal.min, horizontal.max);
    item.y = clamp(start.y + yDelta, vertical.min, vertical.max);
  }
  applyGeometry(drag.el, item);
  syncFrameControls(item);
};
$('sheet').onpointerup = (event) => {
  if (!drag || event.pointerId !== drag.pointer) return;
  const current = drag;
  drag = null;
  if (['x', 'y', 'w', 'h'].some((key) => current.item[key] !== current.start[key])) record(current.previous);
  else render();
};
function cancelDrag(event) {
  if (!drag || event.pointerId !== drag.pointer) return;
  Object.assign(drag.item, drag.start);
  drag = null;
  render();
}
$('sheet').onpointercancel = cancelDrag;
$('sheet').onlostpointercapture = cancelDrag;
$('sheet').onclick = (event) => {
  if (activeTool === 'select') return;
  if (activeTool === 'type') {
    if (event.target === $('sheet')) { selected = null; render(); }
    return;
  }
  const bounds = $('sheet').getBoundingClientRect();
  const x = clamp(Math.round((event.clientX - bounds.left) / scale), 0, width - 200);
  const y = clamp(Math.round((event.clientY - bounds.top) / scale), 0, height - 120);
  const item = activeTool === 'text'
    ? textFrame(x, y, 200, 85, 'New text', 24)
    : frame('rectangle', x, y, 150, 100, { color: '#bcbcbc' });
  addFrame(page(), item);
};
function addFrame(entry, item) {
  change(() => {
    entry.frames.push(item);
    if (activePage === entry.id) {
      selected = item.id;
      activeTool = 'select';
      panel = item.kind === 'text' || wideWorkspace.matches ? 'properties' : null;
    }
  });
}
function requestImage(placement) {
  imagePlacement = placement;
  $('image-file').value = '';
  $('image-file').click();
}
function placeImage() {
  requestImage({ pageId: activePage, x: (width - 200) / 2, y: (height - 120) / 2 });
}
$('image-file').onchange = async () => {
  const placement = imagePlacement;
  const file = $('image-file').files[0];
  if (!file || !placement) return;
  try {
    const photo = await createImageBitmap(file);
    const canvas = node('canvas');
    const factor = Math.min(1, 1400 / Math.max(photo.width, photo.height));
    canvas.width = Math.max(1, Math.round(photo.width * factor));
    canvas.height = Math.max(1, Math.round(photo.height * factor));
    canvas.getContext('2d').drawImage(photo, 0, 0, canvas.width, canvas.height);
    photo.close();
    const src = canvas.toDataURL('image/webp', 0.85);
    const destination = doc.pages.find((entry) => entry.id === placement.pageId);
    if (!destination) return;
    if (placement.frameId) {
      const item = destination.frames.find((entry) => entry.id === placement.frameId);
      if (item) change(() => { item.src = src; });
    } else {
      addFrame(destination, frame('image', placement.x, placement.y, 200, 120, { src, fit: 'cover' }));
    }
  } catch { announce('The selected image could not be opened.'); }
};
Object.entries(tools).forEach(([name, { label, group, hint }]) => {
  const control = button('', () => {
    if (name === 'image') {
      placeImage();
      return;
    }
    activeTool = name;
    render();
  }, 'tool');
  control.title = label + ' — ' + hint;
  control.setAttribute('aria-label', label);
  if (name !== 'image') control.dataset.tool = name;
  control.innerHTML = icon(name);
  $(group).append(control);
});
document.querySelectorAll('[data-panel]').forEach((el) => {
  el.insertAdjacentHTML('afterbegin', icon(el.dataset.panel));
  el.onclick = el.dataset.panel === 'pages' ? togglePages :
    () => showPanel(panel === el.dataset.panel ? null : el.dataset.panel);
});
function togglePages() {
  if (!wideWorkspace.matches) {
    showPanel(panel === 'pages' ? null : 'pages');
    return;
  }
  const dock = $('page-dock');
  dock.hidden = !dock.hidden;
  if (dock.hidden) document.querySelector('[data-panel="pages"]').focus();
  drawPageDock();
  fitSheet();
}
$('close-page-dock').onclick = togglePages;
$('add-dock-page').onclick = addPage;
$('delete-dock-page').onclick = deletePage;
wideWorkspace.addEventListener('change', () => {
  if (wideWorkspace.matches && panel === 'pages') {
    panel = 'properties';
    $('page-dock').hidden = false;
  }
  drawPanel();
  drawPageDock();
  fitSheet();
});
function showPanel(name) {
  panel = name;
  drawPanel();
  fitSheet();
}
$('close-panel').onclick = () => {
  const opener = document.querySelector('[data-panel="' + panel + '"]');
  showPanel(null);
  opener?.focus();
};

let panelDrag;
function setPanelFloating(floating) {
  const sidebar = $('sidebar');
  const control = $('dock-panel');
  sidebar.toggleAttribute('data-floating', floating);
  if (!floating) {
    sidebar.style.removeProperty('left');
    sidebar.style.removeProperty('top');
  }
  const label = floating ? 'Dock panel' : 'Float panel';
  control.setAttribute('aria-label', label);
  control.title = label;
  control.innerHTML = icon(floating ? 'dock' : 'undock');
}
$('dock-panel').onclick = () => {
  setPanelFloating(!$('sidebar').hasAttribute('data-floating'));
  fitSheet();
};
setPanelFloating(false);
function positionPanel(x, y) {
  const stage = $('workspace-stage');
  const sidebar = $('sidebar');
  const style = getComputedStyle(stage);
  const inset = parseFloat(style.getPropertyValue('--stage-inset'));
  const topInset = inset + parseFloat(style.getPropertyValue('--ruler-edge'));
  const rail = parseFloat(style.getPropertyValue('--rail-space'));
  sidebar.style.left = clamp(x, inset, Math.max(inset, stage.clientWidth - rail - sidebar.offsetWidth)) + 'px';
  sidebar.style.top = clamp(y, topInset, Math.max(topInset, stage.clientHeight - sidebar.offsetHeight - inset)) + 'px';
}
function constrainPanel() {
  const sidebar = $('sidebar');
  if (!sidebar.hidden && sidebar.style.left) positionPanel(sidebar.offsetLeft, sidebar.offsetTop);
}
const titlebar = $('panel-titlebar');
titlebar.onpointerdown = (event) => {
  if (!event.isPrimary || event.button !== 0 || event.target.closest('button')) return;
  const sidebar = $('sidebar');
  panelDrag = {
    pointer: event.pointerId,
    x: sidebar.offsetLeft - event.clientX, y: sidebar.offsetTop - event.clientY,
    startX: event.clientX, startY: event.clientY,
  };
  titlebar.setPointerCapture(event.pointerId);
};
titlebar.onpointermove = (event) => {
  if (event.pointerId !== panelDrag?.pointer) return;
  if (!$('sidebar').hasAttribute('data-floating')) {
    if (Math.hypot(event.clientX - panelDrag.startX, event.clientY - panelDrag.startY) < 4) return;
    setPanelFloating(true);
    fitSheet();
  }
  positionPanel(event.clientX + panelDrag.x, event.clientY + panelDrag.y);
};
titlebar.onlostpointercapture = () => { panelDrag = null; };

$('documents').onclick = () => {
  const buttons = Object.entries(library.documents).map(([documentId, entry]) =>
    button(entry.title + ' · ' + entry.pages.length + (entry.pages.length === 1 ? ' page' : ' pages'), () => openDocument(documentId)));
  $('saved-documents').replaceChildren(...buttons);
  $('document-list').showModal();
};
$('close-documents').onclick = () => $('document-list').close();
$('new-document').onclick = () => {
  const documentId = id();
  library.documents[documentId] = { title: 'Untitled', pages: [{ id: id(), frames: [] }] };
  openDocument(documentId);
  $('title').focus();
  $('title').select();
};
$('title').onchange = () => {
  const title = $('title').value.trim() || 'Untitled';
  if (title !== doc.title) change(() => { doc.title = title; });
  $('title').value = doc.title;
};
$('undo').innerHTML = icon('undo');
$('redo').innerHTML = icon('redo');
$('undo').onclick = () => restore(undo, redo);
$('redo').onclick = () => restore(redo, undo);
$('previous-page').onclick = () => goToPage(doc.pages.indexOf(page()) - 1);
$('next-page').onclick = () => goToPage(doc.pages.indexOf(page()) + 1);
$('fit').onclick = () => fitInWindow(false);
$('zoom-in').onclick = () => { zoom = clamp(scale * 1.25, 0.08, 2); fitSheet(); };
$('zoom-out').onclick = () => { zoom = clamp(scale / 1.25, 0.08, 2); fitSheet(); };
$('guides').onclick = () => { guides = !guides; render(); };
$('export').onclick = async () => {
  $('print-layout').replaceChildren(...doc.pages.map(drawPage));
  await Promise.allSettled([...$('print-layout').querySelectorAll('img')].map((img) => img.decode()));
  document.title = doc.title;
  if (window.ScrimbleAndroid) window.ScrimbleAndroid.printDocument(doc.title);
  else window.print();
};

const statusBar = $('status-bar');
const stage = $('workspace-stage');
function showByDefault(key) {
  try { return localStorage.getItem(key) !== 'hidden'; }
  catch { return true; }
}
function saveVisibility(key, visible) {
  try { localStorage.setItem(key, visible ? 'visible' : 'hidden'); }
  catch { /* Apply the preference for this session. */ }
}
statusBar.hidden = !showByDefault(statusBarKey);
stage.toggleAttribute('data-rulers', showByDefault(rulersKey));
function toggleStatusBar() {
  statusBar.hidden = !statusBar.hidden;
  saveVisibility(statusBarKey, !statusBar.hidden);
}
function toggleRulers() {
  const visible = stage.toggleAttribute('data-rulers');
  saveVisibility(rulersKey, visible);
  constrainPanel();
  fitSheet();
}

const commandDialog = $('command-dialog');
const commandForm = $('command-form');
const commandContent = $('command-content');
function openCommand(title, content, confirm, action) {
  $('command-heading').textContent = title;
  commandContent.replaceChildren(...content);
  $('cancel-command').hidden = !action;
  $('confirm-command').textContent = confirm;
  commandForm.onsubmit = (event) => {
    event.preventDefault();
    const data = Object.fromEntries(new FormData(commandForm));
    commandDialog.close();
    action?.(data);
  };
  commandDialog.showModal();
}
function commandField(name, label, value, attributes = {}) {
  const wrap = node('label', 'field', label);
  const { type, ...rest } = attributes;
  const control = node(type === 'textarea' ? 'textarea' : 'input');
  if (type && type !== 'textarea') control.type = type;
  Object.assign(control, { name, value, ...rest });
  wrap.append(control);
  return wrap;
}
$('cancel-command').onclick = () => commandDialog.close();

function saveDocument() {
  if (save()) announce('Document saved on this device.');
}
function saveDocumentCopy(openCopy) {
  openCommand(openCopy ? 'Save As' : 'Save a Copy', [
    commandField('title', 'Document title', doc.title.slice(0, 93) + ' copy', { required: true, maxLength: 100 }),
  ], 'Save', ({ title }) => {
    const documentId = id();
    library.documents[documentId] = { ...structuredClone(doc), title: title.trim() || 'Untitled' };
    if (openCopy) openDocument(documentId);
    else saveDocument();
  });
}
function documentInfo() {
  openCommand('File Info', [
    node('p', '', doc.title),
    node('p', '', doc.pages.length + (doc.pages.length === 1 ? ' page' : ' pages') + ' · ' + width + ' × ' + height + ' px'),
  ], 'Done');
}
function copyFrame() {
  const item = selection();
  if (!item) return;
  copiedFrame = structuredClone(item);
  announce('Frame copied.');
}
function cutFrame() {
  copyFrame();
  deleteFrame(selection());
}
function pasteFrame(source = copiedFrame, inPlace = false) {
  if (!source) return;
  const item = { ...structuredClone(source), id: id() };
  if (!inPlace) {
    const horizontal = positionLimits(item.w, width);
    const vertical = positionLimits(item.h, height);
    item.x = clamp(item.x + 12, horizontal.min, horizontal.max);
    item.y = clamp(item.y + 12, vertical.min, vertical.max);
  }
  addFrame(page(), item);
}
function deselect() {
  selected = null;
  render();
}
function findNext() {
  if (!lastFind?.query) return;
  const frames = doc.pages.flatMap((entry) => entry.frames.filter((item) => item.kind === 'text')
    .map((item) => ({ item, pageId: entry.id })));
  const start = Math.max(0, frames.findIndex(({ item }) => item.id === selected));
  const query = lastFind.query;
  for (let i = 0; frames.length && i <= frames.length; i++) {
    const { item, pageId } = frames[(start + i) % frames.length];
    const previous = i === 0 && item.id === lastFind.frameId ? lastFind.offset + query.length : 0;
    const offset = item.text.indexOf(query, previous);
    if (offset === -1) continue;
    lastFind = { query, frameId: item.id, offset };
    activePage = pageId;
    selected = item.id;
    panel = 'properties';
    render();
    const text = $('panel').querySelector('textarea');
    text.focus();
    text.setSelectionRange(offset, offset + query.length);
    return;
  }
  announce('No matching text.');
}
function findChange() {
  openCommand('Find/Change', [
    commandField('query', 'Find text', lastFind?.query ?? '', { required: true }),
    commandField('replacement', 'Change to', ''),
    commandField('replace', 'Replace all matches', 'yes', { type: 'checkbox' }),
  ], 'Apply', ({ query, replacement, replace }) => {
    lastFind = { query };
    if (!replace) {
      findNext();
      return;
    }
    const matches = doc.pages.flatMap((entry) => entry.frames
      .filter((item) => item.kind === 'text' && item.text.includes(query)));
    if (!matches.length) {
      announce('No matching text.');
      return;
    }
    change(() => {
      for (const item of matches) item.text = item.text.replaceAll(query, () => replacement);
    });
    announce('Text replaced in ' + matches.length + (matches.length === 1 ? ' frame.' : ' frames.'));
  });
}
function goToPageCommand() {
  openCommand('Go to Page', [
    commandField('number', 'Page number', doc.pages.indexOf(page()) + 1, { type: 'number', min: 1, max: doc.pages.length, required: true }),
  ], 'Go', ({ number }) => goToPage(Number(number) - 1));
}
function editPageGuides() {
  openCommand('Margins and Columns', [
    commandField('margin', 'Margin in pixels', doc.margin ?? 25, { type: 'number', min: 0, max: 250, required: true }),
    commandField('columns', 'Columns', doc.columns ?? 1, { type: 'number', min: 1, max: 12, required: true }),
  ], 'Apply', ({ margin, columns }) => {
    guides = true;
    change(() => {
      doc.margin = Number(margin);
      doc.columns = Number(columns);
    });
  });
}
function editProperty(key) {
  showPanel('properties');
  $('panel').querySelector('[data-inspector-key="' + key + '"]')?.focus();
}
function storyEditor() {
  const item = selection();
  openCommand('Story Editor', [commandField('text', 'Story text', item.text, { type: 'textarea' })],
    'Apply', ({ text }) => { if (text !== item.text) change(() => { item.text = text; }); });
}
function insertText(symbol) {
  const item = selection();
  change(() => { item.text += symbol; });
}

function tableFrame(x, y, w, h, cells) {
  return frame('table', x, y, w, h, { cells, size: 16, color: '#ffffff' });
}
function insertTable() {
  openCommand('Insert Table', [
    commandField('rows', 'Rows', 3, { type: 'number', min: 1, max: tableLimit.rows, required: true }),
    commandField('columns', 'Columns', 3, { type: 'number', min: 1, max: tableLimit.columns, required: true }),
  ], 'Insert', ({ rows, columns }) => {
    const cells = Array.from({ length: Number(rows) }, () => Array(Number(columns)).fill(''));
    addFrame(page(), tableFrame(50, 60, 300, Math.max(100, Number(rows) * 26), cells));
    editTable(selection());
  });
}
function editTable(item) {
  const fields = item.cells.flatMap((row, r) => row.map((value, c) =>
    commandField(r + '-' + c, 'Row ' + (r + 1) + ', column ' + (c + 1), value)));
  openCommand('Edit Cells', fields, 'Apply', (values) => {
    const cells = item.cells.map((row, r) => row.map((_, c) => values[r + '-' + c]));
    if (JSON.stringify(cells) !== JSON.stringify(item.cells)) change(() => { item.cells = cells; });
  });
}
function textToTable() {
  const item = selection();
  const values = item.text.split(/\r?\n/).map((line) => line.split('\t'));
  const columns = Math.max(...values.map((row) => row.length));
  if (values.length > tableLimit.rows || columns > tableLimit.columns) {
    announce('A table can have up to 12 rows and 8 columns.');
    return;
  }
  const cells = values.map((row) => Array.from({ length: columns }, (_, i) => row[i] ?? ''));
  replaceSelectedFrame(tableFrame(item.x, item.y, item.w, item.h, cells));
}
function tableToText() {
  const item = selection();
  const text = item.cells.map((row) => row.join('\t')).join('\n');
  replaceSelectedFrame(textFrame(item.x, item.y, item.w, item.h, text, item.size));
}
function replaceSelectedFrame(replacement) {
  change(() => {
    const frames = page().frames;
    const index = frames.indexOf(selection());
    frames[index] = replacement;
    selected = replacement.id;
    activeTool = 'select';
  });
}
function editTableAxis(rows, add) {
  const item = selection();
  change(() => {
    if (rows) {
      if (add) item.cells.push(Array(item.cells[0].length).fill(''));
      else item.cells.pop();
    } else {
      for (const row of item.cells) {
        if (add) row.push('');
        else row.pop();
      }
    }
  });
}

const shortcuts = [
  ['S', 'Save', saveDocument],
  ['Z', 'Undo', () => $('undo').click()],
  ['Shift+Z', 'Redo', () => $('redo').click()],
  ['X', 'Cut frame', cutFrame],
  ['C', 'Copy frame', copyFrame],
  ['V', 'Paste frame', () => pasteFrame()],
];
function showShortcuts() {
  openCommand('Keyboard Shortcuts', shortcuts.map(([key, label]) => node('p', '', 'Ctrl or ⌘ + ' + key + ' — ' + label)), 'Done');
}
function showHelp() {
  openCommand('Scrimble Help', [
    node('p', '', 'Use Layout to add or navigate pages. Select a frame to change its position and size.'),
    node('p', '', 'Use Type to edit text, Table to work with rows and columns, and Window to open panels.'),
    node('p', '', 'Use File → Export to open print options and save a PDF. Editable layouts are saved on this device.'),
  ], 'Done');
}

const click = (id) => () => $(id).click();
const menus = {
  file: () => [
    ['New Document', click('new-document')],
    ['Open Documents…', click('documents')],
    ['Save', saveDocument],
    ['Save As…', () => saveDocumentCopy(true)],
    ['Save a Copy…', () => saveDocumentCopy(false)],
    ['Place…', placeImage],
    ['File Info…', documentInfo],
    ['Export…', click('export')],
    ['Print…', click('export')],
  ],
  edit: () => [
    ['Undo', click('undo'), !undo.length],
    ['Redo', click('redo'), !redo.length],
    ['Cut', cutFrame, !selection()],
    ['Copy', copyFrame, !selection()],
    ['Paste', () => pasteFrame(), !copiedFrame],
    ['Paste in Place', () => pasteFrame(copiedFrame, true), !copiedFrame],
    ['Clear', () => deleteFrame(selection()), !selection()],
    ['Duplicate', () => pasteFrame(selection()), !selection()],
    ['Deselect All', deselect, !selection()],
    ['Find/Change…', findChange],
    ['Find Next', findNext, !lastFind?.query],
  ],
  layout: () => [
    ['Pages', togglePages],
    ['Add Page', addPage],
    ['Move Page Earlier', () => movePage(-1), pageIndex() === 0],
    ['Move Page Later', () => movePage(1), pageIndex() === doc.pages.length - 1],
    [doc.facingPages ? 'Single Pages' : 'Facing Pages', () => setFacingPages(!doc.facingPages)],
    ['Margins and Columns…', editPageGuides],
    ['Go to Page…', goToPageCommand],
    ['First Page', () => goToPage(0), $('previous-page').disabled],
    ['Previous Page', click('previous-page'), $('previous-page').disabled],
    ['Next Page', click('next-page'), $('next-page').disabled],
    ['Last Page', () => goToPage(doc.pages.length - 1), $('next-page').disabled],
    ['Previous Spread', () => goToPage(spreadStart() - 2), !doc.facingPages || spreadStart() < 2],
    ['Next Spread', () => goToPage(spreadStart() + 2), !doc.facingPages || spreadStart() + 2 >= doc.pages.length],
  ],
  type: () => [
    ['Font…', () => editProperty('family'), selection()?.kind !== 'text'],
    ['Character…', () => editProperty('size'), selection()?.kind !== 'text'],
    ['Paragraph…', () => editProperty('align'), selection()?.kind !== 'text'],
    ['Story Editor…', storyEditor, selection()?.kind !== 'text'],
    ['Insert Break Character', () => insertText('\n'), selection()?.kind !== 'text'],
    ['Insert Em Dash', () => insertText('—'), selection()?.kind !== 'text'],
    ['Insert Nonbreaking Space', () => insertText('\u00a0'), selection()?.kind !== 'text'],
  ],
  object: () => [
    ['Transform…', () => editProperty('x'), !selection()],
    ['Bring Forward', () => moveFrame(selection(), 1), !canMoveFrame(selection(), 1)],
    ['Send Backward', () => moveFrame(selection(), -1), !canMoveFrame(selection(), -1)],
    ['Fitting…', () => editProperty('fit'), selection()?.kind !== 'image'],
    ['Text Frame Options…', () => editProperty('w'), selection()?.kind !== 'text'],
    ['Delete Frame', () => deleteFrame(selection()), !selection()],
  ],
  table: () => {
    const item = selection();
    const cells = item?.cells;
    return [
      ['Insert Table…', insertTable],
      ['Convert Text to Table', textToTable, item?.kind !== 'text'],
      ['Convert Table to Text', tableToText, !cells],
      ['Edit Cells…', () => editTable(item), !cells],
      ['Insert Row', () => editTableAxis(true, true), !cells || cells.length >= tableLimit.rows],
      ['Insert Column', () => editTableAxis(false, true), !cells || cells[0].length >= tableLimit.columns],
      ['Delete Last Row', () => editTableAxis(true, false), !cells || cells.length < 2],
      ['Delete Last Column', () => editTableAxis(false, false), !cells || cells[0].length < 2],
      ['Table Options…', () => editProperty('size'), !cells],
    ];
  },
  view: () => [
    ['Fit Page in Window', () => fitInWindow(true)],
    ['Fit Spread in Window', () => fitInWindow(false), $('companion-page').hidden],
    ['Zoom In', click('zoom-in')],
    ['Zoom Out', click('zoom-out')],
    ['Actual Size', () => { zoom = 1; fitSheet(); }],
    [stage.hasAttribute('data-rulers') ? 'Hide Rulers' : 'Show Rulers', toggleRulers],
    [guides ? 'Hide Guides' : 'Show Guides', click('guides')],
    [statusBar.hidden ? 'Show Status Bar' : 'Hide Status Bar', toggleStatusBar],
  ],
  window: () => [
    ['Pages', togglePages],
    ['Layers', () => showPanel('layers')],
    ['Properties', () => showPanel('properties')],
    ['Color…', () => editProperty('color'), !selection() || selection().kind === 'image'],
    ['Close Panel', () => showPanel(null), !panel],
  ],
  help: () => [
    ['Scrimble Help', showHelp],
    ['Keyboard Shortcuts', showShortcuts],
  ],
};
const popup = $('menu-popup');
let menuTrigger;
function closeMenu(restoreFocus = false) {
  if (!menuTrigger) return;
  menuTrigger.setAttribute('aria-expanded', 'false');
  popup.hidden = true;
  const trigger = menuTrigger;
  menuTrigger = null;
  if (restoreFocus) trigger.focus();
}
function openMenu(trigger) {
  closeMenu();
  menuTrigger = trigger;
  trigger.setAttribute('aria-expanded', 'true');
  popup.setAttribute('aria-label', trigger.textContent);
  popup.replaceChildren(...menus[trigger.dataset.menu]().map(([label, action, disabled]) => {
    const command = button(label, () => { closeMenu(true); action(); }, '');
    command.disabled = Boolean(disabled);
    return command;
  }));
  popup.hidden = false;
  const bar = $('application-bar');
  const left = trigger.getBoundingClientRect().left - bar.getBoundingClientRect().left;
  popup.style.left = clamp(left, 4, bar.clientWidth - popup.offsetWidth - 4) + 'px';
  (popup.querySelector('button:enabled') ?? popup).focus();
}
popup.tabIndex = -1;
document.querySelectorAll('[data-menu]').forEach((trigger) => {
  trigger.onclick = () => menuTrigger === trigger ? closeMenu(true) : openMenu(trigger);
  trigger.onkeydown = (event) => {
    if (event.key !== 'ArrowDown') return;
    event.preventDefault();
    openMenu(trigger);
  };
});
popup.onkeydown = (event) => {
  if (event.key !== 'ArrowDown' && event.key !== 'ArrowUp') return;
  const commands = [...popup.querySelectorAll('button:enabled')];
  if (!commands.length) return;
  event.preventDefault();
  const offset = event.key === 'ArrowDown' ? 1 : -1;
  commands[(commands.indexOf(document.activeElement) + commands.length + offset) % commands.length].focus();
};
document.addEventListener('keydown', (event) => {
  if (event.key === 'Escape' && menuTrigger) {
    event.preventDefault();
    closeMenu(true);
    return;
  }
  if (!(event.ctrlKey || event.metaKey) || event.altKey ||
    event.target.closest?.('input, textarea, select, [contenteditable], dialog')) return;
  const command = (event.shiftKey ? 'Shift+' : '') + event.key.toUpperCase();
  const shortcut = shortcuts.find(([key]) => key === command);
  if (!shortcut) return;
  event.preventDefault();
  shortcut[2]();
});
document.addEventListener('pointerdown', (event) => {
  if (!event.target.closest('[data-menu], #menu-popup')) closeMenu();
});
document.addEventListener('focusin', (event) => {
  if (!event.target.closest('[data-menu], #menu-popup')) closeMenu();
});
window.addEventListener('resize', () => closeMenu());
$('pasteboard').addEventListener('scroll', scheduleRulers, { passive: true });
new ResizeObserver(constrainPanel).observe($('workspace-stage'));
new ResizeObserver(fitSheet).observe($('pasteboard'));
render();
