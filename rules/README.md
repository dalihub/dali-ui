# dali-ui Rules

This directory documents development rules for `dali-ui`.

The rules are written for two audiences:

- Humans reviewing and changing `dali-ui`.
- AI tools that may later validate changes through skills, scripts, or MCP servers.

Rules should be precise enough to turn into checks, but still explain the intent
behind the convention. Prefer examples from the current codebase over abstract
style advice.

## Document Types

This directory contains:

- Context and index documents that describe the project and route work to the
  applicable rules.
- Enforceable rule documents that define required, recommended, or contextual
  behavior and its validation.
- Procedural validation documents that collect executable checks.

Context and index documents do not need to force all content into a single rule
template. Enforceable rules use the format below.

## Rule Format

Use this structure when adding or updating a rule:

```md
## Rule: Short Rule Name

- Status: required | recommended | contextual
- Scope: public-api | extension-api | integration-api | internal | docs | tests
- Applies To: Concrete code or document pattern

### Intent
Why this rule exists.

### Required | Preferred
Examples of the pattern to use.

### Prohibited | Avoid
Examples of patterns to avoid.

### Exceptions
Known cases where the rule should not apply.

### Validation
Searches, scripts, or manual checks that can detect likely violations.
```

The names of the two pattern sections follow the status. A `required` rule
names them `### Required` and `### Prohibited` and states their items as
obligations. A `recommended` or `contextual` rule names them `### Preferred`
and `### Avoid`.

Rules written before this convention use `### Preferred` and `### Avoid` for
every status. In a `required` rule those sections are equally binding.

## Status Levels

- `required`: Follow unless there is an explicit design decision to do otherwise.
- `recommended`: Prefer this pattern, but local context may justify another shape.
- `contextual`: Apply only when the described context is present.

## Current Rule Areas

- [dali-ui Project Context](dali-ui-context.md)
- [Build and Test](build-and-test.md)
- [Test and Sample Development](test-and-sample-development.md)
- [Component Development](component-development.md)
- [OneUIComponents Reference](oneui-components-reference.md)
- [API Naming](api-naming.md)
- [Public API and ABI](public-api-abi.md)
- ABI-Safe Type Design: kept in dali-core, as `rules/abi-safe-type-design.md` there
- Running the ABI-Safe Type Design Check: kept in dali-core, as `rules/running-abi-safe-type-design-check.md` there
- [Bit-field Enums](bitfield-enums.md)
- [Handle-Body Pattern](handle-body-pattern.md)
- [Locale-Safe Numeric Formatting and Parsing](locale-safe-numeric-formatting.md)
- [Component Boundaries](component-boundaries.md)
- [Docs and Wiki](docs-and-wiki.md)
- [Validation Checks](validation-checks.md)

## Maintenance Notes

Coding agents find these rules through [AGENTS.md](../AGENTS.md) at the
repository root, which maps a change to the rule documents to read. When a rule
document is added, add it to Current Rule Areas above, to the table in
`AGENTS.md`, and to Rule Routing in [dali-ui Project Context](dali-ui-context.md).
`scripts/tests/test_agent_instructions.py` fails when a rule document is
missing from one of the three.

The ABI-safe type design rules and their check script are kept in dali-core,
and each repository keeps its own baseline file. `AGENTS.md` here and in
dali-adaptor names them by path. The `AGENTS.md` of dali-core, dali-adaptor
and this repository share two marked blocks: the titles of those rules, and
what to do with each line of the result of the check. The same test checks
the paths, that the blocks are identical, and that the titles are those of the
rule document, when the repositories are checked out beside each other.

When a rule is created from a real code review or refactoring, include the
motivating pattern and the exceptions discovered during the change. This keeps
the rules useful for future automation instead of turning them into generic
style notes.
