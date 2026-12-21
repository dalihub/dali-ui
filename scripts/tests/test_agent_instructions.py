#!/usr/bin/env python3
"""Keeps the agent instruction files and the rule indexes complete.

AGENTS.md routes a coding agent to the rule documents of a change. A rule
document that no index names is never read, so every rule document must be
named by AGENTS.md, by rules/README.md and by rules/dali-ui-context.md.

dali-core and dali-adaptor have an AGENTS.md of their own. The ABI-safe type
design rules and their check script are kept in dali-core, so the AGENTS.md
files here and in dali-adaptor name them by path. The three AGENTS.md files
share two marked blocks: the titles of those rules, and what to do with the
result of the check. The paths, the blocks and the titles are checked when the
repositories are checked out beside this one.
"""

import os
import re
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RULES = os.path.join(REPO, "rules")

# Codex stops reading AGENTS.md at 32 KiB; Claude Code asks for fewer than 200 lines.
MAX_BYTES = 32 * 1024
MAX_LINES = 200

# Repositories beside this one that have an AGENTS.md of their own.
SIBLINGS = ("dali-core", "dali-adaptor")
TYPE_DESIGN_RULES = "rules/abi-safe-type-design.md"
TYPE_DESIGN_CHECK = "rules/running-abi-safe-type-design-check.md"
BASELINE = "scripts/abi-safe-type-design-baseline.txt"

# Blocks that are identical in the AGENTS.md of dali-core, dali-adaptor and dali-ui.
SHARED_BLOCKS = ("abi-rules", "abi-check")
# A rule that is named by its place goes wrong when the rules are reordered; name it by its title.
# The words can be on two lines of a paragraph.
RULE_BY_PLACE = re.compile(
    r"\b(?:first|second|third|fourth|fifth|sixth|seventh|eighth|ninth|tenth|last|next|previous)(?:\s+\w+)?\s+rules?\b",
    re.IGNORECASE,
)


def read(*parts):
    with open(os.path.join(REPO, *parts), encoding="utf-8") as stream:
        return stream.read()


def rule_documents():
    """Rule documents by file name; the README and translations are not rule documents."""
    names = (name for name in os.listdir(RULES) if name.endswith(".md"))
    return sorted(name for name in names if name != "README.md" and not name.endswith(".ko.md"))


def shared_block(text, name):
    """The text between the begin and end markers of a shared block, or None."""
    match = re.search(r"^<!-- %s: begin\b.*?-->\n(.*?)^<!-- %s: end -->$" % (name, name), text, re.DOTALL | re.MULTILINE)
    return match.group(1) if match else None


def listed_rule_titles(text):
    """The titles that the abi-rules block lists."""
    return re.findall(r"^- (.+)$", shared_block(text, "abi-rules") or "", re.MULTILINE)


def rule_titles(document):
    """The titles of the rules of the type design document, in order."""
    return re.findall(r"^## Rule: (.+)$", document, re.MULTILINE)


def linked_files(text):
    """Targets of the Markdown links in text, without anchors and URLs."""
    targets = re.findall(r"\]\(([^)#\s]+)(?:#[^)]*)?\)", text)
    return [target for target in targets if "://" not in target]


class AgentInstructionsTest(unittest.TestCase):
    def test_agents_file_names_every_rule_document(self):
        linked = {os.path.normpath(target) for target in linked_files(read("AGENTS.md"))}
        missing = [name for name in rule_documents() if os.path.join("rules", name) not in linked]
        self.assertEqual(missing, [], "rule documents that AGENTS.md does not route to")

    def test_rule_indexes_name_every_rule_document(self):
        for index in ("README.md", "dali-ui-context.md"):
            linked = set(linked_files(read("rules", index)))
            missing = [name for name in rule_documents() if name not in linked and name != index]
            self.assertEqual(missing, [], "rule documents missing from rules/" + index)

    def test_links_and_script_paths_exist(self):
        text = read("AGENTS.md")
        paths = linked_files(text) + re.findall(r"`(scripts/[^`\s]+)`", text)
        self.assertTrue(paths)
        missing = [path for path in paths if not os.path.exists(os.path.join(REPO, path))]
        self.assertEqual(missing, [], "paths in AGENTS.md that do not exist")

    def test_agents_file_does_not_route_to_translations(self):
        self.assertEqual([target for target in linked_files(read("AGENTS.md")) if target.endswith(".ko.md")], [])

    def test_agents_file_stays_within_the_size_limits(self):
        text = read("AGENTS.md")
        self.assertLessEqual(len(text.encode("utf-8")), MAX_BYTES)
        self.assertLessEqual(len(text.splitlines()), MAX_LINES)

    def test_claude_file_imports_the_agents_file(self):
        lines = [line.strip() for line in read("CLAUDE.md").splitlines() if line.strip()]
        self.assertIn("@AGENTS.md", lines)

    def test_agents_file_names_the_type_design_documents_of_dali_core_and_the_baseline(self):
        text = read("AGENTS.md")
        self.assertIn("`../dali-core/%s`" % TYPE_DESIGN_RULES, text)
        self.assertIn("`../dali-core/%s`" % TYPE_DESIGN_CHECK, text)
        self.assertIn("`%s`" % BASELINE, text)
        self.assertTrue(os.path.exists(os.path.join(REPO, BASELINE)))

    def test_agents_file_has_the_shared_blocks(self):
        text = read("AGENTS.md")
        for name in SHARED_BLOCKS:
            self.assertTrue(shared_block(text, name), name)
        self.assertTrue(listed_rule_titles(text))

    def test_agents_file_names_rules_by_title(self):
        self.assertEqual(RULE_BY_PLACE.findall(read("AGENTS.md")), [])


class SiblingAgentInstructionsTest(unittest.TestCase):
    def sibling_files(self):
        """(repository name, directory) of each sibling checkout that has an AGENTS.md."""
        parent = os.path.dirname(REPO)
        found = [(name, os.path.join(parent, name)) for name in SIBLINGS]
        found = [(name, root) for name, root in found if os.path.exists(os.path.join(root, "AGENTS.md"))]
        if not found:
            self.skipTest("no sibling repository with an AGENTS.md beside this one")
        return found

    @staticmethod
    def read_sibling(root, name):
        with open(os.path.join(root, name), encoding="utf-8") as stream:
            return stream.read()

    def test_paths_into_another_repository_exist(self):
        # The directory of this repository may have another name; the others are found beside it.
        roots = {"dali-ui": REPO}
        roots.update(self.sibling_files())
        for name, root in sorted(roots.items()):
            text = self.read_sibling(root, "AGENTS.md")
            references = re.findall(r"\.\./(dali-[a-z]+)/([^\s`)]+)", text)
            missing = [
                "../%s/%s" % (other, path)
                for other, path in references
                if other in roots and not os.path.exists(os.path.join(roots[other], path))
            ]
            self.assertEqual(missing, [], "paths in the AGENTS.md of %s that do not exist" % name)

    def test_each_names_the_type_design_documents_and_its_own_baseline(self):
        for name, root in self.sibling_files():
            text = self.read_sibling(root, "AGENTS.md")
            # dali-core holds the documents; the others name them in dali-core.
            for document in (TYPE_DESIGN_RULES, TYPE_DESIGN_CHECK):
                self.assertIn(document if name == "dali-core" else "../dali-core/" + document, text, name)
            self.assertIn("`%s`" % BASELINE, text, name)
            self.assertTrue(os.path.exists(os.path.join(root, BASELINE)), name)

    def test_each_stays_within_the_size_limits(self):
        for name, root in self.sibling_files():
            text = self.read_sibling(root, "AGENTS.md")
            self.assertLessEqual(len(text.encode("utf-8")), MAX_BYTES, name)
            self.assertLessEqual(len(text.splitlines()), MAX_LINES, name)

    def test_each_claude_file_imports_the_agents_file(self):
        for name, root in self.sibling_files():
            lines = [line.strip() for line in self.read_sibling(root, "CLAUDE.md").splitlines() if line.strip()]
            self.assertIn("@AGENTS.md", lines, name)

    def test_shared_blocks_are_identical(self):
        text = read("AGENTS.md")
        for name, root in self.sibling_files():
            other = self.read_sibling(root, "AGENTS.md")
            for block in SHARED_BLOCKS:
                self.assertIsNotNone(shared_block(other, block), "%s has no %s block" % (name, block))
                self.assertEqual(shared_block(other, block), shared_block(text, block), "%s: %s" % (name, block))

    def test_listed_rule_titles_are_those_of_the_document(self):
        roots = dict(self.sibling_files())
        if "dali-core" not in roots:
            self.skipTest("no dali-core beside this repository")
        titles = rule_titles(self.read_sibling(roots["dali-core"], TYPE_DESIGN_RULES))
        self.assertTrue(titles)
        self.assertEqual(listed_rule_titles(read("AGENTS.md")), titles)

    def test_each_names_rules_by_title(self):
        for name, root in self.sibling_files():
            self.assertEqual(RULE_BY_PLACE.findall(self.read_sibling(root, "AGENTS.md")), [], name)

if __name__ == "__main__":
    unittest.main()
