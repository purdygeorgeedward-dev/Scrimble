const $ = (id) => document.getElementById(id);
const width = 600;
const height = 800;
const icons = {
  select: '<path fill="currentColor" stroke="none" d="M5 2.5v17l4.6-4 3.1 6 2.5-1.2-3-5.8 6.2-.6z"/>',
  type: '<path d="M5 7V4h14v3M12 4v16m-4.5 0h9"/>',
  text: '<path d="M3.5 4.5h17v15h-17z"/><path d="M8 10V8h8v2m-4-2v8m-2.5 0h5"/>',
  image: '<path d="M3.5 4.5h17v15h-17zM3.5 4.5l17 15m0-15-17 15"/>',
  rectangle: '<path d="M3.5 4.5h17v15h-17z"/>',
  undo: '<path d="M9 5 4 10l5 5m-5-5h9a5 5 0 0 1 0 10h-3"/>',
  redo: '<path d="m15 5 5 5-5 5m5-5h-9a5 5 0 0 0 0 10h3"/>',
};
const tools = {
  select: {
    label: 'Selection Tool', caption: 'Select', group: 'editing-tools',
    hint: 'Drag a frame to move it. Pull its corner to resize.',
  },
  type: {
    label: 'Type Tool', caption: 'Type', group: 'editing-tools',
    hint: 'Tap a text frame to edit its text.',
  },
  text: {
    label: 'Text Frame', caption: 'Text Frame', group: 'frame-tools',
    hint: 'Tap the page to add a text frame.',
  },
  image: {
    label: 'Place Image', caption: 'Place Image', group: 'frame-tools',
    hint: 'Choose an image to place on the page.',
  },
  rectangle: {
    label: 'Rectangle Tool', caption: 'Rectangle', group: 'frame-tools',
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
  return { title: 'Fieldnotes', pages: [{ id: id(), frames: cover }, { id: id(), frames: [
    frame('rectangle', 0, 0, 600, 800, { color: '#f2eadb' }),
    textFrame(40, 35, 520, 30, 'F I E L D N O T E S   /   C O N T E N T S', 15, { weight: '700' }),
    textFrame(40, 90, 520, 95, 'The ascent', 69, { family: 'Georgia' }),
    textFrame(40, 210, 500, 130, 'Beyond the last trees, the landscape opens up. Follow the contours of the ridge and make time to stop and look back.', 29, { family: 'Georgia' }),
    frame('image', 40, 365, 520, 380, { src: 'assets/alpine.jpg', fit: 'cover' }),
  ] }] };
}
const storageKey = 'scrimble-library-v1';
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
let panel = 'pages';
let zoom = null;
let scale = 1;
let guides = false;
let drag;
let imagePlacement;
let statusTimer;
const undo = [];
const redo = [];
const page = () => doc.pages.find((entry) => entry.id === activePage);
const selection = () => page().frames.find((entry) => entry.id === selected);
const clamp = (number, min, max) => Math.min(max, Math.max(min, number));
function positionLimits(size, pageSize) {
  const visible = Math.min(size, 12);
  return { min: visible - size, max: pageSize - visible };
}
function sizeLimits(position, pageSize, minimum = 12) {
  return { min: minimum + Math.max(0, -position), max: pageSize };
}
function announce(message) {
  $('status').textContent = message;
  clearTimeout(statusTimer);
  statusTimer = setTimeout(() => { $('status').textContent = ''; }, 2700);
}
function save() {
  try { localStorage.setItem(storageKey, JSON.stringify(library)); }
  catch { announce('Device storage is full or unavailable. This layout is held in memory.'); }
}
function snapshot() { return { doc: structuredClone(doc), activePage, selected }; }
function record(previous) {
  undo.push(previous);
  if (undo.length > 20) undo.shift();
  redo.length = 0;
  save();
  render();
}
function openDocument(documentId) {
  library.active = documentId;
  doc = library.documents[documentId];
  activePage = doc.pages[0].id;
  selected = null;
  activeTool = 'select';
  panel = 'pages';
  zoom = null;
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
  } else {
    content.style.backgroundColor = item.color;
  }
  el.append(content);
  if (editable) {
    el.dataset.frame = item.id;
    el.onpointerdown = (event) => beginDrag(event, item, el);
    el.onclick = (event) => {
      if (activeTool !== 'type' || item.kind !== 'text') return;
      event.stopPropagation();
      selected = item.id;
      panel = 'properties';
      render();
      $('panel').querySelector('textarea')?.focus();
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
function fitSheet() {
  const board = $('pasteboard');
  const padding = parseFloat(getComputedStyle(board).paddingLeft) * 2;
  const fit = Math.min((board.clientWidth - padding) / width, (board.clientHeight - padding) / height, 1);
  scale = Math.max(0.08, zoom ?? fit);
  const holder = $('sheet-holder');
  holder.style.width = width * scale + 'px';
  holder.style.height = height * scale + 'px';
  $('sheet').style.transform = 'scale(' + scale + ')';
  $('sheet').style.setProperty('--inverse-scale', 1 / scale);
  $('fit').textContent = Math.round(scale * 100) + '%';
  $('fit').title = 'Fit Page in Window';
}
function drawSheet() {
  const sheet = $('sheet');
  sheet.dataset.toolMode = activeTool;
  sheet.replaceChildren(...page().frames.map((item) => renderFrame(item, true)));
  if (guides) sheet.append(node('div', 'guide'));
}
function drawPanel() {
  const target = $('panel');
  target.replaceChildren();
  if (!panel) return;
  const header = node('div', 'panel-head');
  header.append(node('h2', '', panel[0].toUpperCase() + panel.slice(1)));
  target.append(header);
  if (panel === 'pages') {
    header.append(button('+ Page', () => change(() => {
      const entry = { id: id(), frames: [] };
      doc.pages.splice(doc.pages.indexOf(page()) + 1, 0, entry);
      activePage = entry.id;
      selected = null;
    })));
    const list = node('div', 'page-list');
    doc.pages.forEach((entry, i) => {
      const card = button('Page ' + (i + 1), () => {
        activePage = entry.id;
        selected = null;
        render();
      }, 'page-card');
      card.setAttribute('aria-current', String(entry.id === activePage));
      const thumb = node('span', 'thumbnail');
      thumb.setAttribute('aria-hidden', 'true');
      thumb.append(drawPage(entry));
      card.prepend(thumb);
      list.append(card);
    });
    target.append(list);
    const controls = node('div', 'row');
    const previous = button('Move up', () => movePage(-1));
    const next = button('Move down', () => movePage(1));
    previous.disabled = doc.pages.indexOf(page()) === 0;
    next.disabled = doc.pages.indexOf(page()) === doc.pages.length - 1;
    const remove = button('Delete page', () => change(() => {
      const index = doc.pages.indexOf(page());
      doc.pages.splice(index, 1);
      activePage = doc.pages[Math.min(index, doc.pages.length - 1)].id;
      selected = null;
    }));
    remove.disabled = doc.pages.length < 2;
    controls.append(previous, next, remove);
    target.append(controls);
  } else if (panel === 'layers') {
    [...page().frames].reverse().forEach((item) => {
      const label = item.kind === 'text' ? item.text.slice(0, 45) || 'Text Frame' : item.kind === 'image' ? 'Image Frame' : 'Rectangle';
      const layer = button(label, () => { selected = item.id; render(); }, 'layer');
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
      add('Font Family', 'family', { values: ['sans-serif', 'Georgia', 'serif', 'monospace'] });
      add('Font Size', 'size', { min: 6, max: 240 });
      add('Font Weight', 'weight', { values: ['400', '700'] });
      add('Alignment', 'align', { values: ['left', 'center', 'right', 'justify'] });
    }
    if (item.kind === 'image') add('Fitting', 'fit', { values: ['cover', 'contain', 'fill'] });
    else add(item.kind === 'text' ? 'Text Color' : 'Fill', 'color', { type: 'color' });
    add('X', 'x', { limits: () => positionLimits(item.w, width) });
    add('Y', 'y', { limits: () => positionLimits(item.h, height) });
    add('Width', 'w', { limits: () => sizeLimits(item.x, width) });
    add('Height', 'h', { limits: () => sizeLimits(item.y, height) });
    target.append(fields);
    drawFrameActions(target, item);
  } else {
    target.append(node('p', '', 'Select a frame to edit its properties.'));
  }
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
  input.onchange = () => {
    const { min, max } = options.limits?.() ?? options;
    const value = min === undefined ? input.value : clamp(input.valueAsNumber, min, max);
    if (typeof value === 'number' && !Number.isFinite(value)) { input.value = item[key]; return; }
    if (value !== item[key]) {
      const previous = snapshot();
      item[key] = value;
      undo.push(previous);
      if (undo.length > 20) undo.shift();
      redo.length = 0;
      save();
      drawSheet();
      updateHistory();
    }
    input.value = item[key];
  };
  wrap.append(input);
  return wrap;
}
function drawFrameActions(target, item) {
  const row = node('div', 'row');
  const frames = page().frames;
  const move = (offset) => change(() => {
    const index = frames.indexOf(item);
    frames.splice(index, 1);
    frames.splice(index + offset, 0, item);
  });
  const forward = button('Bring Forward', () => move(1));
  const backward = button('Send Backward', () => move(-1));
  forward.disabled = frames.at(-1) === item;
  backward.disabled = frames[0] === item;
  row.append(forward, backward, button('Delete Frame', () => change(() => {
    frames.splice(frames.indexOf(item), 1);
    selected = null;
  })));
  if (item.kind === 'image') row.append(button('Place…', () => requestImage({ pageId: activePage, frameId: item.id })));
  target.append(row);
}
function updateHistory() {
  $('undo').disabled = !undo.length;
  $('redo').disabled = !redo.length;
}
function render() {
  if (document.activeElement !== $('title')) $('title').value = doc.title;
  $('page-label').textContent = 'Page ' + (doc.pages.indexOf(page()) + 1) + ' of ' + doc.pages.length;
  const hint = tools[activeTool].hint;
  $('tool-hint').textContent = hint;
  if ($('mobile-tool-hint').textContent !== hint) $('mobile-tool-hint').textContent = hint;
  $('guides').setAttribute('aria-pressed', String(guides));
  document.querySelectorAll('[data-tool]').forEach((el) => el.setAttribute('aria-pressed', String(el.dataset.tool === activeTool)));
  document.querySelectorAll('[data-panel]').forEach((el) => el.setAttribute('aria-pressed', String(el.dataset.panel === panel)));
  updateHistory();
  drawSheet();
  drawPanel();
  fitSheet();
}
function beginDrag(event, item, el, resize = false) {
  if (drag || activeTool !== 'select' || event.button !== 0 || !event.isPrimary) return;
  event.stopPropagation();
  event.preventDefault();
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
      panel = 'properties';
    }
  });
}
function requestImage(placement) {
  imagePlacement = placement;
  $('image-file').value = '';
  $('image-file').click();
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
Object.entries(tools).forEach(([name, { label, caption, group, hint }]) => {
  const control = button(caption, () => {
    if (name === 'image') {
      requestImage({ pageId: activePage, x: (width - 200) / 2, y: (height - 120) / 2 });
      return;
    }
    activeTool = name;
    render();
  }, 'tool');
  control.title = label + ' — ' + hint;
  control.setAttribute('aria-label', label);
  if (name !== 'image') control.dataset.tool = name;
  const glyph = node('span', 'tool-glyph');
  glyph.innerHTML = icon(name);
  control.replaceChildren(glyph, node('span', 'tool-caption', caption));
  $(group).append(control);
});
document.querySelectorAll('[data-panel]').forEach((el) => {
  el.onclick = () => { panel = panel === el.dataset.panel ? null : el.dataset.panel; render(); };
});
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
$('fit').onclick = () => { zoom = null; fitSheet(); };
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
new ResizeObserver(fitSheet).observe($('pasteboard'));
render();
