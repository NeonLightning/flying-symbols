#!/bin/sh
set -eu

project=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
output=$(realpath -m -- "${1:-$project/flyingsymbols-lockscreen-installer.run}")
work=$(mktemp -d "$project/.lockscreen-installer-build.XXXXXX")
result=''
trap 'rm -rf -- "$work"; [ -z "$result" ] || rm -f -- "$result"' EXIT

for command in realpath tar xz; do
    command -v "$command" >/dev/null 2>&1 || {
        printf 'Required packaging utility is missing: %s\n' "$command" >&2
        exit 1
    }
done
test -f "$project/plasma/metadata.json" || {
    printf 'The Plasma lockscreen package is missing: %s/plasma\n' "$project" >&2
    exit 1
}
test -x "$project/install-lockscreen.sh" || {
    printf 'The lockscreen setup script is missing: %s/install-lockscreen.sh\n' "$project" >&2
    exit 1
}

XZ_OPT='-9e -T2' tar -cJf "$work/payload.tar.xz" --sort=name --mtime=@0 \
    --owner=0 --group=0 --numeric-owner -C "$project" \
    install-lockscreen.sh plasma
result=$(mktemp -- "$output.tmp.XXXXXX")
cat -- "$project/install-flyingsymbols-lockscreen.sh" > "$result"
printf '\n__FLYINGSYMBOLS_LOCKSCREEN_PAYLOAD__\n' >> "$result"
cat -- "$work/payload.tar.xz" >> "$result"
chmod 755 "$result"
mv -f -- "$result" "$output"
result=''
printf 'Packaged %s (%s bytes)\n' "$output" "$(wc -c < "$output")"
