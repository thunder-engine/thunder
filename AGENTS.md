# AGENTS.md

This file defines the AI agents and skills available for this project.

## Project Overview

**Thunder Engine** — C++ game engine with Qt for tooling and custom engine core. Build systems: CMake and Qbs.

## Available Skills

Skills are located in `.agents/skills/` and can be used across different development environments.

### Code Review
- **Location**: `.agents/skills/code-review/SKILL.md`
- **Purpose**: Review code changes (diff, staged changes, commits, or specific files) and report potential problems: bugs, security issues, memory safety, performance, style, and missing tests.
- **Reports**: Saved to `.agents/reports/` in English (for repository commits).

### API Documentation
- **Location**: `.agents/skills/api-docs/SKILL.md`
- **Purpose**: Plan and write API documentation for the Thunder Engine project, scoped to exported (public SDK) classes marked with `*_EXPORT` macros.
- **Reports**: Saved to `.agents/reports/` in English (for repository commits).

### Test Automation
- **Location**: `.agents/skills/test-automation/SKILL.md`
- **Purpose**: Plan and propose test automation strategies for the Thunder project, especially the new UiKit-based editor replacing the old Qt-based editor.
- **Reports**: Saved to `.agents/reports/` in English (for repository commits).

## Reports

All reports are stored in `.agents/reports/` and written in English since they will be committed to the repository.

Reports are named by convention:
- `code-review-<scope>.md` — code review reports
- `documentation-<module>.md` — API documentation plans
- `test-automation-<scope>.md` — test automation plans

## Usage

To use a skill, invoke it by name in your AI assistant:
- "Review the code changes" → uses `code-review` skill
- "Document the API" → uses `api-docs` skill
- "Plan test automation" → uses `test-automation` skill

## Project Structure

```
.agents/
├── skills/
│   ├── code-review/
│   │   └── SKILL.md
│   ├── api-docs/
│   │   └── SKILL.md
│   └── test-automation/
│       └── SKILL.md
└── reports/
    └── code-review-next.md
```

## Notes

- Skills are written in English for consistency and portability.
- Reports are written in English since they will be committed to the repository.
- The `.agents/` directory is portable and can be used across different development environments and AI assistants.
