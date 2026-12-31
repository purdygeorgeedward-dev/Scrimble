#!/usr/bin/env python3
"""Static regression for Android menu registration; no Qt or emulator required."""
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
def read(path):
    return (ROOT / path).read_text()

def platform(source, android):
    # The audited menu functions use only this platform gate.
    pattern = r'#if defined\(Q_OS_ANDROID\)\n(.*?)(?:#else\n(.*?))?#endif'
    return re.sub(pattern, lambda m: m[1] if android else (m[2] or ''), source, flags=re.S)

def menu_graph(source, android):
    start = source.index('void ScribusMainWindow::initMenuBar()')
    end = source.index('void ScribusMainWindow::initStatusBar()', start)
    fragment = platform(source[start:end], android)
    fragment = re.sub(r'//[^\n]*', '', fragment)
    menus = defaultdict(list)
    top = []
    names = {}
    rx = re.compile(r'scrMenuMgr->(createMenu|addMenuItemString|moveMenuItemString|addMenuStringToMenuBar|setText)\(([^;]+)\);')
    for op, args in rx.findall(fragment):
        vals = re.findall(r'"([^"]+)"', args)
        if op == 'createMenu':
            menus[vals[0]]
        elif op == 'setText':
            names[vals[0]] = vals[1]
        elif op == 'addMenuItemString':
            menus[vals[1]].append(vals[0])
        elif op == 'addMenuStringToMenuBar':
            top.append(vals[0])
        else:
            entry, src, dst, *before = vals
            assert entry in menus[src], (entry, src)
            assert entry not in menus[dst], (entry, dst)
            menus[src].remove(entry)
            if before:
                menus[dst].insert(menus[dst].index(before[0]), entry)
            else:
                menus[dst].append(entry)
    def flatten(menu, ancestors=()):
        assert menu not in ancestors, ('cycle', menu)
        for entry in menus[menu]:
            if entry == 'SEPARATOR':
                continue
            if entry in menus:
                yield from flatten(entry, ancestors + (menu,))
            else:
                yield entry
    return top, menus, names, Counter(x for t in top for x in flatten(t))

def run(source, tools, actions):
    desktop, dm, _, da = menu_graph(source, False)
    mobile, mm, names, ma = menu_graph(source, True)
    assert desktop == ['File','Edit','Item','Insert','Page','ItemTable','Extras','View','Windows','Help']
    assert mobile == ['File','Edit','Page','Type','Item','ItemTable','View','Windows','Help']
    assert {k: names[k] for k in ('Page','Item','Windows')} == {'Page':'&Layout','Item':'&Object','Windows':'&Window'}
    assert ma == da, ('lost', da-ma, 'duplicated', ma-da)
    expected = {
        'Edit': ('filePreferences','itemDuplicate','itemMulDuplicate'),
        'FileExport': ('fileExportAsPDF',),
        'Type': ('toolsInsertTextFrame','TextFeatures','TextTransformation','TextLinking','InsertChar','InsertSpace','insertGlyph','itemConvertToOutlines','viewShowTextControls'),
        'Page': ('editMasterPages','extrasGenerateTableOfContents'),
        'ViewGrids': ('viewSnapToGrid','viewSnapToGuides','viewSnapToItems'),
        'ItemTable': ('toolsInsertTable',),
        'Item': ('Insert',),
        'Windows': ('Extras','WindowColor','WindowStyles'),
        'WindowColor': ('editColorsAndFills','editReplaceColors'),
        'WindowStyles': ('editStyles',),
    }
    for menu, entries in expected.items():
        for entry in entries:
            assert entry in mm[menu], (menu, entry)
    assert mm['ItemTable'][0] == 'toolsInsertTable'
    assert mm['Type'][0] == 'toolsInsertTextFrame'
    assert mm['FileExport'][0] == 'fileExportAsPDF'
    # Every existing Android rail action stays available, without duplication.
    match = re.search(r'const char\* toolOrder\[\] = \{(.*?)\};', tools, re.S)
    rail = re.findall(r'"(tools[^"]+)"', match[1])
    assert len(rail) == len(set(rail)) == 23
    assert rail[:3] == ['toolsSelect','toolsEditContents','toolsInsertTextFrame']
    assert rail[rail.index('toolsZoom')-1] == 'toolsPan'
    for key in rail:
        assert f'["{key}"]' in actions or f'("{key}"' in actions, key
    print(f'Android: {len(mobile)} top-level menus; {sum(ma.values())} static action registrations preserved; {len(rail)} rail actions preserved.')
    print('Desktop order unchanged; all legacy native actions reachable.')
    return ma, da

if __name__ == '__main__':
    if len(sys.argv) == 4:
        source, tools, actions = (Path(p).read_text() for p in sys.argv[1:])
    else:
        source, tools, actions = (read(p) for p in ('scribus/scribus.cpp','scribus/ui/modetoolbar.cpp','scribus/actionmanager.cpp'))
    run(source, tools, actions)
