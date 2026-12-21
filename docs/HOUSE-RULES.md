<!-- synced from housekeeping@5dbb4ba on 2026-12-21 -->
# House rules

Copied from github.com/adamtrabold/housekeeping. Don't edit this file: change house-rules
and re-run its `scripts/adopt.sh`. This project's own docs win where they differ; the owner's
words in `design/owner.md` win over all.
How the team works is the owner's design-buds skill, not this file.
Short names in sources: ml maschine-lab, gas, stg synths-to-go, tri triplet, db the design-buds skill; `DECISIONS.md` and `OPEN-QUESTIONS.md` are house-rules files.

## First

| ID | Rule | Source |
|---|---|---|
| HR-1 | **Don't make rules for things that don't need rules; never delete a rule that is the owner's stated preference.** A rule earns its place only if it records something he said he wants, or prevents a problem that actually happened or would be costly. Ordinary good practice and anything the design-buds skill already says stay out. | `DECISIONS.md` 2026-12-21 ("Don’t make rules for things that don’t need rules. This is true for every agent working"; "Also don’t delete rules that are my stated preference") |
| HR-2 | **Look for ways to improve his standards, by default.** Every agent proposes them; he decides. Proposals go to him as questions with buttons (TALK-1), and nothing changes without his answer. | `DECISIONS.md` 2026-12-21 ("Agents should be looking for opportunities to improve my standards by default") |

## Records

| ID | Rule | Source |
|---|---|---|
| REC-1 | Everything about the project lives in the repo (decisions, reviews, logs, docs), so it can be shared and picked up cold. Nothing that matters lives only in a chat. | ml `design/owner.md:4` ("i want everything to live in the file so i can share it"); stg `design/owner.md:225` ("i want all review and logs and documents there, not here") |
| REC-2 | His words go **verbatim and dated** at the bottom of `design/owner.md` the moment he says them, then into the spec or `docs/STANDARDS.md` if they set behaviour or a rule. | ml `CLAUDE.md:4`; stg `CLAUDE.md:5`; gas `CLAUDE.md:66`; ml `design/owner.md:36` ("…logging standards and rules and process along the way…") |
| REC-3 | Read `HANDOFF.md` and `docs/` before working. Every change that lands adds an entry to `docs/LOG.md` and updates every doc it makes out of date in the same commit; problems found along the way go into `docs/BACKLOG.md`. A reviewer blocks a change whose docs aren't updated. | ml `design/owner.md:36-38` (asked to add these lines → "Yes, add them (Recommended)"; backlog → "Yes, start it (Recommended)") |
| REC-4 | `docs/BUILDING.md` takes any agent from a fresh clone to everything built and checked; a step is run from a fresh clone before it's written down. | ml `design/owner.md:36` ("I want to make sure there are clear build directions for any agent to pick things up in the future") |
| REC-5 | `HANDOFF.md` says where things stand and the next jobs in order, for future agents to do, and ends with a prompt to paste into a new session. Brought up to date before any handoff. | ml `design/owner.md:31` ("i want the handoff to have future agents do this not you"); stg `design/owner.md:600` ("Log that in a handoff") |

## Git

| ID | Rule | Source |
|---|---|---|
| GIT-1 | Commit **as the owner**: `Adam Trabold <adamtrabold@users.noreply.github.com>`, set in **every** clone, worktree and publish repo (none carries it), and checked with `git log -1 --format='%an <%ae>'` before any push. Never write his personal email anywhere. | commits authored "Claude" (tri `55d86c1`, gas early commits) and with his personal email (abra, gbcam-obs, …), found 2026-12-21; `OPEN-QUESTIONS.md` Q6 ("Leave history, fix going forward") |
| GIT-2 | **No Claude or AI attribution anywhere**: no `Co-Authored-By`, session or "generated with" lines in commits, PRs, code or files. This overrides any tool default that adds them. | stg `PRINCIPLES.md:60` ("No Claude attribution on GitHub."); `Co-Authored-By: Claude` found in abra `9649df4`, gbcam-obs `b97e73f` |
| GIT-3 | **Builders commit on their own branches**, each in its own worktree with its own temp folders and port, so work runs in parallel; the orchestrator merges after review. | `OPEN-QUESTIONS.md` Q2 ("Builders on branches (Recommended)"); ml `design/owner.md:40` ("parallelize as much as possible") |
| GIT-4 | **Agents merge to `main` and publish the site freely**, without asking. Wait only for what needs his answer (a design call, his taste, anything design-buds says lands on his yes). The site is the shared visual workspace: publishing is how he sees the work. | `OPEN-QUESTIONS.md` Q1 ("Agents can land and publish freely … unless it’s something that needs my answer. The site is our visual workspace.") |
| GIT-5 | Merge and publish only a finished, committed tree. A review is of one exact commit; nothing lands on that branch while its review runs, and nothing merges or publishes while an agent is mid-edit. | changes landed during a running review twice (ml `docs/PROCESS.md:46`, REVIEW3 and REVIEW4); gas `CLAUDE.md:43` |

## Proving changes

| ID | Rule | Source |
|---|---|---|
| QA-1 | **A change meant to change nothing** (a refactor, a page tidy-up) is proven identical against a baseline captured before the work starts: same output, same stills. Any difference blocks it unless explained exactly, and goes to him. A change meant to change the result is a design decision, not a refactor. | costly if missed: ml's refactor was proven bit-identical (ml `docs/STANDARDS.md:59-61`); gas `CLAUDE.md:41` |
| QA-2 | **Models: the cheapest model that can do the task well.** This replaces design-buds `SKILL.md:160-163` ("most capable model") until the skill is updated to match. | `OPEN-QUESTIONS.md` Q3 ("The cheapest model that can achieve the task well") |

## Sites

For any project that has pages people look at.

| ID | Rule | Source |
|---|---|---|
| SITE-1 | Sites are served by **GitHub Pages**, from the `gh-pages` branch unless the project says otherwise. | stg `design/owner.md:232` ("gh pages is fine"); gas `design/gas-station/owner.md:185` ("I'll make it a GitHub page") |
| SITE-2 | Pages are **plain HTML, CSS and JS** that the browser runs as written: no framework or bundler. A script may render Markdown records into pages when publishing. | tri `CLAUDE.md:4-5`; `OPEN-QUESTIONS.md` Q8 ("Allow scripts (Recommended)") |
| SITE-3 | Check every page at phone and desktop size. He looks on an **iPhone in Safari**. | gas `design/gas-station/owner.md:298` ("iPhone safari"); stg `PRINCIPLES.md:59` ("Made for the site, viewed responsively.") |
| SITE-4 | Keep internal material off the site: builders' `NOTES.md` files and third-party reference images are never published. | `OPEN-QUESTIONS.md` Q7 ("Keep them off (Recommended)"); gas `design/gas-station/owner.md:298` ("let's make sure we're not putting a ton of unnecessary content up there") |
| SITE-5 | Edit hand-made pages in place; never regenerate or copy one wholesale. | a wholesale copy once wiped work he had approved (ml `docs/STANDARDS.md:99`) |
| SITE-6 | **Impeccable** checks the site's pages, never non-page code, and is kept at the **latest version**, never pinned. | ml `design/owner.md:32` ("…not for the plugin but for the site"), `design/owner.md:41` ("Impeccable should be the latest version.") |

## Talking to him

How the team talks to him otherwise is the design-buds skill's.

| ID | Rule | Source |
|---|---|---|
| TALK-1 | Ask questions **with buttons** (tappable choices) whenever the tool allows, so he doesn't have to type. | ml `design/owner.md:39` ("Always ask me questions with buttons when possible so I don’t have to type."); restated 2026-12-21 ("Always ask me questions with buttons") |
| TALK-2 | He knows HTML, CSS and JS; explain anything else (other languages, build tools, git internals) in plain terms. | ml `HANDOFF.md:43` |
| TALK-3 | Agents do the work. Don't hand him steps; when only he can do one (a device test, an account setting), name it plainly as his. | ml `design/owner.md:4` ("i dont want to do any of this myself") |
