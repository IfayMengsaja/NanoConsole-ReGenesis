#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REV="d6216f7537b73c4f757730504f47842c2e1920f3"
DEST="$ROOT/_work/upstream/NFS3"
mkdir -p "$(dirname "$DEST")"
if [[ -d "$DEST/.git" ]]; then
  git -C "$DEST" fetch --depth 1 origin "$REV"
else
  rm -rf "$DEST"
  git clone --filter=blob:none https://github.com/Buyukcaglar/NFS3.git "$DEST"
fi
git -C "$DEST" checkout --detach "$REV"
[[ "$(git -C "$DEST" rev-parse HEAD)" == "$REV" ]]
[[ -z "$(git -C "$DEST" status --porcelain)" ]]
printf 'Pinned NFS3 upstream ready at %s\n' "$DEST"
