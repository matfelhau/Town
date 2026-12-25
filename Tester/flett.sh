#!/usr/bin/env bash
# Fra prosjektroten: Tester/flett.sh 163 155 156 154
# Kjør bare med grener du stoler på. Prøvene kjører kode fra hver gren.
set -euo pipefail
if (($# == 0)); then echo "Bruk: Tester/flett.sh <PR> ..." >&2; exit 2; fi
for nr in "$@"; do
    [[ $nr =~ ^[1-9][0-9]*$ ]] || { echo "Ugyldig nummer: $nr" >&2; exit 2; }
done
rot=$(git rev-parse --show-toplevel)
url=$(git remote get-url origin)
gren=claude/project-thread-fu2nlc
mappe=$(mktemp -d)
trap 'rm -rf -- "$mappe"' EXIT
git clone -q --shared --no-checkout "$rot" "$mappe/kopi"
cd "$mappe/kopi"
git remote set-url origin "$url"
git config user.name matfelhau
git config user.email 111960714+matfelhau@users.noreply.github.com
git fetch -q --no-tags origin "$gren"
git checkout -q --detach FETCH_HEAD
echo "Samlegren $(git rev-parse --short HEAD)"
feil=0
prov() {
    local navn=$1
    shift
    if "$@" >"$mappe/logg" 2>&1; then
        echo "  PR $nr $navn OK"
    else
        echo "  PR $nr $navn FEIL"
        if [[ $navn == bygg.sh ]]; then grep '^Kjører ' "$mappe/logg" | tail -1 || true; fi
        tail -8 "$mappe/logg"
        feil=1
    fi
}

for nr in "$@"; do
    if ! git fetch -q --no-tags origin "pull/$nr/head"; then
        echo "PR $nr kunne ikke hentes"; feil=1; continue
    fi
    id=$(git rev-parse --short FETCH_HEAD)
    if git merge-base --is-ancestor FETCH_HEAD HEAD; then
        echo "PR $nr $id er allerede med"; continue
    fi
    if ! git merge --no-ff --no-edit -q FETCH_HEAD >"$mappe/flett" 2>&1; then
        if git rev-parse -q --verify MERGE_HEAD >/dev/null; then
            echo "PR $nr $id konflikt, hopper over"
            git diff --name-only --diff-filter=U
            git merge --abort
        else
            echo "PR $nr $id kunne ikke flettes"; cat "$mappe/flett"
        fi
        feil=1; continue
    fi
    echo "PR $nr $id flettet"
    prov bygg.sh bash Tester/bygg.sh
    prov uekte.sh bash Tester/uekte.sh
    for fil in bildenavn spilltekst bildeark replikker; do
        prov "$fil.js" node "Tester/$fil.js"
    done
done
exit "$feil"
