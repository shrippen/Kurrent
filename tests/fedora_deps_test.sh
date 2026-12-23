#!/usr/bin/env bash
# install-linux.sh and README.md must name the same Fedora build packages.
set -euo pipefail
ROOT="$(dirname "$0")/.."
INSTALLER="${ROOT}/install-linux.sh"

# Package names, one per line: drop the shell and dnf words around them.
packages() {
    tr -s ' \t\\' '\n' | grep -vxE '|sudo|run_root|dnf|install|-y|if|!|then|fi|\|\||true|;|;;|fedora\)' \
        | sed 's/;$//' | sort -u
}

# README: the code block after "On Fedora:".
readme=$(sed -n '/^On Fedora:/,/^Without the KRunner/p' "${ROOT}/README.md" \
    | sed -n '/^```bash/,/^```$/p' | grep -v '^```' | packages)

# Installer: the fedora branch of install_build_deps. git, curl and tar only fetch the source.
installer=$(sed -n '/^install_build_deps()/,/^}/p' "${INSTALLER}" \
    | sed -n '/^ *fedora)/,/;;/p' | packages | grep -vxE 'git|curl|tar')

failed=0
if ! diff <(echo "${readme}") <(echo "${installer}"); then
    echo "Fedora packages differ: '<' only README.md, '>' only install-linux.sh"
    failed=1
fi

# The hint for Fedora Atomic may only name -devel packages the README has (or a glob).
for package in $(grep 'warn ".*qt6-qtbase-devel\|warn ".*akonadi.*-devel' "${INSTALLER}" \
    | grep -oE '[a-z0-9*-]+-devel'); do
    if [[ "${package}" != *'*'* ]] && ! grep -qxF "${package}" <<<"${readme}"; then
        echo "Atomic hint names a package the README does not: ${package}"
        failed=1
    fi
done
exit "${failed}"
