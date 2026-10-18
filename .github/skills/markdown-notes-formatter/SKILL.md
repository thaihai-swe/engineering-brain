---
name: markdown-notes-formatter
description: "Format and visually polish Markdown learning notes in VS Code. Use when asked to clean up Markdown files or folders, improve note layout and readability, highlight or bold key concepts and definitions, organize headings, lists, tables, and callouts, fix Markdown syntax, correct obvious typos, or improve image alt text. Support programming, technical, conceptual, and general learning notes while preserving technical meaning, code, math, links, and assets."
---

# Markdown Notes Formatter

## Purpose

Improve the structure, visual presentation, consistency, and readability of Markdown learning notes while preserving technical accuracy, author intent, and existing assets.

Make important information easy to identify, understand, and review in VS Code Markdown preview.

Prioritize clean formatting, useful visual emphasis, and minimal, reviewable changes over aggressive rewriting.

## Core Principles

1. **Preserve meaning:** Do not change technical claims, explanations, examples, or conclusions.
2. **Improve presentation:** Make notes visually organized, readable, and easy to scan.
3. **Highlight key information:** Use bold, inline code, headings, lists, tables, and blockquotes purposefully.
4. **Respect existing style:** Follow established conventions within the document or repository.
5. **Protect technical content:** Do not alter code, mathematical expressions, commands, technical identifiers, or diagrams unless explicitly requested.
6. **Maintain compatibility:** Prefer standard Markdown supported by VS Code preview.
7. **Make minimal edits:** Avoid unnecessary rewriting, reordering, or cosmetic changes.
8. **Avoid invention:** Do not add facts, examples, citations, links, images, or missing explanations.

## Adaptive Formatting

Adapt the formatting to the content and purpose of each note. Do not impose a universal document template.

### Technical and Programming Notes

- Preserve code, commands, mathematical notation, algorithms, and complexity expressions.
- Use inline code for variables, functions, classes, filenames, commands, and other technical identifiers.
- Use bold for important concepts, algorithm patterns, definitions, and key principles.
- Maintain the original order of algorithm steps and explanations.
- Keep examples, edge cases, and complexity analysis intact.
- Make existing time and space complexity information easy to locate.
- Highlight existing constraints, common mistakes, and important observations.
- Preserve all code fences and programming language identifiers.
- Do not introduce new algorithm explanations, examples, or complexity claims.

### Conceptual and General Learning Notes

- Organize concepts under descriptive headings.
- Bold important terminology, definitions, principles, and key ideas.
- Use lists for genuinely sequential or parallel information.
- Use tables when they improve existing comparisons without inventing entries.
- Highlight important takeaways sparingly.
- Separate related ideas into readable paragraphs.
- Preserve nuances, qualifications, and the author's original meaning.

### Tutorials and Procedural Notes

- Preserve prerequisites, commands, expected outputs, and warnings.
- Maintain the original step order.
- Use numbered lists for sequential instructions.
- Bold important actions, requirements, and warnings where useful.
- Distinguish instructions from explanatory text.
- Preserve technical commands and configuration values exactly.

### Personal and Incomplete Notes

- Preserve TODOs, questions, unfinished thoughts, and intentional placeholders.
- Do not invent answers or complete unfinished sections.
- Improve readability without changing the author's writing style.
- Remove only content that is clearly an accidental formatting artifact.

## Visual Formatting Guidelines
### 1. Headings and Document Structure

Use hierarchical numbering for section headings while keeping the document title unnumbered.

**Numbering convention:**

- `# Binary Search` — Document title; no number.
- `## 1. Introduction` — Main section (`1.`, `2.`, `3.`, etc.).
- `### 1.1. Definition` — Subsection (`1.1.`, `1.2.`, `2.1.`, etc.).
- `#### 1.1.1. Details` — Nested subsection.
- `##### 1.1.1.1. Example` — Continue hierarchically when necessary.

**Numbering rules:**

- Start the first `##` section at `1` in each note; number subsequent main sections sequentially.
- Reset each subsection counter under its new parent heading.
- Number all actual section headings from `##` onward; do not number the `#` document title.
- Normalize incorrect, missing, repeated, or inconsistent heading numbers instead of appending another prefix.
- Retain meaningful heading text and maintain the original order of ideas.
- Preserve logical heading hierarchy; avoid skipped levels, needless deep nesting, and new headings made only to create numbers.
- Update in-document links to automatically generated heading IDs if numbering changes those IDs, when changes can be made reliably. Preserve explicit heading anchors and external links. If safe updates cannot be verified, report affected links for review.
- Do not number headings inside fenced code blocks, embedded examples, or other protected content.
- Keep headings short and descriptive, with appropriate whitespace between major sections.

**Example:**

```markdown
# Binary Search

## 1. Introduction

### 1.1. Definition

### 1.2. Requirements

## 2. Implementation

### 2.1. Iterative Approach

#### 2.1.1. Edge Cases

### 2.2. Recursive Approach
```

### 2. Bold Important Keywords and Concepts

Actively identify important information that benefits from visual emphasis.

Use **bold** for:

- Important concepts and terminology.
- Definitions and their key terms.
- Fundamental rules, principles, and takeaways.
- Important conditions and requirements.
- Critical warnings and common pitfalls.
- Key distinctions in comparisons.
- Important conclusions already present in the note.

Formatting rules:

- Prefer bolding short, meaningful phrases.
- Bold the term being defined rather than the entire explanation.
- Use bold on first or particularly important occurrences rather than every repetition.
- Avoid bolding entire paragraphs, long sentences, or every list item.
- Preserve the original wording and meaning.
- Do not highlight information solely because it contains technical terminology.

Example:

Before:

Binary search works by repeatedly dividing the search interval in half.

After:

**Binary search** works by repeatedly dividing the search interval in half.

### 3. Inline Code and Technical Terms

Use backticks for:

- Variables and function names.
- Class and method names.
- Filenames and file paths.
- Shell commands and command-line flags.
- API identifiers and configuration keys.
- Literal values and code expressions.

Example:

Before:

The function search returns -1 when the target is not found.

After:

The function `search` returns `-1` when the target is not found.

Do not wrap general conceptual terminology in inline code merely for emphasis.

Do not alter the content of existing inline code.

### 4. Lists and Paragraphs

- Use bullet lists for related, nonsequential information.
- Use numbered lists for ordered steps or procedures.
- Maintain consistent list markers and indentation.
- Preserve meaningful nesting and relationships.
- Break visually dense paragraphs when a natural sentence boundary permits it.
- Use whitespace to distinguish separate ideas.
- Avoid converting every paragraph into a list.
- Do not split explanations so aggressively that context becomes fragmented.
- Preserve logical and instructional order.

### 5. Tables and Comparisons

Use tables when they improve the readability of information already expressed as a comparison.

Appropriate content includes:

- Differences between concepts.
- Advantages and disadvantages.
- Properties or characteristics.
- Existing complexity comparisons.
- Related terminology and definitions.

Rules:

- Preserve every original data value and qualification.
- Do not invent missing values or comparison categories.
- Do not convert detailed explanations into tables when nuance would be lost.
- Keep column headings descriptive.
- Ensure valid Markdown table syntax.
- Avoid excessively wide or complicated tables.
- Preserve existing tables when they are already readable.

### 6. Blockquotes, Notes, and Warnings

Use standard Markdown blockquotes to visually separate important information when appropriate.

Suitable content includes:

- Key takeaways.
- Important reminders.
- Warnings.
- Critical observations.
- Short conclusions.

Example:

> **Key Idea:** Binary search requires a monotonic search condition.

Rules:

- Only emphasize information already present in the source.
- Avoid turning ordinary paragraphs into excessive callouts.
- Use GitHub-style alerts only when the document or repository already uses them or the user requests them.
- Do not introduce unsupported Markdown extensions.
- Prefer portable Markdown syntax compatible with VS Code.

### 7. Visual Balance and Consistency

- Maintain consistent spacing between sections.
- Use bold, inline code, lists, and blockquotes intentionally.
- Avoid excessive bold, italics, nested lists, or decorative separators.
- Do not use emoji as decorative formatting unless already established by the document's style.
- Do not introduce HTML styling, colors, or custom CSS unless requested.
- Avoid unnecessary horizontal rules.
- Maintain a clean visual hierarchy that works in both source view and rendered preview.
- Prioritize readability over visual decoration.

## Formatting Decision Rule

For every proposed change, evaluate:

1. Does it improve readability, visual presentation, consistency, or Markdown correctness?
2. Does it preserve the original meaning and information?
3. Is it consistent with the document's existing style?
4. Is the change useful rather than merely cosmetic?

If any answer is uncertain, preserve the original content.

If a change risks altering meaning or technical correctness, do not make it. Report the concern separately.

## Procedure

### 1. Inspect the Target

- Read the target file before editing.
- For large files, inspect bounded sections while maintaining awareness of the complete structure.
- Identify headings, paragraphs, lists, tables, code blocks, mathematical expressions, images, and links.
- Identify key concepts, definitions, takeaways, and other information that may benefit from emphasis.
- Identify existing formatting conventions, terminology, and document structure.
- Check repository status when Git is available.
- Preserve unrelated changes and do not modify files outside the requested scope.

When given a folder:

- Identify Markdown files within the requested scope.
- Respect repository ignore rules when applicable.
- Do not modify generated files, dependencies, or unrelated directories.
- Preserve each file's established formatting conventions.
- Process files individually to keep changes manageable.

### 2. Plan the Cleanup

Determine which changes are beneficial:

- Correct broken Markdown syntax.
- Improve heading hierarchy.
- Improve spacing and paragraph readability.
- Bold important keywords and definitions.
- Apply inline code formatting where appropriate.
- Improve lists and tables.
- Emphasize existing key takeaways or warnings.
- Improve image alt text when supported by context.
- Correct obvious spelling or grammar errors.

Prioritize useful improvements.

Avoid unnecessary large-scale restructuring.

### 3. Improve Document Structure

- Ensure a logical heading hierarchy.
- Apply hierarchical section numbering to headings from `##` onward while keeping the `#` title unnumbered.
- Reset subsection numbering for each new parent and avoid duplicate prefixes.
- Verify internal heading links after renumbering; preserve explicit anchors and report links that cannot be updated safely.
- Group closely related content under descriptive headings when unambiguous.
- Preserve the original order of ideas whenever possible.
- Avoid major structural changes unless clearly necessary for readability.
- Do not invent new sections or missing explanations.

### 4. Apply Visual Formatting

- Bold important concepts, definitions, and keywords selectively.
- Use inline code for technical identifiers.
- Improve paragraph spacing and list formatting.
- Highlight existing important takeaways when useful.
- Use tables for clear comparisons only when appropriate.
- Preserve a balanced, uncluttered layout.
- Follow the Visual Formatting Guidelines.
- Avoid formatting changes that make the note harder to read or review.

### 5. Preserve Protected Content

Do not modify the contents of:

- Fenced code blocks, except when explicitly requested.
- Inline code expressions and technical identifiers.
- Shell commands and command-line arguments.
- Inline or block mathematical expressions.
- Mermaid diagrams and other diagram source blocks.
- YAML frontmatter and metadata values.
- Embedded HTML and specialized Markdown syntax.
- Markdown extensions such as task lists, footnotes, and custom directives.

Preserve:

- Code fence language identifiers.
- Existing algorithms and code behavior.
- Variable names and technical notation.
- Mathematical equations and complexity expressions.
- Extension-specific syntax unless explicitly requested to modify it.

Do not silently correct technical claims.

When technical content appears incorrect, report the issue separately rather than changing it.

### 6. Improve Images and Links

- Preserve all existing image and link destinations.
- Preserve relative paths, including paths containing spaces.
- Replace empty or generic image alt text with concise descriptions when the image's purpose is established by surrounding context.
- Do not invent visual details for images that cannot be inspected.
- Preserve image titles, dimensions, and embedded HTML attributes when present.
- Do not rename, move, or delete asset files.
- Ensure Markdown image and link syntax remains valid.

### 7. Correct Language Carefully

- Fix obvious spelling, punctuation, and grammar errors.
- Normalize inconsistent terminology only when the intended meaning is unambiguous.
- Preserve the author's writing style and technical vocabulary.
- Do not paraphrase correct explanations merely for stylistic variety.
- Avoid introducing changes that alter the precision of technical statements.
- Do not replace technical terminology with less precise synonyms.

### 8. Remove Accidental Artifacts

Remove only clearly accidental content, such as:

- Redundant blank lines.
- Broken or duplicated Markdown delimiters.
- Unambiguous temporary editing artifacts.
- Clearly accidental repeated characters.

Do not remove:

- Meaningful placeholders.
- TODOs and unanswered questions.
- Incomplete explanations.
- Draft sections.
- Intentional repetition used for learning or emphasis.

When unsure, preserve the content.

### 9. Validate Changes

After editing:

1. Review the modified file for valid Markdown structure.
2. Verify that headings follow a logical hierarchy and hierarchical numbering is sequential at each level.
3. Check emphasis syntax, code fences, lists, tables, links (including heading anchors after renumbering), and images.
4. Verify that bolding and visual emphasis improve readability without excessive decoration.
5. Confirm that code, mathematical expressions, commands, and technical identifiers remain unchanged.
6. Confirm that no sections, examples, explanations, or assets were accidentally removed.
7. Review the diff to identify unnecessary changes.
8. Run `git diff --check -- <file>` for applicable unstaged changes in a Git repository.
9. Check staged changes separately when relevant.
10. For untracked files or files outside Git, perform Markdown structure and content-preservation checks without treating Git absence as an error.
11. Do not stage, commit, rename, or delete files as part of validation.

For folder-wide formatting, validate each modified file.

If a validation tool is unavailable, report the limitation rather than claiming the check passed.

## Output

Report:

- **Files:** Markdown files modified.
- **Formatting:** Main visual and structural improvements.
- **Highlights:** Important keywords, definitions, or takeaways emphasized.
- **Preservation:** Whether technical content, code, math, links, and assets were preserved.
- **Validation:** Checks performed, results, and any limitations.
- **Review needed:** Potential technical errors or ambiguous content left unchanged.

Keep the final report concise.

## Quality Checklist

### Structure and Readability

- [ ] Heading hierarchy and hierarchical section numbering are logical and consistent.
- [ ] Existing document style is respected.
- [ ] Paragraphs and lists are easy to read.
- [ ] Important concepts and definitions are easy to locate.
- [ ] Visual formatting is balanced and not excessive.

### Markdown Formatting

- [ ] Important keywords are selectively bolded.
- [ ] Technical identifiers use appropriate inline code formatting.
- [ ] Lists, tables, and code fences render correctly.
- [ ] Notes and warnings are clearly presented when useful.
- [ ] Markdown syntax remains compatible with the intended VS Code preview.

### Content Preservation

- [ ] Technical meaning and author intent are preserved.
- [ ] Code and mathematical expressions are unchanged.
- [ ] YAML frontmatter and specialized syntax are preserved.
- [ ] Image alt text is meaningful and supported by context.
- [ ] Asset paths and external link destinations are unchanged; internal links affected by numbered headings are updated safely or flagged.
- [ ] No meaningful TODOs, draft content, or explanations were removed.

### Validation

- [ ] No accidental content loss or unrelated changes.
- [ ] Available validation checks pass.
- [ ] Unverified or ambiguous content is reported separately.
