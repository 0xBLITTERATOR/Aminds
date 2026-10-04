# R0524 — specification: the input port's host and machine halves, the observation check (against ADR-0068 Amendment A1, PROPOSED)

**Model in force for this step: Sonnet.** Gate 1, **Revision 2 of 2026-10-04**, tree `9f23ae84`.

The authority is Manifest v2.1 §17.3, then ADR-0068 with Amendment A1 (`docs/adr_0068_a1.md`; **this file is a specification against A1 and takes effect only if Francesco ratifies it**), then this file (Manifest §11.1). It fixes names, places, texts and tests so that Gate 3 implements one reading. A clause here that disagrees with A1 is a defect of this file. Line references are to the tree above; `src/hal/am_input_port.c` is unchanged since `96a8c61b` (sha256 `c58adf93e8ea142cbd039d5c7d93b076ccaa21a9c820e8223e17b112f3d31552`, git blob `bff6b7193b934d7b3326b5fda0b5d005684522a4`).

**Reference implementation.** `docs/gate0_scratch/am_input_port_take.patch` is the Gate 0 scratch implementation of §2–§3. It applies cleanly to the file above and the result compiles under `-Wall -Wextra -Werror` (re-verified at Gate 1). It is evidence for the *semantics*; Gate 3 writes the code with the differences §2 and §3 state (named stage constants, comments) and T1 (§7) then proves the result equal to HEAD's port.

**Not in this release** (Smallest Correct Change, Manifest §6.5): the refusal rule, the capacity (4,096), the type-ahead; the exporter; `kbd_input.c`, `main.c`, `guest.c` and the bridge as code (the check reads them; none is edited); `src/machine/`; any physical sub-struct or translation-unit split (R-IC-PORTCORE); disk I/O (R0525); the status line's `refused` read (`main.c:2091`, R0528).

## 1. The ownership table (`include/aminds/am_input_port.h:86-100`)

Every member has exactly one tag, `[host]` or `[machine]`, as the first bracketed lower-case word of the comment on its declaration line (a tag covers every declarator on that line). **Wiring is not a tag**: it is a class of *functions* (§6, R4) that write machine-owned members before the run. Members, types and order are unchanged; only comments change.

| member | tag | written by (after) | read by (after) |
|---|---|---|---|
| `kbd` | machine | wiring: `am_input_port_init` (`am_input_port.c:30`) | the boundary (`:222`, `:285`, `:290`), `port_key` (`:171-172`), `port_reset` (`:186-187`) |
| `ptr` | machine | wiring: `am_input_port_init` (`:31`), `kbd_input_bind_pointing` (`kbd_input.c:120`) | the boundary (`:225-226`), `port_pointing` (`:196`, `:200`) |
| `q[]` | host | `port_enqueue` (`:50`) | `port_take` (was the boundary, `:234`) |
| `tail` | host | `port_enqueue` (`:51`) | `port_enqueue` only |
| `head` | host | `port_take` (was the boundary, `:235`) | `port_take` only |
| `count` | host | `port_enqueue` `++` (`:52`); `port_take` `--` (was the boundary, `:236`) | `port_closed` (`:37`); `port_take` (was the boundary, `:232`) |
| `refused` | host | `port_refuse` (`:44`) | outside the TU: the status line (`main.c:2091`), the test suites |
| `recovering` | host | `port_refuse` (`:45`) sets; `port_take` clears (was the boundary, `:257`) | `port_closed` (`:37`); `port_take` (was `:256`) |
| `down[16]` | host | push (`:73` set, `:88` clear); `port_take` clears (was `:261`) | `port_take` (was `:259`) |
| `refused_make[16]` | host | push (`:69`, `:74`, `:80`, `:94`) | push (`:77`) |
| `reset_pending` | host | `am_input_port_push_reset` (`:121`); `port_take` clears (was `:277`) | `port_take` (was `:276`) |
| `dev_pending[2]` | host | `am_input_port_push_pointing` (`:142`); `port_take` clears (was `:272`) | `port_take` (was `:270-271`) |
| `observer`, `observer_ctx` | machine | wiring: `kbd_input_init` (`kbd_input.c:101`) | `port_key` (`:178-179`) |
| `on_machine_reset`, `reset_ctx` | machine | wiring: `main.c:1969-1970` | the boundary (`:287-288`) |
| `record`, `record_ctx` | machine | wiring: `kbd_input_bind_record` (`kbd_input.c:161-162`) | `port_record` (`:159`, `:164`) |

Ten host members, eight machine members. `am_input_port_init`'s `memset` (`:29`) clears all of them once at wiring. After the split no host-owned word has a writer outside the host group, no machine-owned member a writer outside wiring, and the machine group names no host-owned member. The new member declarations in the header, with their tags (existing comment text kept after the tag):

```
typedef struct am_input_port {
    am_kbd_model_t      *kbd;                /* [machine] the keyboard model (set at wiring) */
    am_pointing_model_t *ptr;                /* [machine] the pointing model (set at wiring) */
    am_input_ev_t        q[AM_INPUT_PORT_CAP];                       /* [host] the queue */
    uint32_t             head, tail, count;  /* [host] head: taken by port_take; tail: pushed; count: queued */
    uint32_t             refused;            /* [host] events refused, ever */
    uint8_t              recovering;         /* [host] a refusal happened; the queue is closed */
    uint8_t              down[16];           /* [host] raw codes whose MAKE was accepted, BREAK not */
    uint8_t              refused_make[16];   /* [host] raw codes whose MAKE was refused */
    uint8_t              reset_pending;      /* [host] a RESET was refused */
    uint8_t              dev_pending[2];     /* [host] refused DEV_STATUS per device (arg bit 1): 0 none, else arg + 1 */
    void (*observer)(void *ctx, am_kbd_event_t ev);   void *observer_ctx;   /* [machine] */
    void (*on_machine_reset)(void *ctx);               void *reset_ctx;      /* [machine] */
    void (*record)(void *ctx, const am_input_record_t *r); void *record_ctx;   /* [machine] R0522 (ADR-0070 D3) */
} am_input_port_t;
```

`sizeof (am_input_port_t)` and every member offset are unchanged (comments only).

## 2. The hand-off, `port_take` (`src/hal/am_input_port.c`)

**Place.** In the host group's text, after `am_input_port_push_pointing` (`:130-150`) and before `port_record`'s comment (`:152`), as the patch places it.

**Types.**

```c
typedef enum {
    TAKE_START,      /* nothing taken yet: fix the queue's length */
    TAKE_QUEUE,      /* the queue's events, then the end-of-queue test */
    TAKE_DOWN,       /* the BREAK scan over `down`, codes ascending */
    TAKE_BTN,        /* pointing BTN 0 */
    TAKE_SW,         /* pointing SW 0 */
    TAKE_DEV,        /* the remembered DEV_STATUS, device 0 then 1 */
    TAKE_RESET,      /* RESET, if one was refused */
    TAKE_DONE        /* exhausted: every later call is false */
} port_take_stage_t;

typedef struct {     /* the machine half's: on the boundary's stack, zeroed at entry */
    uint32_t n;      /* queued events left to take (fixed at TAKE_START) */
    uint8_t  stage;  /* a port_take_stage_t */
    uint8_t  code;   /* the BREAK scan's next raw code */
    uint8_t  dev;    /* the DEV_STATUS scan's next device */
} port_cursor_t;
```

The stage values, in this order, are the patch's `0u`…`7u` (No Magic: named, not bare). `TAKE_START` must be 0 so that `memset(&cur, 0, sizeof cur)` is the initial state.

**Signature.** `static bool port_take(am_input_port_t *port, port_cursor_t *cur, am_input_ev_t *out)`.

**Contract.**

- `*out` is zeroed on entry to every call; it is meaningful only when true is returned. On true, `out->kind` is `AM_INPUT_EV_KEY`, `AM_INPUT_EV_RESET` or `AM_INPUT_EV_POINTING` with the event's fields.
- The function reads and writes only host-owned members of `*port`, `*cur` and `*out`; it names no machine-owned member, calls no model entry point, no callback, no `port_record`/`port_key`/`port_reset`/`port_pointing`, and nothing of `am_machine_*` (R1, R4).
- Each state change of a host-owned word that an event reflects is made **before** the call returns that event: the head advanced and `count` decremented before a queue event is returned; the `down` bit, the `dev_pending[d]` word and `reset_pending` cleared before their events are returned.
- Idempotent at the end: once `stage == TAKE_DONE`, a call returns false and changes nothing but zeroing `*out`.

**Order** (the only order; D3/D4's):

| stage | action |
|---|---|
| `TAKE_START` | `cur->n = port->count; cur->stage = TAKE_QUEUE;` and fall into `TAKE_QUEUE` in the same call. |
| `TAKE_QUEUE` | if `cur->n > 0`: `*out = port->q[port->head]; port->head = (port->head + 1u) % AM_INPUT_PORT_CAP; port->count--; cur->n--;` return true. Else, if `!port->recovering`: `cur->stage = TAKE_DONE`, return false. Else: `port->recovering = 0u;` — the **first statement after the exhaustion test, before any recovery event is returned** — `cur->stage = TAKE_DOWN; cur->code = 0u;` and fall through. |
| `TAKE_DOWN` | while `cur->code < 128u`: `code = cur->code++`; if `bit_get(port->down, code)`: `bit_clr(port->down, code)`; yield `{AM_INPUT_EV_KEY, key {AM_KBD_EV_BREAK, code}}`, return true. At 128: `TAKE_BTN`. |
| `TAKE_BTN` | `cur->stage = TAKE_SW`; yield `{AM_INPUT_EV_POINTING, ptr {AM_PTR_EV_BTN, 0}}`; true. |
| `TAKE_SW` | `cur->stage = TAKE_DEV; cur->dev = 0u;` yield `{AM_INPUT_EV_POINTING, ptr {AM_PTR_EV_SW, 0}}`; true. |
| `TAKE_DEV` | while `cur->dev < 2u`: `d = cur->dev++`; if `port->dev_pending[d] != 0u`: `arg = dev_pending[d] - 1u; dev_pending[d] = 0u;` yield `{AM_INPUT_EV_POINTING, ptr {AM_PTR_EV_DEV_STATUS, arg}}`; true. At 2: `TAKE_RESET`. |
| `TAKE_RESET` | `cur->stage = TAKE_DONE`; if `port->reset_pending`: `port->reset_pending = 0u;` yield `{AM_INPUT_EV_RESET}`; true. |
| `TAKE_DONE` | return false. |

Mapping to HEAD: `TAKE_START`/`TAKE_QUEUE` = `:232-251`; the end-of-queue test and the flag = `:256-257`; `TAKE_DOWN` = `:258-266`; `TAKE_BTN`, `TAKE_SW` = `:267-268`; `TAKE_DEV` = `:269-275`; `TAKE_RESET` = `:276-279`. Where a callback pushes during a stage, the effect is the one HEAD has: during the queue stage the port is as closed as it was (the flag is still set); from the end-of-queue call on it is open; the scans read `down`/`dev_pending` at their turn, so a push during the recovery that sets a later code's `down` bit has that BREAK yielded in the same recovery (as HEAD's `for` loop would).

**A comment** above `port_take` states, in this order: that it is the host half's one hand-off and the only place the queue is popped; what it yields and in what order (D3, then D4); that the cursor is the machine half's and the host half keeps nothing between calls; and the three "before the call returns" clearances.

## 3. The boundary's new body (`am_input_port_boundary`, `:210-294`)

Steps 1 and 4 are unchanged (`:219-228`, `:282-293`); the locals `n`, `code`, `d` (`:212-213`) are removed; steps 2 and 3 (`:230-280`) become one block:

```c
    /* 2.-3. the host half's publication, pulled through its one hand-off in
     *    D3/D4's order (the queue's events, then the recovery), each event
     *    through the one dispatch: the observer after the model (R0479), the
     *    record sink after each model call (ADR-0070 D3) */
    {
        port_cursor_t cur;
        am_input_ev_t e;

        memset(&cur, 0, sizeof cur);
        while (port_take(port, &cur, &e)) {
            switch (e.kind) {
            case AM_INPUT_EV_KEY:      port_key(port, e.u.key); break;
            case AM_INPUT_EV_RESET:    port_reset(port); break;
            case AM_INPUT_EV_POINTING: port_pointing(port, e.u.ptr.kind, e.u.ptr.arg); break;
            default: break;
            }
        }
    }
```

The block is exactly one `port_take` call (the loop's condition) and exactly one dispatch (three calls, one each). Nothing else in the boundary names a host-owned member. `port_key`, `port_reset`, `port_pointing`, `port_record` are unchanged. The block sits between step 1 and step 4: the first `port_take` call is made after the tick and the hook and before any dispatch.

## 4. The header comment changes (`include/aminds/am_input_port.h`)

- `:10-11`, "Only am_input_port_boundary pops, at a line boundary, between the machine's steps, in Manifest v2.1 Sec 17.3's order:" becomes a statement that the port has a HOST half (the pushes, `port_take` and their helpers: it gathers and publishes; `port_take`, a static function of the unit, is the one hand-off and the only place the queue is popped) and a MACHINE half (`am_input_port_boundary` and what it calls: it pulls the publication through `port_take` at a line boundary, between the machine's steps, in Manifest v2.1 Sec 17.3's order).
- `:16-25`, steps 2 and 3: the numbering (1–4) and every statement of the order are kept; each of steps 2 and 3 now says it is the events `port_take` yields (step 2: the queue's, fixed at the first take; step 3: the recovery, the flag cleared when the queue is exhausted, before the first recovery event, then a BREAK per `down` key ascending, BTN 0, SW 0, each remembered DEV_STATUS, then the RESET) and that both go through the one dispatch.
- A new paragraph after the record-sink paragraph (`:36-49`): "OWNERS (R0524, ADR-0068 A1)": each member of `am_input_port_t` carries one tag, `[host]` or `[machine]`; host members are written only by the host group; machine members are set at wiring and read only by the machine group; the machine group names no host member and calls no host function but `port_take`; `tests/check_component_observation.sh` checks it.
- `:86-100`: the member comments of §1. `:107-108` and `:113` unchanged.
- `am_input_port.c:2-15` (the file's header comment) gains one sentence naming the two halves and the hand-off; its statement that this file is the only caller of the models' machine-entry functions in `src/hal` stays true.

## 5. The two amended assertions

Both amend an assertion where it lives (ADR-0068 D8's rule; ADR-0066 R-DN2). Nothing else in either script changes; the scripts' header comments (`check_input_boundary.sh:24-27`, `check_board_hash.sh:29-33`) take the new wording of the clause.

### 5.1 `tests/check_input_boundary.sh` (4) (`:150-176`)

**Current.** In `PB` (the boundary's body) the line numbers of twelve anchors — `am_kbd_model_tick(port->kbd, field_us)`, `am_pointing_model_field(port->ptr)`, `n = port->count;`, `port->head = (port->head + 1u) % AM_INPUT_PORT_CAP;`, `port_key(port, e.u.key);`, `if (port->recovering) {`, `port->recovering = 0u;`, `am_kbd_reset_asserted(`, `am_machine_reset(machine)`, `if (st == AM_OK && port->on_machine_reset != NULL)`, `port->on_machine_reset(port->reset_ctx)`, `am_kbd_model_reset(port->kbd)` (`:151-162`, in the order tick hook n head event recovery-if recovery-clear ask reset ok callback model, `:163`) — must be present and strictly increasing, and the recovery's flag clear must be the first statement of the recovery block (`:171`); pass message (`:173`): *"(4) am_input_port_boundary: the tick, the hook, the events (the head advanced before the call), the recovery (its flag cleared first), then the machine reset, the callback only on AM_OK, the model reset"*.

**New.** Two parts; both must hold, and (4) passes only if both do. Positions are character offsets in the comment-stripped body, so two statements on one line are ordered by column.

*(4a) the boundary's order*, in `PB`, strictly increasing: `am_kbd_model_tick(port->kbd, field_us)`; `am_pointing_model_field(port->ptr)`; `memset(&cur, 0, sizeof cur);`; `while (port_take(port, &cur, &e)) {`; `port_key(port, e.u.key);`; `am_kbd_reset_asserted(`; `am_machine_reset(machine)`; `if (st == AM_OK && port->on_machine_reset != NULL)`; `port->on_machine_reset(port->reset_ctx)`; `am_kbd_model_reset(port->kbd)`. And: exactly one `port_take(` in `PB`; the dispatch block (the braces of that `while`) holds exactly one `port_key(port, e.u.key)`, one `port_reset(port)` and one `port_pointing(port,`. ("Exactly one `port_take(`" and R4d, which forbids the boundary to name `port->head`, `port->count` or `port->q`, already exclude a second loop over the queue; Q3 pins it.)

*(4b) the hand-off's order*, in `PT = fbody "${PC}" '^static bool port_take\('`, strictly increasing: `cur->n = port->count;` · `*out = port->q[port->head];` · `port->head = (port->head + 1u) % AM_INPUT_PORT_CAP;` · `port->count--;` · `if (!port->recovering)` · `port->recovering = 0u;` · `uint8_t code = cur->code++;` · `bit_get(port->down, code)` · `bit_clr(port->down, code);` · `out->u.key.kind = AM_KBD_EV_BREAK;` · `out->u.ptr.kind = AM_PTR_EV_BTN;` · `out->u.ptr.kind = AM_PTR_EV_SW;` · `uint8_t d = cur->dev++;` · `port->dev_pending[d] = 0u;` · `out->u.ptr.kind = AM_PTR_EV_DEV_STATUS;` · `port->reset_pending = 0u;` · `out->kind = (uint8_t)AM_INPUT_EV_RESET;`. And: exactly one `port->recovering = 0u;` in `PT` and the statement that follows the `if (!port->recovering) { … }` block is that assignment (the flag cleared first).

New pass message: *"(4) am_input_port_boundary: the tick, the hook, the take loop with its one dispatch, then the machine reset, the callback only on AM_OK, the model reset; port_take: the queue (the head advanced before the yield), the flag cleared first, the BREAKs ascending, BTN, SW, the DEV_STATUS, the RESET"*. New fail message: the position list of both parts.

### 5.2 `tests/check_board_hash.sh` (5) (`:175-201`)

**Current.** The sink is called in one place (`port_record`: `N_CB == 1`, `N_PRC == 1`, `N_PR == 3`), right after each of the three entry points in `port_key`, `port_reset`, `port_pointing` (`k1`, `k2`, `k3`), the boundary itself records nothing and calls no entry point (`N_PBREC == 0`, `N_DIRECT == 0`), and the pop loop and the recovery both reach all three: `POP` is the boundary's text from `n = port->count;` to `if (port->recovering) {` and `RECOV` from `if (port->recovering) {` to `/* 4.` (`:189-190`), and each of `port_key(port`, `port_reset(port`, `port_pointing(port` must appear in both (`:191-195`). Pass message (`:198`): *"(5) the port calls the sink in one place (port_record), from exactly three sites - right after am_kbd_post_event, am_kbd_post_reset and am_pointing_post - which the pop loop and the recovery both reach; am_input_port_boundary records nothing itself (the tick, the hook, the resets)"*.

**New.** Everything except the `reach` test stays as it is. `reach` becomes:

1. `DISP` — the text of the `while (port_take(` block in `PB` — contains `port_key(port`, `port_reset(port` and `port_pointing(port`, each exactly once (the one dispatch both kinds of event take);
2. in `PT`, the text from `port->recovering = 0u;` to the end contains `AM_INPUT_EV_KEY`, `AM_INPUT_EV_POINTING` and `AM_INPUT_EV_RESET` (the recovery's stages yield each of the three kinds), and the text before it contains `*out = port->q[port->head];` (the queue stage yields stored events);
3. `PT` contains no `am_kbd_post_event(`, `am_kbd_post_reset(`, `am_pointing_post(` and no `port_record(` (the hand-off enters no model and records nothing).

New pass message: *"(5) the port calls the sink in one place (port_record), from exactly three sites - right after am_kbd_post_event, am_kbd_post_reset and am_pointing_post - which the boundary's one dispatch reaches for the queue's events and the recovery's alike (port_take yields all three kinds in its recovery stages); am_input_port_boundary and port_take record nothing themselves"*. The fail message keeps the existing fields and adds the three new tests' results.

## 6. `tests/check_component_observation.sh` (register R-IC-OBS)

A bash script of the siblings' form (`ROOT` from its own path; `pass`/`fail`; `exit "${FAIL}"`; an `=== … ===` banner). Added to `CMakeLists.txt`'s `verify` target beside `check_board_hash.sh` (`:3769` is that script's line) with a banner line naming R0524 and ADR-0068 A1.

**Parsing** (all precedented). Comment-stripped text with `strip` (`check_input_boundary.sh:64`); `lnum`, `blockend` as `check_input_boundary.sh:75-79`; the preprocessor lines are dropped before every census (`#include <string.h>` would otherwise read as a receiver). The struct members are parsed from the header's raw text (comments kept) in the manner of `check_hash_coverage.sh:85-130`, **extended to function-pointer members**, which that parser rejects at `check_hash_coverage.sh:105` (`void (*observer)(void *ctx, am_kbd_event_t ev);`, `am_input_port.h:97-99`): a declarator `\(\s*\*\s*(\w+)\s*\)` yields the member `\1`.

**Stripper failure.** A file whose stripped text is empty fails the check, never passes it (`check_input_boundary.sh:66-71`'s rule), **with a number**: unlike the siblings, which `exit 1` before any check number is printed, this script prints, for every check number *n* whose text is read from that file, `  [FAIL] (n) the comment stripper produced nothing (<path>) - refusing to pass on missing text`, sets `FAIL=1`, skips the rest of that check, and continues; M24 requires that number.

**Statements.** A *column-0 statement* of the stripped text is the text from a line that starts at column 0 to the first `;` at brace depth 0, or to the `}` that balances its first `{` (then, for an object with an initialiser, to the `;` after it). It is, by its first tokens:
- a **non-object statement** — begins with `typedef`, `enum` or `_Static_assert`, or is a **prototype** (a `(` before any `=` or `{`, no body, ends in `;`): not an R3 object, not a function;
- a **function definition** — a `(` before any `=` or `{`, followed by a body `{…}`, not ending in `;`;
- otherwise an **object definition** (or declaration, if `extern`). Its **type words** are the identifier tokens before the declarator name (`static`, `const`, `volatile`, `extern`, `unsigned`, `struct`, `uint8_t`, `am_x_t`, …; the declarator is the identifier before the first `[`, `=`, `;` or `,`). The object is **`const`** if `const` is among its type words.

**A function's body** runs from the first `{` of its statement to the `{`/`}` balance that closes it — on the same line for a one-line definition (`bit_get`, `bit_set`, `bit_clr`, `am_input_port.c:20-22`), which therefore ends on its own line and does not swallow `am_input_port_init` (`:24-32`). It is never "to the first column-0 `}`" (negative control N1 below fails if `bit_get` is read as naming `port->kbd`).

**The rules.**

| rule | text | how |
|---|---|---|
| **R1 reach** | a group's text names no identifier of another process: `am_(machine\|chipset\|bus\|cia\|drive\|memory\|cpu\|denise\|paula\|timing)_[a-z0-9_]+`, nor `g_machine`, except the row's own prefix (its own unit) and the row's named allowances. **Host groups of the port additionally** call no `am_kbd_*(`, no `am_pointing_*(`, no callback (`->observer(`, `->on_machine_reset(`, `->record(`) and no machine-group function | grep over the group's stripped text |
| **R2 receivers** | every receiver in the group's text is in the row's allow-list. A receiver is the identifier opening a postfix chain: not preceded by a word character, `.` or `>`, followed (through any `[…]`) by `.` or `->` and an identifier | perl census per row; the lists below are the Gate 0 census of the real files, re-run at Gate 1 |
| **R3 file-scope state** | the non-`const` object definitions at brace depth 0 of the row's TU are exactly the row's list (set equality), the TU read as source, both branches of any `#if` | depth scan |
| **R4 owner** (the port) | (a) every member of `am_input_port_t` has exactly one tag, from `[host]`, `[machine]`; any other lower-case bracketed word in a member comment fails; the tagged sets equal the script's pinned sets (10 host, 8 machine, §1), so a new member or a changed tag forces a decision in two places; (b) every function of `am_input_port.c` and `kbd_input.c` is in the script's group table (host, machine, wiring), **a function in no group fails** and a listed function that does not exist fails; (c) in `am_input_port.c`, no declaration of `am_input_port_t *` other than a parameter spelled `port` (no alias); (d) in a **host** function, no `port->M` with `M` machine-owned; in a **machine** function, no `port->M` with `M` host-owned; the host group calls no machine-group function; the machine group calls no host-group function **except `port_take`**; for `kbd_input.c`, no host or machine function names a member of `g_port` (`g_port.`/`g_port->`) | member names from (a); `port->M` only (the receiver `port`: `e.u.ptr` is the event union's member, not the port's `ptr`); calls by the functions' names |
| **R5 exceptions** | a known violation is a **named exception** carrying its register row and owner. The check passes only if the listed hit exists exactly as listed; a listed exception that no longer matches **fails** ("remove it"); a hit not listed fails | table in the script |
| **R6 bare globals** | the row's translation unit (for row (6), the function) names none of **G**, declares no `extern` object itself, and names no macro that expands to a member of **G**. **G** is derived by the script, not typed: the names of the non-`const` objects declared `extern` (a column-0 statement beginning `extern`, with no `(` before `;` or `=`) in any `.h` under `include/`, `src/` and `tools/`; the macros are the `#define`s of those headers whose body (continuation lines joined) names a member of G. Today (verified): `am_engine_prof_active`, `am_engine_prof_cycles`, `am_engine_prof_calls`, `am_engine_prof_quiet_clocks` (`include/aminds/am_engine_profile.h:124-138`) and the macros `AM_ENGINE_PROF_BEGIN`, `AM_ENGINE_PROF_END` (`:154-167`); the two `extern const` profile tables of `am_machine.h:82`, `:90` are `const` and not in G | word-boundary grep over the stripped text, both branches of any `#if` |
| **R7 function-local state** | every `static` (or `_Thread_local`) statement at brace depth ≥ 1 in the row's translation unit (for row (6), the function) is `const` and has no `*` among its type words and declarator before `=`/`;`. Today all five are arrays of `const` (`am_paula.c:268`; `am_denise.c:1120`, `:1127`, `:1129`, `:1130`) | depth scan, as R3's |
| **R8 port access** | in every `.c` and `.h` under `src/hal` and `tools/`, comment-stripped, every occurrence of `kbd_input_port(`, other than the definition (`kbd_input.c:181`) and the declaration (`kbd_input.h:90`), is one of the **listed uses** or a named exception: (i) `kbd_input_port()->on_machine_reset =`, once, and (ii) `kbd_input_port()->reset_ctx =`, once, both in `src/hal/rpi4/main.c` (wiring: machine-owned members; `main.c:1969-1970`); (iii) `am_input_port_boundary(kbd_input_port(),`, exactly twice, in `main.c` (`:2528`, `:2575`); **exception E-REFUSED**: `kbd_input_port()->refused`, once, in `main.c` (`:2091`), owner R0528. Any other occurrence — another member, an alias (`am_input_port_t *p = kbd_input_port();`), a third boundary call, another file, any use under `tools/` — fails | grep per file; R5's rule for the exception |

**The group table** (`am_input_port.c`): *host* — `am_input_port_push_key`, `am_input_port_push_reset`, `am_input_port_push_pointing`, `port_take`, `port_closed`, `port_refuse`, `port_enqueue`, `bit_get`, `bit_set`, `bit_clr`; *machine* — `am_input_port_boundary`, `port_key`, `port_reset`, `port_pointing`, `port_record`; *wiring* — `am_input_port_init`. (`kbd_input.c`): *host* — `sink_event`, `sink_reset`, `sink_pointing`, `kbd_input_poll`; *machine* — `observe_key`, `record_sink`; *wiring* — `kbd_input_init`, `kbd_input_bind_pointing`, `kbd_input_bind_record`, `kbd_input_port`, `kbd_input_bridge`, `kbd_input_disk_select`.

**Rows** (each is one numbered check, `[PASS]`/`[FAIL]`):

| check | row | text | rules | receiver allow-list; notes |
|---|---|---|---|---|
| (1) | the port's header | `am_input_port.h`, the struct | R4a | the pinned sets; the function-pointer parse |
| (2) | **board, host half**, the port | `am_input_port.c`, the host group | R1 (+ the host extras), R2, R4b-d, R4c; R6, R7 over the whole TU | `port`, `e`, `ev`, `out`, `cur` (Gate 0 census, HEAD's host functions: `e`, `ev`, `port`; with `port_take` the patched file adds `cur`, `out`) |
| (3) | **board, machine half**, the port | `am_input_port.c`, the machine group | R4b-d only — **not R1/R2**: a machine-facing step may touch the machine (§17.3: it runs at the barrier); its reach stays `check_input_boundary.sh` (1) and (6) | wiring exempt by name |
| (4) | **board, host half**, the bridge | `src/hal/am_input_bridge.c`, the whole file | R1, R2, R3 (none), R6, R7 | `b`, `ev` |
| (5) | **board, the driver** | `src/hal/rpi4/kbd_input.c` | R4b, R4d (the `g_port` rule); on the host functions R1, R2 (empty list: none of them has a receiver today); R3, R6, R7 over the whole file | file-scope objects exactly `g_bridge`, `g_port`, `g_disk_select` (`kbd_input.c:46`, `:50`, `:54`) |
| (6) | **exporter, host half** | `tools/refexport/refexport.c`, `rx_parse_event` (`:209-239`) | R1, R2, R6, R7 | `ev`. The script loader is inline in `rx_run` and cannot be separated without moving code: not covered, not moved |
| (7) | **Denise** (prior art) | `src/machine/am_denise.c` | R1 (own prefix `am_denise_`), R2, R3, R5, R6, R7 | `den`, `rec`, `row`, `e`, `out`; **exception F4**: the file-scope objects `g_clx_hits_lut` and `g_clx_hits_ready` (`am_denise.c:756-757`), R0523 finding F4 (`releases/R0523_Independent_Components_Gate0/R0523_Independent_Components_Gate0.md:44`), owner R0526 (that release's item "the lazy LUT removed from shared state (F4)", `:83`), removed when R0526 removes them; **exception E-PROF** (R6): `am_engine_prof_quiet_clocks` once (`am_denise.c:2126`, under `#ifdef AM_ENGINE_PROFILE`, a global mutable counter), `AM_ENGINE_PROF_BEGIN` four times (`:1647`, `:1919`, `:2122`, `:2133`) and `AM_ENGINE_PROF_END` four times (`:1649`, `:1921`, `:2124`, `:2135`), which expand to the profile accumulators when the instrument is on and to nothing when it is off (`am_engine_profile.h:154-172`); register row R-IC-OBS-X, owner R0526, removed when R0526 moves or removes the instrument; R6 reports it as listed, and fails if the count or a site changes |
| (8) | **Paula's output** (prior art) | `src/machine/am_paula.c` | R1 (own prefix `am_paula_`; the one named allowance `am_chipset_audio_output_t`, the published output-stage record: `am_paula.c:260`, `:347`), R2, R3, R6, R7 | `p`, `rec`, `e`, `a`, `b`, `s`, `out`; the file-scope objects are `static const` tables (`:167`, `:174`) and a `_Static_assert` |

| (9) | **board, access to the port** | every `.c`/`.h` under `src/hal` and `tools/` | R8, R5 | exception E-REFUSED (`main.c:2091`, A-0068-AUDIT, owner R0528) |

"Prior art" means: the script runs R1–R3, R6 and R7 over the Denise and Paula translation units now, where they hold (with F4 and E-PROF the Denise row's two listed exceptions), so the instrument is exercised on three components before R0526 and R0527 depend on it. The older checks are not weakened or moved (`check_denise_process_structure.sh` (18), `check_bus_discipline.sh`), and no new Denise or Paula rule that fails today is added by this release: the record's read-only rule (F3) and the ring flag (F5) are R0526's. The status line's read of `refused` (`main.c:2091`) is in row (9) as E-REFUSED; R0528 classifies it.

**What the check does not enforce** (stated, not hidden; register R-IC-OBS-X, owner *Independent Components*, trigger each later release's Gate 0, A1's Register): (a) **state reached through a call into another unit** — an accessor or function returning or reading global state; R1 matches identifiers by prefix and R6 objects by their names in headers; (b) **L2**, what a driver's schedule hands a component; (c) **the consumer writing into the record** (R0523 F3, R0526) and **the bus reading its consumers' state back** (F5, R0526 for Denise's, R0527 for Paula's; A-0067-BACKEDGE); (d) R3's `const` test accepts a file-scope `static const T *p` (a mutable pointer to `const` data); none exists in the rows' TUs (swept); (e) R4d does not see a libc call on the whole port (`memset(port, …)`, `memcpy`) from a machine-group function; low risk; (f) the exporter's script loader, inline in `rx_run`; (g) the board's reads at the LED, the drain and the status line other than `refused` (A-0068-AUDIT; R0528); (h) the test suites, which read and write the port freely and are outside every row; (i) a second instance of `am_input_port_t` defined elsewhere. The L1 claim is made within this list, and F16 is closed for L1 within it.

The Gate 0 prototype of R4's member test, `docs/gate0_scratch/own_proto.sh`, gives the control values re-run at Gate 1: HEAD's `am_input_port.c` **FAIL, 7 pairs, all in `am_input_port_boundary`** (`reset_pending`, `count`, `head`, `q`, `dev_pending`, `down`, `recovering`); the file with the patch **PASS, 0**.

**The mutation runner**, `releases/R0524_Input_Host_Halves/tests/host/mutate_component_observation.sh <repo-root>` — on a scratch tree (`src/hal`, `src/machine`, `include/aminds`, `tools/refexport`, and the three scripts; the repository is never modified; the copy is deleted on exit; precedent `releases/R0451_IACK_ESYNC/tests/host/mutate_bus_discipline.sh`). **Every mutant must fail, with the targeted check's number among the failing lines; the unmutated copy must pass first; an edit whose anchor is not found is an error of the runner, never a pass.** Record: `logs/r0524_component_observation_mutations.log`. Mutants are text edits of the scratch copy; a statement "injected into F" is inserted as the first statement of F's body.

| id | target | edit |
|---|---|---|
| M01 | (2) R1 | `port_closed` gains `am_machine_t *r0524_m = 0; (void)r0524_m;` |
| M02 | (4) R1 | the bridge gains a function naming `am_machine_t` |
| M03 | (5) R1 | `sink_event` gains `(void)g_machine.timing;` |
| M04 | (6) R1 | `rx_parse_event` gains `(void)sizeof(am_machine_t);` |
| M05 | (2) R2 | `port_closed` returns `… \|\| machine->timing.cck` (receiver `machine`) |
| M06 | (4) R2 | a bridge function gains `(void)m->x;` |
| M07 | (5) R2 | `kbd_input_poll` gains `(void)g_bridge.held;` |
| M08 | (2) R3 | `static int r0524_state;` at file scope in `am_input_port.c` |
| M09 | (4) R3 | the same in `am_input_bridge.c` |
| M10 | (5) R3 | a fourth file-scope object in `kbd_input.c` |
| M11 | (3) R4d | the boundary gains `(void)port->count;` |
| M12 | (3) R4d | the boundary gains `port->down[0] = 0u;` |
| M13 | (2) R4d | `am_input_port_push_key` gains `(void)port->observer;` |
| M14 | (2) R4d | `port_take` gains `(void)port->kbd;` |
| M15 | (1) R4a | a member `uint32_t r0524_extra;` added to the struct without a tag |
| M16 | (2) R4b | a function `static void r0524_extra(void) {}` in `am_input_port.c`, in no group |
| M17 | (3) R4d | the boundary calls `am_input_port_push_key(port, (am_kbd_event_t){0});` (a host function other than the hand-off) |
| M18 | (2) R4d | `port_take` calls `port_key(port, *out);` (host calls machine) |
| M19 | (3) R4c | the boundary declares `am_input_port_t *r0524_alias = port;` |
| M20 | (1) R4a | the `[host]` tag removed from `refused`'s line |
| M21 | (1) R4a | `refused`'s line carries `[both]` |
| M22 | (7) R5 | `g_clx_hits_ready` renamed everywhere in the scratch `am_denise.c`: F4 reported **stale** |
| M23 | (7) R3/R5 | a third file-scope object `static int r0524_second;` in `am_denise.c`: an unlisted hit among the listed |
| M24 | (2) instrument | `am_input_port.c` emptied: the check fails on "the comment stripper produced nothing", it does not pass |
| M25 | (1) instrument | every `[host]`/`[machine]` tag removed from the header |
| M26 | (1) instrument | the struct's typedef renamed: "no struct" fails |
| M27 | (2)/(3) R4d | **the split reverted**: `am_input_port.c` replaced by the reference copy of HEAD's file (`tests/host/ref/am_input_port_head.c`); the seven pairs of the control above are reported |
| M28 | (8) R1 | `am_paula.c` gains a use of `am_chipset_t` (the allowance is one identifier, not the prefix) |
| M29 | (2) R1 host extra | `am_input_port_push_key` gains a call of `am_kbd_post_event(` (any arguments; Gate 0 S4's host-extras mutant) |
| M30 | (2) R1 host extra | `am_input_port_push_key` gains `r0524_p->record(0, 0);` on a local pointer (a callback called from the host group) |
| M31 | (5) R4d | `sink_event` gains `(void)g_port.head;` |
| M32 | (5) R4d | `observe_key` gains `(void)g_port.count;` |
| M33 | (5) R4b | a function `static void r0524_extra(void) {}` in `kbd_input.c`, in no group |
| M34 | (5) R4b | `observe_key` renamed in the scratch `kbd_input.c`: a listed function that does not exist |
| M35 | (6) R2 | `rx_parse_event` gains `(void)r0524_s->x;` (a receiver other than `ev`) |
| M36 | (7) R1 | a Denise function gains `(void)sizeof(am_chipset_t);` |
| M37 | (7) R2 | a Denise function gains `(void)r0524_z->x;` |
| M38 | (8) R2 | a Paula function gains `(void)r0524_z->x;` |
| M39 | (8) R3 | `const` removed from `k_aud_flt_op` (`am_paula.c:174`), a file-scope table made non-const |
| M40 | (2) R4b | `bit_clr` renamed in the scratch `am_input_port.c`: a listed function that does not exist |
| M41 | (2) R4c | `am_input_port_push_key` gains `am_input_port_t *r0524_alias2 = port;` |
| M42 | (7) R6 | a Denise function gains `(void)am_engine_prof_active;` |
| M43 | (7) R5/R6 | the statement `am_engine_prof_quiet_clocks += …;` deleted from the scratch `am_denise.c`: E-PROF reported **stale** |
| M44 | (7) R6 | a Denise function gains `AM_ENGINE_PROF_BEGIN(DEN, 0u)`: a ninth macro use, an unlisted hit |
| M45 | (2) R6 | `port_closed` gains `(void)am_engine_prof_calls;` |
| M46 | (4) R6 | a bridge function names `am_engine_prof_cycles` |
| M47 | (5) R6 | `sink_event` gains a local declaration `extern int r0524_ext;` |
| M48 | (8) R6 | a Paula function gains `(void)am_engine_prof_active;` |
| M49 | (2) R6 | the scratch `am_input_port.h` gains `extern uint32_t r0524_g;` and `port_closed` names it (G is derived from the headers) |
| M50 | (2) R7 | `static uint32_t r0524_n;` as the first statement of `port_closed` |
| M51 | (7) R7 | the same, in a Denise function |
| M52 | (8) R7 | the same, in a Paula function |
| M53 | (5) R7 | the same, in `sink_event` |
| M54 | (9) R8 | `main.c` gains `kbd_input_port()->count = 0u;` in a function |
| M55 | (9) R8 | `main.c` gains `am_input_port_t *r0524_p = kbd_input_port();` |
| M56 | (9) R8 | `tools/refexport/refexport.c` gains `(void)kbd_input_port();` (the `tools/` scope) |
| M57 | (9) R5 | the `->refused` read at `main.c:2091` replaced by `0`: E-REFUSED reported **stale** |
| M58 | (9) R8 | `main.c` gains a third `am_input_port_boundary(kbd_input_port(), …)` call (the listed count is exact) |
| M59 | (1) R4a | `refused`'s tag changed to `[machine]` (a tag moved: the tagged sets differ from the pinned sets) |

**Gaps in the plan, listed**: no mutant for R7 on row (4) or (6), nor for R6 on row (6); none for R4d's libc blindness (it is unenforced, above); R4b "a listed function missing" is exercised on rows (2) and (5) only. R2 and R3 on rows (2) and (8) have one mutant each (M05, M08; M38, M39).

**The amended assertions** (§5) have their own mutants, run by the same runner against `check_input_boundary.sh` and `check_board_hash.sh` on the scratch tree; each must fail the named check:

| id | target | edit |
|---|---|---|
| Q1 | `check_input_boundary` (4a) | the take loop before the tick and the hook |
| Q2 | (4a) | `/KBRST` before the take loop |
| Q3 | (4a) | a second `while (port_take(…))` loop after `/KBRST` |
| Q4 | (4b) | the `port->head = …` statement deleted from the queue stage |
| Q5 | (4b) | `port->recovering = 0u;` moved after the BREAK scan |
| Q6 | (4b) | the BTN stage and the DEV stage exchanged |
| Q7 | (4b) | the RESET stage before the DEV stage |
| Q8 | (4b) | the BREAK scan descending (`uint8_t code = cur->code++;` replaced by a decreasing index) |
| Q9 | (4b) | the `if (!port->recovering)` test deleted (the recovery always runs) |
| Q10 | `check_board_hash` (5) | the dispatch's `AM_INPUT_EV_RESET` case calls `am_kbd_post_reset(port->kbd)` directly (R0522's mutant 5e, `logs/r0522_check_board_hash_mutations.log:25`, can no longer be written; this is its form here) |
| Q11 | (5) | `port_take`'s recovery stages no longer yield `AM_INPUT_EV_RESET` |
| Q12 | (5) | `port_take` calls `port_record(port, …)` |
| Q13 | (5) | the dispatch's `AM_INPUT_EV_POINTING` case deleted |
| Q14–Q17 | (5) | R0522's mutants 5a–5d (the pointing hook recorded; the reset recorded before its call; the pointing call not recorded; the model reset recorded; `logs/r0522_check_board_hash_mutations.log:21-24`), re-created, because their runner was not kept in the tree |

**Negative controls** (the runner reports them first): N1 the real tree passes all three scripts; N2 the unmutated scratch copy passes; N3 a comment-only mention (`/* am_machine_t */` and `/* port->count */` inside host and machine functions respectively, and in the bridge) still passes; **N4** the one-line definitions end on their own line: `bit_get`, `bit_set` and `bit_clr` read as host functions with bodies that name no machine-owned member (a parser that runs them to a column-0 `}` fails here), and a comment-only `/* kbd_input_port()->count */` in `main.c` still passes R8.

## 7. The tests (`releases/R0524_Input_Host_Halves/tests/host/`)

New tests go in this release's own directory (CLAUDE.md); older releases' files are reused by inclusion or linking, never edited.

**Files.** `test_input_halves.c`; `ref/am_input_port_head.c` — a **verbatim copy of HEAD's `src/hal/am_input_port.c`** (sha256 and blob above, recorded again in the release notes; a copy whose hash differs fails T1's start-up); `mutate_component_observation.sh` (§6); `mutate_input_halves.sh` (T4).

**Build** (`CMakeLists.txt`, beside `test_input_port`, `:2202-2205`): an `OBJECT` library `r0524_port_head` from the reference copy, compiled with the renames `am_input_port_init=head_init`, `am_input_port_push_key=head_push_key`, `…_push_reset=head_push_reset`, `…_push_pointing=head_push_pointing`, `am_input_port_boundary=head_boundary` (X1's recipe); `test_input_halves` from the test file plus `$<TARGET_OBJECTS:r0524_port_head>`, linking `aminds_machine`, with `src` as an include directory. **The test file `#include`s `hal/am_input_port.c` (the new port) directly**, so `port_take` and its cursor are visible to T3, and links the renamed reference as the second port. `add_test(NAME input_halves COMMAND test_input_halves)` beside `input_port` (`:3301`) and a `verify` line beside `test_input_port`'s (`:3723`).

**T1 — the differential.** Seeds 1…400, 4,000 operations per seed, a fixed LCG (reproducible), both ports and both model pairs set up identically; the machine is `am_machine_init` + `am_machine_reset`, one per port, for the /KBRST step. Operations: pushes (MAKE, BREAK, STATUS over codes drawn from `{0x00, 0x01, 0x02, 0x40, 0x7E, 0x7F}` so the ascending scan has both extremes; RESET; the five pointing kinds with DEV_STATUS arguments 0..7 so both devices are used), boundaries (field-closing or not, `field_us` 19,967), and one burst in 64 operations of 4,090 to 4,160 pushes so that **the real capacity (4,096)** is reached and refusals, recoveries and refused RESET/DEV_STATUS occur on the unmodified header. The observer and the record sink push from inside their calls in 0, 25, 50 and 75 % of calls (`seed % 4`); `on_machine_reset` never pushes. After **every** operation compare: the live window of the queue (`count` slots from `head`: kind and fields, field-wise, never `memcmp` of the union's padding), `head`, `tail`, `count`, `refused`, `recovering`, `down`, `refused_make`, `reset_pending`, `dev_pending`, both models (`memcmp`), the folded stream of record-sink, observer and `on_machine_reset` calls (kind, fields, result), the call counts, the machine's `timing.cck`, and the returned status; and the whole queue array at the end of each seed. **Pass:** zero divergences, **and** the run's coverage counters are all nonzero (refusals; recoveries; BREAKs, DEV_STATUS and RESET applied by a recovery; observer pushes made during a recovery; /KBRST resets) — a differential that did not reach the corner is not a pass. It prints the counters.

**T2 — the recovery, absolute and relative.** One constructed case, run on both ports and asserted equal and against the expected sequence: `down` holds codes `0x00`, `0x40`, `0x7F`; the queue is full and then refuses a pointing DEV_STATUS argument 1, a DEV_STATUS argument 3 and a RESET; one boundary. The record sink's stream must be exactly: the queue's events, then `AM_INREC_KEY_BREAK 0x00`, `… 0x40`, `… 0x7F`, `AM_INREC_MOUSE_BTN` (kind `AM_PTR_EV_BTN`, argument 0), `AM_INREC_JOY` (`AM_PTR_EV_SW`, 0), `AM_INREC_PAD_STATUS` (argument 1), `AM_INREC_PAD_STATUS` (argument 3), `AM_INREC_KEY_RESET` (the kinds of `port_key`, `port_pointing`, `port_reset`, `am_input_port.c:173-176`, `:188`, `:201-206`); the observer sees the three BREAKs in order; `recovering`, `down`, `dev_pending`, `reset_pending` are 0 afterwards. This is the order of D4, pinned independently of the reference copy.

**T3 — `port_take` directly (white box).** (a) On a port with three queued events and every recovery stage populated, calls return, in order, the three queue events, then the recovery events of T2; between calls the host words are as the contract says: after each queue event `count` has dropped and `head` advanced; `recovering` is still 1 after the last queue event and **0 after the call that returns the first BREAK**; the `down` bit, `dev_pending[d]` and `reset_pending` are 0 when their event is returned. (b) After the last event, the next call returns false with `*out` zeroed; every later call returns false and changes no member of the port, the cursor or the queue. (c) An empty queue with `recovering == 0`: the first call returns false. (d) The length is fixed at the first call: events pushed between calls are not returned by that cursor; a fresh cursor returns them. (e) A BREAK code set in `down` while the BREAK scan is between two codes is returned in the same scan if its code is ahead of the cursor and not if behind.

**T4 — the differential's sensitivity** (`mutate_input_halves.sh`, run by the same Gate 4 step as the check's runner; not part of `verify`). T1 is built against three scratch variants of the new port and **must report divergences on each**: V1 the flag `recovering` cleared at `TAKE_START` instead of at the end of the queue; V2 `down` snapshotted and cleared at `TAKE_START`; V3 the queue's length re-read at every call instead of fixed at the first (a callback's push is then dispatched in the same boundary). An anchor not found is an error. Gate 0 measured V1 and V2 (300 of 400 seeds diverge, S2.2); V3 is new here and, if T1 does not kill it, T1 is strengthened until it does.

## 8. Gate 4 acceptance

All on the committed tree (no `-dirty` in any image's banner), logs under `logs/r0524_*`:

1. `verify` PASS, with 0 `[FAIL]` lines; the count recorded against R0522's 30,321 (`releases/R0522_Board_Hash/R0522_Board_Hash.md:105`); the new check and `test_input_halves` inside it.
2. **The acceptance set at ε = 0**, `bash releases/R0517_Line_Loop/tests/host/acceptance.sh <build-dir> <work-dir>` (usage and titles as the script states them: State of the Art, Capricorn One, Workbench 1.3): the F lines identical to golden, the Oracle's frames and progress verdicts PASS, and the two new-machine runs identical at every barrier on all three. This release cannot move them (the set carries no input events and the exporter does not use the port); they are the milestone's standing constraint, not the evidence for this change.
3. **The five suites unedited and passing**: `test_input_port`, `test_hal_boundary` (`releases/R0520_HAL_Models_Barrier/tests/host/`), `test_exporter_record` (`releases/R0521_Exporter_Record/tests/host/`), `test_board_hash`, `test_board_method` (`releases/R0522_Board_Hash/tests/host/`) — `git diff --exit-code <Gate-1 tree> -- <the five files>` clean, and their output as it was. `test_board_method` T3 drives the board's loop on the host with the real `src/hal/rpi4/board_hash.c` and the real `am_input_port.c` and `am_input_record.c` (`CMakeLists.txt:2257-2261`).
4. **Only the two assertions change**: `git diff` of `tests/check_input_boundary.sh` and `tests/check_board_hash.sh` is confined to (4) and (5) and their header comments; `check_kbd_reset.sh`, `check_pointing_integration.sh`, `check_input_integration.sh`, `check_uart_overrun.sh`, `check_hash_coverage.sh` are byte-unchanged and pass.
5. **The new check** passes on the real tree (9 checks), and **100 % of the runner's mutants are killed** (M01–M59, Q1–Q17: 76), the runner's log kept; T4's variants all diverge.
6. **T1–T3 pass** with their coverage counters printed; the host micro-benchmark of one empty boundary (Gate 0's `bench_boundary.c` recipe, X4) reported as a number, not a pass criterion.
7. **Both board images build clean**, `r0524-bench` (`AMINDS_BOARD_HASH` OFF) and `r0524-hash` (ON), and `tools/check_rpi4_boot_image.sh` reports **40 PASS / 0 FAIL** on each (R0522's Gate 3 record, `docs/gate3_implementation_notes.md`, is the precedent for the images and the boot check).
8. **The board comparison is carried to R0525's sitting** (Gate 0 S6; decided 2026-10-04: the split is trace-identical on the host, no board-specific code is edited, and a sitting is the project's scarcest resource). A separate minimal sitting (`r0524-hash`, keyboard and joystick play, one Ctrl-Amiga-Amiga, `tools/board_compare.sh` expecting `PASS over n fields`) happens only if Francesco asks. R0524's freeze records that its first real-board run of the split port rides that sitting.
