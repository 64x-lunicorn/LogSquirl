#!/usr/bin/env bash
# The repository settings the workflows rely on but cannot declare themselves
# (#201): read-only GITHUB_TOKEN by default, no pull requests created or
# approved by workflows, an explicit allowlist of third-party actions, SHA
# pinning required (#202), protected release tags, and the same protection for
# master and dev (#1097); plus the head branch of a pull request deleted when it
# is merged (#773), which nothing else cleans up. .github/scripts/stale-branches.sh lists what is left over.
#
# Usage:
#   .github/scripts/repo-settings.sh check    # report drift, exit 1 on any
#   .github/scripts/repo-settings.sh apply    # make the settings match
#   .github/scripts/repo-settings.sh apply --defer-sha-pinning
#   .github/scripts/repo-settings.sh list-allowed   # ALLOWED_ACTIONS, one per line
#
# --defer-sha-pinning leaves sha_pinning_required as it is (and check does not
# report it). Use it while master still has workflows with unpinned actions:
# requiring pins then fails every run on master and in open pull requests.
#
# Needs `gh` authenticated as a repository admin. Adding a third-party action
# to a workflow means adding it to ALLOWED_ACTIONS here and re-running apply;
# otherwise the job using it fails with "action is not allowed".
# check-action-allowlist.py reads list-allowed and fails a pull request whose
# workflows (or the actions they call internally) need a pattern missing here.
set -euo pipefail

REPO=${REPO:-64x-lunicorn/LogSquirl}
mode=${1:-check}
defer_sha_pinning=false
if [ "${2:-}" = "--defer-sha-pinning" ]; then
  defer_sha_pinning=true
elif [ -n "${2:-}" ]; then
  echo "usage: $0 check|apply [--defer-sha-pinning] | list-allowed" >&2
  exit 2
fi

# GitHub-owned actions (actions/*, github/*) are allowed separately.
ALLOWED_ACTIONS=(
  'anchore/sbom-action@*'
  'apple-actions/import-codesign-certs@*'
  'aquasecurity/trivy-action@*'
  # Called from inside trivy-action; the allowlist covers nested actions too.
  'aquasecurity/setup-trivy@*'
  'dawidd6/action-download-artifact@*'
  'docker/build-push-action@*'
  'docker/login-action@*'
  'docker/setup-buildx-action@*'
  # Docker actions without nested ones; a pattern matches subdirectories only
  # when it names them.
  'google/clusterfuzzlite/actions/build_fuzzers@*'
  'google/clusterfuzzlite/actions/run_fuzzers@*'
  'ilammy/msvc-dev-cmd@*'
  'jurplel/install-qt-action@*'
  # install-qt-action runs its implementation from this subdirectory ("$/action");
  # a pattern matches subdirectories only when it names them.
  'jurplel/install-qt-action/action@*'
  'mozilla-actions/sccache-action@*'
  'ossf/scorecard-action@*'
  'SamKirkland/FTP-Deploy-Action@*'
  'sigstore/cosign-installer@*'
  'softprops/action-gh-release@*'
  'zizmorcore/zizmor-action@*'
)

TAG_RULESET_NAME="Protect release tags"
MASTER_RULESET_NAME="Protect Master"
DEV_RULESET_NAME="Protect dev"
KEEP_DEV_RULESET_NAME="Keep dev"

# What master and dev both ask for (#1097): changes only by a pull request that
# is up to date with the branch and passed the required checks. No linear
# history: dev is merged into master, and master into dev, with a merge commit,
# so that neither loses track of what it has from the other. Admins may merge a
# pull request past the rules, but not push past them.
protected_branch_ruleset() { # name, ref
  jq -n --arg name "$1" --arg ref "$2" '{
    name: $name,
    target: "branch",
    enforcement: "active",
    bypass_actors: [{actor_id: 5, actor_type: "RepositoryRole", bypass_mode: "pull_request"}],
    conditions: {ref_name: {include: [$ref], exclude: []}},
    rules: [
      {type: "deletion"},
      {type: "non_fast_forward"},
      {type: "pull_request", parameters: {
        allowed_merge_methods: ["merge", "squash"],
        dismiss_stale_reviews_on_push: true,
        require_code_owner_review: true,
        require_extra_approval_for_unattributed_changes: true,
        require_last_push_approval: false,
        required_approving_review_count: 0,
        required_review_thread_resolution: false
      }},
      {type: "required_status_checks", parameters: {
        do_not_enforce_on_create: false,
        strict_required_status_checks_policy: true,
        required_status_checks: [
          {context: "CI passed", integration_id: 15368},
          {context: "Changelog", integration_id: 15368}
        ]
      }}
    ]
  }'
}

# dev is the head branch of the pull request that releases a milestone, and
# delete_branch_on_merge would delete it then. Nobody bypasses this one, not
# even the admin who merges.
keep_dev_ruleset() {
  jq -n --arg name "$KEEP_DEV_RULESET_NAME" '{
    name: $name,
    target: "branch",
    enforcement: "active",
    bypass_actors: [],
    conditions: {ref_name: {include: ["refs/heads/dev"], exclude: []}},
    rules: [{type: "deletion"}, {type: "non_fast_forward"}]
  }'
}

branch_rulesets() { # one ruleset per line
  protected_branch_ruleset "$MASTER_RULESET_NAME" "~DEFAULT_BRANCH" | jq -c .
  protected_branch_ruleset "$DEV_RULESET_NAME" refs/heads/dev | jq -c .
  keep_dev_ruleset | jq -c .
}

# The parts of a ruleset this script decides, in one order, so that a field
# GitHub adds later is no drift.
ruleset_facts() {
  jq -cS '{
    target, enforcement,
    refs: .conditions.ref_name,
    bypass: [.bypass_actors[] | {actor_id, actor_type, bypass_mode}],
    rules: ([.rules[].type] | sort),
    merge_methods: ([.rules[] | select(.type == "pull_request").parameters.allowed_merge_methods[]] | sort),
    code_owner: [.rules[] | select(.type == "pull_request").parameters.require_code_owner_review],
    up_to_date: [.rules[] | select(.type == "required_status_checks").parameters.strict_required_status_checks_policy],
    checks: ([.rules[] | select(.type == "required_status_checks").parameters.required_status_checks[].context] | sort)
  }'
}

ruleset_id() { # name
  gh api --paginate "repos/$REPO/rulesets" | jq -r --arg name "$1" '.[] | select(.name == $name) | .id'
}

put_ruleset() { # ruleset
  local id
  id=$(ruleset_id "$(jq -r .name <<<"$1")")
  if [ -z "$id" ]; then
    gh api -X POST "repos/$REPO/rulesets" --input - <<<"$1" > /dev/null
  else
    gh api -X PUT "repos/$REPO/rulesets/$id" --input - <<<"$1" > /dev/null
  fi
}

drift=0
report() { # name, expected, actual
  if [ "$2" = "$3" ]; then
    echo "ok     $1"
  else
    echo "DRIFT  $1: expected $2, got $3"
    drift=1
  fi
}

allowed_json() {
  printf '%s\n' "${ALLOWED_ACTIONS[@]}" | LC_ALL=C sort | jq -R . | jq -cs .
}

check() {
  local perms workflow selected ruleset_id wanted name id
  perms=$(gh api "repos/$REPO/actions/permissions")
  report "actions allowed_actions" selected "$(jq -r .allowed_actions <<<"$perms")"
  if [ "$defer_sha_pinning" = false ]; then
    report "actions sha_pinning_required" true "$(jq -r .sha_pinning_required <<<"$perms")"
  fi

  report "delete_branch_on_merge" true "$(gh api "repos/$REPO" --jq .delete_branch_on_merge)"

  workflow=$(gh api "repos/$REPO/actions/permissions/workflow")
  report "default_workflow_permissions" read "$(jq -r .default_workflow_permissions <<<"$workflow")"
  report "can_approve_pull_request_reviews" false "$(jq -r .can_approve_pull_request_reviews <<<"$workflow")"

  if [ "$(jq -r .allowed_actions <<<"$perms")" = selected ]; then
    selected=$(gh api "repos/$REPO/actions/permissions/selected-actions")
    report "github_owned_allowed" true "$(jq -r .github_owned_allowed <<<"$selected")"
    report "verified_allowed" false "$(jq -r .verified_allowed <<<"$selected")"
    report "patterns_allowed" "$(allowed_json)" "$(jq -c '.patterns_allowed | sort' <<<"$selected")"
  fi

  report "merge commits and squash merges allowed" "true true" \
    "$(gh api "repos/$REPO" --jq '"\(.allow_merge_commit) \(.allow_squash_merge)"')"

  while IFS= read -r wanted; do
    name=$(jq -r .name <<<"$wanted")
    id=$(ruleset_id "$name")
    if [ -z "$id" ]; then
      report "ruleset $name" present missing
    else
      report "ruleset $name" "$(ruleset_facts <<<"$wanted")" "$(gh api "repos/$REPO/rulesets/$id" | ruleset_facts)"
    fi
  done < <(branch_rulesets)

  ruleset_id=$(ruleset_id "$TAG_RULESET_NAME")
  if [ -z "$ruleset_id" ]; then
    report "tag ruleset" present missing
  else
    local ruleset
    ruleset=$(gh api "repos/$REPO/rulesets/$ruleset_id")
    report "tag ruleset enforcement" active "$(jq -r .enforcement <<<"$ruleset")"
    report "tag ruleset target" '["refs/tags/v*"]' "$(jq -c .conditions.ref_name.include <<<"$ruleset")"
    report "tag ruleset rules" '["creation","deletion","update"]' "$(jq -c '[.rules[].type] | sort' <<<"$ruleset")"
  fi
}

apply() {
  # The allowlist can only be written once allowed_actions is "selected"; jobs
  # starting in the seconds between the two calls see GitHub-owned actions only.
  local sha_pinning=true
  if [ "$defer_sha_pinning" = true ]; then
    sha_pinning=$(gh api "repos/$REPO/actions/permissions" --jq .sha_pinning_required)
  fi
  gh api -X PUT "repos/$REPO/actions/permissions" \
    -F enabled=true -f allowed_actions=selected -F sha_pinning_required="$sha_pinning" > /dev/null
  jq -n --argjson patterns "$(allowed_json)" \
    '{github_owned_allowed: true, verified_allowed: false, patterns_allowed: $patterns}' |
    gh api -X PUT "repos/$REPO/actions/permissions/selected-actions" --input - > /dev/null
  gh api -X PUT "repos/$REPO/actions/permissions/workflow" \
    -f default_workflow_permissions=read -F can_approve_pull_request_reviews=false > /dev/null
  gh api -X PATCH "repos/$REPO" -F delete_branch_on_merge=true \
    -F allow_merge_commit=true -F allow_squash_merge=true > /dev/null

  local ruleset
  while IFS= read -r ruleset; do
    put_ruleset "$ruleset"
  done < <(branch_rulesets)

  # Only repository admins (role id 5) may create release tags; nobody may move
  # or delete one, so a published release keeps pointing at what was attested.
  local body
  body=$(jq -n --arg name "$TAG_RULESET_NAME" '{
    name: $name,
    target: "tag",
    enforcement: "active",
    bypass_actors: [{actor_id: 5, actor_type: "RepositoryRole", bypass_mode: "always"}],
    conditions: {ref_name: {include: ["refs/tags/v*"], exclude: []}},
    rules: [{type: "creation"}, {type: "update"}, {type: "deletion"}]
  }')
  put_ruleset "$body"
}

case "$mode" in
  list-allowed) printf '%s\n' "${ALLOWED_ACTIONS[@]}"; exit 0 ;;
  check) check ;;
  apply) apply; check ;;
  *) echo "usage: $0 check|apply [--defer-sha-pinning] | list-allowed" >&2; exit 2 ;;
esac
exit $drift
