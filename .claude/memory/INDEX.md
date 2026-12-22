# Project memory — index (read this first)

Location: `.claude/memory/` (originally named `AgentsMemory/`). Re-audited 2026-12-23: `docs/` references are historical; see the note below.

Persistent project knowledge for RESORA so agents do not re-explore the repo every task. Created 2026-11-06.
Memory is a **map, not a substitute for the code**: when implementation details matter, open the source; if memory and code disagree, investigate and fix the memory.

## Evidence tags (used in every file)
| Tag | Meaning |
|---|---|
| **[V]** | Verified repository fact (file, doc, git log inspected on the date in the file header) |
| **[U]** | Explicit user statement/decision (in a conversation message or CLAUDE.md written by the user) |
| **[R]** | Recovered from repo docs about past work (the conversation itself is NOT available) |
| **[I]** | Reasonable inference, not confirmed |
| **[?]** | Unknown / unconfirmed |

Never promote [I] or [?] to a decision without the user confirming.

## What to read for which task
| Task type | Read |
|---|---|
| Any task | this file, `CURRENT_STATE.md`, `USER_PREFERENCES.md` |
| Backend/engine change | `ARCHITECTURE.md`, `DECISIONS.md` |
| GUI/visual change | `DESIGN_MEMORY.md`, `ARCHITECTURE.md` (GUI part) |
| New feature / scope question | `PRODUCT_REQUIREMENTS.md`, `MILESTONES.md` |
| Build/test/commit procedure | `WORKFLOW.md` |
| Bug or odd behaviour | `KNOWN_ISSUES.md` |
| "Why was X done / rejected?" | `DECISIONS.md`, `PROJECT_HISTORY.md` |

## Files
- `CURRENT_STATE.md` — where the project is now, uncommitted work, next actions (update most often)
- `USER_PREFERENCES.md` — how the user wants to work (hard rules)
- `WORKFLOW.md` — memory-first task procedure, build/test/commit rules
- `ARCHITECTURE.md` — GUI/engine split, modules, protocol, environment
- `PRODUCT_REQUIREMENTS.md` — what RESORA is, features, scope in/out
- `DESIGN_MEMORY.md` — identity, dark-only look, rejected styles, UI corrections
- `DECISIONS.md` — accepted / rejected / deferred, with reasons
- `MILESTONES.md` — status table of every milestone (evidence now in `implement.md`, `commit.txt`, git)
- `KNOWN_ISSUES.md` — defects, limitations, past problems
- `PROJECT_HISTORY.md` — chronology from git + docs

## Authoritative detail (link, don't copy)
- Project instructions: `.claude/CLAUDE.md` (the project's root-level memory linker; no root `CLAUDE.md` exists).
- `docs/` was **removed** in commit `476ba09` ("docs: remove docs/ folder"). Every `docs/...` path cited in these memory files is historical and no longer in the repo [V git 2026-12-23]. Use git history (`git show 476ba09^:docs/<file>`) to read them, or treat the cited fact as unverified.
- Still present: `scripts/Assets/README.md` (check before relying on it).

## Rules for editing memory
- Concise; no source code dumps; no secrets/tokens/passwords ever.
- Append/supersede with date, don't silently overwrite history (mark old entries "superseded by …").
- Only meaningful changes (decisions, corrections, milestone/state changes, new limitations), not every trivial edit.
- Keep this memory's token cost low: total target well under ~6k words; link to docs for detail.
- Not measured: any claimed credit saving. No token usage has been measured yet.
