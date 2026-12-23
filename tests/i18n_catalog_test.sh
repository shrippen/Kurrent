#!/usr/bin/env bash
# Every i18n text of the parts po/Messages.sh collects has an entry in every catalog.
#
#   sources ─ Messages.sh (xgettext) ─► template ─ msgmerge with po/<lang>.po ─► untranslated = failure
#
# An entry marked fuzzy counts as known: it waits for a speaker and shows in English until then.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SKIPPED=77

for tool in xgettext msgmerge msgattrib; do
    if command -v "${tool}" >/dev/null 2>&1; then
        continue
    fi
    echo "${tool} not found (gettext)"
    # The CI promises gettext (KURRENT_REQUIRE_TRANSLATION).
    [[ -n "${KURRENT_REQUIRE_TRANSLATION:-}" ]] && exit 1
    exit "${SKIPPED}"
done

podir="$(mktemp -d)"
trap 'rm -rf "${podir}"' EXIT
export podir
# The keywords KDE's own extraction uses; -C reads QML and JavaScript well enough.
export XGETTEXT="xgettext --from-code=UTF-8 -C --kde -ki18n:1 -ki18nc:1c,2 -ki18np:1,2 -ki18ncp:1c,2,3"

cd "${ROOT}"
sh po/Messages.sh 2>"${podir}/xgettext.log" || { cat "${podir}/xgettext.log"; exit 1; }
template="$(echo "${podir}"/*.pot)"
grep -q '^msgid ".' "${template}" || { echo "no texts found in ${template}"; exit 1; }

failed=0
for po in po/*.po; do
    missing="$(msgmerge --quiet --no-fuzzy-matching --no-wrap -o - "${po}" "${template}" \
               | msgattrib --untranslated --no-obsolete --no-wrap | sed -n '/^#:/,$p')"
    if [[ -z "${missing}" ]]; then
        continue
    fi
    echo "${po}: texts without a translation (add them in po/, then po/generate_po.py):"
    echo "${missing}"
    failed=1
done
exit "${failed}"
