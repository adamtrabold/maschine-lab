# Process: how work runs on this project

**How the team works** (roles, rounds, reviews, what the owner sees, how questions are asked) is
not defined here. It is whatever skill the owner uses for it, currently **design-buds**
(`CLAUDE.md` rule 1). The authoritative copy is the owner's repo
**github.com/adamtrabold/design-buds**; if a locally synced copy of the skill differs from it, use
the GitHub version. This page holds only what is specific to this project. (Owner, 2026-12-21:
"Let’s just not pull in rules that would have a conflict like that… I don’t know if we need to
define in this document revisions and stuff like that, like what I wanna see when I may wanna load
a different skill for that sort of thing?")

How the product is built, tested and shipped is this project's: `CLAUDE.md`,
[`STANDARDS.md`](STANDARDS.md), [`BUILDING.md`](BUILDING.md) and this page, on top of the rules
for all the owner's projects in [`HOUSE-RULES.md`](HOUSE-RULES.md) (from
github.com/adamtrabold/housekeeping; this repo's docs win where they differ).

Related: [`STANDARDS.md`](STANDARDS.md) · [`BUILDING.md`](BUILDING.md) · [`LOG.md`](LOG.md) ·
[`BACKLOG.md`](BACKLOG.md) · [`../HANDOFF.md`](../HANDOFF.md) (where things stand) ·
[`../design/owner.md`](../design/owner.md) (decisions).

## Starting cold

Read, in this order (the same order as `README.md` "Start here" and `HANDOFF.md`):

1. `CLAUDE.md`
2. `HANDOFF.md` (where things stand, what's next)
3. the bottom of `design/owner.md` (the owner's latest decisions, verbatim)
4. `docs/BUILDING.md`, `docs/STANDARDS.md`, this file, `docs/HOUSE-RULES.md`, the top of `docs/LOG.md`, `docs/BACKLOG.md`
5. `design/params-spec.md` (what the plug-ins do)
6. `plugins/STRUCTURE.md` (how the code is put together)

Then build and check from a fresh clone with [`BUILDING.md`](BUILDING.md) before changing
anything, so you know the tree you start from is green. Set the commit identity first
(BUILDING §2).

## This project's specifics

### Owner decisions

1. Write the owner's words **verbatim and dated** at the bottom of `design/owner.md`, with the
   question they answered and the outcome after `→`.
2. Then carry the decision into `design/params-spec.md` (bump its version and changelog) if it
   affects plug-in behaviour, and into [`STANDARDS.md`](STANDARDS.md) if it sets a rule.
3. Then log it in [`LOG.md`](LOG.md) when the change it drives lands.

### Fresh reviewers on a frozen tree

Twice, changes landed while a review was running (REVIEW3, REVIEW4). So:

1. The builder commits, then records the commit hash and its tree hash at hand-back:
   `git rev-parse HEAD^{tree}`, run anywhere in the repo.
   For a tree that isn't committed or isn't in a repo, use a content hash, run **from inside the
   folder being frozen** (for the plug-in code, `plugins/`), and never from the repo root (it
   would hash `.git`, `third_party/` and build output):
   ```sh
   cd "$REPO/plugins"
   find . -type f ! -path './out/*' ! -path './third_party/*' -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum
   ```
2. The reviewer is a newly started agent. It copies that exact commit to its own folder
   (`git worktree add --detach $(mktemp -d)/rev <hash>`, or a clone checked out at `<hash>`),
   recomputes the hash, and reviews and builds only that copy.
3. Nothing lands on the reviewed branch until the review is back. Fixes start a new round on a new
   hash (a "delta review", like REVIEW4 round 2).
4. **Every review's report is committed**, from now on, as `docs/reviews/<date>-<topic>.md`
   (e.g. `docs/reviews/2026-12-22-integrate.md`): verdict, blockers with evidence, findings, the
   checks run. The builder's hand-back for a round goes in the same folder or in the round's LOG
   entry. Older reviews: `plugins/REVIEW.md` … `REVIEW4.md`; the 2026-12-21 refactor's reviews and
   hand-backs weren't committed, and their results are in [`LOG.md`](LOG.md). Problems outside the
   work go to [`BACKLOG.md`](BACKLOG.md).

### Parallel builders

Owner, 2026-12-21 (team, `design/owner.md`): "Yeah sure - parallelize as much as possible". How, on this repo:

- Each builder gets its own **git worktree on its own branch**, branched from the same commit
  (`git worktree add /home/claude/wt/<name> -b <topic>/<name> <base>`), sets the commit identity
  in it (BUILDING §2), and gets `plugins/third_party` (copy it in, or run `fetch_third_party.sh`).
  Build folders live inside the worktree.
- Each builder uses its own **port** for page checks and its own **temp folders** (`mktemp -d`);
  never a shared fixed path ([`BUILDING.md`](BUILDING.md), "Agents working in parallel").
- Split the work so branches touch different files (e.g. one on `plugins/`, one on `web/`
  scripts, one on `docs/`).
- An **integration branch** (e.g. `refactor/integrate`) merges them in order, resolves the seams,
  and re-runs every check on the merged tree. Then a fresh review of the integrated tree, then it
  lands (below).

### The bit-identity gate

Any refactor of `plugins/` or `web/` lands only when **both** harnesses print
`RESULT: bit-identical to the baseline` (default and page-1 builds; [`BUILDING.md`](BUILDING.md)
§7). The baseline is the build of commit **3051426**. A difference is a blocker unless explained
exactly, and an explained difference still goes to the owner. A change meant to change the sound
isn't a refactor: it's a design decision and goes through the spec. A spec change that only appends knobs
still passes the harnesses, with the new rows listed as appended at their defaults; a change the
owner asked for that moves existing renders lists each one, with its reason, in
`plugins/tests/bitidentity_expected.txt` (BUILDING §7).

### Site changes

- **A page change that is meant to look the same** (a refactor of the page) is proven like a code
  refactor: `page_dump.js` and `panel_shots.js` before and after, no diff, no console errors, no
  new Impeccable finding ([`BUILDING.md`](BUILDING.md) §8 "Page checks").
- **A page change that is meant to look different**: the same tools produce the stills
  (phone 390×844 and desktop 1440×900, DPR 2) that go to the owner before it lands.
- **The architecture and principles pages** are generated (`web/tools/site_pages/gen.py`). Any
  change to `plugins/`, `web/` or the playable page updates them and `DESCRIBES` in `gen.py` in
  the same change, or logs the update as open in [`BACKLOG.md`](BACKLOG.md) (the generator
  refuses to run otherwise).

### Landing and publishing

The owner, 2026-12-21: "Agents can land and publish freely (not sure the difference) unless it’s
something that needs my answer. The site is our visual workspace." (house rule GIT-4.) So once a
change has passed its review, agents merge it to `main`, push, and publish the site without
asking. They wait only for what needs his answer: a design call, his taste, or a page meant to look
different (its stills go to him first, above). Procedure: [`BUILDING.md`](BUILDING.md) §10 (check
the commit identity with `git log -1 --format='%an <%ae>'` before any push; never force-push
`main`). The publish leaves out `site/NOTES.md` and any other agent notes (owner: "Keep them
off"; house rule SITE-4).

### Keeping records as you go (every agent)

The owner: "I want to make sure there are clear build directions for any agent to pick things up
in the future. Let’s make sure we’re logging standards and rules and process along the way and
that every future agent does the same." (`CLAUDE.md` rules 5–7.) So, **in the same commit as the
work**:

- what landed, why, the decision behind it, the proof and the commit hash → a new entry at the top
  of [`LOG.md`](LOG.md);
- a new rule or convention → [`STANDARDS.md`](STANDARDS.md) the same day (and
  `plugins/STRUCTURE.md` if it's about code layout);
- a new or changed build or check step → [`BUILDING.md`](BUILDING.md), run from a fresh clone;
- a change to how this project works → this file;
- a change to code under `plugins/`, `web/` or the playable page → the architecture page and
  `DESCRIBES` in `web/tools/site_pages/gen.py` (or a [`BACKLOG.md`](BACKLOG.md) entry saying
  they're out of date);
- a plug-in starts, finishes or falls back a stage (designed, built, reviewed, works on Maschine+,
  web page) → its row in the **status table in `README.md`**, and the date under it. Do it **when it
  happens, on `main`**, not when the branch lands: a docs-only commit is fine. A new plug-in gets a row
  in both README tables when its design starts. "Works on Maschine+" is ticked only on the owner's word
  (owner, 2026-12-21: "make it part of operating procedure to update as you build (for all agents)");
- what's next or where things stand changed → `HANDOFF.md`;
- a problem found outside the task → [`BACKLOG.md`](BACKLOG.md) (below);
- the builder's running notes stay in `plugins/NOTES.md` / `web/NOTES.md` / `site/NOTES.md`
  (never published: BUILDING §10).

A reviewer blocks a change whose docs aren't updated (`CLAUDE.md` rule 7).

### Backlog

[`BACKLOG.md`](BACKLOG.md) holds every known problem outside the work at hand, under **Bugs**
(with how to reproduce), **Open tasks** (with why) or **Next up**, each with its source. Add to it
rather than fixing in passing; mark items fixed with the commit. The older "Backlog" sections in
`plugins/NOTES.md` and `web/NOTES.md` are history and point here.
