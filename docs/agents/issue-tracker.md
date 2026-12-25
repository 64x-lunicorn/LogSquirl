# Issue tracker: GitHub

Issues and specs for this repo live as GitHub issues. Use the `gh` CLI for all operations.

## Conventions

- **Create an issue**: `gh issue create --title "..." --body "..."`. Use a heredoc for multi-line bodies.
- **Read an issue**: `gh issue view <number> --comments`, filtering comments by `jq` and also fetching labels.
- **List issues**: `gh issue list --state open --json number,title,body,labels,comments --jq '[.[] | {number, title, body, labels: [.labels[].name], comments: [.comments[].body]}]'` with appropriate `--label` and `--state` filters.
- **Comment on an issue**: `gh issue comment <number> --body "..."`
- **Apply / remove labels**: `gh issue edit <number> --add-label "..."` / `--remove-label "..."`
- **Close**: `gh issue close <number> --comment "..."`

Infer the repo from `git remote -v`; `gh` does this automatically when run inside a clone.

## Release planning: milestones

Which release a ticket is planned for is its **milestone**, never a label. Labels say what kind of ticket it is and where it stands in triage.

LogSquirl is in maintenance mode (`CONTRIBUTING.md`, *Maintenance mode*): bugs and vulnerabilities are fixed, new features are the exception.

- **A new milestone takes fixes and maintenance, plus features the maintainer has accepted after review.** Nothing else goes in.
- **A feature request starts in the backlog**, without a milestone, and is always reviewed. The review decides whether it belongs in LogSquirl itself, or whether it is useful and important enough to become a plugin or part of an existing plugin. Only the maintainer accepts one and gives it a milestone.
- **Planned releases come at most once every three months.** Urgent bug fixes and security patches do not wait for one: they ship as a patch version of the current stable release, without a beta.
- **One milestone per planned release**, named like the release tag without the `v`: `26.11.0`, `26.12.0`, …
- **No milestone means backlog**: wanted, but not planned for a release yet. There is no "Later" milestone.
- **Every other ticket gets its milestone when it is filed**: the release it is planned for. Whoever files it, the maintainer or an agent, sets it; if that release has no milestone yet, they create it (`gh api repos/<owner>/<repo>/milestones -f title=<release>`). An agent that finishes a ticket leaves its milestone as it is.
- **Only the maintainer moves a ticket to another milestone or removes it.**
- **An agent may filter by milestone** to find the planned work: `gh issue list --milestone "26.11.0" --state open`. Among `ready-for-agent` tickets, those in the nearest open milestone come first.
- **A release that has gone into beta takes fixes only.** Accepted features go into the next milestone.
- **Milestone work goes to `dev`**, not to `master` (`BUILD.md`, *Branches*). Its tickets are closed when they are done, not when they are released.
- **A ticket is closed once its pull request is merged to `dev` and every acceptance criterion is met.** `Closes #N` takes effect only on `master`, so whoever merges it closes the ticket by hand, with a comment that links the pull request and says the change ships with the milestone's release. The ticket keeps its milestone, which says which release that is.
- **A ticket stays open while a criterion can only be checked on `master`**, such as a scheduled workflow or the configuration of an update bot. Whoever merges it comments with the pull request and what is left to check. Before picking up an open ticket, check that no merged pull request already covers it, and treat a blocker whose pull request is merged to `dev` as done.
- **At release** the maintainer closes the milestone. Anything still open is moved to the next milestone or back to the backlog, deliberately.

## Pull requests as a triage surface

**PRs as a request surface: no.** _(Set to `yes` if this repo treats external PRs as feature requests; `/triage` reads this flag.)_

When set to `yes`, PRs run through the same labels and states as issues, using the `gh pr` equivalents:

- **Read a PR**: `gh pr view <number> --comments` and `gh pr diff <number>` for the diff.
- **List external PRs for triage**: `gh pr list --state open --json number,title,body,labels,author,authorAssociation,comments` then keep only `authorAssociation` of `CONTRIBUTOR`, `FIRST_TIME_CONTRIBUTOR`, or `NONE` (drop `OWNER`/`MEMBER`/`COLLABORATOR`).
- **Comment / label / close**: `gh pr comment`, `gh pr edit --add-label`/`--remove-label`, `gh pr close`.

GitHub shares one number space across issues and PRs, so a bare `#42` may be either: resolve with `gh pr view 42` and fall back to `gh issue view 42`.

## When a skill says "publish to the issue tracker"

Create a GitHub issue.

## When a skill says "fetch the relevant ticket"

Run `gh issue view <number> --comments`.

## Wayfinding operations

Used by `/wayfinder`. The **map** is a single issue with **child** issues as tickets.

- **Map**: a single issue labelled `wayfinder:map`, holding the Notes / Decisions-so-far / Fog body. `gh issue create --label wayfinder:map`.
- **Child ticket**: an issue linked to the map as a GitHub sub-issue (`gh api` on the sub-issues endpoint). Where sub-issues aren't enabled, add the child to a task list in the map body and put `Part of #<map>` at the top of the child body. Labels: `wayfinder:<type>` (`research`/`prototype`/`grilling`/`task`). Once claimed, the ticket is assigned to the driving dev.
- **Blocking**: GitHub's **native issue dependencies**, the canonical, UI-visible representation. Add an edge with `gh api --method POST repos/<owner>/<repo>/issues/<child>/dependencies/blocked_by -F issue_id=<blocker-db-id>`, where `<blocker-db-id>` is the blocker's numeric **database id** (`gh api repos/<owner>/<repo>/issues/<n> --jq .id`, _not_ the `#number` or `node_id`). GitHub reports `issue_dependencies_summary.blocked_by` (open blockers only, the live gate). Where dependencies aren't available, fall back to a `Blocked by: #<n>, #<n>` line at the top of the child body. A ticket is unblocked when every blocker is closed.
- **Frontier query**: list the map's open children (`gh issue list --state open`, scoped to the map's sub-issues / task list), drop any with an open blocker (`issue_dependencies_summary.blocked_by > 0`, or an open issue in the `Blocked by` line) or an assignee; first in map order wins.
- **Claim**: `gh issue edit <n> --add-assignee @me`, the session's first write.
- **Resolve**: `gh issue comment <n> --body "<answer>"`, then `gh issue close <n>`, then append a context pointer (gist + link) to the map's Decisions-so-far.
