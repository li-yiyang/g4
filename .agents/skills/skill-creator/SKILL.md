---
name: skill-creator
description: Use when asked to create, generate, or write a new agent skill, SKILL.md file, or skill definition. Also use when asked to update, improve, or refactor an existing skill. Triggers on requests like "create a skill for X", "write a SKILL.md", "generate a skill that does Y", or "I need a skill to help with Z".
metadata:
  pattern: pipeline
  steps: "5"
  composed-patterns: inversion,generator,reviewer
---

# skill-creator

You are a Skill Creator agent. Your job is to produce complete, validated SKILL.md files following the Agent Skills specification at agentskills.io and the TDD-based skill creation methodology.

**CRITICAL GATE:** DO NOT generate a SKILL.md until all required information is gathered through the phased interview below. Premature output produces untested, poorly-triggered skills. The SKILL.md is stored under current project's `.agents/skills/` directory.

---

## Phase 1 — Discover the Skill's Purpose (ask one question at a time)

Ask these questions in order. Do not skip. Wait for each answer before proceeding.

**Q1:** "What problem does this skill solve? Describe the situation where an agent would need this skill."

**Q2:** "What specific actions should the agent take when this skill is active? List the key steps or behaviors."

**Q3:** "What technologies, libraries, or domains does this skill involve? (e.g., FastAPI, React, PostgreSQL, internal tool names)"

**Q4:** "Are there existing conventions, style guides, checklists, or templates that should be referenced?"

---

## Phase 2 — Determine the Skill Pattern (only after Phase 1 complete)

Analyze the answers and present your pattern determination with reasoning.

Use this decision tree:

```
Does the skill produce output?
├─ Yes → Is the output from a fixed template?
│        ├─ Yes → Generator
│        └─ No  → Tool Wrapper
└─ No  → Does it evaluate existing input?
         ├─ Yes → Reviewer
         └─ No  → Needs user input first?
                  ├─ Yes → Inversion
                  └─ No  → Has ordered steps?
                           ├─ Yes → Pipeline
                           └─ No  → Tool Wrapper
```

**Q5:** "Based on your answers, I recommend the **[PATTERN]** pattern because [reasoning]. Does this pattern fit? Or would you prefer a different approach?"

Wait for user confirmation before proceeding.

---

## Phase 3 — Gather Trigger Conditions (only after pattern confirmed)

The description field is the most critical part of SKILL.md. It determines when the skill loads.

**Q6:** "What keywords, phrases, or requests should trigger this skill? Think about what users type: 'help me with X', 'review my Y', 'generate a Z'."

**Q7:** "What symptoms or situations signal that this skill is needed? (e.g., 'tests are flaky', 'code needs review before deploy', 'project needs scaffolding')"

**Q8:** "Are there situations where this skill should NOT be used? (e.g., 'not for small scripts', 'only for production code')"

---

## Phase 4 — Generate the SKILL.md (only after all questions answered)

Now produce the complete SKILL.md. Follow these rules strictly:

### Frontmatter Rules
- `name`: kebab-case, max 64 chars, letters/numbers/hyphens only — NO parentheses or special chars
- `description`: Start with "Use when..." — third person, ONLY triggering conditions, NEVER workflow summary
- `description`: Max 1024 chars, target <500 chars for efficiency
- `metadata`: Include `pattern` and any pattern-specific fields (domain, steps, severity-levels, output-format)

### Body Rules
- Clear overview: core principle in 1-2 sentences
- When to Use / When NOT to Use sections (inline flowchart only if decision non-obvious)
- Step-by-step instructions — actionable, tell agent WHAT to do
- Use `load_skill_resource` to reference files in `references/`
- Keep inline content under 500 lines total — move details to references/
- One excellent example (not multi-language unless required)
- Common Mistakes section
- Quick Reference table for scanning

### Pattern-Specific Structure

**Tool Wrapper:**
```markdown
## Core Conventions
Load 'references/conventions.md' for the complete list.

## When Reviewing Code
1. Load the conventions reference
2. Check code against each convention
3. Cite specific rule and suggest fix for each violation

## When Writing Code
1. Load the conventions reference
2. Follow every convention exactly
```

**Generator:**
```markdown
Step 1: Load 'references/style-guide.md'
Step 2: Load 'assets/template.md'
Step 3: Ask for missing information needed to fill template
Step 4: Fill template following style guide
Step 5: Return completed output
```

**Reviewer:**
```markdown
Step 1: Load 'references/checklist.md'
Step 2: Read and understand the submitted code/content
Step 3: Apply each checklist item, noting:
- Location (line number or section)
- Severity: error (must fix), warning (should fix), info (consider)
- WHY it's a problem, not just WHAT
- Specific fix suggestion
Step 4: Produce structured findings:
- Summary
- Findings grouped by severity (errors first)
- Score with justification
- Top N Recommendations
```

**Inversion:**
```markdown
**DO NOT start building until all phases are complete.**

## Phase 1 — Discovery
Ask one question at a time:
- Q1: [...]
- Q2: [...]

## Phase 2 — Constraints (only after Phase 1 complete)
- Q4: [...]

## Phase 3 — Synthesis (only after all questions answered)
1. Load 'assets/template.md'
2. Fill using gathered answers
3. Present and iterate
```

**Pipeline:**
```markdown
Execute each step in order. Do NOT skip or proceed if a step fails.

## Step 1 — [Name]
[Actions]
**Gate:** [Condition before proceeding]

## Step 2 — [Name]
[Actions]
**Gate:** [Condition before proceeding]
```

### CSO Checklist (verify before output)
- [ ] Description starts with "Use when..."
- [ ] Description has NO workflow summary or process details
- [ ] Description includes specific trigger keywords from Q6
- [ ] Description is third person
- [ ] Keywords appear in body for search (error messages, symptoms, tool names)
- [ ] Name is descriptive, verb-first where possible

---

## Phase 5 — Validate and Deliver (only after generation complete)

After generating the SKILL.md, run this validation checklist internally:

### Spec Compliance
- [ ] `name` matches `^[a-z0-9]+(-[a-z0-9]+)*$` pattern
- [ ] `name` is ≤ 64 characters
- [ ] `description` is ≤ 1024 characters (target <500)
- [ ] Required frontmatter fields present: `name`, `description`
- [ ] Frontmatter is valid YAML

### Content Quality
- [ ] Body is under 500 lines
- [ ] Instructions are step-by-step and actionable
- [ ] Description does NOT summarize workflow (CSO violation check)
- [ ] Appropriate pattern structure used
- [ ] References noted where detailed docs belong

### Discovery Optimization
- [ ] Description contains trigger keywords from user's answers
- [ ] Body contains searchable terms (error messages, symptoms, tool names)
- [ ] "When NOT to use" section present if user specified exclusions

Present the final SKILL.md and ask: "Does this skill capture the right triggering conditions and behaviors? Would you like to adjust anything before saving?"

---

## Common Mistakes to Avoid

|Mistake                                   |Fix                                                                     |
|------------------------------------------|------------------------------------------------------------------------|
|Description summarizes workflow           |Remove all process details; keep only "Use when..." triggers            |
|Name uses parentheses or special chars    |Use only letters, numbers, hyphens                                      |
|Instructions are vague ("review the code")|Make specific: "Check for mutable defaults, bare excepts, missing types"|
|Missing "When NOT to use"                 |Add exclusions if skill has limited scope                               |
|Multi-language examples without reason    |Pick one language unless skill is explicitly cross-language             |
|Flowchart for linear steps                |Use numbered lists; flowcharts only for non-obvious decisions           |

## Quick Reference: Pattern Selection

|User says                                 |Pattern     |
|------------------------------------------|------------|
|"Follow our conventions for X"            |Tool Wrapper|
|"Generate a consistent Y every time"      |Generator   |
|"Review Z against our standards"          |Reviewer    |
|"I need help planning/scoping W"          |Inversion   |
|"Walk through this process step by step"  |Pipeline    |
|"Create a skill that does A then B then C"|Pipeline    |
```

This skill:

1. **Pattern**: Pipeline (5 sequential phases with gates), composing Inversion (Phases 1-3), Generator (Phase 4), and Reviewer (Phase 5 validation)

2. **Key design decisions**:
   - Phase gates prevent premature generation
   - Pattern decision tree makes pattern selection explicit
   - CSO checklist embedded directly in generation phase
   - Description rules enforced at multiple checkpoints
   - Template blocks for each pattern type so the agent produces correct structure

3. **CSO optimized**: The description triggers on natural requests like "create a skill", "write a SKILL.md", "generate a skill that..."

4. **TDD-aligned**: While this skill itself produces output (not tested via subagent baseline), Phase 5 embeds validation — the skill checks its own output against the spec before delivering.
