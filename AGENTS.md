# dali-ui

This file is for coding agents that create or change files in this repository.

The development rules are in [rules/](rules/README.md) and are binding. This
file does not repeat them. It says which rule documents to read for a change,
and which checks to run before the change is reported as done.

When the task is a review, or the task itself names the rule documents to
apply, follow the task. The rest of this file is for writing code.

## Before the First Edit

Find every row that matches the change and read the listed documents in full.
A change usually matches several rows. Do this before the first edit. Before
each later edit, find the rows that the edit matches, and read the documents
of a row that was not read yet.

| The change | Read |
|---|---|
| Adds or changes a header under `public-api/` or `extension-api/` | [public-api-abi.md](rules/public-api-abi.md), `../dali-core/rules/abi-safe-type-design.md`, [api-naming.md](rules/api-naming.md) |
| Adds or changes a header under `integration-api/` | [public-api-abi.md](rules/public-api-abi.md), [api-naming.md](rules/api-naming.md), and the rules A Class That Owns a Resource Declares Its Copy Operations and Write the Special Member Functions by Kind of Class of `../dali-core/rules/abi-safe-type-design.md` |
| Adds a class whose destructor releases a member, in any directory | The rule A Class That Owns a Resource Declares Its Copy Operations of `../dali-core/rules/abi-safe-type-design.md` |
| Adds or changes a handle class or its implementation class | [handle-body-pattern.md](rules/handle-body-pattern.md) |
| Stores an enum in a bit-field | [bitfield-enums.md](rules/bitfield-enums.md) |
| Converts between numbers and text in library code | [locale-safe-numeric-formatting.md](rules/locale-safe-numeric-formatting.md) |
| Adds a component to `dali-ui-components`, or changes a component's style, style builder or defaults | [component-development.md](rules/component-development.md), [component-boundaries.md](rules/component-boundaries.md) |
| Adds an include of a `dali-ui-foundation` header to `dali-ui-components` | [component-boundaries.md](rules/component-boundaries.md) |
| Develops a component feature against the OneUIComponents reference | [oneui-components-reference.md](rules/oneui-components-reference.md) |
| Adds or changes files under `automated-tests/`, `manual-tests/` or `samples/` | [test-and-sample-development.md](rules/test-and-sample-development.md) |
| Adds, renames or removes public API | [docs-and-wiki.md](rules/docs-and-wiki.md) |
| Builds, installs, or runs tests or samples | [dali-ui-context.md](rules/dali-ui-context.md), [build-and-test.md](rules/build-and-test.md) |
| Runs the ABI-safe type design check otherwise than this file says | `../dali-core/rules/running-abi-safe-type-design-check.md` |
| Adds or changes a document under `rules/` | [README.md](rules/README.md) |

The ABI-safe type design rules are kept in dali-core, the repository this one
is built on, and apply to dali-core, dali-adaptor and this repository alike.
`../dali-core/rules/abi-safe-type-design.md` is the document when dali-core is
checked out beside this repository, and
`../dali-core/rules/running-abi-safe-type-design-check.md` says how to run
their check. When a document is not there, say in the report that it was not
read.

<!-- abi-rules: begin. Kept identical in the AGENTS.md of dali-core,
dali-adaptor and dali-ui: change the three together. -->
The rules of `abi-safe-type-design.md`, by title:

- A Class That Owns a Resource Declares Its Copy Operations
- Write the Special Member Functions by Kind of Class
- Do Not Put a Count or Last-Value Sentinel in a Public Enum
- Define an `ALL` Flag Only for a Closed Flag Set
- Give Every Class With Virtual Functions an Extension Slot
- Do Not Expose Data Members of a Type That Can Grow
- Keep Changeable Logic and Values Out of Public Headers
- A Default Argument Value Is Permanent
- Use Only the Compile-Time Part of the Standard Library in Public Headers
- A Registered Property Keeps Its Index, Type and Accepted Values

Besides these, the layout, the virtual functions and the signatures of a
released type do not change, and neither do the values of its enumerators:
applications that are already built depend on them. A title says what its
rule requires, not where it applies or what it allows. Read the rules as the
table above says before writing the code.
<!-- abi-rules: end -->

The two marked blocks of this file are kept identical in the AGENTS.md of
dali-core, dali-adaptor and this repository: change them in dali-core and copy
them here. `scripts/tests/test_agent_instructions.py` checks that when the
repositories are checked out beside each other.

Files named `*.ko.md` are translations for human readers, not rule documents.
When a rule document that has a translation changes, change both.

## Before the Change Is Reported as Done

- When a header under `public-api/` or `extension-api/` was added or changed,
  or a `.cpp` file or a header in which a property, a signal or an action is
  registered or a table of enum strings is written, run
  `dali3-check-abi-safe-type-design` from the root of this repository.
  dali-core installs that command; when it is not installed, the same script
  is `../dali-core/scripts/check-abi-safe-type-design.py`. It needs
  clang-query 14 or newer; a versioned name such as `clang-query-18` is found
  too. It also needs the installed headers of dali-core and dali-adaptor,
  which it finds with `pkg-config`. The build runs the same check, so `make`
  fails on a finding as well. Act on its result as the next section says.
- Run the checks named in the Validation section of each rule document that
  was read. [validation-checks.md](rules/validation-checks.md) collects the
  commands.
- In the report, list the rule documents that were read and the checks that
  were run, with their results. Report a check that could not be run as not
  run, with the reason.

## The Result of the Type Design Check

<!-- abi-check: begin. Kept identical in the AGENTS.md of dali-core,
dali-adaptor and dali-ui: change the three together. -->
The change is done when the check exits with status 0 and prints no line with
`warning:`, or when each line that is left is a `-change` line that waits for
the person who owns the API. A result with findings ends with the rules, and
the sections of `running-abi-safe-type-design-check.md`, that its lines belong
to. Act on each line as follows:

- A line of a design check, such as `[owner-copy]` or `[std-type]`: read its
  rule if it was not read, and fix the header as the rule requires.
- A line whose name ends in `-change`, such as `[inline-change]`: the working
  tree differs from an earlier commit in something that applications already
  built depend on. Read its rule or section if it was not read. Undo the
  change when it is to something already released, or when an application
  built earlier would disagree with the new library. A build that sets
  `ABI_TYPE_DESIGN_CHECK_FAIL_ON` prints some of these lines with `warning:`
  and does not fail on them: treat them as lines that fail all the same.
- A `-change` line whose change is not undone: leave the check failing. In the
  report, name the line, why the change is needed and why it is safe. The
  person who owns the API decides.
- A `-change` line whose change that person has confirmed: add a line for it
  to `scripts/abi-safe-type-design-baseline.txt`, with the reason that person
  gave. The header of that file says how the line is written: its symbol is
  the name in the reported line, and for a function the signature in brackets
  as well.
- A line that says a baseline line is stale: remove that baseline line in the
  same change.
- A line that says the working tree was not compared with another commit, was
  compared with the previous commit only, or was compared incompletely because
  the headers of the earlier commit do not compile: repeat it in the report.

Do not:

- add a baseline line to make a new type pass a design check;
- add a baseline line for a `-change` line before the person who owns the API
  has confirmed the change, or without a reason: a line without a reason
  accepts nothing;
- pass `--fail-on` or set `ABI_TYPE_DESIGN_CHECK_FAIL_ON` to make the check
  pass.

What each `-change` name covers, and what `is gone` and `is new` at the end of
a line mean, is in the section Comparison With an Earlier Commit of
`running-abi-safe-type-design-check.md`. Read that document for a line that
this list does not cover.
<!-- abi-check: end -->
