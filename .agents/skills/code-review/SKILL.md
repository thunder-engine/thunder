---
name: Code Review
description: Review code changes (diff, staged changes, commits, or specific files) and report potential problems: bugs, security issues, memory safety, performance, style, and missing tests. Use when the user asks to review code, check a diff, audit changes, or find problems in code.
---

# Code Review

Review code and report potential problems. **Do not modify any files** — this skill is read-only analysis. If the user explicitly asks to fix issues, do that only after presenting the review.

## Workflow

1. **Determine the review scope.** In order of preference:
   - If the user named files, a commit, or a branch — review exactly that.
   - Uncommitted changes: `git diff` (unstaged) and `git diff --staged` (staged).
   - Recent commits: `git log --oneline -10` and ask which to review, or review the latest commit with `git show HEAD`.
   - If nothing is specified, ask the user what to review.

2. **Read the changed code in context.** A diff alone is not enough:
   - Open the full files around each hunk to understand surrounding logic.
   - Check callers/callees of changed functions when behavior matters (`grep` for usages).
   - For this repository (C++/Qt, CMake + Qbs): pay attention to `.pro/.qbs/.cmake` changes affecting build, and to Qt object lifetimes (parent/child ownership, signals/slots).

3. **Analyze against the checklist below.** For each finding, verify it is real by reading the code — do not report speculative issues you cannot substantiate.

4. **Report findings** using the output format below, ordered by severity.

## Checklist

### Correctness (highest priority)
- Logic errors: wrong conditions, off-by-one, inverted checks, unreachable code.
- Unhandled edge cases: empty containers, null/`nullptr`, division by zero, integer overflow.
- Incorrect error handling: swallowed exceptions, ignored return codes, missing error propagation.
- Race conditions and threading issues: shared state without synchronization, data races, deadlocks.
- Resource leaks: memory, file handles, sockets, GPU resources; missing RAII.
- Dangling pointers/references, use-after-free, iterator invalidation.
- Uninitialized variables, uninitialized members.

### Security
- Injection: SQL, command, path traversal.
- Unvalidated input from users, network, or files.
- Hardcoded secrets, credentials, tokens.
- Unsafe deserialization, buffer overflows, unchecked casts (`static_cast`/`reinterpret_cast` without validation).
- Insecure randomness for security purposes.

### Performance
- Unnecessary copies of large objects; prefer const references / move semantics.
- Accidental O(n²) or worse in hot paths; repeated work inside loops.
- Lock contention, holding locks longer than needed.
- Blocking calls on the UI thread (especially Qt: no heavy work in the GUI thread).

### Maintainability / style
- Dead code, commented-out code, debug leftovers (` qDebug`, `TODO` without context).
- Misleading names, duplicated logic that should be shared.
- Inconsistency with the surrounding codebase style and conventions.
- Public API changes without documentation.

### Tests
- Are changed behaviors covered by tests? Check `tests/` for related test files.
- Missing tests for bug fixes (regression coverage).
- Flag this as a finding, not a blocker, unless the project clearly requires tests for the change.

## Output format

Start with a one-paragraph summary: what was reviewed, overall verdict (safe / needs attention / has serious problems).

Then list findings grouped by severity:

```
## 🔴 Critical (bugs, security, crashes)
1. [file:line] Description of the problem.
   Why it matters / how it can be triggered.
   Suggested fix (one or two sentences).

## 🟡 Warnings (potential issues, performance, edge cases)
...

## 🔵 Minor (style, naming, dead code)
...

## ✅ What looks good
Briefly note well-done aspects (1–3 items max).
```

Rules for findings:
- Always cite `file:line` so the user can jump to the code.
- Be concrete: state the trigger scenario, not just "this could be a problem".
- If there are no findings in a category, omit that section.
- If the change is clean, say so plainly — do not invent issues.
- End with a short recommendation: approve / approve with comments / request changes.
- Reports must be written in English since they will be committed to the repository.
- Save reports to `.agents/reports/` directory.

## Known patterns (do NOT flag as issues)

### Virtual methods with unused parameters in base implementation
When a **virtual** method has a parameter that is unused in the base implementation (marked with `A_UNUSED()` or simply not referenced), this is **not a bug**. The parameter may be:
- Intentionally reserved for derived classes to use
- Part of the API contract for future extensions
- Used by overrides in external code that inherits from this class

**Example**: `virtual void setParent(Object *parent, int32_t position = -1, bool force = false)` — the `force` parameter is unused in `Object::setParent()` but may be used by derived classes.

**Do not report** as "dead parameter" or "unused parameter" unless:
1. The method is **not virtual** (then it truly is dead code)
2. There is explicit documentation stating the parameter should be used
3. The parameter is unused in **all** overrides in the codebase
