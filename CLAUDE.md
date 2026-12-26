# Clinamen — working rules

The app and its repository were called Circles until 26 Dec 2026; the older notes still say so.

- Everything in the project (code, comments, docs, commit messages) is in English; the chat with the owner is in Spanish.
- The app is being ported from a web prototype (`web/index.html`, frozen: the reference, do not change it) to C++/JUCE (`plugin/`), by `docs/port-prompt.md`.
  The engine (`plugin/Source/dsp`) has no JUCE and must sound as the web's (see `docs/DECISIONS.md`).
- Same rules as the other ixi apps; shared decisions live in https://github.com/enrike/ixi-juce-guide (read it first,
  reuse `templates/` when the JUCE port starts).
- **The common line comes first** (guide, "The common line comes first" and §1 "Stay in sync"). All the ixi apps follow one line,
  as far as each one allows. Before any change, check how the guide and the other apps do it, and do it the same way (names, texts,
  sizes, behaviour, session format, code). Never change a file copied from `templates/` only here: ask for the change in the template. If another
  app could want what you did, propose it for the guide. **Only the guide session edits ixi-juce-guide** (its id is in the guide, §1):
  send it your proposal with `send_message` and tell the owner; no branches, commits or merges there from here. Differ only with the owner's yes, and write the reason in `docs/DECISIONS.md`.
- **In line with the guide** (guide §1, `SYNC.md`): before starting anything and before asking for a merge, update the guide's clone and run its
  `templates/scripts/check-guide.sh` here. What is in the guide's `main` already has the owner's yes: build it on a branch without asking again (still ask
  before pushing and merging). A new session first sends its id to the guide session. Keep "Guide: <commit>" in `docs/STATUS.md`.
- Commit locally after every change; push only when the owner says so; never push to `main`.
