#!/usr/bin/env bash
# Checks uninstall.sh against a fake kpackagetool6 in a throwaway home: --dry-run changes nothing
# (it used to unregister the plasmoid), the real run unregisters and removes.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PLASMOID_ID="io.github.shrippen.Kurrent"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
failures=0

fail() {
    echo "FAIL: $*" >&2
    failures=$((failures + 1))
}

# The fake records its arguments instead of touching the desktop.
export CALLS="${WORK}/calls"
mkdir -p "${WORK}/bin"
printf '#!/usr/bin/env bash\necho "$*" >>"$CALLS"\n' >"${WORK}/bin/kpackagetool6"
chmod +x "${WORK}/bin/kpackagetool6"

PREFIX_DIR="${WORK}/home/.local"
PLASMOID_DIR="${PREFIX_DIR}/share/plasma/plasmoids/${PLASMOID_ID}"
mkdir -p "$PLASMOID_DIR" "${PREFIX_DIR}/bin"
touch "${PLASMOID_DIR}/metadata.json" "${PREFIX_DIR}/bin/kurrent-tui"

run_uninstall() {
    : >"$CALLS"
    HOME="${WORK}/home" PREFIX="$PREFIX_DIR" PATH="${WORK}/bin:${PATH}" \
        bash "${ROOT}/uninstall.sh" --no-restart "$@" </dev/null >"${WORK}/out" 2>&1
}

before="$(find "${WORK}/home" | sort)"
run_uninstall --dry-run || fail "--dry-run exits with an error"
if [[ -s "$CALLS" ]]; then
    fail "--dry-run calls kpackagetool6: $(tr '\n' ';' <"$CALLS")"
fi
if [[ "$(find "${WORK}/home" | sort)" != "$before" ]]; then
    fail "--dry-run changes files"
fi
if ! grep -q "would unregister: ${PLASMOID_ID}" "${WORK}/out"; then
    fail "--dry-run does not name the plasmoid it would unregister"
fi

run_uninstall || fail "the real run exits with an error"
if ! grep -q -- "-r ${PLASMOID_ID}" "$CALLS"; then
    fail "the real run does not unregister the plasmoid"
fi
if [[ -e "$PLASMOID_DIR" || -e "${PREFIX_DIR}/bin/kurrent-tui" ]]; then
    fail "the real run leaves files behind"
fi

if ((failures > 0)); then
    exit 1
fi
echo "OK"
