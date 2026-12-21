# Process: how work runs on this project

The authority on how the team works is the owner's **design-buds** skill (`CLAUDE.md` rule 1). This
page summarises the parts that matter here and adds this project's own specifics. If this page
and the skill disagree, the skill wins; if the skill and a project rule (`CLAUDE.md`, the guard
rails in [`STANDARDS.md`](STANDARDS.md)) disagree on how the product is built, tested or shipped,
the project wins.

Related: [`STANDARDS.md`](STANDARDS.md) · [`BUILDING.md`](BUILDING.md) · [`LOG.md`](LOG.md) ·
[`../HANDOFF.md`](../HANDOFF.md) (where things stand) · [`../design/owner.md`](../design/owner.md)
(decisions).

## Starting cold

Read, in order: `CLAUDE.md` → `HANDOFF.md` → the bottom of `design/owner.md` → this folder
(`STANDARDS.md`, `PROCESS.md`, the top of `LOG.md`) → `design/params-spec.md` →
`plugins/STRUCTURE.md`. The owner-facing version of the principles is the site page
[`site/principles.html`](../site/principles.html); keep it in step with `STANDARDS.md` (it is
generated: `web/tools/site_pages/`). Then build and check from a fresh clone with [`BUILDING.md`](BUILDING.md)
before changing anything, so you know the tree you start from is green.

## The team (design-buds, summarised)

- **Owner** (Adam): final say on every look and every decision that's his.
- **Orchestrator** = the main session: picks how the work runs, writes briefs, enforces the bar,
  talks to the owner. Makes **no design, UX or brand calls**.
- **Product designers** (systems focus: how it works; visual focus: how it looks), **design
  director** (scores concepts; only 9+ reach the owner), **builder**, **reviewer**, and a **critic**
  on request only.
- Role briefs live in the skill's `roles/` folder. **Paste them verbatim** into a teammate's brief,
  then add the owner's words for the task (verbatim), the confirmed constraints and the exact file
  paths. Teammates see nothing else.
- **Models:** judgment roles (designers, director, builder, reviewer, critic) get the most capable
  model; purely mechanical steps (running suites, screenshots, file sweeps) may use a faster one.
  Never a lighter model on a role whose verdict gates the owner.

## Three ways of working (pick the least process)

1. **Build** — nothing to design: a fix, tooling, a refactor, docs. The builder works from the
   owner's request and checks small changes against the request and the tests. A **fresh
   reviewer** checks it before it lands when it changes how separate parts work together or would
   be hard to undo. On this project that covers every refactor of `plugins/` or `web/`.
2. **Tweak** — a small visual or copy change the owner asked for. Make it, show the owner
   stills, land on his "yes".
3. **Design loop** — anything new to design (a feature, a control, a page). Follow the skill's
   `design-loop.md`: concepts → director scores → owner approves → builder executes → director
   score + jobs walk-through + reviewer → owner.

Anything that would change the intended look or behaviour beyond what was asked is a design call:
stop, save partial work, flag it.

## This project's specifics

### Owner decisions
1. Write the owner's words **verbatim and dated** at the bottom of `design/owner.md`, with the
   question they answered (e.g. "A light only / B dark now") and the outcome after `→`.
2. Then carry the decision into `design/params-spec.md` (bump its version and changelog) if it
   affects plug-in behaviour.
3. Then log it in [`LOG.md`](LOG.md) when the change it drives lands.

### Fresh reviewers on a frozen tree
Twice, changes landed while a review was running (REVIEW3, REVIEW4). So:
1. The builder commits, then records the commit hash and a tree hash at hand-back. Easiest:
   `git rev-parse HEAD^{tree}`. For uncommitted or out-of-repo trees, the content hash from
   `plugins/NOTES.md`:
   `find . -type f ! -path './out/*' -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum`.
2. The reviewer is a **newly started** agent that never worked on the change. It copies or clones
   that exact commit to its own folder (`git worktree add --detach /tmp/rev <hash>`, or a clone
   checked out at `<hash>`), recomputes the hash, and reviews and builds only the copy.
3. Nothing lands on the reviewed branch until the review is back. Fixes start a new round on a new
   hash (a "delta review", like REVIEW4 round 2).
4. Reviewers write `plugins/REVIEW<n>.md`-style reports: verdict (Pass / Blocked), blockers with
   evidence, findings, nits, checks run, and **Bugs / Open tasks / Next up** outside the work.

### Parallel builders
"Parallelize as much as possible" (owner, 2026-12-21). How:
- Each builder gets its own **git worktree on its own branch**, branched from the same commit
  (`git worktree add /home/claude/wt/<name> -b refactor/<name> <base>`), and its own build folder.
  Copy `plugins/third_party` in or run `fetch_third_party.sh` in each worktree.
- Split work so branches touch different files (e.g. `refactor/core` = `plugins/`,
  `refactor/webtools` = `web/` scripts, `refactor/docs` = `docs/`).
- An **integration branch** (`refactor/integrate`) merges them in order, resolves the seams (e.g.
  `web/sources.sh` after `plugins/common` became `plugins/core`), and re-runs every check on the
  merged tree. Then a fresh review of the integrated tree, then the owner.
- Don't merge to `main` or push without the owner's yes.

### The bit-identity gate
Any refactor of `plugins/` or `web/` lands only when **both** harnesses print
`RESULT: bit-identical to the baseline` (default and page-1 builds; see
[`BUILDING.md`](BUILDING.md) §7). The baseline is the build of commit **3051426**. A difference is a
blocker unless explained exactly, and an explained difference still goes to the owner. A change
meant to change the sound isn't a refactor: it's a design decision and goes through the spec.

### Stills before anything visible lands
Any change to how a page (or anything the owner sees) looks: high-resolution screenshots at real
size (phone 390×844 and desktop 1440×900, DPR 2), every state that matters, sent to the owner
**before** it lands. Plus the Impeccable detector before/after on site pages (STANDARDS §6).
A page change that is *meant* to look the same (a refactor of the page) is proven like a code
refactor: `page_dump.js` and `panel_shots.js` before and after, no diff
([`BUILDING.md`](BUILDING.md) §8).

### Publishing
The site is served from the `gh-pages` branch. Publish only on the owner's **yes**. Procedure:
[`BUILDING.md`](BUILDING.md) §10.

### Backlog
Problems found outside the task go under **Bugs** (with how to reproduce), **Open tasks** (with
why) or **Next up**, and get a one-line mention at hand-back. There is no backlog file in the repo
yet: until the owner says yes to one, list items in your hand-back (and the existing
"Backlog" sections in `plugins/NOTES.md` / `web/NOTES.md` hold the older ones).

### Keeping records as you go (every agent)
The owner: "I want to make sure there are clear build directions for any agent to pick things up
in the future. Let's make sure we're logging standards and rules and process along the way and
that every future agent does the same." So, in the same commit as the work:
- a new rule or convention → [`STANDARDS.md`](STANDARDS.md) (and `plugins/STRUCTURE.md` if it's
  about code layout);
- a new build or check step, or a changed command → [`BUILDING.md`](BUILDING.md), run from a fresh
  clone;
- a change to how the team works → this file;
- what landed, why, the decision behind it and the proof → a new entry at the top of
  [`LOG.md`](LOG.md);
- the builder's running notes stay in `plugins/NOTES.md` / `web/NOTES.md` / `site/NOTES.md`.

## Talking to the owner

From `HANDOFF.md` and the project's saved preferences:
- **One question at a time.** (The skill says batch questions; this owner asked for one at a time,
  and that wins here.)
- **Options side by side, with a recommendation.**
- **Plain language.** He knows HTML, CSS and JavaScript, not C++ or build tooling: explain those in
  plain terms.
- **Short.** Lead with the point; only talk when there's a real event (a decision, something live,
  a blocker). No narration, no flattery, no telling him what he thinks.
- He often reads on a phone: put the text in the message, ready to copy.
- Everything he should see lives on the site as pages.
