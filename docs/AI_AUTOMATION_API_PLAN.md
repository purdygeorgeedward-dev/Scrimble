# Scrimble AI automation API — implementation plan v0.1

**Proposed design only.** Audited baseline: commit 3533ceb3cc1e463d83ec73f9fffffc4586fe4afc (cumulative InDesign-style Android workspace candidate). No API server, AI provider integration or printing implementation is added by these documents.

## 1. Human editor first (mandatory)

Scrimble should be an excellent standalone desktop publishing editor before it becomes AI-operable. The command interface is a second way of operating the **same native editable document**, not a separate layout engine, screenshot automation, or replacement for the normal toolbox. A human must be able to use all underlying operations manually, offline, without any AI account. AI should help construct books, magazines, brochures, posters and templates, but must remain optional and disabled by default. Preserve familiar dark UI, menus, compact scrolling toolbox, collapsible controls, default Pan, pinch zoom and double-tap Fit to Page. Never overlay giant assistant panels over the document, steal editing focus or obstruct touch.

No AI implementation until these gates are demonstrated and the owner separately approves implementation. Compilation does not establish physical-device usability.

| Gate | Human-first acceptance |
|---|---|
| H0 | Signed cumulative APK installs/updates with intended signer; normal cold launch, force-stop/restart and recovery; no blank canvas or startup crash. |
| H1 | Actual phone portrait/landscape rotation, menus, tool selection/scroll, one/multiple toolbox columns, Pan, pinch, double-tap fit, collapsible panels and touch keyboard all work. |
| H2 | Create A4/Letter/custom document; change margins and guides, add/reorder pages, create and resize native text/image frames, place image, select/type/paste text, link frames, inspect overset. |
| H3 | Browse bundled fonts, select real family/style, test kerning, GPOS shaping, tracking, line leading, character and paragraph style inheritance, missing glyphs and permitted font embedding. |
| H4 | Save and reopen actual SLA; native undo/redo, links, image refs, styles and geometry survive; no loss of existing user data. |
| H5 | Manually preflight and produce actual PDF with correct physical page boxes, bleed, fonts and images. Verify page count and open result; test native print/export commands. Android physical print is a separate device test, not inferred from a PDF export. |
| H6 | Test ordinary multi-page publications on Galaxy A26 or equivalent ARM64 device; rotation, low-memory/resume, interrupt and recovery. Establish performance/RAM baseline. |
| H7 | Owner approves human usability; all known subfeature limitations recorded in dev logs. Re-run all H gates with API disabled and enabled before later integration ships. |

Never substitute artwork: use only owner-supplied or explicitly approved images; missing art is a flagged placeholder. Preserve authorized text and author intent. Never rewrite, delete, overwrite, send, publish or order prints without authority. The native editor remains offline even when AI is unavailable.

## 2. Existing engine and audited code map

Scrimble is a Scribus-based Qt/C++ application. Native layout is the source of truth. Desktop Python Scripter already exercises many native paths, but is not the cross-platform transport. In the exact baseline, scribus/plugins/CMakeLists.txt explicitly excludes Scripter1 from Android (NOT WIN32 AND NOT ANDROID); scribus/plugins/scriptplugin/CMakeLists.txt links Python3. Reuse its C++ command implementation as a reference, not arbitrary Python evaluation or a second document renderer. Android workflow .github/workflows/android-port.yml builds Qt ARM64, minimum API 28, stages data and verifies bundled fonts. Preserve package identity, working signing identity and release/build chain.

All paths in the following mapping start under scribus/. The names below were inspected in the exact baseline. They are **reference entrypoints**, not proof that every operation's complete Android human path works. Inspect implementation and reproduce validation, native undo, changed-state, layout, selection and redraw before exposing any symbol.

| Capability | Source reference in plugins/scriptplugin/ | Native model/entrypoint |
|---|---|---|
| New/open/save | cmddoc.cpp: scribus_newdocument, scribus_opendoc, scribus_savedoc | scribus.h/.cpp: ScribusMainWindow::doFileNew, loadDoc, slotFileSave; fileloader.h. Refactor modal path where needed, do not bypass save prompts. |
| Pages | cmdpage.cpp: scribus_newpage, scribus_deletepage, scribus_setcurrentpagesize | ScribusDoc::addPage, deletePage; ScPage; follow native main-window workflows for updating page lists. |
| Margins/bleed/guides | cmddoc.cpp and cmdpage.cpp: get/set bleeds/margins, horizontal/vertical/column/row guides | scribusdoc.h, scpage.h (GuideManagerCore guides); native page reform/layout functions. |
| Master pages | cmddoc.cpp: scribus_createmasterpage, scribus_applymasterpage | ScribusDoc::addMasterPage, applyMasterPage, setMasterPageMode; MasterPages/MasterItems are distinct from DocPages/DocItems. |
| Frames/shapes/tables | cmdobj.cpp: scribus_createtext, scribus_createimage, scribus_createrect, scribus_createtable | ScribusDoc::itemAdd, PageItem and typed subclasses. |
| Geometry | cmdmani.cpp: scribus_moveobjectabs, scribus_sizeobject, scribus_setrotation, grouping | ScribusDoc::moveItem, sizeItem, rotateItem, itemSelection_GroupObjects, itemSelection_UnGroupObjects. Native stacking/alignment operations to inspect before exposure. |
| Stories | cmdtext.cpp: scribus_settext, scribus_inserttext, scribus_deletetext | PageItem_TextFrame, text/storytext.h: StoryText::insertChars, setCharStyle, applyStyle. Follow full undo-aware native editing path (bare mutation is insufficient). |
| Story links/overset | cmdtext.cpp: scribus_linktextframes, scribus_unlinktextframes, scribus_layouttextchain, scribus_istextoverflowing | PageItem::link, unlink; native text-frame layout. |
| Typography | cmdtext.cpp: scribus_setfont, scribus_settracking, scribus_setfontfeatures, scribus_setlinespacing, scribus_setcolumns | scfonts.h; ScribusDoc::itemSelection_SetFont, itemSelection_SetFontSize, itemSelection_SetTracking, itemSelection_SetLineSpacing; explicit engine unit conversions. |
| Styles | cmdstyle.cpp: scribus_createparagraphstyle, scribus_createcharstyle; cmdobj.cpp: scribus_setparagraphstyle, scribus_setcharstyle | ScribusDoc::redefineStyles, redefineCharStyles, itemSelection_SetNamedParagraphStyle and itemSelection_SetNamedCharStyle; StyleSet inheritance. |
| Place/crop picture | cmdmani.cpp: scribus_loadimage, scribus_setscaleimagetoframe, scribus_setimageoffset | ScribusDoc::loadPict, native image-frame scaling/offset and image resolution/profile handling. |
| Colors | cmdcolor.cpp: scribus_newcolorcmykfloat, scribus_newcolorrgbfloat, scribus_newcolorlab, spot functions | Native document swatches and color engine, itemSelection_SetFillColor, itemSelection_SetStrokeColor, profile operations. |
| Selection | cmdgetprop.cpp, cmdmani.cpp, cmdutil.cpp | selection.h, ScribusDoc::DocPages/DocItems, PageItem properties; explicit scoped selection. |
| Preflight | cmddoc.cpp: scribus_exportdocumentcheck | DocumentChecker::checkDocument(ScribusDoc*, profile), documentchecker.h. Transform native errors into structured issues. |
| PDF export | objpdffile.cpp: PDFfile_save | pdflib.h: PDFlib(ScribusDoc&, PDFOptions), doExport, errorMessage, exportAborted. Instantiate anew per export. Existing main window SaveAsPDF and fileExportAsPDF action. |
| Other export/print | Native UI | fileExportAsEPS and fileExportText actions; ScribusMainWindow::slotFilePrint, doPrint, doPrintPreview and SaveAsPDF in scribus.cpp. Actual Android device printing unverified; see section 8. |
| Undo | undomanager.h, undotransaction.h | UndoManager::beginTransaction, UndoTransaction::commit/cancel, ScribusDoc::changed/setModified and observed page/item updates. Crucial: cancel discards grouped undo states, **not actual rollback**. |

Native functions often depend on current mode/view/selection. Provide explicit object/page/document scope; restore UI state after operations and never assume an internal call is safe merely because Python Scripter can call it.

## 3. Proposed source tree and responsibilities

The following names are new planned modules, not files that already exist. Add an optional CMake source group (OFF by default until approved), wire through existing scribus/CMakeLists.txt, no change to the human editor's startup dependency chain.

| Proposed location under scribus/automation/ | Purpose |
|---|---|
| protocol/ | Versioned JSON schema, strict parser, typed command metadata; avoid arbitrary reflection. |
| commandregistry.{h,cpp} | Whitelisted operations, input/output validation, scope, risk, availability and native handler. |
| automationcontroller.{h,cpp} | Document-scoped context, sequential queue, revision and session lifecycle; explicit current-document selection. |
| documentfacade.{h,cpp} | Native Qt/C++ operations wrapping verified UI-equivalent behavior. |
| identityregistry.{h,cpp} | IDs for documents/pages/objects/layers/stories/styles; no raw pointers or user filenames. |
| snapshotbuilder.{h,cpp} | Bounded and redacted geometry/metadata/style/overflow snapshots; paginated reads. |
| transactionmanager.{h,cpp} | Preview, preconditions, approval, atomic commit, failure restoration, one native Undo entry. |
| permissionbroker.{h,cpp} | Session-bound consent, scope, revocation, file picker grants. |
| assetresolver.{h,cpp} | Granted asset capabilities, staged files, fingerprints; disallow remote arbitrary URLs. |
| auditjournal.{h,cpp} | Redacted private metadata; no manuscript contents or credentials. |
| commands/ | documents, pages, frames, stories, typography, styles, colors, layout, preflight, exports modules. |
| transport/ | Linux authenticated local IPC; Android in-process interface plus optional later native companion bridge. |
| ui/automationpanel.{h,cpp} | Optional collapsible review/progress/history; no default screen clutter. |

Outside engine: tools/scrimble-mcp/ (optional desktop adapter); docs/automation/ (schemas, examples, security, migration); tests/automation/ (native fixtures, parser, transaction, permissions, layout/print). Android package-source activity/JNI and storage architecture must be audited at implementation time. Do not embed Python or model runtime in default APK.

Flow: user asks → model host plans typed commands → validate capabilities and permissions → read snapshot → preview on separate document copy (or explicitly metadata-only) → approval → native commit → structured results and real canvas redraw → human review/save/export.

Queue mutations on existing Qt GUI thread via queued dispatch. Decode IPC off-thread, bounded requests, never block editor on network or use a deadlocking blocking connection. Serialize one writer/document; suspend mutations when human editing or modal interaction is in progress. Cancellation/document close must invalidate handles and queued work; honor current engine's thread-safety, particularly render/export. Don't introduce a new renderer.

## 4. API contract

The sibling automation/command-envelope.schema.json is an illustrative strict transport envelope, and automation/examples.json contains executable-contract examples for future tests. They are not live endpoints. A command-specific schema is mandatory before registry advertisement, generated/tested from one definition and independent of UI labels.

API version: major.minor. Reject incompatible major version and negotiate additions. request_id: client-generated opaque idempotency key, unique within authorized client and session; repeat identical request retrieves previous result; same ID with different request rejects. document_id: server-issued scoped handle; required for document calls. expected_revision: current monotonically increasing native doc edit revision; required for mutations. operation: explicit verb. args: strict per-command object. mode: inspect, preview, commit. A transport caller cannot self-authorize by setting mode=commit. Only a current, local user authorization bound to approved canonical plan hash, document/revision, principal, scope and expiry permits execution.

Responses: api_version, request_id, status, document_id, revision, result, warnings, optional error {code,message,details}. Use explicit status: ok, approval_required, conflict, denied, cancelled, error. Error codes INVALID_ARGUMENT, UNSUPPORTED, NOT_FOUND, DOCUMENT_CLOSED, STALE_REVISION, PERMISSION_DENIED, USER_APPROVAL_REQUIRED, LOCKED, CONSTRAINT_VIOLATION, TEXT_OVERFLOW, ASSET_MISSING, PRECHECK_FAILED, ROLLBACK_FAILED, BUSY, CANCELLED, RESOURCE_LIMIT, INTERNAL_ERROR. No arbitrary code execution, type reflection, arbitrary properties, local file paths, stack traces or secrets.

Geometry always points (72/in), page-relative origin upper-left, x right/y down, rotation clockwise with declared pivot. Adapter handles spread offsets and engine units, never pixels or inferred screen dimensions. Explicit units for line spacing, stroke width and font size. Page index zero-based, not durable ID. Range offsets use Unicode scalar indexes with checked conversion to native UTF-16/story delimiters; reject splits through grapheme clusters or use an explicit boundary-normalization policy. Preserve bidirectional text and paragraph/character styling. Color definitions explicitly identify model/profiles/spot status; channels normalized within defined ranges; opacity separate.

### 4.1 Operation catalog (future capabilities)

| Phase/domain | Operation names | Validation and semantics |
|---|---|---|
| P0 Discovery | capabilities.get, document.list_open, document.get_snapshot, page.inspect, frame.inspect, style.list, font.list, color.list | Only granted documents/resources; redact text/images unless separately granted; return paginated typed metadata, no hidden content. |
| P1 Document | document.create, document.open, document.save_copy, document.save, document.close | Explicit grants and native workflow; custom page size, trim/margins/bleed, facing spreads; overwrite or close unsaved document requires explicit authority. |
| P1/P2 Pages | page.insert, page.move, page.remove, page.set_geometry, guide.set, layer.list, layer.create, layer.set_properties | Stable IDs, native reorder, locked layers respected; deleting occupied pages is destructive. |
| P1 Frames | frame.create_text, frame.create_image, frame.create_shape, frame.set_geometry, frame.set_order, frame.set_properties, frame.group, frame.ungroup, frame.delete | Explicit page/layer/geometry/type; guard shapes, locks and group cycles; no generic native method invocation. |
| P1/P2 Text/story | story.inspect, story.replace_range, story.insert, story.link_frames, story.unlink_frames, story.layout, story.overset, frame.set_text_layout | Scope to story and revision; preserve formatting; no silent truncation; reject chain cycles or incompatible destination; native layout and overflow. |
| P2 Type/style | paragraph_style.define, character_style.define, style.apply, style.rename, style.inspect, type.set_features | Parent inheritance, real family/style, kerning/leading/tracking/alignment/language, widows/orphans if native support confirmed; never overwrite named style silently. |
| P1/P2 Images | asset.list_granted, frame.place_image, frame.set_image_fit, frame.set_image_crop, frame.relink_image, frame.image_status | Approved asset grants only; preserve bytes/aspect ratio; genuine crop/fit and effective DPI; missing assets flagged, no fabrication. |
| P2 Color | color.define, color.apply, color.inspect | Native RGB/CMYK/Lab/spot swatches, profile validation; no silent profile substitution. |
| P2/P3 Layout | master.create, master.apply, master.inspect, master.frame_create, layout.align, layout.distribute, layout.snap, layout.apply_template | Explicit master scope, native repeated objects, guides/grids; preview many affected pages. No fake template raster. |
| P3 Table/advanced | table.create, table.set_cell, table.resize, table.apply_style, document.section_set, toc.update, index.inspect | Only after manual feature proved; no cell-content loss, native page numbering/fields and styles. |
| P1/P2 Review/output | plan.prepare, plan.status, plan.discard, plan.commit, history.undo, history.redo, preflight.run, preview.render_page, export.pdf | Approval and revision checks; exports only to user-granted destination, no publishing. Render using native engine. |
| P3 Print | print.prepare only | Produce verified immutable PDF and allow native user-initiated print UI; no AI automatic print/spool, printer settings override or print payment. |

Each handler must return real IDs, state and errors. If not supported or proven, advertise unavailable; never return fake results. Begin with 256 KiB JSON limit, 100 rows/page, 5 MiB preview cap; tune empirically on phone, avoid uploading whole manuscripts to model. Separate plan-local symbolic IDs (e.g. local:frame1) from durable IDs; map them to actual created objects on commit.

## 5. Identity, revisions, atomicity and Undo

PageItem::uniqueNr in pageitem.h is an internal number for undo; itemName is user-editable. Neither is assumed durable across reopen/copy/import. Use opaque document/page/layer/item/story/style UUIDs. Audit native SLA metadata round-trip for upstream compatibility; until proven, session-only IDs invalidated on close/reopen. Persistent IDs may use validated native properties or a sidecar tied to exact document fingerprint and structural identity; ambiguous reattach is failure. Duplicate/import gets new IDs; rename preserves identity. Don't alter SLA format gratuitously.

Observe actual native edit events (changed/item/page observables and other paths as needed), coalesce per committed action, advance revision on all human and AI edits including undo/redo. Manual edits invalidate outstanding plans; inspect/replan rather than bypass revision.

Batch transaction:
1. Resolve IDs/asset grants, validate schema, lock state, constraints, expected revision, all command preconditions and symbolic references before touching document.
2. Produce a dry-run native copy or bounded metadata plan and label what was checked; show exact affected pages/objects/text changes/warnings; review in a collapsible UI.
3. Local approval is one-use, time-limited and bound to canonical operation hash, client, document, exact revision and scope. Reject stale or replayed handles; new plan needs new approval.
4. On GUI thread, acquire mutation guard, recheck revision/permissions, prevent reentrancy, preserve selection/mode and establish verified rollback/checkpoint strategy.
5. Use native UndoManager::beginTransaction only for operations with proper undo states, or verified inverse commands/checkpoint restoration preserving document identity and unrelated history. Native UndoTransaction::cancel alone does NOT restore data. If no safe rollback path, do not advertise atomic batch or operation yet.
6. Execute all, re-layout once, verify postconditions, commit one visible "AI: [label]" Undo entry, restore selection, redraw, mark changed and advance revision. Return actual mapped IDs and warnings.
7. Inject failures at each stage. On error, rollback completely, do not commit partial state. If restoration fails, stop automation, preserve checkpoint, offer owner recovery, never claim success.
8. Save/export and external effects are separate user-authorized jobs after document edit transaction. Native Undo doesn't reverse filesystem effects. Use safe private staging and verification; no silent original overwrite.

## 6. AI clients, PWW and MCP

Start with local command runner exercising native engine using deterministic fixtures, no AI network dependency. Add a small optional collapsible review panel, consent/stop/undo/history controls, no mandatory chat overlay.

PWW can later be an independent model host using verified native provider API tool-call support and users' own keys. Convert shared operation schemas to each provider's supported function/tool schema; translate validated proposals and structured results back. No assumption that website wrappers or cookie sessions accept custom tool calls/MCP. Don't inject provider site JS or scrape login tokens. Scrimble does not store model keys or need PWW; host may be a local model. Verify provider support with official current docs during implementation.

Optional MCP adapter for desktop: tools/list and tools/call expose only registry contract; read resources for granted doc snapshots/styles/preflight. Use a pinned standards-compliant SDK, negotiate protocol capabilities and version. MCP 2026-07-28 uses explicit per-request context/handles and server/discover; don't infer document/user from persistent transport connection. Start with stdio adapter + Scrimble local authenticated IPC; all calls still validated by permission broker. No arbitrary shell or file tools. Test independent MCP clients; no MCP integration claimed now.

Remote HTTP MCP is last phase, optional, separately authorized. If implemented, use negotiated Streamable HTTP standard, current auth requirements and TLS, token audience/expiry checks, origin validation, rate limits and revocation. No public IP or blanket device port listener. External cloud chat cannot simply reach a local handset; must design authorized connectivity and consent. No silent hosted relay.

## 7. Security, storage and privacy

Default disabled. User explicitly starts foreground session, grants a client document(s), scopes and expiry; can see/revoke current session, stop/refuse plans. Scopes: geometry/metadata read, separate manuscript text read, preview image read, reversible edit, granted assets, save copy/export, destructive edits/overwrite, external transfer (not initial). Minimal separate approvals for destructive actions and file transmission. Model output, document text, image metadata and tool results are untrusted and cannot authorize anything. Never include secrets or private paths in response.

Linux local IPC: QLocalServer Unix socket under private runtime dir, conservative permissions/OS peer check, paired per-session secret bound to approved client, protected storage, constant-time checking, expiry/replay protection. No wildcard LAN server. Bound JSON and message counts, timeout and concurrency; no shell or filesystem reflection.

Android: first bridge in-process, no exported service. Optional later PWW companion bridge via explicit bound service/JNI only after inspecting manifests/signing: default non-exported; if trusted matching signer, use appropriate signature permission and check UID/certificate; if distinct signer, design independent consent/pairing and privilege separation, do not weaken signing identity. Do not depend on background service. Use Storage Access Framework and ContentResolver streams with user-selected read/write URI permission, private staging for native path-only APIs, honor revocation/expiry and cloud document-provider failures. No arbitrary paths, URI traversal, symlink escape, unrestricted storage permissions or remote image fetch. Validate type/magic, image size and archive limits; audit importers and active content. Separate asset input grants and file export destination grants. Preserve approved original art bytes.

Privacy: expose geometry by default, content only when separately authorized; host explicitly shows provider/destination and what text/images leave device. API credentials stored in model host's OS-protected store; never in document, logs, JSON or native image resources. Audit private events only (time, operation, document/revision, duration, status, approval, redacted failure); user can inspect/clear. No telemetry or hidden cloud uploads. Safe recovery on suspend/restart; session invalidated, no automatic restart of work.

## 8. Publishing-quality export and printing

Existing native action names in baseline route to various Scribus export functions; actual Android printing on physical device is not established. Retain normal print/export workflows and prove manually before exposing prepare/export commands. Native PDF generation uses PDFlib and PDFOptions, not a screenshot or separate composition engine. Export immutable revision and selected native preset; verify page count, page boxes/bleed, readable PDF, eligible embedded fonts, images/effective DPI, profile and preflight warnings. Return output handle, bytes, SHA-256, selected pages and warnings. Never promise PDF/X or commercial-print conformance until independently validated against target preset. Screen and print presets separate; don't change global native defaults.

Android physical print proposal: user invokes Print, native engine produces a validated immutable PDF snapshot, Android PrintManager launches system dialog with a PrintDocumentAdapter. onLayout reports actual page dimensions/page count and reacts to changed printer settings without mutating SLA; distinguish original trim and requested scaling, show mismatch rather than silently cropping. onWrite respects requested PageRange, cancellation, bounded output and correct callbacks (generate or safely subset selected pages without rasterizing editable document), write to framework-supplied file descriptor. Close/delete private temporary PDF as lifecycle and recovery permits. No automatic printing, sending externally, or printer selection by AI; user reviews system print UI and picks settings. Native Qt PrintSupport can be used on platforms with working integration; verify Android-specific packaging/backend rather than assume desktop QPrintDialog works. Test actual printer or OS PDF output, page ranges, orientation, scaling, cancellation, errors and no regression to export. Linux native desktop print also verify.

## 9. DTP and end-to-end workflows

One-page brochure: create exact trim and bleed, native paragraph styles, image and text frames using granted art, explicit geometry, inspect native overset/effective image DPI; human corrects copy; preflight, approved export.
Book: facing pages, left/right master pages with folios, chapter sections, repeated margins, headline/body/caption paragraph styles and emphasis character styles, native linked story chains and page indexing, actual fonts/profile. Add pages, place supplied manuscript in authorized ranges, layout, inspect missing links/overflow and preview trim. Never truncate or rewrite without request. Magazine: verify spread coordinates, grid, alignment, actual crop and reading order. Native output editable and saves/reopens normally. Unavailable advanced style or print property must report unsupported rather than fake.

Example workflow with expected outcomes:
- discover available operations and approved document descriptor; no unapproved content exposed;
- preview batch with create page/frame and explicit symbolic IDs, text supplied by user; native preview, no state change;
- user accepts; commit at expected revision; response maps actual IDs; one Undo entry;
- manually modify native text and save; stale original plan fails conflict;
- undo/redo appropriate edits; run native preflight and export authorized PDF.

## 10. Milestones and verification gates

| Stage | Work | Required outcome |
|---|---|---|
| H0–H7 | Ordinary human editor stabilization | Owner-approved physical ARM64 editor and export, native Print path verified or honestly restricted. |
| P0 | Strict registry/parser, identity, read snapshots, local test runner | No doc/selection/history change on reads, ID lifecycle demonstrated, unsafe input rejected. |
| P1 | Smallest useful one-page workflow; document/page/frame/text/asset/preflight/PDF | Good manually produced and command-produced editable SLA equivalent; atomic rollback, Undo, save/reopen and PDF independently verified; mobile touch unaffected. |
| P2 | Styles/master pages/linked story/advanced typography/geometry/swatches | Two-page spread and 16-page book fixtures; overflow and missing asset/font detection; native Android/Linux parity. |
| P3 | Advanced tables/index/TOC/templates; proposed human print adapter | Existing manual paths proven; page-range print test and failure/cancel; output not automatically sent. |
| P4 | Optional PWW/other model host and MCP stdio | At least two clients discover/test same registry; malformed or denied calls don't mutate; no model credentials needed for regression tests. |
| P5 | Optional remote transport | Separate approval, threat model, auth/rate/replay/CSRF/SSRF/data-transfer tests. |

Test matrix:
- Unit: strict schema/unknown keys, invalid Unicode/range, finite dimensions/overflow, command limits, ID reuse/duplicate/reopen, stale revisions/idempotency, color/font policy, plan digest/scope and approval expiry.
- Integration: human-native vs API equivalent geometry/content/Undo; preserve selection; style inheritance/kerning/link chains/masters/layers; normal SLA opening.
- Fault injection: each batch operation and postcondition; exact restored state + unrelated undo history; stale revision after manual edit, document close/modals, cancellation/rotation/suspend and interrupted export.
- Security: spoofed client, forged approval, ungranted document enumeration, revoked SAF, path/symlink traversal, injection in manuscript/metadata, secret redaction, malformed assets/oversize requests, request replay/conflict, deny-without-mutation.
- Print/layout: verify page boxes, native font embedding and glyph counts, CMYK/spot, bleeds, assets/effective DPI, overflow/preflight, actual readable PDF using independent parser; compare desktop/mobile. Printing test system dialog, selected pages, actual output, cancel and no unsolicited spool.
- Mobile and Linux: native tests, Android ARM64 signed upgrade on actual phone, menu/toolbar/keyboard/pan/pinch/rotation, save/open/share picker, offline and API feature OFF/ON test; Linux arm64/x86_64 GUI and local IPC. Benchmark responsive UI, memory/snapshot/time limits; don't claim speculative performance.
- CI and development: optional feature build OFF and ON; parser fuzz/sanitizers where appropriate, deterministic fixture tests, actual APK verification and exact signer/source/artifact checksum. Record dev logs, changes, limitations and prove every gate. Do not launch/release unless separately authorized, and avoid unreviewed dependency/asset/license changes. Cross-platform API semantics one source of truth.

## 11. Primary references (reviewed 2026-12-31)

Repository exact source:
- https://github.com/purdygeorgeedward-dev/Scrimble/tree/3533ceb3cc1e463d83ec73f9fffffc4586fe4afc
- https://github.com/purdygeorgeedward-dev/Scrimble/blob/3533ceb3cc1e463d83ec73f9fffffc4586fe4afc/scribus/plugins/CMakeLists.txt
- https://github.com/purdygeorgeedward-dev/Scrimble/tree/3533ceb3cc1e463d83ec73f9fffffc4586fe4afc/scribus/plugins/scriptplugin
- https://github.com/purdygeorgeedward-dev/Scrimble/blob/3533ceb3cc1e463d83ec73f9fffffc4586fe4afc/scribus/undomanager.h
- https://github.com/purdygeorgeedward-dev/Scrimble/blob/3533ceb3cc1e463d83ec73f9fffffc4586fe4afc/scribus/pdflib.h
- https://github.com/scribusproject/scribus

Protocol and platform:
- https://modelcontextprotocol.io/specification/2026-07-28 (protocol)
- https://modelcontextprotocol.io/specification/2026-07-28/server/tools (tools)
- https://modelcontextprotocol.io/specification/2026-07-28/server/resources (resources)
- https://modelcontextprotocol.io/specification/2026-07-28/basic/authorization (authorization)
- https://modelcontextprotocol.io/docs/2026-07-28/tutorials/security/security_best_practices (security)
- https://doc.qt.io/qt-6.8/threads-qobject.html (Qt threading)
- https://doc.qt.io/qt-6/qlocalserver.html (local IPC)
- https://doc.qt.io/qt-6/qtprintsupport-index.html (Qt printing)
- https://developer.android.com/training/data-storage/shared/documents-files (SAF)
- https://developer.android.com/training/printing/custom-docs (printing)
- https://developer.android.com/reference/android/print/PrintDocumentAdapter (print lifecycle)
- https://developer.android.com/guide/components/bound-services (bound services)
- https://developer.android.com/guide/topics/manifest/service-element (manifest permissions/exposure)

No code, graphics, signing, package identity, workflow or release changes are authorized by this plan. Document and verify all subsequent implementation changes against these gates.
